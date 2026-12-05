"""Turn an image's resource section into a .res file the linker accepts.

The release build (configure.py, `ninja release`) links our own objects the
ordinary way, so the resources can't come along as a raw section at a fixed
address the way the frozen layout carries them. Instead the resource tree is
read back out of the original image into the resource compiler's .res format
and handed to link.exe, which converts it with cvtres like any other.

The .res is made from the local game files at build time and lives only in
build/; it is never committed.
"""

from __future__ import annotations

import struct

from . import pe

# A .res file starts with an empty entry that marks it as a 32-bit one.
_RES_MAGIC = struct.pack("<IIHHHHIHHII", 0, 0x20, 0xFFFF, 0, 0xFFFF, 0, 0, 0, 0, 0, 0)
# MOVEABLE | PURE | DISCARDABLE: what rc.exe gives most resources. The image
# doesn't keep the flags, and Win32 ignores them.
_MEMORY_FLAGS = 0x1030


def _align4(b: bytes) -> bytes:
    return b + b"\0" * (-len(b) % 4)


def _name_or_id(img: pe.Image, base: int, raw: int) -> tuple[bytes, str | int]:
    """An entry's name as a .res header field, and as a key for sorting."""
    if raw & 0x80000000:
        off = base + (raw & 0x7FFFFFFF)
        n = img.u16(off)
        text = img.read(off + 2, 2 * n)
        return text + b"\0\0", text.decode("utf-16-le")
    return struct.pack("<HH", 0xFFFF, raw & 0xFFFF), raw & 0xFFFF


def _entries(img: pe.Image, base: int, table: int) -> list[tuple[int, int]]:
    """(name field, offset field) of each entry of a resource directory table."""
    n_named, n_ids = struct.unpack("<HH", img.read(base + table + 12, 4))
    return [struct.unpack("<II", img.read(base + table + 16 + 8 * i, 8)) for i in range(n_named + n_ids)]


def to_res(img: pe.Image) -> bytes:
    """Every resource of the image as a .res file (b"" if it has none)."""
    base, size = img.directories[pe.DIR_RESOURCE] if len(img.directories) > pe.DIR_RESOURCE else (0, 0)
    if not base or not size:
        return b""
    out = bytearray(_RES_MAGIC)
    for t_name, t_off in _entries(img, base, 0):
        type_field, _ = _name_or_id(img, base, t_name)
        if not t_off & 0x80000000:
            raise ValueError("resource type entry is not a directory")
        for n_name, n_off in _entries(img, base, t_off & 0x7FFFFFFF):
            name_field, _ = _name_or_id(img, base, n_name)
            if not n_off & 0x80000000:
                raise ValueError("resource name entry is not a directory")
            for lang, d_off in _entries(img, base, n_off & 0x7FFFFFFF):
                if d_off & 0x80000000:
                    raise ValueError("resource language entry is a directory")
                data_rva, data_size, _codepage, _ = struct.unpack("<IIII", img.read(base + d_off, 16))
                data = img.read(data_rva, data_size)
                header = _align4(type_field + name_field)
                header += struct.pack("<IHHII", 0, _MEMORY_FLAGS, lang & 0xFFFF, 0, 0)
                out += struct.pack("<II", len(data), 8 + len(header)) + header
                out += _align4(data)
    return bytes(out)
