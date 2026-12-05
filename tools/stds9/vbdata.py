"""VB5's descriptions of data that needs initialising or releasing.

A module's or object's data (its "public bytes" descriptor), a procedure's
locals and temps (its ProcDscInfo tables) and a record's members (its
record layout) share one entry format: a 16-bit offset, a type nibble with
modifier bits, flags, then data that depends on the type. Arrays carry their
SAFEARRAY description (dimensions, bounds, element size); records point at
their own layout. Plain numbers need no entry and do not appear.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field

from .vb5 import Mem

NIBBLE = {1: "String", 2: "Variant", 3: "Object", 4: "FixedString", 5: "Array", 6: "FixedArray", 9: "Record"}


@dataclass
class Entry:
    offset: int
    type: int
    flags: int
    raw: bytes
    kind: str = ""
    # arrays
    dynamic: bool = False
    elem_type: int = 0
    elem_size: int = 0
    dims: list[tuple[int, int]] = field(default_factory=list)   # (count, lower bound)
    features: int = 0
    # records (or arrays of them)
    layout: "Layout | None" = None
    chars: int = 0          # fixed-length string length


@dataclass
class Layout:
    va: int
    size: int               # the record's (or data block's) size
    entries: list[Entry]


def entry_size(raw: bytes) -> int:
    t = raw[2] & 0x0F
    flags = raw[3]
    floor = 6 if flags & 0x04 else 0
    if t in (1, 2, 3, 0x0B):
        return max(8 if flags & 0x20 else 4, floor)
    if t in (4, 0x0A):
        return 0x0A
    if t == 5 and flags & 0x01:
        elem = struct.unpack_from("<H", raw, 8)[0]
        return 0x20 if elem & 0x60 else (14 if elem & 0x0F == 0x0A else 10)
    if t == 5:
        info = raw[8]
        off = 0x20 if info & 0x60 else 0x10
        dims = struct.unpack_from("<H", raw, off)[0]
        eflags = raw[off + 2]
        return (0x38 if info & 0x60 else 0x28) + max(0, dims - 1) * 8 + (4 if eflags & 0xE0 else 0)
    if t == 6:
        return max(4, floor)
    if t == 8:
        return 6
    if t == 9:
        return 0x1C
    return 4


def read_entries(m: Mem, va: int, count: int, end: int | None = None, depth: int = 0) -> list[Entry]:
    out = []
    pos = va
    for _ in range(count):
        head = m.read(pos, 0x60)
        n = entry_size(head)
        raw = m.read(pos, n)
        e = Entry(struct.unpack_from("<H", raw, 0)[0], raw[2], raw[3], raw, NIBBLE.get(raw[2] & 0x0F, "Value"))
        if e.kind == "Array":
            e.dynamic = bool(e.flags & 1)
            e.elem_type = raw[8]
            if not e.dynamic:
                off = 0x20 if raw[8] & 0x60 else 0x10
                dims, e.features, e.elem_size = struct.unpack_from("<HHI", raw, off)
                for d in range(dims):
                    e.dims.append(struct.unpack_from("<Ii", raw, off + 0x10 + 8 * d))
            if (raw[8] & 0x0F) == 9 and depth < 4:
                lv = struct.unpack_from("<I", raw, 0x0C)[0]
                if lv not in (0, 0xFFFFFFFF) and m.ok(lv):
                    e.layout = read_layout(m, lv, depth + 1)
        elif e.kind == "Record" and depth < 4:
            lv = struct.unpack_from("<I", raw, 0x08)[0]
            if lv not in (0, 0xFFFFFFFF) and m.ok(lv):
                e.layout = read_layout(m, lv, depth + 1)
        elif e.kind == "FixedString":
            e.chars = struct.unpack_from("<H", raw, 8)[0]
        out.append(e)
        pos += n
    return out


def read_layout(m: Mem, va: int, depth: int = 0) -> Layout:
    size, rsize, _, count = struct.unpack("<HHHH", m.read(va, 8))
    return Layout(va, rsize, read_entries(m, va + 0x0C, count, va + size, depth))


def public_bytes(m: Mem, obj) -> Layout:
    """The descriptor of an object's data: its size and the entries."""
    va = m.u32(obj.desc + 0x08)
    size, data_size, _, count = struct.unpack("<HHHH", m.read(va, 8))
    return Layout(va, data_size, read_entries(m, va + 0x0C, count, va + size))


# --- the declared shape of data ----------------------------------------------

SCALAR_SIZE = {"Integer": 2, "Boolean": 2, "Byte": 1, "Long": 4, "Single": 4, "String": 4, "Object": 4,
               "Double": 8, "Currency": 8, "Date": 8, "Variant": 16, "Long?": 4}
NIBBLE_SCALAR = {1: "String", 2: "Variant", 3: "Object"}


@dataclass(eq=False)
class VType:
    kind: str                       # scalar, record, array
    name: str = ""                  # a scalar's type, or a record type's name
    size: int = 0
    fields: dict = field(default_factory=dict)      # record: offset -> Slot
    elem: "VType | None" = None                     # array
    bounds: list | None = None                      # fixed array: [(lo, hi)]; None if dynamic
    layout_va: int = 0
    owner: object = None                            # the object a record type is declared in

    def decl(self) -> str:
        """The `As ...` part, with an array's bounds kept for the name."""
        if self.kind == "array":
            return self.elem.decl()
        return self.name

    def bounds_text(self) -> str:
        if self.kind != "array":
            return ""
        if self.bounds is None:
            return "()"
        return "(" + ", ".join(str(hi) if lo == 0 else f"{lo} To {hi}" for lo, hi in self.bounds) + ")"


@dataclass(eq=False)
class Slot:
    offset: int
    name: str
    type: VType
    public: bool = False
    used: bool = False

    @property
    def size(self) -> int:
        return slot_size(self.type)


def slot_size(t: VType) -> int:
    if t.kind == "scalar":
        return SCALAR_SIZE.get(t.name, 4)
    if t.kind == "record":
        return t.size
    if t.bounds is None:
        return 4                                    # a SAFEARRAY pointer
    return 0x10 + 8 * len(t.bounds)                 # an inline SAFEARRAY descriptor


def scalar(name: str) -> VType:
    return VType("scalar", name, SCALAR_SIZE.get(name, 4))


class Shapes:
    """Record types, by layout address or by size where no layout exists."""

    def __init__(self):
        self.records: dict[int, VType] = {}
        self.order: list[VType] = []

    def record(self, layout: Layout | None, size: int, owner) -> VType:
        key = layout.va if layout else ("size", size, id(owner), len(self.order) if not size else 0)
        t = self.records.get(key)
        if t is None:
            t = VType("record", f"Rec{len(self.order) + 1}", size, layout_va=layout.va if layout else 0, owner=owner)
            self.records[key] = t
            self.order.append(t)
            if layout:
                for e in layout.entries:
                    s = self.slot_from_entry(e, owner, f"F{e.offset:X}")
                    t.fields[e.offset] = s
        return t

    def slot_from_entry(self, e: Entry, owner, name: str) -> Slot:
        return Slot(e.offset, name, self.type_from_entry(e, owner))

    def type_from_entry(self, e: Entry, owner) -> VType:
        k = e.type & 0x0F
        if k in NIBBLE_SCALAR:
            return scalar(NIBBLE_SCALAR[k])
        if k == 4:
            return VType("scalar", f"String * {e.chars}", e.chars)
        if k == 9:
            size = e.layout.size if e.layout else 0
            return self.record(e.layout, size, owner)
        if k == 5:
            et = e.elem_type & 0x0F
            if et == 9:
                elem = self.record(e.layout, e.elem_size, owner)
            elif et in NIBBLE_SCALAR:
                elem = scalar(NIBBLE_SCALAR[et])
            elif e.elem_size in (1, 2, 4, 8):
                elem = scalar({1: "Byte", 2: "Integer", 4: "Long?", 8: "Double"}[e.elem_size])
            else:
                # a record with nothing to initialise has no layout
                elem = self.record(None, e.elem_size, owner)
            bounds = None if e.dynamic else [(lo, lo + n - 1) for n, lo in reversed(e.dims)]
            return VType("array", elem=elem, bounds=bounds)
        return scalar("Long")


class Block:
    """An object's data, or a record type's members: slots by offset."""

    def __init__(self, size: int):
        self.size = size
        self.slots: dict[int, Slot] = {}

    def locate(self, off: int) -> tuple[Slot | None, int]:
        """The slot that holds `off`, and the offset into it."""
        if off in self.slots:
            return self.slots[off], 0
        for o, s in self.slots.items():
            if o < off < o + max(s.size, 1):
                return s, off - o
        return None, 0
