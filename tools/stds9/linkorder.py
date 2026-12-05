"""The order in which the original link loaded library members.

link.exe walks the undefined symbols in the order the objects list them and
loads the library member that defines each one. Import thunks and library
code go into .text in that load order, and the import address table is
built in it too, then sorted by DLL with qsort (see vc6qsort). Delinked
objects list their undefined symbols in whatever order the delinker chose,
so post-processing reorders them to make the linker load members in the
original order. Everything here is recovered from the image itself.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass
from pathlib import Path

from . import coff, pe, vc6qsort


@dataclass
class Event:
    """One library member the original link loaded."""
    what: str  # "DLL!name" for an import, "lib(member)" for library code
    symbols: set[str]  # the symbols that load it


def import_load_order(img: pe.Image) -> list[pe.Import]:
    """The imports in the order their members were loaded: the IAT with
    the linker's qsort undone. Each DLL's null terminator is sorted along
    with its imports, after them."""
    imports = img.imports()
    dlls: list[str] = []
    for i in imports:
        if i.dll not in dlls:
            dlls.append(i.dll)
    slots: list[tuple[str, bool]] = []
    for d in dlls:
        slots += [(d.lower(), True)] * sum(1 for i in imports if i.dll == d) + [(d.lower(), False)]
    perm = vc6qsort.permutation([k for k, _ in slots])
    load: list[pe.Import | None] = [None] * len(slots)
    iat = iter(imports)
    for j, src in enumerate(perm):
        key, is_import = slots[src]
        if not is_import:
            if j + 1 < len(perm) and slots[perm[j + 1]][0] == key:
                raise ValueError(f"{key}: the null terminator does not sort last; the IAT model is wrong")
            continue
        imp = next(iat)
        if imp.dll.lower() != key:
            raise ValueError(f"IAT entry {imp.dll}!{imp.name} does not fit the qsort model")
        load[src] = imp
    return [x for x in load if x is not None]


def thunks(img: pe.Image, ranges: list[tuple[int, int]]) -> dict[int, int]:
    """IAT slot address -> address of its jmp [slot] thunk, in the ranges."""
    slots = {img.image_base + i.iat_rva for i in img.imports()}
    out: dict[int, int] = {}
    for s, e in ranges:
        data = img.read(s - img.image_base, e - s)
        for k in range(len(data) - 5):
            if data[k:k + 2] == b"\xff\x25":
                slot = struct.unpack_from("<I", data, k + 2)[0]
                if slot in slots:
                    out.setdefault(slot, s + k)
    return out


def static_members(lib: Path) -> dict[str, coff.Object]:
    """The ordinary (non-import) objects of a library, by member name."""
    out = {}
    for name, body in coff.archive_members(lib.read_bytes()):
        if body[:2] != b"\x4c\x01":
            continue
        try:
            out[name] = coff.read(body)
        except ValueError:
            continue
    return out


def _find(hay: bytes, needle: bytes, mask: bytearray) -> list[int]:
    """Offsets where needle matches hay at every byte mask leaves alone."""
    # Anchor on the longest run of fixed bytes, then check the rest.
    best, run_start = (0, 0), None
    for i in range(len(needle) + 1):
        fixed = i < len(needle) and not mask[i]
        if fixed and run_start is None:
            run_start = i
        elif not fixed and run_start is not None:
            if i - run_start > best[1] - best[0]:
                best = (run_start, i)
            run_start = None
    a, b = best
    if b - a < 4:
        return []
    hits, at = [], hay.find(needle[a:b])
    while at >= 0:
        base = at - a
        if 0 <= base <= len(hay) - len(needle) and all(
                mask[i] or hay[base + i] == needle[i] for i in range(len(needle))):
            hits.append(base)
        at = hay.find(needle[a:b], at + 1)
    return hits


def locate_members(lib: Path, img: pe.Image, ranges: list[tuple[int, int]]) -> dict[str, int]:
    """Member name -> address of its first code in the ranges, for each
    static member of lib whose code is found there (once)."""
    out: dict[str, int] = {}
    for name, obj in static_members(lib).items():
        found = []
        for sec in obj.sections:
            if not sec.characteristics & coff.SCN_CNT_CODE or len(sec.data) < 8:
                continue
            mask = bytearray(len(sec.data))
            for r in sec.relocs:
                mask[r.offset:r.offset + 4] = b"\1\1\1\1"
            for s, e in ranges:
                hits = _find(img.read(s - img.image_base, e - s), sec.data, mask)
                if len(hits) == 1:
                    found.append(s + hits[0])
        if found:
            out[name] = min(found)
    return out


def load_events(img: pe.Image, import_symbols: dict[int, str], libs: list[Path],
                lib_ranges: list[tuple[int, int]]) -> list[Event]:
    """Every member the original link loaded that delinked objects can
    reference, in load order. import_symbols maps IAT slot -> the thunk
    symbol of the import (its slot is "__imp_" + that)."""
    base = img.image_base
    thunk_at = thunks(img, lib_ranges)
    members: list[tuple[int, Event]] = []
    for lib in libs:
        objs = static_members(lib)
        for name, addr in locate_members(lib, img, lib_ranges).items():
            defined = {s.name for s in objs[name].symbols if s.section > 0 and s.storage == coff.CLASS_EXTERNAL}
            members.append((addr, Event(f"{lib.name}({name.split(chr(92))[-1]})", defined)))
    members.sort(key=lambda m: m[0])

    events: list[Event] = []
    for imp in import_load_order(img):
        slot = base + imp.iat_rva
        sym = import_symbols[slot]
        t = thunk_at.get(slot)
        if t is not None:
            while members and members[0][0] < t:
                events.append(members.pop(0)[1])
        events.append(Event(f"{imp.dll}!{imp.name}", {sym, "__imp_" + sym}))
    events += [m[1] for m in members]
    return events
