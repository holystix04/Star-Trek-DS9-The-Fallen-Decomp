"""Address annotations in source files.

Every function a source file defines carries a comment naming the original
address of its code:

    // FUNCTION: FIRE 0x10501120
    void UFireTexture::AddSpark( INT MouseX, INT MouseY )

(assembly uses ';' for '//'). A function the linker dropped because nothing
calls it out of line (it was inlined everywhere) is marked instead with

    // DISCARDED: FIRE

The check reads every annotation and the
definition after it, and compares the definition's qualified name with the
function the delinked original has at that address. A function defined
without an annotation is reported too, unless it is inline (an inline helper
may have no code of its own). IMPLEMENT_PACKAGE stands for DllMain.

Members defined inside their class are inline: they need no annotation, but
one they have is checked. So are those of the headers a module lists as
annotated_headers (Window.dll's code is nearly all in Window.h).

A static library's source is part of several modules. It is annotated for
one of them, and may be for the others too; a module's check reads its own
annotations and takes another module's as the annotation being there.
"""

from __future__ import annotations

import re
from dataclasses import dataclass
from pathlib import Path

from . import coff, env, module, score

ANNOTATION = re.compile(r"^\s*(?://|;)\s*FUNCTION:\s*(\w+)\s+0x([0-9A-Fa-f]+)\s*$")
LITERAL = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
DISCARDED = re.compile(r"^\s*(?://|;)\s*DISCARDED:\s*(\w+)\s*$")
# A function definition starting a line: return type and qualified name.
DEFINITION = re.compile(r"^(?P<inline>(?:static\s+)?(?:inline|__inline|__forceinline)\s+)?(?:[\w\*&<>,\s]+?\s+[\*&]?)?(?P<name>(?:\w+::)?~?\w+)\s*\(")
# A class at the start of a line, and a member defined inside it. (The name
# is the one before the first parenthesis; "operator HWND()" counts as
# "operator".)
CLASS = re.compile(r"^(?:class|struct)\s+(?:[A-Z][A-Z0-9_]*\s+)?(?P<name>\w+)\s*(?::[^;]*)?(?:\{.*)?$")
MEMBER = re.compile(r"^\s+[^(]*?(?P<name>operator\s*\(\s*\)|operator\s*[^\s\w(]+|operator(?=\s+\w+[\s*]*\()|~?\b\w+)"
                    r"(?:(?<=operator)\s+\w+[\s*]*)?\s*\(")
NOT_MEMBERS = re.compile(r"^(?:guard|unguard)\w*$|^[A-Z][A-Z0-9_]*$")  # macros
# The copy constructor the compiler makes.
IMPLICIT_COPY = re.compile(r"^\?\?0\w+@@QAE@AB[VU]0@@Z$")
OPERATORS = {"2": "new", "3": "delete", "4": "=", "A": "[]", "B": "", "G": "-", "H": "+", "R": "()", "Y": "+=", "Z": "-="}
ASM_PROC = re.compile(r"^(?P<name>\w+)\s+PROC\b", re.IGNORECASE)
MACROS = {"IMPLEMENT_PACKAGE": "DllMain"}
KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do", "else"}


@dataclass
class Definition:
    line: int
    name: str  # qualified, e.g. UFireTexture::AddSpark or ~UObject
    inline: bool
    addresses: dict[str, int]  # module tag -> address, from the annotations before it
    discarded: bool = False  # marked DISCARDED: no code in the image


def undecorate(name: str) -> str:
    """The qualified name of a decorated symbol: enough of the Microsoft
    scheme for functions (constructors, destructors, members, globals)."""
    if name.startswith("_") and "@" in name and not name.startswith("_?"):
        return name[1:].split("@", 1)[0]  # _DllMain@12
    if re.match(r"^@\w+@\d+$", name):
        return name[1:].split("@", 1)[0]  # @MSS_init_3D@0 (__fastcall)
    if name.startswith("_"):
        return name[1:]
    m = re.match(r"^\?\?([01])(\w+)(?:@\w+)*@@", name)
    if m:
        return f"{m.group(2)}::{'~' if m.group(1) == '1' else ''}{m.group(2)}"
    m = re.match(r"^\?\?(\w)(\w+)@@", name)
    if m and m.group(1) in OPERATORS:
        return f"{m.group(2)}::operator{OPERATORS[m.group(1)]}"
    m = re.match(r"^\?(\w+)@(\w+)(?:@\w+)*@@", name)  # (of a nested class: the innermost)
    if m:
        return f"{m.group(2)}::{m.group(1)}"
    m = re.match(r"^\?(\w+)@@", name)
    if m:
        return m.group(1)
    return name


def definitions(path: Path, members: bool = False) -> list[Definition]:
    """Function definitions in a source file, with their annotations. Members
    defined in their class count when they are annotated, or (members) all."""
    out: list[Definition] = []
    pending: dict[str, int] = {}
    discarded = False
    asm = path.suffix.lower() == ".asm"
    lines = path.read_text(errors="replace").splitlines()
    depth = 0
    cls = None  # the class whose body this is
    nested: list[tuple[int, str]] = []  # classes in its body: their depth and name
    after_annotation = False  # the first line of code after an annotation
    for i, raw in enumerate(lines, 1):
        m = ANNOTATION.match(raw)
        if m:
            pending[m.group(1)] = int(m.group(2), 16)
            after_annotation = True
            continue
        if DISCARDED.match(raw):
            discarded = True
            continue
        line = raw.split("//", 1)[0] if not asm else raw.split(";", 1)[0]
        if asm:
            pm = ASM_PROC.match(line)
            if pm:
                out.append(Definition(i, pm.group("name"), False, pending))
                pending = {}
            continue
        if depth == 0 and line.strip():
            cm = CLASS.match(line.rstrip())
            if cm:
                cls = cm.group("name")
            elif line.strip()[0] not in "{:,#" and not line.lstrip().startswith("public "):
                cls = None  # not a class, or past its end
        elif cls and depth and (nm := CLASS.match(line.strip())) and "(" not in line and ";" not in line:
            nested = [n for n in nested if n[0] < depth] + [(depth, nm.group("name"))]
        elif cls and (depth == 1 or nested and nested[-1][0] == depth - 1) and (after_annotation or members and not pending) \
                and (mm := MEMBER.match(line)) and not line.startswith("\t" * (depth + 1)):
            cls_here = cls if depth == 1 else nested[-1][1]
            name = mm.group("name").replace(" ", "")
            nxt = next((l for l in lines[i:i + 3] if l.strip() and l[0] != "#"), "")
            if name not in KEYWORDS and not NOT_MEMBERS.match(name) and \
                    ("{" in line or not line.rstrip().endswith((";", "\\")) and nxt.strip()[:1] in ("{", ":", ",")):
                out.append(Definition(i, f"{cls_here}::{name}", True, pending))
                pending = {}
        if line.strip():
            after_annotation = False
        # (A constructor's initialiser list starts its lines with ',' or ':'.)
        if depth == 0 and line and not line[0].isspace() and line[0] not in ",:":
            macro = line.split("(", 1)[0].strip()
            if macro in MACROS:
                out.append(Definition(i, MACROS[macro], False, pending))
                pending = {}
            else:
                dm = DEFINITION.match(line)
                nxt = next((l for l in lines[i:i + 3] if l.strip()), "")
                if dm and dm.group("name").split("::")[-1] not in KEYWORDS and \
                        not line.rstrip().endswith(";") and (line.rstrip().endswith(")") or "{" in nxt or "{" in line):
                    out.append(Definition(i, dm.group("name"), bool(dm.group("inline")), pending, discarded))
                    pending = {}
                    discarded = False
        # (Braces in string and character literals, TEXT("{"), are not blocks.)
        code = LITERAL.sub('""', line)
        depth += code.count("{") - code.count("}")
        if "}" in code:
            nested = [n for n in nested if n[0] < depth]
    return out


def function_names(mod: module.Module, unit: module.Unit) -> dict[int, str]:
    """Address -> decorated name of every function in the delinked original."""
    obj = coff.load(score.orig_obj(mod, unit))
    ranges = score.section_addresses(mod, unit)
    out = {}
    for s in obj.symbols:
        if s.section > 0 and s.type == 0x20:
            sec = obj.sections[s.section - 1].name
            addr = score.address_of(ranges.get(sec, []), s.value)
            if addr is not None:
                out.setdefault(addr, s.name)
    # (Ghidra also labels library lookalikes; a name of ours wins.)
    out.update({a: n for a, n in mod.symbols.items() if a in out})
    return out


def folded_names(mod: module.Module, unit: module.Unit) -> dict[int, set[str]]:
    """Address -> every decorated name the original gives the function there.
    More than one where identical functions were folded into one (/OPT:ICF)."""
    obj = coff.load(score.orig_obj(mod, unit))
    ranges = score.section_addresses(mod, unit)
    out: dict[int, set[str]] = {}
    for s in obj.symbols:
        if s.section > 0 and s.type == 0x20:
            addr = score.address_of(ranges.get(obj.sections[s.section - 1].name, []), s.value)
            if addr is not None:
                out.setdefault(addr, set()).add(s.name)
    return out


def _names(have: str, d_name: str) -> bool:
    u = undecorate(have)
    return u == d_name or u.endswith("::" + d_name) or u == d_name.split("::")[-1]


def check(mod: module.Module) -> list[str]:
    errors = []
    tag = mod.name.upper()
    for u in mod.units:
        if not u.has_source():
            continue
        path = u.path
        names = function_names(mod, u)
        aliases = folded_names(mod, u)
        tags = {tag} if not u.library else {
            m.name.upper() for m in module.load_all() if any(x.library == u.library for x in m.units)}
        seen: dict[int, int] = {}
        for d in definitions(path):
            where = f"{u.source}:{d.line}"
            address = d.addresses.get(tag)
            if address is None:
                if d.addresses:
                    continue
                if d.discarded:
                    if d.name in {undecorate(n) for n in names.values()}:
                        errors.append(f"{where}: {d.name} is marked DISCARDED but the original has it")
                elif not d.inline:
                    errors.append(f"{where}: {d.name} has no // FUNCTION: {tag} annotation")
                continue
            alias = len(aliases.get(address, ())) > 1 and \
                any(_names(n, d.name) for n in aliases[address])
            if address in seen and not alias:
                errors.append(f"{where}: {address:#x} is also annotated at line {seen[address]}")
            seen[address] = d.line
            have = names.get(address)
            if have is None:
                errors.append(f"{where}: no function of {u.name} starts at {address:#x}")
            elif not _names(have, d.name) and not alias:
                errors.append(f"{where}: {address:#x} is {undecorate(have)} ({have}), not {d.name}")
        for raw_line in path.read_text(errors="replace").splitlines():
            m = ANNOTATION.match(raw_line)
            if m and m.group(1) not in tags:
                errors.append(f"{u.source}: annotation for module {m.group(1)}, expected {tag}")
    if mod.annotated_headers:
        names = {a: n for u in mod.units if u.has_source() for a, n in function_names(mod, u).items()}
        by_name: dict[str, set[int]] = {}
        for a, n in names.items():
            if not IMPLICIT_COPY.search(n):
                by_name.setdefault(undecorate(n), set()).add(a)
        taken: dict[int, str] = {}  # addresses annotated in the units' sources
        for u in mod.units:
            if u.has_source():
                for d in definitions(u.path):
                    if tag in d.addresses:
                        taken[d.addresses[tag]] = f"{u.source}:{d.line}"
        for header in mod.annotated_headers:
            defs = definitions(env.SRC / header, members=True)
            annotated = 0
            for k, l in enumerate((env.SRC / header).read_text(errors="replace").splitlines(), 1):
                m = ANNOTATION.match(l)
                if m and m.group(1) == tag:
                    annotated += 1
                elif m or "FUNCTION:" in l:
                    errors.append(f"{header}:{k}: not an annotation for {tag}: {l.strip()}")
            found = [d for d in defs if tag in d.addresses]
            if annotated != len(found):
                errors.append(f"{header}: {annotated} annotations, but {len(found)} definitions follow them")
            for d in found:
                where, address = f"{header}:{d.line}", d.addresses[tag]
                if address in taken:
                    errors.append(f"{where}: {address:#x} is also annotated at {taken[address]}")
                taken[address] = where
                have = undecorate(names.get(address, ""))
                if have != d.name:
                    errors.append(f"{where}: {address:#x} is {have or 'no function'}, not {d.name}")
            # What the original has must be annotated. (Overloads are told
            # apart by number only: their signatures are not compared.)
            for name in sorted({d.name for d in defs}):
                for a in sorted(by_name.get(name, set()) - taken.keys()):
                    errors.append(f"{header}: {name} ({names[a]}) at {a:#x} has no // FUNCTION: {tag} annotation")
    return errors
