"""Find where library members ended up in a linked image.

Code sections of a library's ordinary members are found by matching their
bytes (relocated bytes masked). From there, every relocation of a placed
section is followed: the image holds the target's address at the relocation
site, which places the target section (or, for an undefined symbol, tells
its address). This repeats until nothing new is found. Sections nothing
points at are then matched by bytes, if they are big enough to be unique.

The result tells which address ranges the link took from libraries, and
the addresses of symbols such as the C runtime's common variables.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from pathlib import Path

from . import coff, linkorder, pe


@dataclass
class Placed:
    member: str
    index: int  # section index in the member
    name: str
    start: int
    size: int


@dataclass
class LibMap:
    sections: list[Placed] = field(default_factory=list)
    symbols: dict[str, int] = field(default_factory=dict)  # undefined symbols the members use
    defined: dict[str, int] = field(default_factory=dict)  # external symbols the members define

    def ranges(self) -> list[tuple[int, int, str]]:
        return sorted((p.start, p.start + p.size, f"{p.member}:{p.name}") for p in self.sections if p.size)


def short(member: str) -> str:
    return member.replace("\\", "/").split("/")[-1]


def map_libraries(img: pe.Image, libs: list[Path], search: list[tuple[int, int]]) -> LibMap:
    """Place the members of libs whose code appears (once) in the search
    ranges, and everything their relocations lead to."""
    out = LibMap()
    base = img.image_base
    members: dict[str, coff.Object] = {}
    for lib in libs:
        for name, obj in linkorder.static_members(lib).items():
            members[f"{lib.name}({short(name)})"] = obj

    # Where each external symbol is defined, to follow references between members.
    defs: dict[str, tuple[str, int, int]] = {}
    for key, obj in members.items():
        for sym in obj.symbols:
            if sym.section > 0 and sym.storage == coff.CLASS_EXTERNAL:
                defs.setdefault(sym.name, (key, sym.section - 1, sym.value))

    placed: dict[tuple[str, int], int] = {}
    for key, obj in members.items():
        for k, sec in enumerate(obj.sections):
            # Small functions are distinctive enough inside the library region.
            if not sec.characteristics & coff.SCN_CNT_CODE or len(sec.data) < 5:
                continue
            mask = bytearray(len(sec.data))
            for r in sec.relocs:
                mask[r.offset:r.offset + 4] = b"\1\1\1\1"
            hits = []
            for s, e in search:
                hits += [s + h for h in linkorder._find(img.read(s - base, e - s), sec.data, mask)]
            if len(hits) == 1:
                placed[(key, k)] = hits[0]

    def in_image(a: int) -> bool:
        return img.section_of(a - base) is not None

    todo = list(placed)
    while todo:
        key, k = todo.pop()
        obj, at = members[key], placed[(key, k)]
        sec = obj.sections[k]
        for r in sec.relocs:
            if r.type not in (coff.REL_I386_DIR32, coff.REL_I386_REL32):
                continue
            site = at + r.offset
            if not in_image(site):
                continue
            stored = struct.unpack_from("<i", sec.data, r.offset)[0]
            raw = img.u32(site - base)
            value = raw if r.type == coff.REL_I386_DIR32 else (site + 4 + struct.unpack("<i", struct.pack("<I", raw))[0])
            sym = obj.symbols[r.symbol]
            target = (value - stored) & 0xFFFFFFFF  # where the symbol itself is
            if sym.section > 0:
                where = target - sym.value
                tk = sym.section - 1
                if (key, tk) not in placed and in_image(where):
                    placed[(key, tk)] = where
                    todo.append((key, tk))
            elif sym.section == coff.SYM_UNDEFINED and in_image(target):
                out.symbols.setdefault(sym.name, target)
                if sym.name in defs:
                    dkey, dk, dval = defs[sym.name]
                    is_code = members[dkey].sections[dk].characteristics & coff.SCN_CNT_CODE
                    # Objects may define it instead (a DLL's own DllMain): only
                    # take library code where library code was searched for.
                    if is_code and not any(s <= target < e for s, e in search):
                        continue
                    if (dkey, dk) not in placed:
                        placed[(dkey, dk)] = target - dval
                        todo.append((dkey, dk))

    # Sections nothing pointed at: match their bytes when that is unambiguous.
    for key, obj in members.items():
        if not any(k == key for k, _ in placed):
            continue
        for k, sec in enumerate(obj.sections):
            if (key, k) in placed or sec.uninitialized or len(sec.data) < 8 or sec.name.startswith((".debug", ".drectve")):
                continue
            mask = bytearray(len(sec.data))
            for r in sec.relocs:
                mask[r.offset:r.offset + 4] = b"\1\1\1\1"
            hits = []
            for s in img.sections:
                if s.characteristics & coff.SCN_MEM_EXECUTE:
                    continue
                hits += [base + s.va + h for h in linkorder._find(img.read(s.va, min(s.vsize, s.raw_size)), sec.data, mask)]
            if len(hits) == 1:
                placed[(key, k)] = hits[0]

    # Library sections land in each group in load order, after the objects'.
    # Sections that could not be found (all relocations, nothing pointing
    # at them) go just before the first one found in their group, if their
    # member was loaded earlier: load order is the order of the code.
    first_code = {}
    for (key, k), at in placed.items():
        if members[key].sections[k].characteristics & coff.SCN_CNT_CODE:
            first_code[key] = min(at, first_code.get(key, at))
    order = sorted(first_code, key=first_code.get)
    for group in sorted({members[key].sections[k].name for key, k in placed}):
        found = sorted((at, key) for (key, k), at in placed.items() if members[key].sections[k].name == group)
        if not found or found[0][1] not in order:
            continue
        cursor = found[0][0]
        for key in reversed(order[:order.index(found[0][1])]):
            for k in reversed(range(len(members[key].sections))):
                sec = members[key].sections[k]
                if sec.name != group or (key, k) in placed or not sec.data:
                    continue
                cursor = (cursor - len(sec.data)) & ~(coff.align_of(sec.characteristics) - 1)
                placed[(key, k)] = cursor

    for (key, k), at in sorted(placed.items(), key=lambda x: x[1]):
        sec = members[key].sections[k]
        out.sections.append(Placed(key, k, sec.name, at, len(sec.data)))
        for s in members[key].symbols:
            if s.section == k + 1 and s.storage == coff.CLASS_EXTERNAL:
                out.defined[s.name] = at + s.value
    return out
