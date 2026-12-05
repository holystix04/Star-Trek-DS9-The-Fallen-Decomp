"""Comparing a rebuilt UnrealEd.exe with the original.

A procedure matches when its p-code, its frame and argument sizes and its
descriptor tables are the same bytes (the padding after the last
instruction aside, which is whatever the compiler's buffer held). Procedures
are paired by object and method index: the order the compiler keeps them in.
"""

from __future__ import annotations

from dataclasses import dataclass

from .vb5 import Procedure, VBImage, disassemble


@dataclass
class ProcResult:
    label: str
    match: bool
    reason: str = ""
    size: int = 0


def junk_offsets(img: VBImage, p: Procedure) -> set[int]:
    """Bytes of a procedure's descriptor (offsets from its start) that hold
    whatever the compiler's buffer did: a dynamic array entry's bytes +4 to
    +8 and the padding after it, to +12 (test builds of one source differ
    there)."""
    from .vbdata import read_entries
    m = img.mem
    out: set[int] = set()
    total = m.u16(p.pdi + 0x0A)
    for base in (p.pdi + 0x18, p.pdi + total if total else None):
        if base is None:
            continue
        try:
            entries = read_entries(m, base + 0x0C, m.u16(base + 6))
        except Exception:
            continue
        pos = base + 0x0C
        for e in entries:
            if e.kind == "Array" and e.dynamic:
                out |= {pos - p.pdi + k for k in (4, 5, 6, 7, 10, 11)}
            pos += len(e.raw)
    return out


def code_bytes(img: VBImage, p: Procedure) -> bytes:
    """The procedure's p-code without the padding after its last
    instruction."""
    insns = disassemble(img.opcodes, p.code)
    end = insns[-1].offset + insns[-1].length if insns else 0
    return p.code[:end]


_iids: dict[int, dict[str, str]] = {}


def project_iids(img) -> dict[str, str]:
    """GUID -> object name for the project's own interfaces, which VB
    generates afresh in every build."""
    key = id(img)
    if key not in _iids:
        from .vbmodel import Model
        _iids[key] = {g: f"{o.name}:{role}" for g, (o, role) in Model(img).project_guids.items()}
    return _iids[key]


def pool_key(pool, obj, index):
    """What a pool entry refers to, comparable across two builds."""
    e = pool.entry(obj, index)
    v = e.value
    if (e.kind == "string" and v == "") or (e.kind == "data" and not any(bytes(v))):
        # an empty literal and the null GUID read alike
        return ("empty",)
    if e.kind == "data":
        g = pool.m.guid(e.va)
        names = project_iids(pool.img)
        if g in names:
            return ("iid", names[g])
    if e.kind == "proc":
        return ("proc", v.obj.name, v.index)
    if e.kind in ("global",) and v:
        return ("global", v[0].name, v[1])
    if e.kind == "instance":
        return ("instance", v.name)
    if e.kind == "data":
        b = bytes(v)
        if int.from_bytes(b[:4], "little") < 0x100:
            # a creation descriptor: a count, then addresses
            return ("desc", b[:4])
        return ("data", b)
    return (e.kind, v)


def normalized(img: VBImage, pool, p: Procedure) -> list:
    out = []
    for i in disassemble(img.opcodes, p.code):
        args = []
        for f, a in zip(i.op.fmt, i.args):
            if f in ("%s", "%c") and i.name in ("PrintFile", "WriteFile", "InputFile", "PrintObject"):
                # an I/O item list: a count, then a byte per item
                va = img.mem.u32(p.obj.constants + 4 * a)
                n = img.mem.u16(va)
                items = img.mem.read(va, 2 + n)
                if i.name == "InputFile":
                    # Input # has no separators: the top bits of its item
                    # codes are whatever the compiler's buffer held
                    items = items[:2] + bytes(c & 0x3F for c in items[2:])
                args.append(("items", items))
            elif f in ("%s", "%c"):
                args.append(pool_key(pool, p.obj, a))
            elif f == "%x":
                args.append((pool_key(pool, p.obj, a[0]), a[1]))
            elif f == "%v":
                args.append((a[0], pool_key(pool, p.obj, a[1])))
            else:
                args.append(a)
        out.append((i.op.table, i.op.code, tuple(args), i.payload))
    return out


def compare_procs(orig: VBImage, new: VBImage, by_value: bool = False) -> list[ProcResult]:
    """by_value: compare constant pool operands by what they refer to
    rather than by index (the pool's order follows the whole object)."""
    from .vbpool import Pool
    pa, pb = Pool(orig), Pool(new)
    out = []
    newobjs = {o.name: o for o in new.objects}
    for o in orig.objects:
        no = newobjs.get(o.name)
        nprocs = {p.index: p for p in no.procs} if no else {}
        for p in o.procs:
            q = nprocs.get(p.index)
            label = p.label
            if q is None:
                out.append(ProcResult(label, False, "missing", p.code_size))
                continue
            a, b = code_bytes(orig, p), code_bytes(new, q)
            if by_value and a != b:
                same = normalized(orig, pa, p) == normalized(new, pb, q)
                if same:
                    a = b
            if a != b:
                k = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b)))
                out.append(ProcResult(label, False, f"p-code differs at +{k:#x} ({len(a)} vs {len(b)} bytes)",
                                      p.code_size))
                continue
            if (p.arg_size, p.frame_size) != (q.arg_size, q.frame_size):
                out.append(ProcResult(label, False, f"frame {p.frame_size}/{q.frame_size}, "
                                                    f"args {p.arg_size}/{q.arg_size}", p.code_size))
                continue
            # +0x10 is the same in all of an object's procedures that
            # handle errors: an object-wide count, compared with the object
            junk = junk_offsets(orig, p) | junk_offsets(new, q)
            da = bytes(0 if k in junk else c for k, c in enumerate(p.descriptor))
            db = bytes(0 if k in junk else c for k, c in enumerate(q.descriptor))
            da, db = da[4:0x10] + da[0x14:], db[4:0x10] + db[0x14:]
            if da != db:
                out.append(ProcResult(label, False, "descriptor tables differ", p.code_size))
                continue
            out.append(ProcResult(label, True, "", p.code_size))
    return out


def byte_match(a: bytes, b: bytes) -> float:
    """The share of the original's bytes that the rebuilt file has at the
    same offset."""
    n = min(len(a), len(b))
    same = sum(1 for i in range(n) if a[i] == b[i])
    return same / max(len(a), 1)
