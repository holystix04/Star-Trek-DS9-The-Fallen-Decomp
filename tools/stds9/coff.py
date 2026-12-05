"""Reading and rewriting i386 COFF objects, and reading import libraries.

The object model is just enough to post-process delinked objects: sections
with their bytes and relocations, and the symbol table with aux records kept
as raw bytes.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from pathlib import Path

# Section characteristics.
SCN_CNT_CODE = 0x20
SCN_CNT_INITIALIZED_DATA = 0x40
SCN_CNT_UNINITIALIZED_DATA = 0x80
SCN_LNK_INFO = 0x200
SCN_LNK_REMOVE = 0x800
SCN_LNK_COMDAT = 0x1000
SCN_ALIGN_MASK = 0x00F00000
SCN_MEM_EXECUTE = 0x20000000
SCN_MEM_READ = 0x40000000
SCN_MEM_WRITE = 0x80000000

# Relocation types.
REL_I386_DIR32 = 0x06
REL_I386_DIR32NB = 0x07
REL_I386_REL32 = 0x14

# COMDAT selection.
COMDAT_SELECT_ANY = 2

# Symbol section numbers and storage classes.
SYM_UNDEFINED = 0
SYM_ABSOLUTE = -1
CLASS_EXTERNAL = 2
CLASS_STATIC = 3
CLASS_LABEL = 6
CLASS_FILE = 103


def align_flag(align: int) -> int:
    """IMAGE_SCN_ALIGN_<n>BYTES for a power of two up to 8192."""
    if align < 1 or align > 8192 or align & (align - 1):
        raise ValueError(f"bad alignment {align}")
    return (align.bit_length()) << 20


def align_of(characteristics: int) -> int:
    n = (characteristics & SCN_ALIGN_MASK) >> 20
    return 1 << (n - 1) if n else 16  # no flag: the linker's default


@dataclass
class Reloc:
    offset: int  # within the section
    symbol: int  # symbol table index
    type: int


@dataclass
class Section:
    name: str
    characteristics: int
    data: bytes  # raw data; for uninitialised sections, only len() matters
    relocs: list[Reloc] = field(default_factory=list)

    @property
    def uninitialized(self) -> bool:
        return bool(self.characteristics & SCN_CNT_UNINITIALIZED_DATA)


@dataclass
class Symbol:
    name: str
    value: int
    section: int  # 1-based; 0 undefined, -1 absolute, -2 debug
    type: int
    storage: int
    aux: list[bytes] = field(default_factory=list)  # 18-byte records


@dataclass
class Object:
    machine: int = 0x14C
    timestamp: int = 0
    characteristics: int = 0
    sections: list[Section] = field(default_factory=list)
    symbols: list[Symbol] = field(default_factory=list)  # aux records not counted

    # Symbol indices in the file count aux records; these map to and from
    # positions in self.symbols.
    def file_indices(self) -> list[int]:
        out, i = [], 0
        for s in self.symbols:
            out.append(i)
            i += 1 + len(s.aux)
        return out


def _name(raw: bytes, strtab: bytes) -> str:
    if raw[:4] == b"\0\0\0\0":
        off = struct.unpack_from("<I", raw, 4)[0]
        return strtab[off:strtab.index(b"\0", off)].decode("latin-1")
    return raw.rstrip(b"\0").decode("latin-1")


def read(data: bytes) -> Object:
    machine, nsec, ts, symptr, nsyms, optsize, chars = struct.unpack_from("<HHIIIHH", data, 0)
    if machine != 0x14C or optsize:
        raise ValueError("not an i386 COFF object")
    strtab = data[symptr + 18 * nsyms:] if symptr else b"\0\0\0\0"
    obj = Object(machine, ts, chars)

    # Symbols first, so relocations can be mapped to positions.
    pos_of: dict[int, int] = {}
    i = 0
    while i < nsyms:
        off = symptr + 18 * i
        raw = data[off:off + 8]
        value, secnum, typ, storage, naux = struct.unpack_from("<IhHBB", data, off + 8)
        aux = [data[off + 18 * (k + 1):off + 18 * (k + 2)] for k in range(naux)]
        pos_of[i] = len(obj.symbols)
        obj.symbols.append(Symbol(_name(raw, strtab), value, secnum, typ, storage, aux))
        i += 1 + naux

    for k in range(nsec):
        h = 20 + 40 * k
        raw = data[h:h + 8]
        name = raw.rstrip(b"\0").decode("latin-1")
        if name.startswith("/"):
            name = strtab[int(name[1:]):strtab.index(b"\0", int(name[1:]))].decode("latin-1")
        _, _, size, ptr, rptr, _, nrel, _, schars = struct.unpack_from("<IIIIIIHHI", data, h + 8)
        body = data[ptr:ptr + size] if ptr else b"\0" * size
        relocs = []
        for r in range(nrel):
            va, sym, typ = struct.unpack_from("<IIH", data, rptr + 10 * r)
            relocs.append(Reloc(va, pos_of[sym], typ))
        obj.sections.append(Section(name, schars, body, relocs))
    return obj


def write(obj: Object) -> bytes:
    strtab = bytearray(b"\0\0\0\0")
    strings: dict[str, int] = {}

    def strref(s: str) -> int:
        if s not in strings:
            strings[s] = len(strtab)
            strtab.extend(s.encode("latin-1") + b"\0")
        return strings[s]

    def secname(s: str) -> bytes:
        b = s.encode("latin-1")
        return b.ljust(8, b"\0") if len(b) <= 8 else f"/{strref(s)}".encode().ljust(8, b"\0")

    def symname(s: str) -> bytes:
        b = s.encode("latin-1")
        return b.ljust(8, b"\0") if len(b) <= 8 else struct.pack("<II", 0, strref(s))

    findex = obj.file_indices()
    nsec = len(obj.sections)
    off = 20 + 40 * nsec
    headers, body = bytearray(), bytearray()
    for s in obj.sections:
        ptr = rptr = 0
        size = len(s.data)
        if not s.uninitialized and size:
            ptr = off + len(body)
            body += s.data
        if s.relocs:
            if len(s.relocs) > 0xFFFF:
                raise ValueError(f"{s.name}: too many relocations")
            rptr = off + len(body)
            for r in s.relocs:
                body += struct.pack("<IIH", r.offset, findex[r.symbol], r.type)
        headers += secname(s.name) + struct.pack(
            "<IIIIIIHHI", 0, 0, size, ptr, rptr, 0, len(s.relocs), 0, s.characteristics)
    symptr = off + len(body)
    symtab = bytearray()
    for s in obj.symbols:
        symtab += symname(s.name) + struct.pack("<IhHBB", s.value & 0xFFFFFFFF, s.section, s.type,
                                                s.storage, len(s.aux))
        for a in s.aux:
            symtab += a
    nsyms = len(symtab) // 18
    struct.pack_into("<I", strtab, 0, len(strtab))
    head = struct.pack("<HHIIIHH", obj.machine, nsec, obj.timestamp, symptr, nsyms, 0, obj.characteristics)
    return bytes(head + headers + body + symtab + strtab)


def load(path: Path) -> Object:
    return read(Path(path).read_bytes())


def save(obj: Object, path: Path) -> None:
    Path(path).write_bytes(write(obj))


# --- import libraries ------------------------------------------------------

@dataclass
class ImportMember:
    symbol: str  # the COFF symbol, e.g. "__CxxThrowException@8"
    dll: str
    name: str | None  # the name looked up in the DLL; None when by ordinal
    ordinal_or_hint: int
    kind: int  # 0 code, 1 data, 2 const


def archive_members(data: bytes):
    """(name, body) for each member of an ar archive, the linker members included."""
    if data[:8] != b"!<arch>\n":
        raise ValueError("not an archive")
    off = 8
    longnames = b""
    while off + 60 <= len(data):
        name = data[off:off + 16].decode("latin-1").rstrip()
        size = int(data[off + 48:off + 58])
        body = data[off + 60:off + 60 + size]
        if name == "//":
            longnames = body
        elif name.startswith("/") and name[1:].isdigit():
            i = int(name[1:])
            name = longnames[i:longnames.index(b"\0", i) if b"\0" in longnames[i:] else
                             longnames.index(b"/\n", i)].decode("latin-1")
        yield name, body
        off += 60 + size + (size & 1)


def import_members(lib: Path) -> list[ImportMember]:
    """The short-format import members of an import library."""
    out = []
    for _, body in archive_members(Path(lib).read_bytes()):
        if body[:4] != b"\0\0\xff\xff":
            continue
        _, _, _, machine, _, size, ord_hint, typ = struct.unpack_from("<HHHHIIHH", body, 0)
        sym, dll = body[20:20 + size].split(b"\0")[:2]
        sym, dll = sym.decode("latin-1"), dll.decode("latin-1")
        kind, name_type = typ & 3, (typ >> 2) & 7
        if name_type == 0:  # IMPORT_ORDINAL
            name = None
        elif name_type == 1:  # IMPORT_NAME
            name = sym
        elif name_type == 2:  # IMPORT_NAME_NOPREFIX
            name = sym[1:] if sym[:1] in "?@_" else sym
        else:  # IMPORT_NAME_UNDECORATE: one prefix character off, cut at '@'
            name = (sym[1:] if sym[:1] in "?@_" else sym).split("@")[0]
        out.append(ImportMember(sym, dll, name, ord_hint, kind))
    return out


def reorder_symbols(obj: Object, order: list[int]) -> None:
    """Put obj.symbols in the given order (a permutation of positions),
    keeping relocations pointing at the same symbols."""
    if sorted(order) != list(range(len(obj.symbols))):
        raise ValueError("not a permutation of the symbol table")
    new_pos = {old: new for new, old in enumerate(order)}
    obj.symbols = [obj.symbols[i] for i in order]
    for s in obj.sections:
        for r in s.relocs:
            r.symbol = new_pos[r.symbol]


def drop_unused_undefined(obj: Object, keep: set[str] = frozenset()) -> int:
    """Remove undefined symbols no relocation refers to (and not in keep);
    the linker would otherwise still insist on resolving them."""
    used = {r.symbol for sec in obj.sections for r in sec.relocs}
    order = [k for k, s in enumerate(obj.symbols)
             if not (s.section == SYM_UNDEFINED and s.storage == CLASS_EXTERNAL and not s.aux
                     and k not in used and s.name not in keep)]
    dropped = len(obj.symbols) - len(order)
    if dropped:
        new_pos = {old: new for new, old in enumerate(order)}
        obj.symbols = [obj.symbols[k] for k in order]
        for sec in obj.sections:
            for r in sec.relocs:
                r.symbol = new_pos[r.symbol]
    return dropped
