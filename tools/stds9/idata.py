"""An image's import tables, as a COFF object with the original bytes.

Used for images whose import tables the linker cannot rebuild as they were
(an incremental link reserves spare IAT slots and keeps .idata a section of
its own; a normal link packs the tables into .rdata). The object holds the
whole original .idata section in one plain section of that name, so the
linker keeps it where it was. Every RVA in the tables becomes a DIR32NB
relocation, and every IAT slot gets the __imp_ symbol the code refers to it
by. The linker does not see these as imports, so tools/fixheader sets the
import and IAT directory entries afterwards.
"""

from __future__ import annotations

import struct

from . import coff, pe


def build(img: pe.Image, start: int, end: int, slot_names: dict[int, str]) -> coff.Object:
    """Import tables in [start, end) (absolute addresses, the whole .idata
    section); slot_names: IAT slot address -> symbol to define there."""
    base = img.image_base
    sec_hdr = img.section_of(start - base)
    data = bytearray(img.read(start - base, end - start))
    obj = coff.Object()
    sec = coff.Section(".idata", sec_hdr.characteristics | coff.align_flag(min(4096, start & -start)), b"")
    obj.sections.append(sec)
    obj.symbols.append(coff.Symbol(".idata", 0, 1, 0, coff.CLASS_STATIC,
                                   [struct.pack("<IHHIHB", end - start, 0, 0, 0, 0, 0) + bytes(3)]))

    def rva_reloc(site: int) -> None:
        rva = img.u32(site - base)
        if not start <= base + rva < end:
            raise ValueError(f"RVA {rva:#x} at {site:#x} is outside the import tables")
        struct.pack_into("<I", data, site - start, base + rva - start)  # addend from the section start
        sec.relocs.append(coff.Reloc(site - start, 0, coff.REL_I386_DIR32NB))

    imp_rva, _ = img.directories[pe.DIR_IMPORT]
    d = base + imp_rva
    while True:
        ilt, _, _, name, iat = struct.unpack("<IIIII", img.read(d - base, 20))
        if not (ilt or name or iat):
            break
        for field, value in ((0, ilt), (12, name), (16, iat)):
            if value:
                rva_reloc(d + field)
        for table in (ilt, iat):
            k = 0
            while table and (entry := img.u32(table + 4 * k)):
                if not entry & 0x80000000:
                    rva_reloc(base + table + 4 * k)
                k += 1
        d += 20

    sec.data = bytes(data)
    sec.relocs.sort(key=lambda r: r.offset)
    for slot, sym in sorted(slot_names.items()):
        if not start <= slot < end:
            raise ValueError(f"IAT slot {slot:#x} is outside .idata")
        obj.symbols.append(coff.Symbol(sym, slot - start, 1, 0, coff.CLASS_EXTERNAL))
    return obj


def raw(img: pe.Image, start: int, end: int) -> coff.Object:
    """A section of the image as it stands (resources, say): in a frozen
    layout nothing in it moves, so its RVAs need no relocation."""
    sec_hdr = img.section_of(start - img.image_base)
    # The linker crashes on a plain .rsrc from an object; as the first of
    # the resource compiler's two groups it goes into .rsrc untouched.
    name = ".rsrc$01" if sec_hdr.name == ".rsrc" else sec_hdr.name
    obj = coff.Object()
    obj.sections.append(coff.Section(name, sec_hdr.characteristics | coff.align_flag(min(4096, start & -start)),
                                     img.read(start - img.image_base, end - start)))
    obj.symbols.append(coff.Symbol(name, 0, 1, 0, coff.CLASS_STATIC,
                                   [struct.pack("<IHHIHB", end - start, 0, 0, 0, 0, 0) + bytes(3)]))
    return obj
