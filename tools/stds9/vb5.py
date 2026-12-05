"""A reader for Visual Basic 5 p-code images (UnrealEd.exe).

A VB5 executable is a thin native shell: the entry point hands a `VB5!`
header to `ThunRTMain` in MSVBVM50.DLL, and everything else (the project,
its objects, their p-code procedures and the forms' designs) is data the
runtime walks from that header. This module follows the same pointers.

The layouts are the ones the runtime reads. The `visualbasic` crate
(Apache-2.0, ATRAPS LLC) documents most of them for VB6; VB5 differs in a
few places, noted where they matter:

- ObjectInfo.lpMethods is left uninitialised in a VB5 p-code image. A
  procedure's entry point is a stub in the object's method table instead,
  `xor eax, eax; mov edx, <ProcDscInfo>; push <thunk>; ret` (20 bytes) for a
  form or class, or `mov edx, <ProcDscInfo>; mov ecx, <thunk>; jmp ecx`
  (12 bytes) for a standard module, laid out in method order after the
  object's constant pool.
- The control property tables of MSVBVM50 have fewer entries than VB6's,
  so a property's opcode in a form's stream differs between the two. They
  are read from the runtime itself (see `property_tables`).
"""

from __future__ import annotations

import csv
import struct
from dataclasses import dataclass, field
from functools import cached_property
from pathlib import Path


# --- a flat view of a PE image ------------------------------------------------

class Mem:
    """A PE image mapped as the loader would map it, addressed by VA."""

    def __init__(self, path: Path):
        d = self.file = Path(path).read_bytes()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        self.pe = pe
        self.base = struct.unpack_from("<I", d, pe + 0x34)[0]
        nsec = struct.unpack_from("<H", d, pe + 6)[0]
        opt = struct.unpack_from("<H", d, pe + 0x14)[0]
        self.sections = []
        size = 0
        for k in range(nsec):
            o = pe + 0x18 + opt + 40 * k
            name = d[o:o + 8].rstrip(b"\0").decode()
            vsize, va, rsize, rptr = struct.unpack_from("<4I", d, o + 8)
            self.sections.append((name, va, vsize, rptr, rsize))
            size = max(size, va + max(vsize, rsize))
        m = bytearray(size)
        hdr = struct.unpack_from("<I", d, pe + 0x54)[0]
        m[:hdr] = d[:hdr]
        for _, va, vsize, rptr, rsize in self.sections:
            n = min(vsize, rsize) if vsize else rsize
            m[va:va + n] = d[rptr:rptr + n]
        self.m = bytes(m)

    def section(self, name: str) -> tuple[int, int]:
        """(VA, virtual size) of a section."""
        for n, va, vsize, _, rsize in self.sections:
            if n == name:
                return self.base + va, vsize or rsize
        raise KeyError(name)

    def file_offset(self, va: int) -> int | None:
        rva = va - self.base
        for _, sva, vsize, rptr, rsize in self.sections:
            if sva <= rva < sva + rsize:
                return rptr + rva - sva
        return None

    def ok(self, va: int) -> bool:
        return 0 <= va - self.base < len(self.m)

    def read(self, va: int, n: int) -> bytes:
        return self.m[va - self.base:va - self.base + n]

    def u8(self, va: int) -> int:
        return self.m[va - self.base]

    def u16(self, va: int) -> int:
        return struct.unpack_from("<H", self.m, va - self.base)[0]

    def i16(self, va: int) -> int:
        return struct.unpack_from("<h", self.m, va - self.base)[0]

    def u32(self, va: int) -> int:
        return struct.unpack_from("<I", self.m, va - self.base)[0]

    def cstr(self, va: int, limit: int = 1024) -> str | None:
        """A NUL-terminated printable string at va, or None."""
        if not va or not self.ok(va):
            return None
        o = va - self.base
        e = self.m.find(b"\0", o, o + limit)
        if e < 0:
            return None
        s = self.m[o:e]
        if not s or any(c < 0x20 and c not in (9, 10, 13) for c in s):
            return None
        return s.decode("latin-1")

    def wstr(self, va: int, limit: int = 4096) -> str | None:
        """A NUL-terminated UTF-16 string at va, or None."""
        if not va or not self.ok(va):
            return None
        o = va - self.base
        out = []
        while len(out) < limit:
            c = struct.unpack_from("<H", self.m, o + 2 * len(out))[0]
            if c == 0:
                return "".join(out)
            out.append(chr(c))
        return None

    def guid(self, va: int) -> str:
        a, b, c = struct.unpack_from("<IHH", self.m, va - self.base)
        d = self.read(va + 8, 8)
        return "{%08X-%04X-%04X-%s-%s}" % (a, b, c, d[:2].hex().upper(), d[2:].hex().upper())

    def find_all(self, needle: bytes, start: int | None = None, end: int | None = None) -> list[int]:
        lo = 0 if start is None else start - self.base
        hi = len(self.m) if end is None else end - self.base
        out = []
        k = self.m.find(needle, lo, hi)
        while k >= 0:
            out.append(self.base + k)
            k = self.m.find(needle, k + 1, hi)
        return out

    def refs(self, value: int) -> list[int]:
        return self.find_all(struct.pack("<I", value))


# --- p-code ---------------------------------------------------------------------

OPCODE_FILE = "opcodes.csv"  # in env.VB5_ROOT, from tools/setup_vb5

# Operand widths of the fixed-size formats (the crate's notation).
FMT_WIDTH = {"%1": 1, "%2": 2, "%4": 4, "%a": 2, "%s": 2, "%l": 2, "%c": 2, "%v": 4, "%x": 4}
SIGNED = {"%a", "%2", "%4"}


@dataclass(frozen=True)
class Opcode:
    table: int     # 0 = one-byte opcodes, 1-5 = after lead byte 0xFB-0xFF
    code: int
    size: int      # bytes after the lead byte, opcode included; -1 = length-prefixed
    name: str
    fmt: tuple[str, ...]


# Where MSVBVM50 (5.01.4319) differs from the VB6 table: instruction sizes
# measured from the VB5 handlers (how far each advances the p-code pointer
# before it dispatches the next opcode), and opcodes VB5 does not have.
VB5_SIZES = {(0, 0x45): 2, (2, 0xC1): 2, (2, 0xC8): 2, (4, 0x1D): 3}
VB5_INVALID = {(5, 0x03), (5, 0x04), (5, 0x32), (5, 0x33)} | {(5, c) for c in range(0x34, 0x100)}


def load_opcodes(path: Path) -> dict[tuple[int, int], Opcode]:
    ops = {}
    with open(path, newline="") as f:
        rows = csv.reader(line for line in f if not line.startswith("#"))
        for row in rows:
            if row[0] == "table":
                continue
            t, c = int(row[0]), int(row[1], 16)
            size = 0 if (t, c) in VB5_INVALID else VB5_SIZES.get((t, c), int(row[2]))
            ops[(t, c)] = Opcode(t, c, size, row[3], tuple(row[4].split()))
    return ops


@dataclass
class Insn:
    offset: int            # from the start of the procedure
    length: int
    op: Opcode
    args: list             # decoded operands, in format order
    payload: bytes = b""   # the tail of a length-prefixed instruction

    @property
    def name(self) -> str:
        return self.op.name


def decode(ops: dict, code: bytes, pos: int) -> Insn:
    b = code[pos]
    table = 0
    p = pos
    if b >= 0xFB:
        table = b - 0xFA
        p += 1
        b = code[p]
    op = ops.get((table, b))
    if op is None or op.size == 0:
        raise ValueError(f"invalid opcode {table}:{b:02x} at +{pos:#x}")
    p += 1
    args = []
    if op.size == -1:
        n = struct.unpack_from("<H", code, p)[0]
        p += 2
        q = p
        for f in op.fmt:
            w = FMT_WIDTH.get(f)
            if w is None:
                break
            args.append(int.from_bytes(code[q:q + w], "little", signed=f in SIGNED))
            q += w
        return Insn(pos, p + n - pos, op, args, bytes(code[q:p + n]))
    q = p
    for f in op.fmt:
        w = FMT_WIDTH[f]
        if f in ("%v", "%x"):
            args.append(struct.unpack_from("<HH", code, q))
        else:
            args.append(int.from_bytes(code[q:q + w], "little", signed=f in SIGNED))
        q += w
    return Insn(pos, (1 if table else 0) + op.size, op, args)


EXITS = {"ExitProc", "ExitProcHresult", "ExitProcI2", "ExitProcI4", "ExitProcR4", "ExitProcR8",
         "ExitProcCy", "ExitProcStr", "ExitProcUI1", "ExitProcCbHresult", "ExitProcCb",
         "ExitProcFrameCb", "ExitProcFrameCbHresult", "ExitProcCbStack"}


FLOW_ENDS = ("ExitProc", "Branch", "End", "Resume", "Return", "OnGoto")


def disassemble(ops: dict, code: bytes) -> list[Insn]:
    """Decode a whole procedure. The compiler pads p-code to a multiple of
    four after the last instruction; the padding is not always zero."""
    out = []
    pos = 0
    while pos < len(code):
        if len(code) - pos < 4 and out and out[-1].name.startswith(FLOW_ENDS) \
                and out[-1].name not in ("BranchF", "BranchT"):
            break
        insn = decode(ops, code, pos)
        out.append(insn)
        pos += insn.length
    if pos > len(code):
        raise ValueError(f"last instruction runs {pos - len(code)} bytes past the end")
    return out


# --- the project structures ----------------------------------------------------

OBJ_MODULE, OBJ_CLASS, OBJ_FORM = "module", "class", "form"


@dataclass
class Procedure:
    obj: "VBObject"
    index: int              # position in the object's method table
    name: str | None        # from the object's method-name table, when it has one
    stub: int               # VA of the entry stub
    pdi: int                # VA of the ProcDscInfo

    @property
    def mem(self) -> Mem:
        return self.obj.image.mem

    @property
    def arg_size(self) -> int:
        return self.mem.u16(self.pdi + 4)

    @property
    def frame_size(self) -> int:
        return self.mem.u16(self.pdi + 6)

    @property
    def code_size(self) -> int:
        return self.mem.u16(self.pdi + 8)

    @property
    def code_va(self) -> int:
        return self.pdi - self.code_size

    @property
    def code(self) -> bytes:
        return self.mem.read(self.code_va, self.code_size)

    @property
    def descriptor(self) -> bytes:
        """The ProcDscInfo and the tables after it (its full extent)."""
        m = self.mem
        total = m.u16(self.pdi + 0x0A)
        second = m.u16(self.pdi + total) if total else 0
        return m.read(self.pdi, total + second)

    @property
    def label(self) -> str:
        return f"{self.obj.name}.{self.name or f'proc{self.index}'}"


@dataclass
class VBObject:
    image: "VBImage"
    index: int
    desc: int               # VA of the PublicObjectDescriptor
    name: str
    flags: int              # fObjectType
    info: int               # VA of the ObjectInfo
    procs: list[Procedure] = field(default_factory=list)

    @property
    def kind(self) -> str:
        if self.flags & 0x80:
            return OBJ_FORM
        if self.flags & 0x02:
            return OBJ_CLASS
        return OBJ_MODULE

    @property
    def has_optional_info(self) -> bool:
        return bool(self.flags & 0x80) or bool(self.flags & 0x02)

    @property
    def constants(self) -> int:
        return self.image.mem.u32(self.info + 0x34)

    @property
    def n_constants(self) -> int:
        return self.image.mem.u16(self.info + 0x28)

    @property
    def max_constants(self) -> int:
        return self.image.mem.u16(self.info + 0x2A)

    @property
    def method_names(self) -> list[str | None]:
        m = self.image.mem
        n = m.u32(self.desc + 0x1C)
        tbl = m.u32(self.desc + 0x20)
        if not tbl:
            return [None] * n
        return [m.cstr(m.u32(tbl + 4 * k)) for k in range(n)]


class VBImage:
    def __init__(self, path: Path, opcodes: Path | None = None):
        self.path = Path(path)
        self.mem = m = Mem(path)
        entry = struct.unpack_from("<I", m.file, m.pe + 0x28)[0] + m.base
        if m.u8(entry) != 0x68:
            raise ValueError("entry point is not `push <VBHeader>; call ThunRTMain`")
        self.header = m.u32(entry + 1)
        if m.read(self.header, 4) != b"VB5!":
            raise ValueError("no VB5! header")
        self.runtime_build = m.u16(self.header + 4)
        self.project = m.u32(self.header + 0x30)
        self.native_code = m.u32(self.project + 0x20)
        self.object_table = m.u32(self.project + 4)
        from . import env
        table = opcodes or env.VB5_ROOT / OPCODE_FILE
        self.opcodes = load_opcodes(table) if table.is_file() else None
        self.objects = self._objects()

    # header strings are offsets from the header
    def header_string(self, off: int) -> str | None:
        rel = self.mem.u32(self.header + off)
        return self.mem.cstr(self.header + rel) if rel else None

    @property
    def project_path(self) -> str:
        raw = self.mem.read(self.project + 0x24, 528)
        return raw.decode("utf-16le").split("\0")[0]

    @cached_property
    def pdis(self) -> dict[int, int]:
        """Every ProcDscInfo, mapped to the index of its object. A
        ProcDscInfo starts with its object's ObjectInfo VA."""
        m = self.mem
        infos = {o.info: o.index for o in self.objects}
        text, size = m.section(".text")
        out = {}
        for va in range(text, text + size - 12, 4):
            v = m.u32(va)
            if v in infos and 0 < m.u16(va + 8) < 0x8000 and m.u16(va + 4) < 0x400:
                out[va] = infos[v]
        return out

    def _objects(self) -> list[VBObject]:
        m = self.mem
        n = m.u16(self.object_table + 0x2A)
        arr = m.u32(self.object_table + 0x30)
        objs = []
        for i in range(n):
            d = arr + 0x30 * i
            objs.append(VBObject(self, i, d, m.cstr(m.u32(d + 0x18)) or f"obj{i}",
                                 m.u32(d + 0x28), m.u32(d)))
        self.objects = objs
        self._find_procs()
        return objs

    def _find_procs(self) -> None:
        """Walk each object's entry stubs. They follow one another in
        method order; a module's are 12 bytes, a class's or form's 20."""
        m = self.mem
        pdis = self.pdis
        text, size = m.section(".text")
        stub_of: dict[int, int] = {}
        for st in m.find_all(b"\x33\xC0\xBA", text, text + size):
            p = m.u32(st + 3)
            if p in pdis and m.u8(st + 7) == 0x68 and m.u8(st + 12) == 0xC3:
                stub_of[p] = st
        for st in m.find_all(b"\xFF\xE1", text, text + size):
            s = st - 10
            if m.u8(s) == 0xBA and m.u8(s + 5) == 0xB9:
                p = m.u32(s + 1)
                if p in pdis:
                    stub_of[p] = s
        by_obj: dict[int, list[tuple[int, int]]] = {}
        for p, s in stub_of.items():
            by_obj.setdefault(pdis[p], []).append((s, p))
        for o in self.objects:
            names = o.method_names
            stubs = sorted(by_obj.get(o.index, []))
            slots = self._method_slots(o)
            for k, (s, p) in enumerate(stubs):
                i = slots.get(s)
                if i is None and o.kind == OBJ_MODULE:
                    i = k
                if i is None:
                    i = 1000 + k          # no FuncTypDesc: named by position later
                o.procs.append(Procedure(o, i, names[i] if i < len(names) else None, s, p))
            # unnamed methods take the unnamed indices in order
            free = [i for i, nm in enumerate(names) if nm is None or i not in {q.index for q in o.procs}]
            free = [i for i in free if i not in {q.index for q in o.procs}]
            for q in o.procs:
                if q.index >= 1000 and free:
                    q.index = free.pop(0)
                    q.name = names[q.index] if q.index < len(names) else None
            o.procs.sort(key=lambda q: q.index)

    def _method_slots(self, o: "VBObject") -> dict[int, int]:
        """stub VA -> method index, for a form or class: a method's
        FuncTypDesc names its vtable offset, and the method link table
        holds the stub at that vtable slot."""
        m = self.mem
        if o.kind == OBJ_MODULE:
            return {}
        opt = o.info + 0x38
        nlinks = m.u16(opt + 0x28)
        inherited = m.u16(opt + 0x2A)
        links = m.u32(opt + 0x30)
        priv = m.u32(o.info + 0x0C)
        if priv in (0, 0xFFFFFFFF):
            return {}
        ftd = m.u32(priv + 0x18)
        out = {}
        for i in range(len(o.method_names)):
            f = m.u32(ftd + 4 * i)
            if not f:
                continue
            vt = m.u16(f + 2) & ~1
            k = (vt - 0x1C) // 4 - inherited
            if 0 <= k < nlinks:
                out[m.u32(links + 4 * k)] = i
        return out

    def procedures(self) -> list[Procedure]:
        return [p for o in self.objects for p in o.procs]

    def disassemble(self, proc: Procedure) -> list[Insn]:
        if self.opcodes is None:
            raise RuntimeError(f"no p-code opcode table ({OPCODE_FILE})")
        return disassemble(self.opcodes, proc.code)

    # --- the GUI table: one entry per form ---------------------------------

    @cached_property
    def gui_entries(self) -> list[dict]:
        m = self.mem
        n = m.u16(self.header + 0x44)
        e = m.u32(self.header + 0x4C)
        out = []
        for _ in range(n):
            out.append(dict(va=e, guid=m.guid(e + 4), object=m.u32(e + 0x24), type=m.u32(e + 0x28),
                            data=m.u32(e + 0x48), size=m.u32(e + 0x40)))
            e += m.u32(e)
        return out

    def form_data(self, obj: VBObject) -> bytes | None:
        for g in self.gui_entries:
            if g["object"] == obj.index:
                return self.mem.read(g["data"], g["size"])
        return None
