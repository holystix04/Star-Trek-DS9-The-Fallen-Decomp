"""UnrealEd's VB project: generating the sources from the original (the
decompiler's first draft) and the build-time pieces the sources need.

    files(img)          object -> source file name, in project order
    draft(img, out)     write a first draft of every source file
    frx(img, out)       write the .frx files the forms reference (build time:
                        their contents are the game's)
"""

from __future__ import annotations

from pathlib import Path

from . import env, vbtypes
from .vb5 import OBJ_CLASS, OBJ_FORM, OBJ_MODULE, VBImage
from .vbdecomp import Project, ProcDecompiler, Unhandled, decompile_all
from .vbform import FormReader, property_tables
from .vbfrm import FormWriter, OcxConverter

EXT = {OBJ_FORM: ".frm", OBJ_MODULE: ".bas", OBJ_CLASS: ".cls"}

VBP_SETTINGS = [
    ("IconForm", '"frmMain"'), ("Startup", '"frmMain"'), ("HelpFile", '"..\\Help\\UnrealEd.hlp"'),
    ("Title", '"UnrealEd"'), ("ExeName32", '"UnrealEd.exe"'), ("Name", '"UnrealEd"'),
    ("Description", '"Unreal Editor"'),
    ("HelpContextID", '"0"'), ("CompatibleMode", '"0"'), ("MajorVer", "0"), ("MinorVer", "41"),
    ("RevisionVer", "722"), ("AutoIncrementVer", "0"), ("ServerSupportFiles", "0"),
    ("VersionCompanyName", '"Epic MegaGames, Inc."'), ("VersionFileDescription", '"Unreal editor client"'),
    ("VersionLegalCopyright", '"Copyright 1997 Epic MegaGames, Inc."'),
    ("VersionProductName", '"Unreal development tools"'), ("CompilationType", "-1"),
    ("OptimizationType", "1"), ("FavorPentiumPro(tm)", "0"), ("CodeViewDebugInfo", "0"),
    ("NoAliasing", "0"), ("BoundsCheck", "0"), ("OverflowCheck", "0"), ("FlPointCheck", "0"),
    ("FDIVCheck", "0"), ("UnroundedFP", "0"), ("StartMode", "0"), ("Unattended", "0"),
    ("ThreadPerObject", "0"), ("MaxNumberOfThreads", "1"),
]

TYPE_SIZE = {"Integer": 2, "Boolean": 2, "Byte": 1, "Long": 4, "Single": 4, "String": 4, "Object": 4,
             "Double": 8, "Currency": 8, "Date": 8, "Variant": 16}


def files(img: VBImage) -> list[tuple[object, str]]:
    return [(o, o.name + EXT[o.kind]) for o in img.objects]


def tables():
    return property_tables(str(env.VB5_ROOT / "system" / "MSVBVM50.DLL"))


_writer = None


def form_writer(img: VBImage) -> FormWriter:
    """One writer for the run, with every hosted control's blob converted
    up front in a single Wine process."""
    global _writer
    if _writer is None:
        T = tables()
        ids = progids()
        _writer = FormWriter(T, OcxConverter(), ids)
        items = []

        def walk(c):
            for p in c.props:
                if p.kind == "blob" and c.progid:
                    items.append((ids[c.progid], p.value[1]))
            for ch in c.children:
                walk(ch)
        for o in img.objects:
            if o.kind == OBJ_FORM:
                walk(FormReader(img.form_data(o), T).read().form)
        _writer.ocx.prepare(items)
    return _writer


def progids() -> dict[str, str]:
    out = {}
    for lib in vbtypes.libraries():
        for t in lib.types:
            if t.kind == 5:
                out[f"{lib.name}.{t.name}"] = t.guid
    return out


def form_libraries(c, acc):
    if c.progid:
        lib = next(l for l in vbtypes.libraries() if l.name == c.progid.split(".")[0])
        if lib not in acc:
            acc.append(lib)
    for ch in c.children:
        form_libraries(ch, acc)
    return acc


def type_text(t) -> str:
    if t.kind == "array":
        return type_text(t.elem)
    if t.kind == "record":
        return t.name
    return "Long" if t.name in ("Long?", None) else t.name


def fillers(gap: int, at: int, prefix: str, used: set) -> list[tuple[str, str]]:
    """Numeric variables that take `gap` bytes nothing names."""
    out = []
    while gap > 0:
        if gap >= 4 and at % 4 == 0:
            t, n = "Long", 4
        elif gap >= 2 and at % 2 == 0:
            t, n = "Integer", 2
        else:
            t, n = "Byte", 1
        name = f"{prefix}{at:X}"
        out.append((name, t))
        at += n
        gap -= n
    return out


def slot_lines(slots: dict, size: int, word: str, prefix: str, inline_arrays: bool) -> list[str]:
    from .vbdata import slot_size
    out = []
    pos = 0
    for off in sorted(slots):
        sl = slots[off]
        if off > pos:
            for name, t in fillers(off - pos, pos, prefix, set()):
                out.append(f"{word} {name} As {t}")
        t = sl.type
        if t.kind == "array" and t.bounds is not None:
            dims = t.bounds_text()
        elif t.kind == "array":
            dims = "()"
        else:
            dims = ""
        w = "Public" if sl.public and word != "" else word
        out.append(f"{w} {sl.name}{dims} As {type_text(t)}".strip())
        n = slot_size(t)
        if inline_arrays and t.kind == "array" and t.bounds is not None:
            count = 1
            for lo, hi in t.bounds:
                count *= hi - lo + 1
            n = count * max(slot_size(t.elem), 1)
        pos = max(pos, off + n)
    if size and size > pos:
        for name, t in fillers(size - pos, pos, prefix, set()):
            out.append(f"{word} {name} As {t}")
    return out


def settle_owners(proj: Project) -> None:
    """A record type found through a form's code may belong to a module's
    type or variable: a module's (public) type can only contain public
    types, so those move to the module."""
    def inner(t):
        for f in t.fields.values():
            x = f.type.elem if f.type.kind == "array" else f.type
            if x is not None and x.kind == "record":
                yield x
    roots = []
    for o in proj.img.objects:
        if o.kind == OBJ_MODULE and o.index in proj.blocks:
            for sl in proj.blocks[o.index].slots.values():
                x = sl.type.elem if sl.type.kind == "array" else sl.type
                if x is not None and x.kind == "record":
                    roots.append((x, o))
    roots += [(t, t.owner) for t in proj.shapes.order if t.owner is not None and t.owner.kind == OBJ_MODULE]
    seen = set()
    while roots:
        t, o = roots.pop()
        if id(t) in seen:
            continue
        seen.add(id(t))
        if t.owner is None or t.owner.kind != OBJ_MODULE:
            t.owner = o
        roots += [(x, t.owner) for x in inner(t)]


def settle_sizes(proj: Project) -> None:
    """A record type known only by its use is as large as its fields
    reach, a fixed array in it taking all its elements."""
    from .vbdata import slot_size

    def extent(t):
        if t.kind == "array" and t.bounds is not None:
            n = 1
            for lo, hi in t.bounds:
                n *= hi - lo + 1
            return n * max(slot_size(t.elem), 1)
        return slot_size(t)
    def align(t):
        # a record is padded to its widest member, up to 4 bytes
        if t.kind == "array":
            return align(t.elem) if t.bounds is not None else 4
        if t.kind == "record":
            return max([align(f.type) for f in t.fields.values()] or [1])
        return min(max(slot_size(t), 1), 4)
    for _ in range(4):
        for t in proj.shapes.order:
            if t.layout_va or not t.fields:
                continue
            end = max(off + extent(f.type) for off, f in t.fields.items())
            a = align(t)
            end = (end + a - 1) // a * a
            if end > t.size:
                t.size = end


def type_lines(proj: Project, o) -> list[str]:
    """The record types this object declares, each after the ones it
    contains."""
    settle_sizes(proj)
    settle_owners(proj)
    out = []
    mine = [t for t in proj.shapes.order if t.owner is o]
    ordered = []

    def visit(t, seen):
        if t in ordered or t in seen:
            return
        seen.add(t)
        for f in t.fields.values():
            inner = f.type.elem if f.type.kind == "array" else f.type
            if inner is not None and inner.kind == "record" and inner in mine:
                visit(inner, seen)
        ordered.append(t)
    for t in mine:
        visit(t, set())
    for t in ordered:
        word = "Type" if o.kind == OBJ_MODULE else "Private Type"
        out.append(f"{word} {t.name}")
        body = ["    " + l for l in slot_lines(t.fields, t.size, "", "Pad", True)]
        out += body or ["    Unknown As Long"]       # a type needs a member
        out.append("End Type")
        out.append("")
    return out


def declarations(proj: Project, o) -> list[str]:
    """Module variables or members, in offset order, with fillers where no
    procedure uses the space (they still take it)."""
    b = proj.block(o)
    if o.kind == OBJ_MODULE:
        lines = slot_lines(dict(b.slots), b.size, "Global", "Unused", False)
        return type_lines(proj, o) + lines
    # A form's or class's Public variables come first, each aligned to its
    # size (VB leaves the gaps), then its private ones in the order they
    # are declared: fillers only stand for unused private variables.
    from .vbdata import slot_size
    slots = {off: sl for off, sl in b.slots.items() if off >= 0x34}
    pub = {off: sl for off, sl in slots.items() if sl.public}
    priv = {off: sl for off, sl in slots.items() if not sl.public}
    lines = []
    pos = 0x34
    for off in sorted(pub):
        sl = pub[off]
        lines += slot_lines({0: sl}, 0, "Dim", "Unused", False)
        pos = max(pos, off + slot_size(sl.type))
    # a procedure's Static block pointer comes after the object's variables
    statics = proj.static_blocks(o)
    size = min([b.size] + list(statics))
    if o.kind == OBJ_FORM:
        # a form's control slots follow its variables: nothing after the
        # last variable it uses is known to be one
        from .vbdata import slot_size as _ss
        size = max([pos] + [off + _ss(sl.type) for off, sl in slots.items() if off not in statics])
    if priv:
        first = min(priv)
        align = 4 if slot_size(priv[first].type) >= 4 else 2
        if first > pos and first == (pos + align - 1) // align * align:
            pos = first                       # the gap is alignment
        lines += slot_lines({k - pos: v for k, v in priv.items() if k not in statics},
                            size - pos if size > pos else 0, "Dim", "Unused", False)
    elif size > pos:
        lines += slot_lines({}, size - pos, "Dim", "Unused", False)
    # fillers are named by their offset in the object
    lines = [rename_filler(l, pos) for l in lines]
    return type_lines(proj, o) + lines


def rename_filler(line: str, base: int) -> str:
    import re
    m = re.match(r"(Dim Unused)([0-9A-F]+)( As .*)", line)
    if not m:
        return line
    return f"{m.group(1)}{int(m.group(2), 16) + base:X}{m.group(3)}"


def declare_owners(proj: Project) -> dict[int, str]:
    """Declare stub -> the object that declares it. A Declare only one
    form or class calls is Private to it (it takes a slot in that object's
    method table, as the original's do); the rest are in undefs, the
    unused ones too."""
    users: dict[int, set] = {}
    for o in proj.img.objects:
        for p in o.procs:
            for i in proj.img.disassemble(p):
                if i.name.startswith("ImpAdCall"):
                    e = proj.pool.entry(o, i.args[0][0])
                    if e.kind == "declare":
                        users.setdefault(e.va, {})[o.index] = o
    out = {}
    for va in proj.pool.declares:
        u = list(users.get(va, {}).values())
        one = u[0] if len(u) == 1 else None
        out[va] = one.name if one is not None and one.kind != OBJ_MODULE else "undefs"
    # an object's descriptors lie together: one only a class calls but that
    # lies among the module's is the module's
    mod = [va for va, o in out.items() if o == "undefs"]
    if mod:
        lo, hi = min(mod), max(mod)
        for va in out:
            if lo <= va <= hi:
                out[va] = "undefs"
    return out


def declare_lines(proj: Project, owner: str = "undefs") -> list[str]:
    """Declares, with the parameters their callers pass: a value pushed
    as is is ByVal, an address ByRef; a String copied to ANSI for the call
    is ByVal As String. In the order of their descriptors."""
    out = []
    owners = declare_owners(proj)
    for va, (lib, fn) in sorted(proj.pool.declares.items()):
        if owners.get(va) != owner:
            continue
        d = proj.declares.get(va) or {"lib": lib, "fn": fn, "name": fn.lstrip("_").split("@")[0]}
        params = []
        for k, kinds in enumerate(d.get("args", [])):
            ref = any(r for t, r in kinds)
            types = sorted({t for t, r in kinds if t and t != "Long?"})
            # a String passed in ANSI is one; otherwise the first seen
            t = "String" if "String" in types else (types[0] if types else "Long")
            if t in ("call",):
                t = "Long"
            params.append(f"{'' if ref else 'ByVal '}p{k + 1} As {'Any' if ref and t == 'record' else t}")
        ret = d.get("returns") or "Long"
        word = "Function" if ret else "Sub"
        pre = "Private " if owner != "undefs" else ""
        out.append(f'{pre}Declare {word} {d["name"]} Lib "{d["lib"]}" Alias "{d["fn"]}" ({", ".join(params)})'
                   + (f" As {ret}" if ret else ""))
    return out


def proc_text(proj: Project, p) -> list[str]:
    d = ProcDecompiler(proj, p)
    try:
        return d.run()
    except Unhandled as e:
        return stub(proj, p, f"not decompiled: {e}")


def stub(proj: Project, p, why: str) -> list[str]:
    """A procedure with the right signature and no body."""
    if (p.obj.index, p.index) in proj.headers:
        head, end = proj.headers[(p.obj.index, p.index)]
        return [head, f"    '! {why}", end]
    sig = proj.model.signatures.get((p.obj.index, p.index))
    name = proj.proc_name(p)
    vis = proj.model.visibility(p.obj).get(p.index)
    pre = f"{vis} " if vis else ""
    if sig:
        ps = ", ".join(f"{'' if q.byref else 'ByVal '}{q.name} As {q.type or 'Variant'}" for q in sig.params)
        kind = sig.kind if sig.kind.startswith("Property") else sig.kind
        word = "Property" if kind.startswith("Property") else kind
        if kind == "Property Let" or kind == "Property Set":
            pass
        ret = f" As {sig.returns}" if sig.returns and kind in ("Function", "Property Get") else ""
        return [f"{pre}{kind} {name}({ps}){ret}", f"    '! {why}", f"End {word}"]
    info = proj.proc_info.get((p.obj.index, p.index), {})
    params = info.get("params", {})
    seen = proj.arg_types.get((p.obj.index, p.index), {})
    ps = ", ".join(f"{'' if d['byref'] else 'ByVal '}Arg{(off - 12) // 4 + 1} As "
                   f"{d['type'] or next((t for t, r in sorted(seen.get(k, ())) if t and t != 'Long?'), 'Variant')}"
                   for k, (off, d) in enumerate(sorted(params.items())))
    if info.get("returns"):
        return [f"{pre}Function {name}({ps}) As {info['returns']}", f"    '! {why}", "End Function"]
    return [f"{pre}Sub {name}({ps})", f"    '! {why}", "End Sub"]


class Draft:
    """The draft sources in memory: per file, the text before its code and
    the code as blocks (declarations, then one block per procedure), so a
    procedure the compiler rejects can be swapped for a stub."""

    def __init__(self, img: VBImage):
        self.img = img
        self.proj = Project(img)
        self.files: dict[str, tuple[list[str], list[tuple[object, list[str]]]]] = {}
        self.vbp: list[str] = []
        self.stubbed: dict[object, str] = {}
        self.last_stub = None

    def build(self) -> None:
        img, proj = self.img, self.proj
        for o in img.objects:
            for p in o.procs:
                proj.proc_info[(o.index, p.index)] = ProcDecompiler(proj, p).analyze()
        for _ in range(2):                    # passes to learn types (they flow
            for o in img.objects:             # between callers and callees)
                for p in o.procs:
                    proc_text(proj, p)
            proj.settle_records()
        # the final pass, before any declarations: it can still add types
        texts = {p.label: proc_text(proj, p) for o in img.objects for p in o.procs}
        T = tables()
        writer = form_writer(img)
        all_libs = []
        for o, fname in files(img):
            # (a module that uses variables without declaring them has no
            # Option Explicit)
            blocks = [("head", [] if o.index in proj.implicit_objects else ["Option Explicit", ""])]
            decl = declare_lines(proj, o.name)
            if decl:
                blocks.append(("declares", decl + [""]))
            blocks.append(("vars", declarations(proj, o) + [""]))
            for p in o.procs:
                blocks.append((p, texts[p.label] + [""]))
            if o.kind == OBJ_FORM:
                fd = FormReader(img.form_data(o), T).read()
                lines, frx = writer.write(fd, o.name + ".frx")
                libs = form_libraries(fd.form, [])
                for l in libs:
                    if l not in all_libs:
                        all_libs.append(l)
                head = ["VERSION 5.00"] + [f'Object = "{l.guid}#{l.version}#0"; "{vbtypes.ocx_file(l)}"' for l in libs]
                attrs = [f'Attribute VB_Name = "{o.name}"', "Attribute VB_GlobalNameSpace = False",
                         "Attribute VB_Creatable = False", "Attribute VB_PredeclaredId = True",
                         "Attribute VB_Exposed = False"]
                pre = head + lines + attrs
            elif o.kind == OBJ_CLASS:
                pre = ["VERSION 1.0 CLASS", "BEGIN", "  MultiUse = -1  'True", "END",
                       f'Attribute VB_Name = "{o.name}"', "Attribute VB_GlobalNameSpace = False",
                       "Attribute VB_Creatable = True", "Attribute VB_PredeclaredId = False",
                       "Attribute VB_Exposed = False"]
            else:
                pre = [f'Attribute VB_Name = "{o.name}"']
            self.files[fname] = (pre, blocks)
        vbp = ["Type=Exe"]
        for o, fname in files(img):
            if o.kind == OBJ_FORM:
                vbp.append(f"Form={fname}")
            elif o.kind == OBJ_MODULE:
                vbp.append(f"Module={o.name}; {fname}")
            else:
                vbp.append(f"Class={o.name}; {fname}")
        vbp += [f"Object={l.guid}#{l.version}#0; {vbtypes.ocx_file(l)}" for l in all_libs]
        vbp += [f"{k}={v}" for k, v in VBP_SETTINGS]
        self.vbp = vbp

    def canonical_names(self) -> dict[str, str]:
        """VB spells an identifier one way throughout a project: the names
        the original's late-bound calls carry show the spelling."""
        if not hasattr(self, "_canon"):
            self._canon = {}
            pool = self.proj.pool
            for o in self.img.objects:
                for p in o.procs:
                    for i in self.img.disassemble(p):
                        for f, a in zip(i.op.fmt, i.args):
                            if f == "%s":
                                e = pool.entry(o, a)
                                if e.kind == "name":
                                    self._canon.setdefault(e.value.lower(), e.value)
        return self._canon

    def recase(self, line: str) -> str:
        import re
        canon = self.canonical_names()
        parts = re.split(r'("(?:[^"]|"")*")', line)
        for k in range(0, len(parts), 2):
            if "'" in parts[k]:
                head, _, tail = parts[k].partition("'")
                parts[k] = re.sub(r"[A-Za-z_]\w*", lambda m: canon.get(m.group(0).lower(), m.group(0)), head) \
                    + "'" + tail
                parts = parts[:k + 1] + ["".join(parts[k + 1:])] if k + 1 < len(parts) else parts
                break
            parts[k] = re.sub(r"[A-Za-z_]\w*", lambda m: canon.get(m.group(0).lower(), m.group(0)), parts[k])
        return "".join(parts)

    def write(self, out: Path) -> None:
        out.mkdir(parents=True, exist_ok=True)
        for fname, (pre, blocks) in self.files.items():
            lines = pre + [self.recase(l) for _, b in blocks for l in b]
            (out / fname).write_text("\r\n".join(lines) + "\r\n", encoding="latin-1", newline="")
        (out / "UnrealEd.vbp").write_text("\r\n".join(self.vbp) + "\r\n", newline="")

    def stub_at(self, fname: str, line: int, why: str, skip: int = 0) -> object | None:
        """Replace the procedure that holds code line `line` (as VB counts:
        from 0, at the first line after the attributes) with a stub; with
        `skip`, the skip-th procedure after it that is not yet a stub (VB's
        count can fall short of the real line)."""
        pre, blocks = self.files[fname]
        line += 1
        n = 0
        start = None
        for k, (key, b) in enumerate(blocks):
            if n < line <= n + len(b):
                start = k
                break
            n += len(b)
        if start is None:
            return None
        cands = [k for k in range(start, len(blocks)) if not isinstance(blocks[k][0], str)
                 and blocks[k][0].label not in self.stubbed]
        if skip >= len(cands):
            return None
        k = cands[skip]
        key = blocks[k][0]
        blocks[k] = (key, stub(self.proj, key, why) + [""])
        self.stubbed[key.label] = why
        return key


def frx(img: VBImage, out: Path) -> None:
    """Write the .frx file of every form into `out`. They hold the
    game's own pictures and control data, so they are made at build time
    from the local original and never committed."""
    T = tables()
    writer = form_writer(img)
    out.mkdir(parents=True, exist_ok=True)
    for o, fname in files(img):
        if o.kind != OBJ_FORM:
            continue
        name = o.name + ".frx"
        _, data = writer.write(FormReader(img.form_data(o), T).read(), name)
        if data.data:
            (out / name).write_bytes(bytes(data.data))


def draft(img: VBImage, out: Path) -> Draft:
    d = Draft(img)
    d.build()
    d.write(out)
    return d


def compile_draft(d: Draft, out: Path, log=print, limit: int = 2000) -> tuple[bool, str]:
    """Build the draft; while VB rejects a procedure, stub it and retry."""
    import re
    from . import vbbuild
    last = None
    skip = 0
    for _ in range(limit):
        ok, msg = vbbuild.make(out / "UnrealEd.vbp")
        if ok:
            return True, msg
        m = re.search(r"File '.*\\([^\\']+)', Line (\d+) : (.*)", msg)
        if not m:
            return False, msg
        where = (m.group(1), int(m.group(2)), m.group(3).strip())
        skip = skip + 1 if where == last else 0
        last = where
        key = d.stub_at(where[0], where[1], where[2], 0)
        if key is None:
            return False, msg
        log(f"stubbed {key.label}: {where[2]} ({where[0]} line {where[1]})")
        d.write(out)
    return False, "too many errors"
