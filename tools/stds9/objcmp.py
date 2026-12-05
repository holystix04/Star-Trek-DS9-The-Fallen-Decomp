"""Compare a hand-written object with its delinked original, section by
section (Fire's assembly is checked by a byte comparison).

Both objects are reduced to what the linker places: each named section's
bytes, and each relocation as (offset, type, target). A target in one of the
object's own sections is (section, offset), whatever symbol the relocation
names; anything else is the external symbol's name. Trailing padding the
delinker kept from the image (int3 or zeros after the last byte the original
object had) is ignored.
"""

from __future__ import annotations

from . import coff

PAD = (0xCC, 0x00)


def _sections(obj: coff.Object) -> dict[str, tuple[bytes, dict[int, tuple]]]:
    out = {}
    for si, sec in enumerate(obj.sections, 1):
        if sec.name.startswith((".debug", ".drectve")) or sec.characteristics & 0x800:  # LNK_REMOVE
            continue
        relocs = {}
        for r in sec.relocs:
            sym = obj.symbols[r.symbol]
            addend = int.from_bytes(sec.data[r.offset:r.offset + 4], "little", signed=True)
            if sym.section > 0 and not sym.name.startswith("_stds9_"):
                target = (obj.sections[sym.section - 1].name, sym.value + addend)
            else:
                target = (sym.name, addend)
            relocs[r.offset] = (r.type, target)
        name = sec.name
        if name in out:  # several sections of one name: compare them in order
            k = 2
            while f"{name}#{k}" in out:
                k += 1
            name = f"{name}#{k}"
        out[name] = (sec.data, relocs)
    return out


def compare(orig: coff.Object, ours: coff.Object) -> list[str]:
    """Differences, as messages; empty when the objects match."""
    a, b = _sections(orig), _sections(ours)
    errors = []
    for name in sorted(set(a) | set(b)):
        if name not in b:
            if not a[name][1] and not any(x not in PAD for x in a[name][0]):
                continue
            errors.append(f"{name}: missing from ours")
            continue
        if name not in a:
            errors.append(f"{name}: not in the original")
            continue
        (da, ra), (db, rb) = a[name], b[name]
        tail = da[len(db):]
        if len(db) > len(da) or (tail and len(set(tail)) != 1) or (tail and tail[0] not in PAD):
            errors.append(f"{name}: size {len(db):#x}, original {len(da):#x}")
        n = min(len(da), len(db))
        masked = set()
        for off in set(ra) | set(rb):
            masked.update(range(off, off + 4))
            if ra.get(off) != rb.get(off):
                errors.append(f"{name}+{off:#x}: relocation {rb.get(off)}, original {ra.get(off)}")
        diffs = [i for i in range(n) if da[i] != db[i] and i not in masked]
        if diffs:
            shown = ", ".join(f"{i:#x}" for i in diffs[:8])
            errors.append(f"{name}: {len(diffs)} byte(s) differ, first at {shown}")
    return errors
