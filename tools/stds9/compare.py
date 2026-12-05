"""Compare a relinked image with the original, region by region.

Timestamps and the checksum are expected to differ and are
masked: the file header's TimeDateStamp, the optional header's CheckSum and
the export directory's TimeDateStamp. Everything else is reported, grouped
by the region it falls in: headers, the Rich header, and each section group
and unit of the module's config.
"""

from __future__ import annotations

from dataclasses import dataclass

from . import module, pe


@dataclass
class Region:
    name: str
    start: int  # file offset
    end: int
    diffs: int = 0
    first: int | None = None


def masked_offsets(img: pe.Image) -> set[int]:
    out = set(range(img.pe_offset + 8, img.pe_offset + 12))  # TimeDateStamp
    out |= set(range(img.checksum_offset, img.checksum_offset + 4))
    rva, _ = img.directories[pe.DIR_EXPORT]
    if rva:
        s = img.section_of(rva)
        off = s.raw_ptr + rva - s.va + 4
        out |= set(range(off, off + 4))
    return out


def file_offset(img: pe.Image, addr: int) -> int:
    rva = addr - img.image_base
    s = img.section_of(rva)
    return s.raw_ptr + rva - s.va


def regions(mod: module.Module, img: pe.Image) -> list[Region]:
    rich_end = img.data.find(b"Rich", 0x80, img.pe_offset)
    out = [Region("DOS header and stub", 0, 0x80)]
    if rich_end > 0:
        out.append(Region("Rich header", 0x80, rich_end + 8))
    out.append(Region("PE headers", out[-1].end, img.sections[0].raw_ptr))
    named: list[tuple[int, int, str]] = []
    for u in mod.units:
        for s, e in u.ranges:
            g = mod.group_at(s).name
            named.append((s, e, f"{g} {u.name}"))
    named.sort()
    for sec in img.sections:
        lo, hi = img.image_base + sec.va, img.image_base + sec.va + min(sec.vsize, sec.raw_size)
        pos = lo
        for s, e, n in named:
            if e <= lo or s >= hi:
                continue
            if s > pos:
                out.append(Region(f"{sec.name} padding", file_offset(img, pos), file_offset(img, s)))
            out.append(Region(n, file_offset(img, s), file_offset(img, min(e, hi))))
            pos = min(e, hi)
        if sec.name == ".reloc":
            out.append(Region(".reloc", file_offset(img, lo), file_offset(img, hi)))
            pos = hi
        if pos < hi:
            out.append(Region(f"{sec.name} padding", file_offset(img, pos), file_offset(img, hi)))
        tail_lo = sec.raw_ptr + min(sec.vsize, sec.raw_size)
        if tail_lo < sec.raw_ptr + sec.raw_size:
            out.append(Region(f"{sec.name} file padding", tail_lo, sec.raw_ptr + sec.raw_size))
    return out


def compare(mod: module.Module, orig: pe.Image, new: pe.Image) -> tuple[list[Region], list[str]]:
    """The regions (of the original's layout) with their differing bytes,
    and notes about differences in shape."""
    notes = []
    if len(orig.data) != len(new.data):
        notes.append(f"file size {len(new.data):#x}, original {len(orig.data):#x}")
    for a, b in zip(orig.sections, new.sections):
        if (a.name, a.va, a.vsize, a.raw_ptr, a.raw_size) != (b.name, b.va, b.vsize, b.raw_ptr, b.raw_size):
            notes.append(f"section {b.name} va {b.va:#x} vsize {b.vsize:#x} raw {b.raw_ptr:#x}+{b.raw_size:#x}, "
                         f"original {a.name} va {a.va:#x} vsize {a.vsize:#x} raw {a.raw_ptr:#x}+{a.raw_size:#x}")
    if len(orig.sections) != len(new.sections):
        notes.append(f"{len(new.sections)} sections, original {len(orig.sections)}")
    masked = masked_offsets(orig) | masked_offsets(new)
    rs = regions(mod, orig)
    n = min(len(orig.data), len(new.data))
    for r in rs:
        for off in range(r.start, min(r.end, n)):
            if orig.data[off] != new.data[off] and off not in masked:
                r.diffs += 1
                if r.first is None:
                    r.first = off
    return rs, notes


def exports_equal(orig: pe.Image, new: pe.Image, addresses: bool = True) -> list[str]:
    """Differences between the export tables. Without `addresses`, only the
    names and ordinals count: what the engine looks exports up by."""
    a, b = orig.exports(), new.exports()
    out = []
    if a[0] != b[0]:
        out.append(f"export DLL name {b[0]!r}, original {a[0]!r}")
    ea = {(e.ordinal, e.name, e.rva if addresses else 0) for e in a[1]}
    eb = {(e.ordinal, e.name, e.rva if addresses else 0) for e in b[1]}
    for x in sorted(ea - eb, key=lambda t: t[0])[:10]:
        out.append(f"missing or moved export @{x[0]} {x[1]} at {x[2]:#x}")
    for x in sorted(eb - ea, key=lambda t: t[0])[:10]:
        out.append(f"new or moved export @{x[0]} {x[1]} at {x[2]:#x}")
    return out
