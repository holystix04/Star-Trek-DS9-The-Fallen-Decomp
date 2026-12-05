"""Compiled VB5 form designs: the binary a GUI table entry points at.

The stream is what the compiler writes from the loaded form: a header, the
form's own property record, then its controls and menus as nested records.
Each property is a one-byte index into the control type's property table
in the runtime, followed by a value whose encoding the table entry gives.
The tables are read from the MSVBVM50.DLL the toolchain installs (VB5's
differ from VB6's), so nothing about them is kept in the repository.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from functools import lru_cache
from pathlib import Path

from .vb5 import Mem

# The cType byte of a record: VB's intrinsic controls. 0xFF is a hosted
# (ActiveX) control.
CTYPES = {0: "PictureBox", 1: "Label", 2: "TextBox", 3: "Frame", 4: "CommandButton",
          5: "CheckBox", 6: "OptionButton", 7: "ComboBox", 8: "ListBox", 9: "HScrollBar",
          10: "VScrollBar", 11: "Timer", 13: "Form", 16: "DriveListBox", 17: "DirListBox",
          18: "FileListBox", 19: "Menu", 20: "MDIForm", 22: "Shape", 23: "Line", 24: "Image",
          37: "Data", 38: "OLE", 0xFF: "OCX"}

# Class records in MSVBVM50: the class name is at +0x2C and the property
# table at +0x40 (see `property_tables`).
CLASS_NAME_AT, CLASS_TABLE_AT = 0x2C, 0x40


@dataclass(frozen=True)
class PropDesc:
    index: int
    name: str
    flags: int

    @property
    def ser(self) -> int:
        return self.flags & 0x7F

    @property
    def callback(self) -> bool:
        return bool(self.flags & 0x10000000)


@lru_cache(maxsize=2)
def property_tables(runtime: str) -> dict[str, list[PropDesc]]:
    """{control class: its property descriptors, by stream index}, read from
    MSVBVM50.DLL. A table is an array of pointers to 16-byte descriptors
    whose first field names the property; the class records that point at
    them are found by the class name they carry."""
    m = Mem(Path(runtime))
    text_lo, text_n = m.section(".text")

    def is_desc(p: int) -> bool:
        return p % 4 == 0 and m.ok(p) and text_lo <= p < text_lo + text_n + 0x200000 \
            and m.cstr(m.u32(p), 48) is not None

    def table(va: int) -> list[PropDesc]:
        out = []
        while is_desc(m.u32(va + 4 * len(out))):
            d = m.u32(va + 4 * len(out))
            out.append(PropDesc(len(out), m.cstr(m.u32(d)), m.u32(d + 4)))
        return out

    tables: dict[str, list[PropDesc]] = {}
    for name in ["Form", "MDIForm", "Data", "OLE", "Frame", "CheckBox", "ComboBox", "DirListBox",
                 "DriveListBox", "TextBox", "FileListBox", "Label", "Image", "ListBox", "Line",
                 "Menu", "OptionButton", "PictureBox", "CommandButton", "VScrollBar",
                 "HScrollBar", "Shape", "Timer", "UserControl"]:
        for s in m.find_all(name.encode() + b"\0"):
            for rec in m.refs(s):
                rec -= CLASS_NAME_AT
                t = m.u32(rec + CLASS_TABLE_AT)
                if m.ok(t) and is_desc(m.u32(t)) and m.cstr(m.u32(m.u32(t))) == "Name":
                    tables.setdefault(name, table(t))
    # The extender of a hosted control has no class name of its own: it is
    # the table that starts Name, Index, _, Left and keeps OleObjectBlob at
    # 45. Of the two, VB5 uses the one that ends with ToolTipText.
    for rec in range(0, len(m.m) - CLASS_TABLE_AT - 4, 4):
        t = struct.unpack_from("<I", m.m, rec + CLASS_TABLE_AT)[0]
        if not (m.ok(t) and is_desc(m.u32(t))):
            continue
        tb = table(t)
        names = [d.name for d in tb]
        if names[:4] == ["Name", "Index", "_", "Left"] and len(names) > 45 \
                and names[45] == "OleObjectBlob" and names[-1] == "ToolTipText":
            tables["OCX"] = tb
            break
    return tables


@dataclass
class Prop:
    index: int
    name: str
    kind: str          # how the value was encoded
    value: object
    raw: bytes         # the value's bytes in the stream


@dataclass
class Control:
    cid: int
    name: str
    ctype: int
    array_index: int | None
    props: list[Prop]
    children: list["Control"] = field(default_factory=list)
    is_menu: bool = False
    progid: str | None = None

    @property
    def type_name(self) -> str:
        return self.progid or CTYPES.get(self.ctype, f"type{self.ctype}")

    def prop(self, name: str):
        for p in self.props:
            if p.name == name:
                return p.value
        return None


@dataclass
class FormData:
    raw: bytes
    header: bytes
    form: Control
    tail: bytes = b""


class FormReader:
    def __init__(self, data: bytes, tables: dict[str, list[PropDesc]], ocx_table=None):
        self.d = data
        self.t = tables
        self.pos = 0
        # cId -> "OCX" or "OCX-small", chosen by the caller from ControlInfo
        self.ocx_table = ocx_table or {}

    def u8(self) -> int:
        v = self.d[self.pos]
        self.pos += 1
        return v

    def u16(self) -> int:
        v = struct.unpack_from("<H", self.d, self.pos)[0]
        self.pos += 2
        return v

    def i32(self) -> int:
        v = struct.unpack_from("<i", self.d, self.pos)[0]
        self.pos += 4
        return v

    def take(self, n: int) -> bytes:
        v = self.d[self.pos:self.pos + n]
        self.pos += n
        return v

    def read(self) -> FormData:
        d = self.d
        magic, version = struct.unpack_from("<HH", d, 0)
        if magic != 0xCCFF or version & 0x7FFF != 0x31:
            raise ValueError("not a VB form stream")
        self.pos = 0x5D
        header = d[:0x5D]
        form = self.record(top=True)
        self.children(form)
        return FormData(d, header, form, d[self.pos:])

    def children(self, parent: Control) -> None:
        """The structure after a record: 01 opens a level, 03 continues it,
        02 closes it; 05 opens the menu list; 04 ends the form."""
        stack = [parent]
        last = parent
        while self.pos < len(self.d):
            mark = self.u8()
            if mark == 0x04:
                return
            if mark == 0x01:          # opens a level under the last record
                stack.append(last)
                last = self.record()
                stack[-1].children.append(last)
            elif mark == 0x03:        # the next record at this level
                last = self.record()
                stack[-1].children.append(last)
            elif mark == 0x02:        # closes the level
                last = stack.pop()
            elif mark == 0x05:        # the menus
                self.menus(parent)
            else:
                raise ValueError(f"unexpected structure byte {mark:#x} at {self.pos - 1:#x}")

    def menus(self, parent: Control) -> None:
        """05 <first>, then 02 before each further record; a record whose
        table entry 7 is set opens a level for the records after it, and 03
        closes a level. The last 03 closes the list."""
        stack = [parent]
        rec = self.record()
        while True:
            stack[-1].children.append(rec)
            if any(p.index == 7 for p in rec.props):
                stack.append(rec)
            while True:
                mark = self.u8()
                if mark == 0x02:
                    rec = self.record()
                    break
                if mark == 0x03:
                    stack.pop()
                    if not stack:
                        return
                    continue
                raise ValueError(f"unexpected menu structure byte {mark:#x} at {self.pos - 1:#x}")

    def record(self, top: bool = False) -> Control:
        start = self.pos
        size = struct.unpack_from("<I", self.d, start)[0]
        self.pos += 4
        has_index = bool(size & 0x80000000)
        size &= 0x7FFFFFFF
        cid = self.u8()
        idx = self.u16() if has_index else None
        n = self.u16()
        name = self.take(n).decode("latin-1")
        self.pos += 1  # NUL
        ctype = self.u8()
        progid = None
        cname = CTYPES.get(ctype, "OCX")
        if ctype == 0xFF:
            n = self.u16()
            progid = self.take(n).decode("latin-1")
            self.pos += 1
            cname = self.ocx_table.get(cid, "OCX")
        table = self.t[cname]
        self.end = start + size
        props = []
        while True:
            op = self.u8()
            if op == 0xFF:
                break
            if op >= len(table):
                raise ValueError(f"{name}: property {op} beyond {cname}'s table at {self.pos - 1:#x}")
            props.append(self.value(table[op], cname))
        end = start + size
        if self.pos != end:
            raise ValueError(f"{name}: record ends at {self.pos:#x}, size says {end:#x}")
        c = Control(cid, name, ctype, idx, props, progid=progid)
        if cname == "Menu":
            c.is_menu = True
        return c

    def value(self, desc: PropDesc, cname: str) -> Prop:
        at = self.pos
        s = desc.ser
        name = desc.name
        kind, v = "flag", None
        if name in ("List", "ItemData"):
            n = self.u16()
            items = []
            for _ in range(n):
                if name == "List":
                    k = self.u16()
                    items.append(self.take(k).decode("latin-1"))
                    self.pos += 1
                else:
                    items.append(self.i32())
            return Prop(desc.index, name, "list", items, self.d[at:self.pos])
        if name == "OleObjectBlob" and cname == "OLE":
            pass                        # the container writes the opcode alone
        elif name == "OleObjectBlob":
            tag = self.i32()
            n = self.i32()
            kind, v = "blob", (tag, self.take(n))
        elif s == 0:
            pass
        elif s in (1, 18, 26, 33):
            # A property the control cannot take in its current style (a
            # drop-down list's Text) is written as the opcode alone.
            n = struct.unpack_from("<H", self.d, self.pos)[0]
            if self.pos + 2 + n >= self.end or self.d[self.pos + 2 + n] != 0:
                return Prop(desc.index, name, "flag", None, b"")
            self.pos += 2
            kind, v = "str", self.take(n).decode("latin-1")
            self.pos += 1
        elif s in (2, 17):
            kind, v = "i16", struct.unpack("<h", self.take(2))[0]
        elif s == 3:
            kind, v = "i32", self.i32()
        elif s == 4:
            kind, v = "u8", self.u8()
        elif s == 5:
            kind, v = "color", struct.unpack("<I", self.take(4))[0]
        elif s == 6 and desc.callback:      # ScaleMode and the scale state
            mode = self.u8()
            self.u8()
            scale = struct.unpack("<4f", self.take(16)) if mode == 0 else None
            flags = self.u8()
            self.u8()
            kind, v = "scale", (mode, scale, flags)
        elif s == 6:
            kind, v = "u8", self.u8()
        elif s == 7:
            kind, v = "single", struct.unpack("<f", self.take(4))[0]
        elif s in (8, 9) and desc.callback and name.startswith("Client"):
            kind, v = "client", struct.unpack("<4i", self.take(16))
        elif s in (8, 9) and desc.callback:
            if struct.unpack_from("<H", self.d, self.pos)[0] == 0x8000:
                self.pos += 2
                kind, v = "bounds32", struct.unpack("<4i", self.take(16))
            else:
                kind, v = "bounds", struct.unpack("<4h", self.take(8))
        elif s in (8, 9, 10, 11):
            kind, v = "i32", self.i32()
        elif s == 13:
            n = self.u16()
            kind, v = "wstr", self.take(2 * n).decode("utf-16le")
        elif s == 20:
            hdr = self.take(11)
            nm = self.take(hdr[10])
            kind, v = "font", (hdr, nm.decode("latin-1"))
        elif s == 21:
            n = struct.unpack_from("<I", self.d, self.pos)[0]
            self.pos += 4
            kind, v = ("picture", None) if n == 0xFFFFFFFF else ("picture", self.take(n))
        else:
            raise ValueError(f"{cname}.{name}: unknown encoding {s} at {at:#x}")
        return Prop(desc.index, name, kind, v, self.d[at:self.pos])
