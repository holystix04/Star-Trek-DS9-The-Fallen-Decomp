"""Per-function scores for a module's source units.

A C++ unit is scored by objdiff-cli: the delinked original object is the
target, our compiled object the base. Two things in the delinked object would
throw the comparison off, so it is scored through a copy (build/<Module>/
score/<unit>.target.obj) with:
  - funclets demoted: Ghidra makes functions of catch blocks and of the
    unwind funclets and handlers in .text$x; the compiler emits them as
    labels inside or beside their function. A function symbol that nothing
    calls and only exception-handling data or a function's frame setup
    refers to becomes a local label, so its code counts as its parent's;
  - names synced: a symbol Ghidra had to invent a name for (a string, a
    float constant, a funclet) is renamed after ours wherever a relocation
    in a function both objects define points at it in the same place.
An assembly unit is compared byte for byte (objcmp.py) and scores all or
nothing.
"""

from __future__ import annotations

import bisect
import json
import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from . import coff, env, module, objcmp, pe

STORAGE_EXTERNAL, STORAGE_STATIC, STORAGE_LABEL = 2, 3, 6
FUNCTION = 0x20
# Names Ghidra gives code it found by itself: plain functions, and the catch
# blocks and unwind funclets its exception-handling analysis finds.
INVENTED_CODE = ("FUN_", "Catch@", "Unwind@")
# Exception-handling tables: .xdata$x in a normal layout; a frozen layout
# names the group that holds them .rdata$x (config/DS9/module.toml).
EH_DATA = {".xdata$x", ".rdata$x"}


def is_code_section(name: str) -> bool:
    """A section whose functions are scored: .text, or a group of it (a
    frozen layout splits .text into .text$a, .text$b, ...), but not the
    exception-handling funclets in .text$x."""
    return name.split("$")[0] == ".text" and name != ".text$x"


@dataclass
class Function:
    name: str
    address: int | None  # in the original image
    size: int
    match: float  # percent; 0 when our object lacks it


@dataclass
class UnitScore:
    name: str
    source: str
    language: str
    built: bool
    functions: list[Function] = field(default_factory=list)
    errors: list[str] = field(default_factory=list)  # assembly differences

    @property
    def code_bytes(self) -> int:
        return sum(f.size for f in self.functions)

    @property
    def matched_bytes(self) -> int:
        return sum(f.size for f in self.functions if f.match >= 100.0)


def score_dir(mod: module.Module) -> Path:
    return env.REPO / "build" / mod.name / "score"


def src_obj(mod: module.Module, unit: module.Unit) -> Path:
    return env.REPO / "build" / mod.name / "src" / unit.obj_name


def orig_obj(mod: module.Module, unit: module.Unit) -> Path:
    return env.REPO / "build" / mod.name / "orig" / unit.obj_name


def section_addresses(mod: module.Module, unit: module.Unit) -> dict[str, list[tuple[int, int]]]:
    """For each group the unit has bytes in: its ranges, in order. The
    delinked object's section for that group is those ranges back to back."""
    out: dict[str, list[tuple[int, int]]] = {}
    for s, e in unit.ranges:
        out.setdefault(mod.group_at(s).name, []).append((s, e))
    return out


def address_of(ranges: list[tuple[int, int]], offset: int) -> int | None:
    for s, e in ranges:
        if offset < e - s:
            return s + offset
        offset -= e - s
    return None


def _function_extents(obj: coff.Object) -> dict[int, list[tuple[int, int]]]:
    """Per section (1-based): sorted (offset, symbol position) of functions."""
    out: dict[int, list[tuple[int, int]]] = {}
    for i, s in enumerate(obj.symbols):
        if s.section > 0 and s.type == FUNCTION and s.storage in (STORAGE_EXTERNAL, STORAGE_STATIC):
            out.setdefault(s.section, []).append((s.value, i))
    for v in out.values():
        v.sort()
    return out


def demote_funclets(obj: coff.Object, keep: set[str]) -> int:
    """Turn the function symbols Ghidra gave to exception-handling code into
    local labels (see the module docstring): everything in .text$x, and in
    .text whatever only exception-handling data (.xdata$x) refers to: catch
    blocks. VC6 frame handler thunks load FuncInfo into eax and jump to
    __CxxFrameHandler. Returns how many were demoted."""
    refs: dict[int, set[str]] = {}
    frame_handlers: set[tuple[int, int]] = set()
    for section, sec in enumerate(obj.sections, 1):
        for r in sec.relocs:
            refs.setdefault(r.symbol, set()).add(sec.name)
            if (r.type == coff.REL_I386_REL32 and obj.symbols[r.symbol].name == "___CxxFrameHandler"
                    and r.offset >= 6 and sec.data[r.offset - 6] == 0xB8 and sec.data[r.offset - 1] == 0xE9):
                frame_handlers.add((section, r.offset - 6))
    n = 0
    for i, s in enumerate(obj.symbols):
        if s.section <= 0 or s.type != FUNCTION or s.name in keep or not s.name.startswith(INVENTED_CODE):
            continue
        secname = obj.sections[s.section - 1].name
        if (secname == ".text$x" or s.name.startswith(("Catch@", "Unwind@"))
                or (i in refs and refs[i] <= EH_DATA) or (s.section, s.value) in frame_handlers):
            s.type, s.storage = 0, STORAGE_LABEL
            n += 1
    return n


def merge_export_aliases(obj: coff.Object, keep: set[str]) -> int:
    """A function exported under its undecorated name (Miles' RIB_ and DLS
    functions) has two symbols in the delinked object: the export name and
    the decorated one symbols.txt gives. Ours has only the decorated one, so
    the alias is folded into it: references move over and it becomes a
    label. Returns the number folded."""
    named: dict[tuple[int, int], int] = {}
    for i, s in enumerate(obj.symbols):
        if s.section > 0 and s.type == FUNCTION and s.name in keep:
            named[(s.section, s.value)] = i
    alias: dict[int, int] = {}
    for i, s in enumerate(obj.symbols):
        j = named.get((s.section, s.value)) if s.section > 0 and s.type == FUNCTION else None
        if j is not None and j != i and s.name not in keep:
            alias[i] = j
    for sec in obj.sections:
        for r in sec.relocs:
            if r.symbol in alias:
                r.symbol = alias[r.symbol]
    for i in alias:
        obj.symbols[i].type, obj.symbols[i].storage = 0, STORAGE_LABEL
    return len(alias)


def hide_offcut_labels(obj: coff.Object) -> int:
    """Ghidra labels some addresses inside a relocated field (a jump table
    entry's upper bytes). objdiff-cli never finishes on such an object, so
    unreferenced symbols there become absolute ones, outside every section."""
    referenced = {r.symbol for sec in obj.sections for r in sec.relocs}
    inside: dict[int, set[int]] = {}
    for k, sec in enumerate(obj.sections, 1):
        inside[k] = {o for r in sec.relocs for o in range(r.offset + 1, r.offset + 4)}
    n = 0
    for i, s in enumerate(obj.symbols):
        if s.section > 0 and i not in referenced and s.value in inside[s.section]:
            s.section, s.storage = -1, STORAGE_STATIC
            n += 1
    return n


def catch_returns(obj: coff.Object) -> set[int]:
    """The data labels Ghidra put where a catch block returns to: the block
    ends in `mov eax, label; ret`."""
    out = set()
    for sec in obj.sections:
        for r in sec.relocs:
            s = obj.symbols[r.symbol]
            if s.name.startswith("DAT_") and s.section > 0 and s.type != FUNCTION \
                    and obj.sections[s.section - 1] is sec \
                    and sec.data[r.offset - 1:r.offset] == b"\xb8" and sec.data[r.offset + 4:r.offset + 5] == b"\xc3":
                out.add(r.symbol)
    return out


def add_internal_calls(obj: coff.Object) -> int:
    """A call (or a tail jump) within a section needs no relocation, so the
    delinked object has none where ours, made of one section per function,
    has one. Give every such call to a function symbol, and jump to another
    function, a relocation, as ours has."""
    starts: dict[tuple[int, int], int] = {}
    for i, s in enumerate(obj.symbols):
        if s.section > 0 and s.type == FUNCTION:
            starts[(s.section, s.value)] = i
    n = 0
    for k, sec in enumerate(obj.sections, 1):
        if not sec.name.startswith(".text"):
            continue
        data = bytearray(sec.data)
        taken = {o for r in sec.relocs for o in range(r.offset, r.offset + 4)}
        own = sorted(v for s, v in starts if s == k)
        for p in range(len(data) - 4):
            if data[p] not in (0xE8, 0xE9) or any(q in taken for q in range(p, p + 5)):
                continue
            target = p + 5 + int.from_bytes(data[p + 1:p + 5], "little", signed=True)
            sym = starts.get((k, target))
            if sym is None:
                continue
            if data[p] == 0xE9:  # a loop may jump back to its own function's start
                i = bisect.bisect_right(own, p)
                if i and own[i - 1] == target:
                    continue
            data[p + 1:p + 5] = bytes(4)  # as the compiler leaves it
            sec.relocs.append(coff.Reloc(p + 1, sym, 20))
            taken.update(range(p + 1, p + 5))
            n += 1
        sec.data = bytes(data)
        sec.relocs.sort(key=lambda r: r.offset)
    return n


def absorb_pieces(target: coff.Object, base: coff.Object) -> int:
    """Ghidra sometimes makes a function of a piece of another one (a shared
    epilogue reached by a jump, a case of a switch). Where our object has the
    function and it is longer, the invented functions inside its length
    become labels."""
    bf = _function_extents(base)
    bsize = {}
    for sec, lst in bf.items():
        size = len(base.sections[sec - 1].data)
        for k, (off, i) in enumerate(lst):
            end = lst[k + 1][0] if k + 1 < len(lst) else size
            bsize[base.symbols[i].name] = end - off
    n = 0
    for sec, lst in _function_extents(target).items():
        k = 0
        while k < len(lst):
            off, i = lst[k]
            name = target.symbols[i].name
            k += 1
            if name not in bsize:
                continue
            while k < len(lst) and target.symbols[lst[k][1]].name.startswith(("FUN_", "$L", "switchD_")) \
                    and lst[k][0] < off + bsize[name]:
                s = target.symbols[lst[k][1]]
                s.type, s.storage = 0, STORAGE_LABEL
                n += 1
                k += 1
    return n


def strip_absolute_relocs(obj: coff.Object) -> int:
    """Relocations against absolute symbols (__except_list, which is 0) are
    resolved at link time and leave nothing in the image; the delinked
    object has the value instead. Write it in and drop the relocation."""
    n = 0
    for sec in obj.sections:
        keep = []
        data = bytearray(sec.data)
        for r in sec.relocs:
            s = obj.symbols[r.symbol]
            # __except_list comes from the C runtime library as an absolute 0.
            if (s.section == -1 or s.name == "__except_list") and r.type == 6:
                v = int.from_bytes(data[r.offset:r.offset + 4], "little") + s.value
                data[r.offset:r.offset + 4] = (v & 0xFFFFFFFF).to_bytes(4, "little")
                n += 1
            else:
                keep.append(r)
        sec.relocs = keep
        sec.data = bytes(data)
    return n


def _relocs_by_offset(obj: coff.Object, section: int, lo: int, hi: int) -> dict[int, int]:
    return {r.offset - lo: r.symbol for r in obj.sections[section - 1].relocs if lo <= r.offset < hi}


def sync_names(target: coff.Object, base: coff.Object) -> int:
    """Rename target symbols whose names our object does not know after the
    symbols ours uses in the same place. Returns how many were renamed."""
    base_names = {s.name for s in base.symbols}
    tf, bf = _function_extents(target), _function_extents(base)
    bpos = {base.symbols[i].name: (sec, off, i) for sec, lst in bf.items() for off, i in lst}
    mapping: dict[int, str] = {}
    conflicts: set[int] = set()
    for sec, lst in tf.items():
        size = len(target.sections[sec - 1].data)
        for k, (off, i) in enumerate(lst):
            name = target.symbols[i].name
            if name not in bpos:
                continue
            end = lst[k + 1][0] if k + 1 < len(lst) else size
            bsec, boff, _ = bpos[name]
            bl = _function_extents(base)[bsec]
            bend = next((o for o, _ in bl if o > boff), len(base.sections[bsec - 1].data))
            tr = _relocs_by_offset(target, sec, off, end)
            br = _relocs_by_offset(base, bsec, boff, bend)
            bdata = base.sections[bsec - 1].data
            for rel_off, tsym in tr.items():
                if rel_off not in br:
                    continue
                tname = target.symbols[tsym].name
                bname = base.symbols[br[rel_off]].name
                at = boff + rel_off
                if tname.startswith(("DAT_", "dat_")) and any(bdata[at:at + 4]):
                    continue  # a label inside a variable: sync_offsets handles it
                if tname in base_names or tname == bname or bname.startswith("."):
                    continue
                if mapping.get(tsym, bname) != bname:
                    conflicts.add(tsym)
                mapping[tsym] = bname
    # Static initializers have compiler-made names ($E...): pair them by
    # their place in the initializer table.
    for table in (".CRT$XCU",):
        tr = [r.symbol for sec in target.sections if sec.name == table
              for r in sorted(sec.relocs, key=lambda r: r.offset)]
        br = [r.symbol for sec in base.sections if sec.name == table
              for r in sorted(sec.relocs, key=lambda r: r.offset)]
        for tsym, bsym in zip(tr, br):
            tname, bname = target.symbols[tsym].name, base.symbols[bsym].name
            if tname not in base_names and tsym not in mapping:
                mapping[tsym] = bname
    used = {s.name for s in target.symbols}
    base_labels = {s.name for s in base.symbols if s.storage == STORAGE_LABEL}
    n = 0
    for tsym, bname in mapping.items():
        if tsym in conflicts or bname in used:
            continue
        target.symbols[tsym].name = bname
        # A name that is a label in ours (a goto's target) stays one: as a
        # static symbol it would end its function for objdiff.
        if bname in base_labels and target.symbols[tsym].type != FUNCTION:
            target.symbols[tsym].storage = STORAGE_LABEL
        used.add(bname)
        n += 1
    return n


INVENTED_DATA = ("DAT_", "dat_")


def named_variables(mod: module.Module) -> list[tuple[int, str]]:
    """(address, name) of every named, non-invented symbol the module's
    delinked objects define, sorted."""
    out = []
    for u in mod.objects:
        path = orig_obj(mod, u)
        if not path.is_file():
            continue
        obj = coff.load(path)
        ranges = section_addresses(mod, u)
        for s in obj.symbols:
            if s.section <= 0 or s.storage != STORAGE_EXTERNAL or s.name.startswith(INVENTED_DATA + INVENTED_CODE) \
                    or s.name.startswith(("ilt_", "s_", "PTR_", "LAB_", "u_", "$")):
                continue
            a = address_of(ranges.get(obj.sections[s.section - 1].name, []), s.value)
            if a is not None:
                out.append((a, s.name))
    out.sort()
    return out


def sync_offsets(target: coff.Object, base: coff.Object, variables: list[tuple[int, str]]) -> int:
    """Ghidra labels the middle of a variable it saw referred to there
    (DAT_<address> four bytes into a TArray, say); the compiler refers to
    the variable plus an offset. Where ours refers to the variable the
    label falls in (the nearest named one below it, within 64 bytes),
    refer to it and the offset in the original too; further in (a large
    object), where ours refers to the variable at exactly that offset.
    Returns how many references were changed."""
    import bisect
    base_names = {s.name for s in base.symbols}
    base_refs = {(base.symbols[r.symbol].name, int.from_bytes(sec.data[r.offset:r.offset + 4], "little", signed=True))
                 for sec in base.sections for r in sec.relocs if r.type == 6}
    addrs = [a for a, _ in variables]
    names = {s.name: i for i, s in enumerate(target.symbols)}
    # A pointer one past the end of an array (a loop's bound) is the next
    # variable's address: the original names that variable, ours the array.
    # The instruction's opcode bytes tell which of our references it is.
    where = {name: a for a, name in variables}
    ends = {}
    for sec in base.sections:
        for r in sec.relocs:
            vname = base.symbols[r.symbol].name
            if r.type == 6 and vname in where and r.offset >= 2:
                addend = int.from_bytes(sec.data[r.offset:r.offset + 4], "little", signed=True)
                key = (where[vname] + addend, bytes(sec.data[r.offset - 2:r.offset]))
                ends.setdefault(key, set()).add((vname, addend))
    n = 0
    for sec in target.sections:
        data = bytearray(sec.data)
        for r in sec.relocs:
            tname = target.symbols[r.symbol].name
            at = where.get(tname)
            if at is None and tname.startswith(INVENTED_DATA):
                try:
                    at = int(tname[4:].split("+")[0], 16)
                except ValueError:
                    pass
            if r.type == 6 and at is not None and r.offset >= 2:
                addend = int.from_bytes(data[r.offset:r.offset + 4], "little", signed=True)
                ours = ends.get((at + addend, bytes(data[r.offset - 2:r.offset])), set())
                if len(ours) == 1 and (tname, addend) not in ours:
                    vname, addend = next(iter(ours))
                    if vname not in names:
                        names[vname] = len(target.symbols)
                        target.symbols.append(coff.Symbol(vname, 0, coff.SYM_UNDEFINED, 0, STORAGE_EXTERNAL))
                    r.symbol = names[vname]
                    data[r.offset:r.offset + 4] = addend.to_bytes(4, "little", signed=True)
                    n += 1
                    continue
            if tname in where:
                continue
            if r.type != 6 or not tname.startswith(INVENTED_DATA):
                continue
            try:
                at = int(tname[4:].split("+")[0], 16)
            except ValueError:
                continue
            k = bisect.bisect_right(addrs, at) - 1
            if k < 0 or at == addrs[k]:
                continue
            vname = variables[k][1]
            if vname not in base_names:
                continue
            addend = int.from_bytes(data[r.offset:r.offset + 4], "little", signed=True) + at - addrs[k]
            if at - addrs[k] >= 64 and (vname, addend) not in base_refs:
                continue
            if vname not in names:
                names[vname] = len(target.symbols)
                target.symbols.append(coff.Symbol(vname, 0, coff.SYM_UNDEFINED, 0, STORAGE_EXTERNAL))
            r.symbol = names[vname]
            data[r.offset:r.offset + 4] = addend.to_bytes(4, "little", signed=True)
            n += 1
        sec.data = bytes(data)
    return n


def retarget_jump_table(mod: module.Module, unit: module.Unit, obj: coff.Object) -> int:
    """In an incremental link, code reaches functions through the jump
    table's stubs (ilt_<address>, in another object); ours names the
    function itself. Point such references at the function the stub jumps
    to, where the object defines it. Returns how many were changed."""
    stubs = {f"ilt_{a:08X}": t for a, t in pe.load(mod.binary_path()).jump_table().items()}
    if not stubs:
        return 0
    ranges = section_addresses(mod, unit)
    at: dict[int, int] = {}
    for i, s in enumerate(obj.symbols):
        if s.section > 0 and s.type == FUNCTION:
            a = address_of(ranges.get(obj.sections[s.section - 1].name, []), s.value)
            if a is not None:
                at.setdefault(a, i)
    n = 0
    for sec in obj.sections:
        for r in sec.relocs:
            target = stubs.get(obj.symbols[r.symbol].name)
            if target in at:
                r.symbol = at[target]
                n += 1
    return n


PAD_PREFIX = "$pad_"


def split_padding(obj: coff.Object) -> int:
    """An incremental link pads every function with int3, after the nops the
    compiler aligns optimized functions with. Give that padding a symbol of its own so it does not
    count as part of the function before it. Returns how many were added."""
    n = 0
    for sec, lst in _function_extents(obj).items():
        data = obj.sections[sec - 1].data
        if not is_code_section(obj.sections[sec - 1].name):
            continue
        for k, (off, _) in enumerate(lst):
            end = lst[k + 1][0] if k + 1 < len(lst) else len(data)
            pad = end
            while pad > off and data[pad - 1] == 0xCC:
                pad -= 1
            # An import thunk (jmp [__imp_X]) the linker left on a paragraph
            # in a function's alignment nops, which nothing calls, is
            # padding too (Editor.dll has one, after its operator delete).
            if pad - 7 > off and pad % 16 == 6 and data[pad - 6:pad - 4] == b"\xff\x25" and data[pad - 7] == 0x90:
                pad -= 6
            if off < pad < end:
                obj.symbols.append(coff.Symbol(f"{PAD_PREFIX}{pad:x}", pad, sec, FUNCTION, STORAGE_STATIC))
                n += 1
    return n


def name_configured(mod: module.Module, unit: module.Unit, obj: coff.Object) -> int:
    """Give a function the name symbols.txt has for its address where the
    delinked object carries another one: Ghidra's function-ID analysis names
    a function it thinks it recognises (FGuid's constructor became CRect's),
    and that name survives the delink. Returns the number renamed."""
    ranges = section_addresses(mod, unit)
    have = {s.name for s in obj.symbols}
    renamed = 0
    for s in obj.symbols:
        if s.section <= 0 or s.type != FUNCTION or s.storage != STORAGE_EXTERNAL:
            continue
        sec = obj.sections[s.section - 1].name
        if not is_code_section(sec):
            continue
        addr = address_of(ranges.get(sec, []), s.value)
        want = mod.symbols.get(addr) if addr is not None else None
        if want and want != s.name and want not in have:
            have.add(want)
            s.name = want
            renamed += 1
    return renamed


def prepare(mod: module.Module, unit: module.Unit, base_path: Path, target_out: Path, base_out: Path) -> None:
    """Write the comparable copies of the original (target) and of ours."""
    target = coff.load(orig_obj(mod, unit))
    base = coff.load(base_path)
    strip_absolute_relocs(base)
    name_configured(mod, unit, target)
    merge_export_aliases(target, set(mod.symbols.values()))
    demote_funclets(target, set(mod.symbols.values()))
    hide_offcut_labels(target)
    # Ghidra's labels at catch blocks' return points (loc_, or DAT_ where it made
    # no code of them), and the pointers and index bytes it names in a switch's
    # tables, end a function for objdiff.
    returns = catch_returns(target)
    for i, s in enumerate(target.symbols):
        if s.section > 0 and (s.name.startswith("loc_") and s.storage == STORAGE_STATIC or i in returns
                              or s.name.startswith(("PTR_", "BYTE_")) and s.type != FUNCTION
                              and is_code_section(target.sections[s.section - 1].name)):
            s.storage = STORAGE_LABEL
    if mod.frozen:
        retarget_jump_table(mod, unit, target)
        split_padding(target)
    add_internal_calls(target)
    absorb_pieces(target, base)
    sync_names(target, base)
    sync_names(target, base)  # again, for what the first pass's names lead to
    sync_offsets(target, base, named_variables(mod))
    absorb_pieces(target, base)  # pieces of functions only the sync named
    target_out.parent.mkdir(parents=True, exist_ok=True)
    coff.save(target, target_out)
    coff.save(base, base_out)


def objdiff_report(units: list[tuple[str, Path, Path]], workdir: Path) -> dict:
    """Run objdiff-cli's report over (name, target, base) units."""
    workdir.mkdir(parents=True, exist_ok=True)
    project = {
        "min_version": "2.0.0",
        "custom_make": "true",
        "build_target": False,
        "build_base": False,
        "units": [{"name": n, "target_path": str(t), "base_path": str(b)} for n, t, b in units],
    }
    (workdir / "objdiff.json").write_text(json.dumps(project, indent=1) + "\n")
    out = workdir / "report.json"
    r = subprocess.run([str(env.tool("objdiff-cli")), "report", "generate", "-p", str(workdir),
                        "-o", str(out), "-f", "json"], capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"objdiff-cli report failed:\n{r.stderr}")
    return json.loads(out.read_text())


def score_module(mod: module.Module, only: str | None = None) -> list[UnitScore]:
    """Score every source file of the module, or just the unit `only`."""
    results = []
    sd = score_dir(mod)
    cpp_units = []
    for u in mod.units:
        if not u.source or only not in (None, u.name):
            continue
        built = src_obj(mod, u).is_file() and u.has_source()
        us = UnitScore(u.name, u.source, u.language, built)
        results.append(us)
        if u.language == "asm":
            orig = coff.load(orig_obj(mod, u))
            size = sum(e - s for s, e in u.ranges)
            # A frozen layout links the object laid out by tools/place: its
            # sections are the original's groups, padding included.
            ours = src_obj(mod, u).with_name(f"{u.name}.placed.obj") if mod.frozen else src_obj(mod, u)
            built = built and ours.is_file()
            us.built = built
            if built:
                us.errors = objcmp.compare(orig, coff.load(ours))
            match = 100.0 if built and not us.errors else 0.0
            us.functions.append(Function(u.name, u.ranges[0][0], size, match))
        else:
            cpp_units.append(us)
    if not cpp_units:
        return results
    jobs = []
    for us in cpp_units:
        u = next(x for x in mod.units if x.name == us.name)
        target = sd / f"{u.name}.target.obj"
        base = sd / f"{u.name}.base.obj"
        if us.built:
            prepare(mod, u, src_obj(mod, u), target, base)
        else:
            t = coff.load(orig_obj(mod, u))
            demote_funclets(t, set(mod.symbols.values()))
            hide_offcut_labels(t)
            if mod.frozen:
                split_padding(t)
            target.parent.mkdir(parents=True, exist_ok=True)
            coff.save(t, target)
        jobs.append((u.name, target, base if us.built else None))
    report = objdiff_report([(n, t, b) for n, t, b in jobs if b], sd) if any(b for _, _, b in jobs) else {}
    by_unit = {u["name"]: u for u in report.get("units", [])}
    for us, (name, target, base) in zip(cpp_units, jobs):
        u = next(x for x in mod.units if x.name == us.name)
        ranges = section_addresses(mod, u)
        tobj = coff.load(target)
        matches = {f["name"]: f.get("fuzzy_match_percent", 0.0) for f in by_unit.get(name, {}).get("functions", [])}
        ext = _function_extents(tobj)
        for sec, lst in ext.items():
            secname = tobj.sections[sec - 1].name
            if not is_code_section(secname):
                continue
            size_total = len(tobj.sections[sec - 1].data)
            for k, (off, i) in enumerate(lst):
                s = tobj.symbols[i]
                if s.name.startswith(("_stds9_", PAD_PREFIX)):
                    continue
                end = lst[k + 1][0] if k + 1 < len(lst) else size_total
                if end == off:
                    continue  # an alias of the next symbol (identical code folded)
                us.functions.append(Function(s.name, address_of(ranges.get(secname, []), off),
                                             end - off, matches.get(s.name, 0.0)))
    return results


AUTO_NAME = re.compile(r"^(FUN|DAT|LAB|PTR|s|u)_[0-9a-fA-F]+")
