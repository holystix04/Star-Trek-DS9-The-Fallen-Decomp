"""Frozen-layout placement of the rebuilt UnrealEd.exe.

VB5 lays a project's procedures out in the order its heap hands out memory
while it compiles, which depends on every byte of the original source text,
and it writes fresh GUIDs and uninitialised padding into every build. So a
rebuild from our sources reproduces each procedure but not where it sits.
As for the incrementally linked C++ modules (the frozen
layout), the rebuilt pieces are put into the original's slots instead:

- The frame is the original image, read at build time from the local game
  files; nothing derived from it is committed.
- Each procedure's p-code (up to its last instruction) and its descriptor
  tables come from our build. Its constant pool operands are mapped to the
  original's pool by what each entry refers to, since VB numbers the pool
  per object in an order the layout also decides.
- Each form's design data comes from our build, but for its three GUIDs.
- A piece that does not fit its slot, or that refers to a pool entry the
  original object does not have, keeps the original's bytes; place()
  reports each one.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .vb5 import VBImage
from .vbcompare import code_bytes, junk_offsets, pool_key
from .vbpool import Pool

POOL_FORMATS = ("%s", "%c", "%x", "%v")
FMT_WIDTH = {"%s": 2, "%c": 2, "%x": 4, "%v": 4}


@dataclass
class Placement:
    image: bytearray
    procs: int = 0                      # procedures placed from the rebuild
    forms: int = 0
    kept: list[str] = field(default_factory=list)   # pieces left as the original's, and why


def _operand_positions(insn) -> list[tuple[int, str]]:
    """(byte offset in the procedure, format) of an instruction's pool
    operands."""
    from .vb5 import FMT_WIDTH as WIDTHS
    p = insn.offset + (1 if insn.op.table else 0) + 1
    if insn.op.size == -1:
        p += 2
    out = []
    for f in insn.op.fmt:
        w = WIDTHS.get(f)
        if w is None:
            break
        if f in POOL_FORMATS:
            out.append((p + (2 if f == "%v" else 0), f))
        p += w
    return out


IO_OPS = ("PrintFile", "WriteFile", "InputFile", "PrintObject")


def _key(img: VBImage, pool, obj, insn, idx: int):
    """What a pool operand refers to: an I/O item list by its count and
    item codes (the bytes after them are whatever the buffer held)."""
    if insn.name in IO_OPS:
        va = img.mem.u32(obj.constants + 4 * idx)
        items = img.mem.read(va, 2 + img.mem.u16(va))
        if insn.name == "InputFile":
            # (Input # has no separators: the top bits of its item codes
            # are whatever the compiler's buffer held)
            items = items[:2] + bytes(c & 0x3F for c in items[2:])
        return ("items", items)
    return pool_key(pool, obj, idx)


def place(orig: VBImage, new: VBImage) -> Placement:
    out = Placement(bytearray(orig.mem.file))
    pa, pb = Pool(orig), Pool(new)
    newobjs = {o.name: o for o in new.objects}

    def write(va: int, data: bytes) -> None:
        off = orig.mem.file_offset(va)
        out.image[off:off + len(data)] = data

    for o in orig.objects:
        no = newobjs.get(o.name)
        if no is None:
            out.kept.append(f"{o.name}: not in the rebuild")
            continue
        # the original's pool, by what its entries refer to
        keymap: dict = {}
        for p in o.procs:
            for i in orig.disassemble(p):
                for pos, f in _operand_positions(i):
                    idx = int.from_bytes(p.code[pos:pos + 2], "little")
                    keymap.setdefault(_key(orig, pa, o, i, idx), idx)
        nprocs = {q.index: q for q in no.procs}
        for p in o.procs:
            q = nprocs.get(p.index)
            if q is None:
                out.kept.append(f"{p.label}: not in the rebuild")
                continue
            code = bytearray(code_bytes(new, q))
            if len(code) > p.code_size:
                out.kept.append(f"{p.label}: {len(code)} bytes of p-code for a {p.code_size}-byte slot")
                continue
            missing = None
            for i in new.disassemble(q):
                for pos, f in _operand_positions(i):
                    if pos + 2 > len(code):
                        continue
                    key = _key(new, pb, no, i, int.from_bytes(code[pos:pos + 2], "little"))
                    if key not in keymap:
                        missing = key
                        break
                    code[pos:pos + 2] = keymap[key].to_bytes(2, "little")
                if missing is not None:
                    break
            if missing is not None:
                out.kept.append(f"{p.label}: refers to {missing}, which the original's pool lacks")
                continue
            da, db = p.descriptor, q.descriptor
            if len(da) != len(db):
                out.kept.append(f"{p.label}: descriptor of {len(db)} bytes for {len(da)}")
                continue
            write(p.code_va, bytes(code))
            # the descriptor but its object pointer and the object-wide
            # count at +0x10, which belong to the object's own layout, and
            # the bytes that hold whatever the compiler's buffer did
            db = bytearray(db)
            for k in junk_offsets(new, q) | junk_offsets(orig, p):
                if k < len(db):
                    db[k] = da[k]
            write(p.pdi + 4, bytes(db[4:0x10]))
            write(p.pdi + 0x14, bytes(db[0x14:]))
            out.procs += 1

    gb = {g["object"]: g for g in new.gui_entries}
    for g in orig.gui_entries:
        o = orig.objects[g["object"]] if g["object"] < len(orig.objects) else None
        if o is None:
            continue
        no = newobjs.get(o.name)
        h = gb.get(no.index) if no is not None else None
        if h is None or h["size"] != g["size"]:
            out.kept.append(f"{o.name} design: {h['size'] if h else 'no'} bytes for {g['size']}")
            continue
        data = bytearray(new.mem.read(h["data"], h["size"]))
        data[0x05:0x35] = orig.mem.read(g["data"] + 0x05, 0x30)     # its GUIDs: a build's own
        write(g["data"], bytes(data))
        out.forms += 1
    return out
