"""The OLE Automation name hash VB uses for its symbol tables.

LHashValOfNameSys(SYS_WIN32, US English): each character's weight is its
upper-case code, except W and Y, which sort as 0x56 and 0x55; the low word
is the running value modulo 65599. VB lists a procedure's variables that
need releasing in the order of their hash modulo 16 (see tools/vb5/namehash.c
to check against the system's own function).
"""

from __future__ import annotations

WEIGHT = {"W": 0x56, "Y": 0x55}


def name_hash(name: str) -> int:
    h = 0x0DEADBEE
    for c in name.upper():
        h = (h * 37 + WEIGHT.get(c, ord(c))) & 0xFFFFFFFF
    return (h % 65599) & 0xFFFF


def bucket(name: str) -> int:
    return name_hash(name) % 16
