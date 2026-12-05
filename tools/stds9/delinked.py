"""Post-processing and checks for the delinker's objects.

finish() takes the raw objects from Stds9Delink.java and:
  - gives each section the flags of the image section it came from, and the
    alignment of its original start address, so the linker puts it back
    exactly where it was;
  - turns .bss sections into uninitialised data;
  - defines every export's symbol, adding aliases where identical-code
    folding put several exports at one address;
  - checks every relocation: it must resolve (to another object's symbol or
    to a library or linker symbol named in the Ghidra input) and point
    exactly where the original pointed;
  - checks that the absolute (DIR32) relocations are exactly the binary's
    own .reloc entries in the objects' ranges, no more and no fewer;
  - checks that every other byte equals the original;
  - restores what the original objects had beyond their bytes: the
    @comp.id the Rich header counts, references the compiler adds (such as
    __fltused), and the absolute relocations of sections the linker dropped
    (they only show in the size it reserved for .reloc);
  - orders each object's undefined symbols so the linker loads library
    members, and so lays out import thunks, library code and the IAT, in
    the original order (see linkorder).
"""

from __future__ import annotations

import json
import struct
from pathlib import Path

from . import coff, env, linkorder, module, pe

MAX_LISTED = 12


def _lowbit(n: int) -> int:
    return n & -n


def coff_name(export: str) -> str:
    """The symbol behind an export name: C++ and stdcall names are already
    decorated; a plain C name gets its leading underscore back."""
    return export if export.startswith("?") or "@" in export else "_" + export


def export_symbols(img: pe.Image) -> dict[int, list[str]]:
    """Absolute address -> symbols exported there, in ordinal order."""
    out: dict[int, list[str]] = {}
    for e in img.exports()[1]:
        if e.name:
            out.setdefault(img.image_base + e.rva, []).append(coff_name(e.name))
    return out


def finish(mod: module.Module, img: pe.Image, raw: Path, out: Path) -> list[str]:
    base = mod.base
    problems: list[str] = []
    objs: dict[str, coff.Object] = {}
    starts: dict[str, list[int]] = {}  # object -> start address of each section

    for u in mod.objects:
        obj = coff.load(raw / u.obj_name)
        by_group: dict[str, tuple[int, int]] = {}
        for s, e in u.ranges:
            g = mod.group_at(s).name
            if g in by_group:
                problems.append(f"{u.name}: two ranges in group {g}; one object section per group")
            by_group[g] = (s, e)
        st = []
        for sec in obj.sections:
            if sec.name not in by_group:
                problems.append(f"{u.name}: section {sec.name} is not one of its groups")
                st.append(0)
                continue
            s, e = by_group.pop(sec.name)
            st.append(s)
            if len(sec.data) != e - s:
                problems.append(f"{u.name}: {sec.name} is {len(sec.data):#x} bytes, range is {e - s:#x}")
            # The linker starts a group at the largest alignment of its
            # sections. In a frozen layout every section follows the one
            # before it, so none may ask for more than its group's start has.
            align_to = min(4096, _lowbit(s))
            if mod.frozen:
                align_to = min(align_to, _lowbit(mod.group_at(s).start))
            align = coff.align_flag(align_to)
            if sec.name.split("$")[0] == ".bss":
                # The PE is authoritative for zero-fill. Ghidra can export
                # stray bytes from a split block in the virtual tail of .data.
                if any(img.read(s - base, e - s)) or sec.relocs:
                    problems.append(f"{u.name}: .bss has data or relocations")
                else:
                    sec.data = bytes(e - s)
                sec.characteristics = coff.SCN_CNT_UNINITIALIZED_DATA | coff.SCN_MEM_READ | coff.SCN_MEM_WRITE | align
            else:
                sec.characteristics = img.section_of(s - base).characteristics | align
        for g in by_group:
            problems.append(f"{u.name}: no section for its range in {g}")
        objs[u.name] = obj
        starts[u.name] = st

    # Every export needs its symbol; add aliases for folded exports.
    defined = {sym.name for obj in objs.values() for sym in obj.symbols if sym.section > 0}
    wanted = {addr: list(syms) for addr, syms in export_symbols(img).items()}
    # Library routines' second names, from the delinker's input.
    for a in json.loads((out / "ghidra-input.json").read_text()).get("aliases", []):
        wanted.setdefault(int(a["at"], 16), []).append(a["name"])
    for addr, syms in wanted.items():
        for name in syms:
            if name in defined:
                continue
            for u in mod.objects:
                hit = [k for k, st in enumerate(starts[u.name])
                       if st <= addr < st + len(objs[u.name].sections[k].data)]
                if hit:
                    k = hit[0]
                    objs[u.name].symbols.append(coff.Symbol(
                        name, addr - starts[u.name][k], k + 1, 0x20 if objs[u.name].sections[k].characteristics
                        & coff.SCN_CNT_CODE else 0, coff.CLASS_EXTERNAL))
                    defined.add(name)
                    break
            else:
                problems.append(f"export {name} at {addr:#x} is in no object")

    # Where every symbol lives: defined symbols of the objects, then the
    # names given to library and linker addresses.
    where: dict[str, int] = {}
    for name, obj in objs.items():
        for sym in obj.symbols:
            if sym.section > 0 and sym.storage == coff.CLASS_EXTERNAL:
                addr = starts[name][sym.section - 1] + sym.value
                if where.setdefault(sym.name, addr) != addr:
                    problems.append(f"symbol {sym.name} defined twice")
    given = json.loads((out / "ghidra-input.json").read_text())
    for s in given["symbols"]:
        where.setdefault(s["name"], int(s["at"], 16))

    relocs = set(base + r for r in img.base_relocs())
    owned = [(s, e) for u in mod.objects for s, e in u.ranges]
    expected = {r for r in relocs if any(s <= r < e for s, e in owned)}

    # Ghidra takes some constants for addresses (a flag that equals the image
    # base, say). The binary did not relocate them, so neither do we: drop
    # the relocation and put the constant back.
    dropped = 0
    for name, obj in objs.items():
        for k, sec in enumerate(obj.sections):
            keep = []
            for r in sec.relocs:
                site = starts[name][k] + r.offset
                if r.type == coff.REL_I386_DIR32 and site not in relocs:
                    data = bytearray(sec.data)
                    data[r.offset:r.offset + 4] = img.read(site - base, 4)
                    sec.data = bytes(data)
                    dropped += 1
                else:
                    keep.append(r)
            sec.relocs = keep
    if dropped:
        print(f"delink: dropped {dropped} absolute relocations the binary does not have", flush=True)
    seen: set[int] = set()
    bad: list[str] = []
    unresolved: set[str] = set()

    for name, obj in objs.items():
        for k, sec in enumerate(obj.sections):
            start = starts[name][k]
            orig = img.read(start - base, len(sec.data))
            mask = bytearray(len(sec.data))
            for r in sec.relocs:
                sym = obj.symbols[r.symbol]
                site = start + r.offset
                mask[r.offset:r.offset + 4] = b"\1\1\1\1"
                if r.type == coff.REL_I386_DIR32:
                    seen.add(site)
                if sym.section > 0:
                    s_addr = starts[name][sym.section - 1] + sym.value
                elif sym.name in where:
                    s_addr = where[sym.name]
                else:
                    unresolved.add(sym.name)
                    continue
                addend = struct.unpack_from("<i", sec.data, r.offset)[0]
                was = struct.unpack_from("<I", orig, r.offset)[0]
                if r.type == coff.REL_I386_DIR32:
                    now = (s_addr + addend) & 0xFFFFFFFF
                elif r.type == coff.REL_I386_REL32:
                    now = (s_addr + addend - (site + 4)) & 0xFFFFFFFF
                elif r.type == coff.REL_I386_DIR32NB:
                    now = (s_addr + addend - base) & 0xFFFFFFFF
                else:
                    bad.append(f"{name}: {site:#x}: relocation type {r.type:#x} not supported")
                    continue
                if now != was:
                    bad.append(f"{name}: {site:#x} -> {sym.name}{addend:+#x} = {now:#x}, original {was:#x}")
            if not sec.uninitialized:
                diff = [i for i in range(len(sec.data)) if not mask[i] and sec.data[i] != orig[i]]
                if diff:
                    bad.append(f"{name}: {sec.name}: {len(diff)} bytes differ from the original, first at {start + diff[0]:#x}")

    if unresolved:
        problems.append(f"{len(unresolved)} symbols resolve to nothing: " + ", ".join(sorted(unresolved)[:MAX_LISTED]))
    problems += bad[:MAX_LISTED]
    if len(bad) > MAX_LISTED:
        problems.append(f"... {len(bad) - MAX_LISTED} more relocation or byte mismatches")
    missing, extra = sorted(expected - seen), sorted(seen - expected)
    if missing:
        problems.append(f".reloc has {len(missing)} entries with no DIR32 relocation, e.g. "
                        + ", ".join(hex(a) for a in missing[:MAX_LISTED]))
    if extra:
        problems.append(f"{len(extra)} DIR32 relocations are not in .reloc, e.g. "
                        + ", ".join(hex(a) for a in extra[:MAX_LISTED]))

    if problems:
        return problems

    lib_ranges = [r for u in mod.units if u.kind == "library" for r in u.ranges]
    slots = {int(s["at"], 16): s["name"][len("__imp_"):] for s in given["symbols"]
             if s["name"].startswith("__imp_")}
    events: list[linkorder.Event] = []
    if not mod.frozen:  # a frozen layout links no library: nothing to load in order
        try:
            events = linkorder.load_events(img, slots, [env.vc6_dir() / "LIB" / lib for lib in mod.libs],
                                           lib_ranges)
        except ValueError as e:
            return [str(e)]
    rank = {sym: k for k, ev in enumerate(events) for sym in ev.symbols}
    (out / "load-order.txt").write_text(
        "# Library members in the order the original link loaded them.\n"
        + "".join(f"{k:4} {ev.what}\n" for k, ev in enumerate(events)))

    # References into the headers (the image base itself): no section holds
    # them, so point them at the first object's first section, minus the
    # distance. The linker still relocates them, as the binary does.
    first = mod.objects[0].name
    head_sym = next(k for k, sym in enumerate(objs[first].symbols) if sym.section == 1 and sym.storage == coff.CLASS_STATIC
                    and sym.aux)
    for name, obj in objs.items():
        for k, sec in enumerate(obj.sections):
            for r in sec.relocs:
                sym = obj.symbols[r.symbol]
                at = where.get(sym.name) if sym.section == coff.SYM_UNDEFINED else None
                if at is not None and img.section_of(at - base) is None and at < base + img.sections[0].va:
                    if name != first:
                        return [f"{name}: a reference into the headers outside the first object"]
                    addend = struct.unpack_from("<i", sec.data, r.offset)[0]
                    data = bytearray(sec.data)
                    struct.pack_into("<i", data, r.offset, addend + at - starts[first][0])
                    sec.data = bytes(data)
                    r.symbol = head_sym

    for u in mod.objects:
        try:
            restore(objs[u.name], u, rank)
        except ValueError as e:
            return [str(e)]
        coff.save(objs[u.name], out / f"{u.name}.obj")
    return problems


def restore(obj: coff.Object, u: module.Unit, rank: dict[str, int]) -> None:
    """Add what the original object had beyond its bytes, and put its
    undefined symbols in load order."""
    coff.drop_unused_undefined(obj)
    present = {s.name for s in obj.symbols}
    for name in u.externs:
        if name not in present:
            obj.symbols.append(coff.Symbol(name, 0, coff.SYM_UNDEFINED, 0, coff.CLASS_EXTERNAL))

    if u.discarded_relocs:
        # An unreferenced COMDAT that /OPT:REF drops: its relocations count
        # towards the .reloc reservation, as the original dropped ones did.
        n = u.discarded_relocs
        target = next((k for k, s in enumerate(obj.symbols) if s.section > 0 and s.storage == coff.CLASS_EXTERNAL),
                      None)
        if target is None:
            raise ValueError(f"{u.name}: discarded_relocs needs a defined symbol to point at")
        obj.sections.append(coff.Section(
            ".text", coff.SCN_CNT_CODE | coff.SCN_MEM_EXECUTE | coff.SCN_MEM_READ | coff.SCN_LNK_COMDAT
            | coff.align_flag(1), bytes(4 * n), [coff.Reloc(4 * k, target, coff.REL_I386_DIR32) for k in range(n)]))
        k = len(obj.sections)
        aux = struct.pack("<IHHIHB", 4 * n, n, 0, 0, 0, coff.COMDAT_SELECT_ANY) + bytes(3)
        obj.symbols.append(coff.Symbol(".text", 0, k, 0, coff.CLASS_STATIC, [aux]))
        obj.symbols.append(coff.Symbol(f"_stds9_discarded_relocs_{u.name}", 0, k, 0x20, coff.CLASS_EXTERNAL))

    # Undefined symbols last, the compiler-added ones first among them, the
    # rest in the order the linker must load what defines them.
    undefined = [k for k, s in enumerate(obj.symbols)
                 if s.section == coff.SYM_UNDEFINED and s.storage == coff.CLASS_EXTERNAL and not s.aux]
    first = {name: i for i, name in enumerate(u.externs)}
    undefined.sort(key=lambda k: (0, first[obj.symbols[k].name]) if obj.symbols[k].name in first
                   else (1, rank.get(obj.symbols[k].name, -1)))
    moved = set(undefined)
    rest = [k for k in range(len(obj.symbols)) if k not in moved]
    coff.reorder_symbols(obj, rest + undefined)

    if u.comp_id:
        prodid, build = u.comp_id
        obj.symbols.insert(0, coff.Symbol("@comp.id", (prodid << 16) | build, coff.SYM_ABSOLUTE, 0, coff.CLASS_STATIC))
        for sec in obj.sections:
            for r in sec.relocs:
                r.symbol += 1
