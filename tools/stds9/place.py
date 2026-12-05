"""Lay out a compiled object the way an incremental link placed the original
(frozen layouts).

A frozen layout links every byte of the image from delinked objects, the
incremental jump table and the linker's padding included. To swap a source
file in, our object has to land on the original's addresses, so that the
rest of the image (which refers to it by those addresses) still fits.

Our object is cut into pieces: each COMDAT section (a function, a string, a
vtable...) is one; a section with several variables (.data, .bss, the
guard names in .rdata) is cut at its symbols, one piece per variable,
because the compiler need not order them as the original was. Each piece
gets an address:
  - a function by its name in config/<Module>/symbols.txt (data too, if
    it is listed there);
  - a section named after one of the unit's groups (.CRT$XCU) at its start;
  - anything else by following references from what is placed, reading in
    the original image where the same reference points (a string a
    function pushes, the exception tables its handler loads, the data a
    vtable points at, ...), where the delinked original has a relocation
    at the same place or the reference is a call;
  - what no reference leads to, where its bytes occur once in the unit;
  - what fits nowhere there (a function grown past its slot), in the unit's
    padding, or in the slot of another of its functions that moved.

The placed object has one section per section group of the unit, as long
as the original's ranges and filled with the linker's padding (int3 in
code, zeros in data), with our pieces copied in at their addresses. A
reference that leaves our object (through the jump table, to an import,
to the C runtime) takes the name the delinked original uses at the same
place, where our bytes are the original's. Every name the other objects
use for something in this unit is defined at its original place.

What cannot be placed is reported; the build fails on it.
"""

from __future__ import annotations

import bisect
import struct
from dataclasses import dataclass, field

from . import coff, module, pe

CODE_FILL, DATA_FILL = 0xCC, 0x00
ABSOLUTE = {"__except_list": 0}  # absolute symbols the C runtime would define
# Where a piece of each kind may go when it needs room of its own: groups of
# the same section (never .CRT, whose groups are tables the C runtime walks).
KIND = {".xdata": ".rdata"}
# Overflow: what fits nowhere in the unit goes into a group of its own at the
# end of its image section ("$zz" sorts after every group there), in the
# room the section's alignment leaves. Pieces there get pseudo-addresses.
OVERFLOW = {  # kind -> (pseudo base, characteristics: 16-byte or 8-byte aligned)
    ".text": (0xF0000000, 0x60000020 | 0x00500000),
    ".rdata": (0xF1000000, 0x40000040 | 0x00400000),
    ".data": (0xF2000000, 0xC0000040 | 0x00400000),
    ".bss": (0xF3000000, 0xC0000080 | 0x00400000),
}
WEAK_EXTERNAL = 105  # IMAGE_SYM_CLASS_WEAK_EXTERNAL: its aux record names the default


@dataclass(frozen=True)
class Piece:
    section: int  # 0-based section index in our object
    lo: int
    hi: int


@dataclass
class Placement:
    pieces: list[Piece] = field(default_factory=list)
    placed: dict[Piece, int] = field(default_factory=dict)  # piece -> address of its lo
    size: dict[Piece, int] = field(default_factory=dict)  # pieces cut short at the padding they end in
    # COMDATs the original image holds in another unit (the linker kept the
    # first object's copy): piece -> the address of its lo there.
    outside: dict[Piece, int] = field(default_factory=dict)
    dropped: set[Piece] = field(default_factory=set)  # unreferenced COMDATs left out
    # Functions the original's linker folded into an identical one (/OPT:ICF):
    # piece -> the placed piece whose code stands for both.
    folded: dict[Piece, Piece] = field(default_factory=dict)
    # Groups added at the end of a section for what fits nowhere else:
    # name -> (pseudo-address of its start, end, section characteristics).
    extra: dict[str, tuple[int, int, int]] = field(default_factory=dict)
    problems: list[str] = field(default_factory=list)

    def piece_at(self, section: int, offset: int) -> Piece | None:
        for p in self.pieces:
            if p.section == section and p.lo <= offset < max(p.hi, p.lo + 1):
                return p
        return None

    def address(self, section: int, offset: int) -> int | None:
        p = self.piece_at(section, offset)
        q = self.folded.get(p, p)
        if q is None or q not in self.placed:
            return None
        return self.placed[q] + offset - p.lo


def _wanted(sec: coff.Section) -> bool:
    """Sections that end up in the image."""
    if sec.characteristics & (coff.SCN_LNK_REMOVE | coff.SCN_LNK_INFO):
        return False
    return not sec.name.startswith((".debug", ".drectve"))


def _is_section_symbol(sym: coff.Symbol) -> bool:
    return sym.storage == coff.CLASS_STATIC and bool(sym.aux) and sym.value == 0


def _cut(ours: coff.Object) -> list[Piece]:
    pieces = []
    for k, sec in enumerate(ours.sections):
        if not _wanted(sec):
            continue
        size = len(sec.data)
        if sec.characteristics & coff.SCN_LNK_COMDAT or sec.characteristics & coff.SCN_CNT_CODE:
            pieces.append(Piece(k, 0, size))
            continue
        cuts = sorted({s.value for s in ours.symbols
                       if s.section == k + 1 and not _is_section_symbol(s) and s.value < size} | {0})
        for a, b in zip(cuts, cuts[1:] + [size]):
            pieces.append(Piece(k, a, b))
    return pieces


def _find_masked(hay: bytes, needle: bytes, mask: bytearray, start: int) -> int:
    """The first offset from start where needle occurs in hay, bytes under
    a set mask matching anything."""
    best, i = (0, 0), 0
    while i < len(needle):
        if mask[i]:
            i += 1
            continue
        j = i
        while j < len(needle) and not mask[j]:
            j += 1
        if j - i > best[0]:
            best = (j - i, i)
        i = j
    length, at = best
    if length == 0:
        return -1
    key = needle[at:at + length]
    pos = start + at
    while True:
        h = hay.find(key, pos)
        if h < 0:
            return -1
        cand = h - at
        if cand >= start and cand + len(needle) <= len(hay) and all(
                mask[k] or hay[cand + k] == needle[k] for k in range(len(needle))):
            return cand
        pos = h + 1


def _same_bytes(ours: coff.Object, img: pe.Image, p: Piece, at: int) -> bool:
    """Whether a piece is byte for byte the original's at its place,
    relocated fields left out: only then does the original's reference at
    a site stand for ours."""
    sec = ours.sections[p.section]
    if sec.uninitialized:
        return True
    data = sec.data[p.lo:p.hi]
    mask = bytearray(len(data))
    for r in sec.relocs:
        if p.lo <= r.offset < p.hi:
            mask[r.offset - p.lo:r.offset - p.lo + 4] = b"\1\1\1\1"
    if sec.characteristics & coff.SCN_CNT_CODE:
        data = data.rstrip(b"\x90")
    if img.section_of(at - img.image_base) is None:
        return False
    theirs = img.read(at - img.image_base, len(data))
    return all(mask[i] or data[i] == theirs[i] for i in range(len(data)))


def _function_part(ours: coff.Object, p: Piece, off: int) -> Piece:
    """The function of a code piece that holds the byte at off: without
    /Gy a whole object's code is one section, and one function that differs
    from the original must not keep the others from counting as matching."""
    sec = ours.sections[p.section]
    if not sec.characteristics & coff.SCN_CNT_CODE:
        return p
    starts = sorted({s.value for s in ours.symbols
                     if s.section == p.section + 1 and s.type == 0x20 and p.lo <= s.value < p.hi} | {p.lo})
    lo = max(a for a in starts if a <= off) if any(a <= off for a in starts) else p.lo
    later = [a for a in starts if a > off]
    return Piece(p.section, lo, later[0] if later else p.hi)


def _site_matches(ours: coff.Object, img: pe.Image, p: Piece, at: int, off: int) -> bool:
    """Whether the function holding offset off of piece p (placed at at) is
    byte for byte the original's."""
    q = _function_part(ours, p, off)
    return _same_bytes(ours, img, q, at + q.lo - p.lo)


def _groups(mod: module.Module, unit: module.Unit) -> dict[str, tuple[int, int]]:
    return {mod.group_at(s).name: (s, e) for s, e in unit.ranges}


def defined_at(mod: module.Module, unit: module.Unit, obj: coff.Object) -> dict[str, int]:
    """The addresses of the external symbols a delinked object defines."""
    groups = _groups(mod, unit)
    out = {}
    for s in obj.symbols:
        if s.section > 0 and s.storage == coff.CLASS_EXTERNAL:
            g = obj.sections[s.section - 1].name
            if g in groups:
                out[s.name] = groups[g][0] + s.value
    return out


def _only_relocations(ours: coff.Object, p: Piece) -> bool:
    """Whether every byte of the piece is part of a relocated address."""
    sec = ours.sections[p.section]
    covered = bytearray(p.hi - p.lo)
    for r in sec.relocs:
        if p.lo <= r.offset < p.hi:
            covered[r.offset - p.lo:r.offset - p.lo + 4] = b"\1\1\1\1"
    return all(covered)


def _is_comdat(ours: coff.Object, p: Piece) -> bool:
    return bool(ours.sections[p.section].characteristics & coff.SCN_LNK_COMDAT)


def _assoc_parent(ours: coff.Object, k: int) -> int | None:
    """The section (0-based) that COMDAT section k is associated with (its
    exception handlers and tables go with a function), or None."""
    if not ours.sections[k].characteristics & coff.SCN_LNK_COMDAT:
        return None
    for s in ours.symbols:
        if s.section == k + 1 and _is_section_symbol(s):
            number, selection = struct.unpack_from("<HB", s.aux[0], 12)
            return number - 1 if selection == 5 else None
    return None


def _placed_over(res: Placement, at: int) -> bool:
    """Whether any placed piece covers an address."""
    return any(a <= at < a + max(res.size.get(p, p.hi - p.lo), 1) for p, a in res.placed.items())


def place(mod: module.Module, unit: module.Unit, ours: coff.Object, orig: coff.Object,
          elsewhere: dict[str, int] | None = None) -> Placement:
    """elsewhere: the names the other units' objects define, at their addresses."""
    img = pe.load(mod.binary_path())
    base = img.image_base
    jt = img.jump_table()
    groups = _groups(mod, unit)
    elsewhere = elsewhere or {}
    by_name = defined_at(mod, unit, orig)
    listed = {name: addr for addr, name in mod.symbols.items()
              if any(s <= addr < e for s, e in unit.ranges)}
    by_name.update(listed)
    res = Placement(_cut(ours))

    orig_sites: set[int] = set()
    for sec in orig.sections:
        gs = groups[sec.name][0]
        orig_sites.update(gs + r.offset for r in sec.relocs)

    def group_of(addr: int) -> str | None:
        for g, (s, e) in groups.items():
            if s <= addr < e:
                return g
        return None

    def set_place(p: Piece, addr: int) -> bool:
        if p in res.placed:
            return False
        g = group_of(addr)
        if g is None or addr + (p.hi - p.lo) > groups[g][1]:
            return False
        res.placed[p] = addr
        return True

    # Functions by name, and data the original names too: symbols.txt
    # names (a vtable of a class no other unit sees, which only code that
    # differs may refer to) and the external symbols of the delinked object,
    # which include the exported data. Other modules find exported data
    # through the export table, at the original address, and uninitialized
    # data has no bytes to match it by.
    for sym in ours.symbols:
        if sym.section > 0 and (sym.name in by_name and (sym.type == 0x20 or sym.storage == coff.CLASS_EXTERNAL)
                                or sym.name in listed):
            p = res.piece_at(sym.section - 1, sym.value)
            if p is not None:
                set_place(p, by_name[sym.name] - sym.value + p.lo)

    # A COMDAT another unit defines (an exported inline function the first
    # object emitted, say): the linker kept that copy, not ours.
    for sym in ours.symbols:
        if sym.section > 0 and sym.storage == coff.CLASS_EXTERNAL and sym.name in elsewhere \
                and sym.name not in by_name:
            p = res.piece_at(sym.section - 1, sym.value)
            if p is not None and p not in res.placed and _is_comdat(ours, p):
                res.outside.setdefault(p, elsewhere[sym.name] - sym.value + p.lo)

    # A section named after one of the unit's groups, the only one of its name.
    for g, (gs, ge) in groups.items():
        same = [k for k, sec in enumerate(ours.sections) if sec.name == g and _wanted(sec)]
        if len(same) == 1:
            for p in res.pieces:
                if p.section == same[0]:
                    set_place(p, gs + p.lo)

    def target_at(site: int, rtype: int) -> int | None:
        if img.section_of(site - base) is None:
            return None
        raw = img.u32(site - base)
        if rtype == coff.REL_I386_DIR32:
            return raw
        if rtype == coff.REL_I386_REL32:
            return (site + 4 + struct.unpack("<i", struct.pack("<I", raw))[0]) & 0xFFFFFFFF
        return None

    def matches(p: Piece, at: int) -> bool:
        return _same_bytes(ours, img, p, at)

    # Where each of our functions is in the original, by name. Without /Gy a
    # function that changes size moves every later one in the section, so
    # a function's original bytes (and the references in them) are looked
    # up at its original address, not at its offset in our section.
    func_orig = {(sym.section - 1, sym.value): by_name[sym.name] for sym in ours.symbols
                 if sym.section > 0 and sym.type == 0x20 and sym.name in by_name}

    starts_of: dict[int, list[int]] = {}  # section -> sorted function starts
    same_cache: dict[tuple[Piece, int], bool] = {}

    def orig_site(p: Piece, at: int, off: int) -> tuple[int, bool]:
        """The original's address for offset off of placed piece p, and
        whether the function holding it is byte for byte the original's."""
        sec = ours.sections[p.section]
        if sec.characteristics & coff.SCN_CNT_CODE:
            starts = starts_of.get(p.section)
            if starts is None:
                starts = starts_of[p.section] = sorted({sym.value for sym in ours.symbols
                                                        if sym.section == p.section + 1 and sym.type == 0x20})
            i = bisect.bisect_right(starts, off)
            lo = max(starts[i - 1], p.lo) if i else p.lo
            hi = min(starts[i], p.hi) if i < len(starts) else p.hi
            q = Piece(p.section, lo, hi)
        else:
            q = p
        start = func_orig.get((p.section, q.lo), at + q.lo - p.lo)
        key = (q, start)
        if key not in same_cache:
            same_cache[key] = _same_bytes(ours, img, q, start)
        return start + off - q.lo, same_cache[key]

    def follow(loose: bool = False) -> None:
        """Place what placed pieces refer to where the original's references
        lead. Loosely, code or tables that differ from the original still
        lead to exception-handling pieces (handlers, their tables), where a
        reference sits where the original has one: such pieces have their
        slot in the original even when they differ from it."""
        changed = True
        while changed:
            changed = False
            for p, at in list(res.placed.items()):
                sec = ours.sections[p.section]
                for r in sec.relocs:
                    if not p.lo <= r.offset < p.hi:
                        continue
                    sym = ours.symbols[r.symbol]
                    if sym.section <= 0 or not _wanted(ours.sections[sym.section - 1]):
                        continue
                    checked = False  # whether the target's bytes must prove it
                    site, same = orig_site(p, at, r.offset)
                    if not same:
                        # A function that differs need not refer where the original did,
                        # unless what it refers to is a COMDAT (a pooled string) whose
                        # bytes are the original's where the original's reference leads.
                        if loose and ours.sections[sym.section - 1].name in (".text$x", ".xdata$x"):
                            pass
                        elif ours.sections[sym.section - 1].characteristics & coff.SCN_LNK_COMDAT \
                                and not ours.sections[sym.section - 1].characteristics & coff.SCN_CNT_CODE:
                            checked = True
                        else:
                            continue
                    call = r.type == coff.REL_I386_REL32 and img.section_of(site - 1 - base) is not None \
                        and img.read(site - 1 - base, 1) in (b"\xe8", b"\xe9")
                    if site not in orig_sites and not call:
                        continue
                    tgt = target_at(site, r.type)
                    if tgt is None:
                        continue
                    tgt = jt.get(tgt, tgt)
                    addend = struct.unpack_from("<i", sec.data, r.offset)[0] if not sec.uninitialized else 0
                    offset = sym.value + addend  # where in its section the reference points
                    q = res.piece_at(sym.section - 1, offset)
                    if q is None or q in res.placed or q in res.outside:
                        continue
                    at_q = (tgt - (offset - q.lo)) & 0xFFFFFFFF
                    if checked and (img.section_of(at_q - base) is None or not matches(q, at_q)
                                    or _only_relocations(ours, q)):
                        # A piece that is all addresses (a vtable) has no bytes
                        # of its own to prove the place: any table of its size
                        # would do, and a function that differs can point at another.
                        continue
                    if group_of(tgt) is None:
                        if _is_comdat(ours, q):
                            res.outside[q] = at_q
                        continue
                    if set_place(q, at_q):
                        changed = True

    follow()

    # Tables another unit's copy stands for lead to more of them (a throw's
    # type information: __TI, __CTA, __CT, the type descriptors).
    todo = list(res.outside.items())
    while todo:
        p, at = todo.pop()
        sec = ours.sections[p.section]
        if sec.characteristics & coff.SCN_CNT_CODE or img.section_of(at - base) is None:
            continue
        for r in sec.relocs:
            sym = ours.symbols[r.symbol]
            if not p.lo <= r.offset < p.hi or r.type != coff.REL_I386_DIR32 or sym.section <= 0:
                continue
            offset = sym.value + struct.unpack_from("<i", sec.data, r.offset)[0]
            q = res.piece_at(sym.section - 1, offset)
            if q is None or q in res.placed or q in res.outside or not _is_comdat(ours, q) \
                    or ours.sections[q.section].characteristics & coff.SCN_CNT_CODE:
                continue
            tgt = struct.unpack("<I", img.read(at + r.offset - p.lo - base, 4))[0]
            at_q = (tgt - (offset - q.lo)) & 0xFFFFFFFF
            if img.section_of(at_q - base) is not None and group_of(tgt) is None and matches(q, at_q):
                res.outside[q] = at_q
                todo.append((q, at_q))

    def orphan(p: Piece) -> bool:
        parent = _assoc_parent(ours, p.section)
        return parent is not None and res.piece_at(parent, 0) in res.outside

    # What no placed reference leads to: where its bytes occur once.
    for p in res.pieces:
        sec = ours.sections[p.section]
        relocated = any(p.lo <= r.offset < p.hi for r in sec.relocs)
        short = 2 if not relocated and not sec.characteristics & coff.SCN_CNT_CODE else 4
        if p in res.placed or p in res.outside or sec.uninitialized or p.hi - p.lo < short:
            continue
        # Nor the handler and tables of a COMDAT another unit's copy stands for:
        # they would take the place of a function's that has the same.
        if orphan(p):
            continue
        data = sec.data[p.lo:p.hi]
        mask = bytearray(len(data))
        for r in sec.relocs:
            if p.lo <= r.offset < p.hi:
                mask[r.offset - p.lo:r.offset - p.lo + 4] = b"\1\1\1\1"
        code_piece = bool(sec.characteristics & coff.SCN_CNT_CODE)
        if code_piece:
            data = data.rstrip(b"\x90")
            mask = mask[:len(data)]
        busy = sorted((a, a + q.hi - q.lo) for q, a in res.placed.items())
        hits = []
        kind = sec.name.split("$")[0]
        for g, (gs, ge) in groups.items():
            # Only where pieces of its kind go (no data inside exception tables).
            if img.section_of(gs - base) is None or g.split("$")[0] != KIND.get(kind, kind):
                continue
            region = img.read(gs - base, ge - gs)
            start = 0
            while True:
                i = _find_masked(region, data, mask, start)
                if i < 0:
                    break
                a = gs + i
                if not any(ts < a + len(data) and a < te for ts, te in busy):
                    hits.append(a)
                start = i + 1
        # Data without relocations that occurs several times (the "%s" each
        # guard leaves behind) is interchangeable: take the first free copy.
        pure = not code_piece and not any(p.lo <= r.offset < p.hi for r in sec.relocs)
        if len(hits) == 1 or (hits and pure):
            set_place(p, hits[0])
            follow()

    follow(loose=True)

    # Overlaps. A piece's tail that is only the compiler's alignment (zeros,
    # nops in code, or nothing at all in .bss) gives way; a piece that differs
    # from the original gives way to one that matches and is moved below. In
    # code a zero is no alignment: it may be the last byte of a `ret 8`.
    def extent(p: Piece) -> int:
        return res.size.get(p, p.hi - p.lo)

    def tail_is_padding(p: Piece, keep: int) -> bool:
        sec = ours.sections[p.section]
        if any(p.lo + keep <= r.offset + 3 and r.offset < p.hi for r in sec.relocs):
            return False
        fill = b"\x90" if sec.characteristics & coff.SCN_CNT_CODE else b"\x00\x90"
        return sec.uninitialized or not sec.data[p.lo + keep:p.hi].strip(fill)

    def identical(p1: Piece, p2: Piece) -> bool:
        s1, s2 = ours.sections[p1.section], ours.sections[p2.section]
        if not s1.characteristics & s2.characteristics & coff.SCN_CNT_CODE or extent(p1) != extent(p2):
            return False
        if s1.data[p1.lo:p1.lo + extent(p1)] != s2.data[p2.lo:p2.lo + extent(p2)]:
            return False
        r1 = [(r.offset - p1.lo, r.type, ours.symbols[r.symbol].name) for r in s1.relocs if p1.lo <= r.offset < p1.hi]
        r2 = [(r.offset - p2.lo, r.type, ours.symbols[r.symbol].name) for r in s2.relocs if p2.lo <= r.offset < p2.hi]
        return r1 == r2

    for _ in range(len(res.placed)):
        spans = sorted(((a, a + extent(p), p) for p, a in res.placed.items() if extent(p) > 0),
                       key=lambda x: (x[0], x[1]))
        clash = next(((x, y) for x, y in zip(spans, spans[1:]) if y[0] < x[1]), None)
        if clash is None:
            break
        (a1, e1, p1), (a2, e2, p2) = clash
        if tail_is_padding(p1, a2 - a1):
            res.size[p1] = a2 - a1
        elif not matches(p2, a2):
            del res.placed[p2]
        elif not matches(p1, a1):
            del res.placed[p1]
        elif not ours.sections[p1.section].characteristics & coff.SCN_CNT_CODE \
                and not ours.sections[p2.section].characteristics & coff.SCN_CNT_CODE:
            # Two tables both fit the bytes there (exception tables are mostly
            # relocations): the smaller gives way and goes to the overflow.
            del res.placed[p2 if extent(p2) <= extent(p1) else p1]
        elif orphan(p1) != orphan(p2):
            # Two handlers alike, one of a COMDAT another unit's copy stands
            # for: the linker dropped that one with the COMDAT.
            del res.placed[p1 if orphan(p1) else p2]
        elif a1 == a2 and identical(p1, p2):
            # Two functions with the same code at one address: the original
            # was linked with identical-code folding, so both names lead there.
            res.folded[p2] = p1
            del res.placed[p2]
        else:
            res.problems.append(f"{p1} at {a1:#x} and {p2} at {a2:#x} overlap")
            break

    # What is still without a place (the exception tables of a function
    # that differs, a function grown past its slot) goes into the unit's
    # padding: never over anything placed, only where the original has
    # padding too (or, among exception tables and handlers, which nothing
    # outside the unit refers to, anywhere still free).
    def free(g: str) -> list[tuple[int, int]]:
        gs, ge = groups[g]
        busy = sorted([(a, a + extent(q)) for q, a in res.placed.items() if gs <= a < ge]
                      + [(a, e) for a, e in unit.guests if gs <= a < ge])
        out, pos = [], gs
        for a, e in busy + [(ge, ge)]:
            if a > pos:
                out.append((pos, a))
            pos = max(pos, e)
        return out

    # COMDATs that nothing kept refers to are left out, as the linker would
    # have taken another object's copy or none.
    # One the original object defines by name stays, even when nothing in the
    # unit refers to it: other units may call it, and its slot is gone once it
    # (or a grown neighbour) no longer fits there.
    named = {s.name for s in orig.symbols if s.section > 0 and s.storage == coff.CLASS_EXTERNAL}
    defines = {res.piece_at(s.section - 1, s.value) for s in ours.symbols
               if s.section > 0 and s.storage == coff.CLASS_EXTERNAL and s.name in named}
    kept = [p for p in res.pieces if p in res.placed
            or (p not in res.outside and (p in defines or not _is_comdat(ours, p)))]
    needed = set(kept)
    by_file_index = {fi: i for i, fi in enumerate(ours.file_indices())}
    while kept:
        p = kept.pop()
        for r in ours.sections[p.section].relocs:
            if not p.lo <= r.offset < max(p.hi, p.lo + 1):
                continue
            sym = ours.symbols[r.symbol]
            if sym.storage == WEAK_EXTERNAL and sym.aux:
                # A vtable's `??_E`: the `??_G` it falls back to is needed.
                sym = ours.symbols[by_file_index[struct.unpack_from("<I", sym.aux[0], 0)[0]]]
            if sym.section <= 0:
                continue
            sec = ours.sections[p.section]
            addend = struct.unpack_from("<i", sec.data, r.offset)[0] if not sec.uninitialized else 0
            q = res.piece_at(sym.section - 1, sym.value + (addend if _is_section_symbol(sym) else 0))
            if q is not None and q not in needed and q not in res.outside:
                needed.add(q)
                kept.append(q)
    for p in res.pieces:
        if p not in needed and p not in res.outside and p not in res.placed and p not in res.folded:
            res.dropped.add(p)

    # A string literal the compiler pooled (/Gf) and no matching reference led
    # to: the original holds it once, perhaps in another unit's data.
    literals = {s.section - 1 for s in ours.symbols if s.section > 0 and s.name.startswith("??_C@")}
    mine = [(s, e) for s, e in unit.ranges]
    for p in res.pieces:
        if p.section not in literals or p in res.placed or p in res.folded or p in res.dropped or p in res.outside or p not in needed:
            continue
        sec = ours.sections[p.section]
        text = bytes(sec.data[p.lo:p.hi])
        dsec = img.section(".data")
        raw = img.read(dsec.va, min(dsec.vsize, dsec.raw_size))
        at = raw.find(b"\0" + text)
        while at >= 0:
            addr = base + dsec.va + at + 1
            if not any(s <= addr < e for s, e in mine) and img.section_of(addr - base) is dsec:
                res.outside[p] = addr
                break
            at = raw.find(b"\0" + text, at + 1)

    for p in res.pieces:
        if p in res.placed or p in res.folded or p in res.outside or p in res.dropped or p.hi <= p.lo:
            continue
        sec = ours.sections[p.section]
        code = bool(sec.characteristics & coff.SCN_CNT_CODE)
        writable = bool(sec.characteristics & coff.SCN_MEM_WRITE)
        align = 16 if code else 4
        fill = b"\xcc" if code else b"\x00"
        size = p.hi - p.lo
        for g, (gs, ge) in groups.items():
            gsec = img.section_of(gs - base)
            if gsec is None:
                continue
            gcode = bool(gsec.characteristics & coff.SCN_MEM_EXECUTE)
            gwrite = bool(gsec.characteristics & coff.SCN_MEM_WRITE)
            if gcode != code or (writable and not gwrite):
                continue
            if g.split("$")[0] != KIND.get(sec.name.split("$")[0], sec.name.split("$")[0]):
                continue
            spot = None
            for fs, fe in free(g):
                a = (fs + align - 1) & ~(align - 1)
                while a + size <= fe:
                    # Exception tables and handlers ($x) are only the unit's own,
                    # so the slots of the original's that nothing took are free.
                    if sec.uninitialized or g.endswith("$x") or set(img.read(a - base, size)) <= set(fill):
                        spot = a
                        break
                    a += align
                if spot is not None:
                    break
            if spot is not None:
                res.placed[p] = spot
                break

    def unplaced() -> list[Piece]:
        return [p for p in res.pieces if p.hi > p.lo and p not in res.placed and p not in res.folded
                and p not in res.outside and p not in res.dropped]

    # A function that still has no place may take the slot of one that moved
    # (by name, so everything refers to it where it went): from the moved
    # function's start to the next thing the original has there.
    starts = {a for a in by_name.values()} | set(res.placed.values())
    for sec in orig.sections:
        if sec.characteristics & coff.SCN_CNT_CODE:
            starts |= {groups[sec.name][0] + s.value for s in orig.symbols
                       if s.section > 0 and orig.sections[s.section - 1] is sec and s.type == 0x20}
    vacated: set[tuple[int, int]] = set()
    for sym in ours.symbols:
        if sym.section > 0 and sym.type == 0x20 and sym.name in by_name:
            at = by_name[sym.name]
            p = res.piece_at(sym.section - 1, sym.value)
            g = group_of(at)
            if p is None or g is None or p in res.outside or p in res.dropped or _placed_over(res, at):
                continue
            vacated.add((at, min([x for x in starts if x > at] + [groups[g][1]])))
    for p in sorted(unplaced(), key=lambda p: p.lo - p.hi):
        if not ours.sections[p.section].characteristics & coff.SCN_CNT_CODE:
            continue
        fits = [s for s in vacated if s[1] - s[0] >= p.hi - p.lo]
        if fits:
            slot = min(fits, key=lambda s: s[1] - s[0])
            vacated.remove(slot)
            res.placed[p] = slot[0]

    fill_at: dict[str, int] = {}
    for p in res.pieces:
        if p.hi > p.lo and p not in res.placed and p not in res.folded and p not in res.outside and p not in res.dropped:
            sec = ours.sections[p.section]
            if sec.characteristics & coff.SCN_CNT_CODE:
                kind = ".text"
            elif sec.uninitialized:
                kind = ".bss"
            elif p.section in literals:
                # More initialised data would push .bss, and every exported
                # variable there, along; read-only data has room at its end.
                kind = ".rdata"
            elif sec.characteristics & coff.SCN_MEM_WRITE:
                kind = ".data"
            else:
                kind = ".rdata"
            pbase, _ = OVERFLOW[kind]
            align = 16 if kind == ".text" else 8
            at = (fill_at.get(kind, pbase) + align - 1) & ~(align - 1)
            res.placed[p] = at
            fill_at[kind] = at + p.hi - p.lo
    for kind, end in fill_at.items():
        pbase, chars = OVERFLOW[kind]
        res.extra[kind + "$zz"] = (pbase, end, chars)
    return res


def build(mod: module.Module, unit: module.Unit, ours: coff.Object, orig: coff.Object,
          others: list[tuple[module.Unit, coff.Object]]) -> tuple[coff.Object, list[str]]:
    """The placed object, and what went wrong. others: every other linked
    unit with its delinked original."""
    elsewhere: dict[str, int] = {}
    for u, o in others:
        if u.kind == "object":
            elsewhere.update(defined_at(mod, u, o))
    res = place(mod, unit, ours, orig, elsewhere)
    # Names for addresses in other units: one some original object refers
    # to where there is one (every unit, swapped or not, defines those).
    used = {s.name for _, o in others for s in o.symbols if s.section == coff.SYM_UNDEFINED}
    used |= {s.name for s in orig.symbols if s.section == coff.SYM_UNDEFINED}
    addr_name: dict[int, str] = {}
    for name, a in sorted(elsewhere.items(), key=lambda x: (x[0] not in used, x[0])):
        addr_name.setdefault(a, name)
    named_addrs = sorted(addr_name)
    problems = list(res.problems)
    img = pe.load(mod.binary_path())
    jump = img.jump_table()
    groups = _groups(mod, unit)
    extra_chars = {}
    for g, (s, e, chars) in res.extra.items():
        groups[g] = (s, e)
        extra_chars[g] = chars
    order = list(groups)
    gindex = {g: i for i, g in enumerate(order)}
    orig_sec = {s.name: s for s in orig.sections}

    def group_of(addr: int) -> str:
        # An end counts only where no other group begins.
        return next((g for g in order if groups[g][0] <= addr < groups[g][1]), None) \
            or next(g for g in order if addr == groups[g][1])

    out = coff.Object(ours.machine, 0, 0)
    outdata: dict[str, bytearray] = {}
    for g in order:
        s, e = groups[g]
        chars = extra_chars[g] if g in extra_chars else orig_sec[g].characteristics
        fill = CODE_FILL if chars & coff.SCN_CNT_CODE else DATA_FILL
        out.sections.append(coff.Section(g, chars, b"", []))
        outdata[g] = bytearray([fill]) * (e - s)
    # Another file's data in this unit's padding (it has no relocations).
    for a, e in unit.guests:
        g = group_of(a)
        off = a - groups[g][0]
        outdata[g][off:off + e - a] = orig_sec[g].data[off:off + e - a]

    # Names the other objects refer to.
    wanted = {s.name for _, o in others for s in o.symbols if s.section == coff.SYM_UNDEFINED}
    # And what the original exports: a swapped unit's code may call a copy
    # that only the original's callers inlined (it links that way while
    # this unit is not swapped, so no other object defines the name).
    wanted |= {s.name for s in orig.symbols if s.section > 0 and s.storage == coff.CLASS_EXTERNAL}
    # A weak external's default (a vtable's `??_E` falling back to `??_G`)
    # is found by name, so the COMDAT it names must stay external.
    by_file_index = {fi: i for i, fi in enumerate(ours.file_indices())}
    for s in ours.symbols:
        if s.storage == WEAK_EXTERNAL and s.aux:
            tag = struct.unpack_from("<I", s.aux[0], 0)[0]
            if tag in by_file_index:
                wanted.add(ours.symbols[by_file_index[tag]].name)

    # A C common variable (an uninitialised global: undefined, with its size
    # as the value) the original keeps in this unit: defined at its place.
    # The group's data covers it already.
    common_home = defined_at(mod, unit, orig)
    common_home.update({name: addr for addr, name in mod.symbols.items()
                        if any(s <= addr < e for s, e in unit.ranges)})

    # Symbols: ours, at their pieces' places.
    sym_map: dict[int, int] = {}
    for i, sym in enumerate(ours.symbols):
        if sym.section == coff.SYM_UNDEFINED and sym.value > 0 and \
                sym.storage == coff.CLASS_EXTERNAL and sym.name in common_home:
            at = common_home[sym.name]
            g = group_of(at)
            new = coff.Symbol(sym.name, at - groups[g][0], gindex[g] + 1, sym.type, coff.CLASS_EXTERNAL, [])
        elif sym.section > 0:
            if _is_section_symbol(sym):
                continue
            at = res.address(sym.section - 1, sym.value)
            if at is None:
                p = res.piece_at(sym.section - 1, sym.value - 1)  # a label at a piece's end
                if p is None or p not in res.placed or sym.value != p.hi:
                    continue
                at = res.placed[p] + p.hi - p.lo
            g = group_of(at)
            storage = sym.storage
            p = res.piece_at(sym.section - 1, sym.value)
            if storage == coff.CLASS_EXTERNAL and p is not None and _is_comdat(ours, p) \
                    and sym.name not in wanted:
                # A COMDAT is no longer one once placed; other placed units
                # may hold their own copy (a float constant, say).
                storage = coff.CLASS_STATIC
            new = coff.Symbol(sym.name, at - groups[g][0], gindex[g] + 1, sym.type, storage, [])
        elif sym.section in (coff.SYM_UNDEFINED, coff.SYM_ABSOLUTE):
            new = coff.Symbol(sym.name, sym.value, sym.section, sym.type, sym.storage,
                              list(sym.aux) if sym.storage == WEAK_EXTERNAL else [])
        else:
            continue
        sym_map[i] = len(out.symbols)
        out.symbols.append(new)

    sec_sym: dict[str, int] = {}
    for g in order:
        sec_sym[g] = len(out.symbols)
        out.symbols.append(coff.Symbol(g, 0, gindex[g] + 1, 0, coff.CLASS_STATIC, []))
    names_out = {s.name: i for i, s in enumerate(out.symbols)}

    def external(name: str) -> int:
        if name not in names_out:
            names_out[name] = len(out.symbols)
            out.symbols.append(coff.Symbol(name, 0, coff.SYM_UNDEFINED, 0, coff.CLASS_EXTERNAL, []))
        return names_out[name]

    orig_reloc: dict[int, tuple[coff.Symbol, int]] = {}  # site -> (symbol, addend) in the original
    for sec in orig.sections:
        s = groups[sec.name][0]
        for r in sec.relocs:
            addend = struct.unpack_from("<i", sec.data, r.offset)[0] if not sec.uninitialized else 0
            orig_reloc[s + r.offset] = (orig.symbols[r.symbol], addend)

    # Whether each of our functions sits where the original had it. Where a
    # function moved (one earlier in an unsplit section changed size), the
    # original's relocation at the same address belongs to another function:
    # identical stubs (IMPLEMENT_CLASS initialisers) then pass the byte check
    # but name the wrong class.
    orig_at = defined_at(mod, unit, orig)
    orig_at.update({name: addr for addr, name in mod.symbols.items()
                    if any(s <= addr < e for s, e in unit.ranges)})
    # A function the original does not name (a static initialiser) was put
    # where its bytes matched, and identical initialisers match each other's
    # slots, so it never takes the original's names.
    fstarts: dict[int, list[tuple[int, bool]]] = {}
    for sym in ours.symbols:
        if sym.section > 0 and sym.type == 0x20:
            home = sym.name in orig_at and orig_at[sym.name] == res.address(sym.section - 1, sym.value)
            fstarts.setdefault(sym.section - 1, []).append((sym.value, home))
    for v in fstarts.values():
        v.sort()

    def at_home(section: int, offset: int) -> bool:
        starts = fstarts.get(section)
        if not starts:
            return True
        k = bisect.bisect_right(starts, (offset, True)) - 1
        return starts[k][1] if k >= 0 else True

    # Our own functions whose address every reference in the unit can take
    # through the original's incremental-link thunk (a vtable's entries, say):
    # each such site is the original's, and the function sits where the
    # thunk leads. One site that cannot keeps them all on the direct address.
    thunked: set[str] = set()
    direct: set[str] = set()
    for p, at in res.placed.items():
        for r in ours.sections[p.section].relocs:
            if not p.lo <= r.offset < p.hi or r.type != coff.REL_I386_DIR32:
                continue
            sym = ours.symbols[r.symbol]
            if sym.section <= 0 or _is_section_symbol(sym) or sym.name in ABSOLUTE:
                continue
            o, _ = orig_reloc.get(at + r.offset - p.lo, (None, 0))
            if o is not None and o.section == coff.SYM_UNDEFINED and o.name.startswith(sym.name + "$") \
                    and orig_at.get(sym.name) == res.address(sym.section - 1, sym.value) \
                    and at_home(p.section, r.offset) and _site_matches(ours, img, p, at, r.offset):
                thunked.add(sym.name)
            else:
                direct.add(sym.name)
    thunked -= direct

    relocs: dict[str, list[coff.Reloc]] = {g: [] for g in order}
    for p, at in res.placed.items():
        sec = ours.sections[p.section]
        g = group_of(at)
        off = at - groups[g][0]
        data = outdata[g]
        if not sec.uninitialized:
            n = res.size.get(p, p.hi - p.lo)
            data[off:off + n] = sec.data[p.lo:p.lo + n]
        for r in sec.relocs:
            if not p.lo <= r.offset < p.hi:
                continue
            roff = off + r.offset - p.lo
            site = at + r.offset - p.lo
            sym = ours.symbols[r.symbol]
            if sym.name in ABSOLUTE:
                v = struct.unpack_from("<I", data, roff)[0] + ABSOLUTE[sym.name]
                struct.pack_into("<I", data, roff, v & 0xFFFFFFFF)
                continue
            o, o_addend = orig_reloc.get(site, (None, 0))
            if o is not None and r.type == coff.REL_I386_REL32 and sym.section > 0 and not _is_section_symbol(sym):
                # A call of our own function that did not land where the
                # original's call leads (it took an identical one's slot, or
                # moved): the original's jump-table stub would reach filler.
                was = img.u32(site - img.image_base) + site + 4 & 0xFFFFFFFF
                was = jump.get(was, was)
                now = res.address(sym.section - 1, sym.value)
                q = res.piece_at(sym.section - 1, sym.value)
                if now is None and q in res.outside:
                    now = res.outside[q]
                if now is not None and now != was and orig_at.get(sym.name) != was and \
                        any(a <= was < b for a, b in unit.ranges):
                    o = None
            # Not for the address of one of our own functions, though, unless
            # every reference to it can (`thunked`): the original's name there
            # is its incremental-link thunk, and code that compares such
            # addresses (GRegisterNative against execUndefined) needs one
            # address for it throughout.
            if o is not None and o.section == coff.SYM_UNDEFINED and \
                    at_home(p.section, r.offset) and \
                    _site_matches(ours, img, p, at, r.offset) and \
                    (sym.section <= 0 or sym.name != o.name) and \
                    not (sym.section > 0 and r.type == coff.REL_I386_DIR32 and o.name.startswith(sym.name + "$")
                         and sym.name not in thunked):
                # The original's name, with the original's addend: it may
                # name a neighbour of the target (a label just before it).
                idx = external(o.name)
                struct.pack_into("<i", data, roff, o_addend)
            elif sym.section > 0 and (_is_section_symbol(sym) or r.symbol not in sym_map):
                # Into one of our sections: point at the piece's place.
                addend = struct.unpack_from("<i", sec.data, r.offset)[0]
                offset = sym.value + addend
                q = res.piece_at(sym.section - 1, offset)
                if q is not None and q in res.outside:
                    # The original's copy in another unit, by a name it has there.
                    target = res.outside[q] + offset - q.lo
                    k = bisect.bisect_right(named_addrs, target) - 1
                    if k < 0:
                        problems.append(f"{g}+{roff:#x}: no name near {target:#x} for {sym.name}")
                        continue
                    idx = external(addr_name[named_addrs[k]])
                    struct.pack_into("<i", data, roff, target - named_addrs[k])
                    relocs[g].append(coff.Reloc(roff, idx, r.type))
                    continue
                tat = res.address(sym.section - 1, sym.value + addend)
                if tat is None:
                    problems.append(f"{g}+{roff:#x}: refers to {sym.name}+{addend:#x}, which is not placed")
                    continue
                tg = group_of(tat)
                struct.pack_into("<i", data, roff, tat - groups[tg][0])
                idx = sec_sym[tg]
            else:
                idx = sym_map[r.symbol]
            relocs[g].append(coff.Reloc(roff, idx, r.type))

    # Names the other objects use for things in this unit, at their places:
    # those the other originals refer to, and the handlers of the original's
    # exception tables, which another placed unit may have taken over for
    # its own copy of an inline function whose code is this unit's.
    defined = {s.name for s in out.symbols if s.section > 0 and s.storage == coff.CLASS_EXTERNAL}
    for s in orig.symbols:
        if s.section > 0 and s.storage == coff.CLASS_EXTERNAL and s.name not in defined and \
                (s.name in wanted or s.name.startswith(("Catch@", "Unwind@"))):
            g = orig.sections[s.section - 1].name
            out.symbols.append(coff.Symbol(s.name, s.value, gindex[g] + 1, s.type, coff.CLASS_EXTERNAL, []))
            defined.add(s.name)

    # Weak externals name their default by symbol table index.
    our_pos = {fi: i for i, fi in enumerate(ours.file_indices())}
    weak: list[tuple[coff.Symbol, coff.Symbol]] = []
    for i, sym in enumerate(ours.symbols):
        if sym.storage == WEAK_EXTERNAL and i in sym_map and sym.aux:
            tag = struct.unpack_from("<I", sym.aux[0], 0)[0]
            target = sym_map.get(our_pos.get(tag, -1))
            if target is None:
                problems.append(f"weak external {sym.name}: its default is not placed")
                continue
            weak.append((out.symbols[sym_map[i]], out.symbols[target]))
            out.symbols[sym_map[i]].aux = [bytes(18)]  # filled in once the table is final

    for i, g in enumerate(order):
        sec = out.sections[i]
        sec.data = bytes(outdata[g])
        sec.relocs = sorted(relocs[g], key=lambda r: r.offset)
    coff.drop_unused_undefined(out, {d.name for _, d in weak})
    fidx = out.file_indices()
    pos = {id(s): i for i, s in enumerate(out.symbols)}
    for sym, default in weak:
        sym.aux = [struct.pack("<II", fidx[pos[id(default)]], 3) + bytes(10)]  # 3: search alias
    return out, problems
