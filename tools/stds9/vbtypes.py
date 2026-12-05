"""The type libraries UnrealEd is compiled against, as tlbdump lists them.

VB's own object library (VB5.OLB), the VBA runtime library in MSVBVM50.DLL,
stdole, and the controls. The dump is made once in the VB5 prefix and kept
in the cache (it is Microsoft's data, never committed).
"""

from __future__ import annotations

import subprocess
from dataclasses import dataclass, field
from functools import lru_cache

from . import env

LIBRARIES = ["F:\\msdev\\vb\\VB5.OLB", "C:\\windows\\syswow64\\MSVBVM50.DLL",
             "C:\\windows\\syswow64\\stdole2.tlb",
             "C:\\windows\\syswow64\\THREED32.OCX", "C:\\windows\\syswow64\\MSOUTL32.OCX",
             "C:\\windows\\syswow64\\COMCTL32.OCX", "C:\\windows\\syswow64\\COMDLG32.OCX",
             "C:\\windows\\syswow64\\TABCTL32.OCX", "C:\\windows\\syswow64\\RICHTX32.OCX",
             "C:\\windows\\syswow64\\PICCLP32.OCX"]


@dataclass
class Member:
    kind: str           # "F" function/property, "V" variable/constant
    memid: int
    invkind: int        # 1 method, 2 get, 4 let, 8 set (functions)
    ovft: int           # vtable offset (functions)
    ret: str
    name: str
    params: list[tuple[str, str, int]] = field(default_factory=list)  # name, type, PARAMFLAGS
    value: str | None = None


@dataclass
class TypeInfo:
    lib: "Library"
    index: int
    kind: int           # TYPEKIND
    name: str
    guid: str
    flags: int
    impl: list[tuple[int, str, str]] = field(default_factory=list)  # flags, name, guid
    members: list[Member] = field(default_factory=list)


@dataclass
class Library:
    file: str
    name: str
    guid: str
    version: str
    types: list[TypeInfo] = field(default_factory=list)


@lru_cache(maxsize=1)
def libraries() -> list[Library]:
    cache = env.VB5_ROOT / "typelibs.txt"
    if not cache.is_file():
        exe = env.to_windows(env.VB5_ROOT / "bin" / "tlbdump.exe")
        r = subprocess.run(["wine", exe, *LIBRARIES], env=env.vb5_env(), check=True,
                           stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, errors="replace")
        cache.write_text(r.stdout)
    libs: list[Library] = []
    t = None
    for line in cache.read_text().splitlines():
        f = line.rstrip("\r").split("\t")
        if f[0] == "L":
            libs.append(Library(f[1], f[2], f[3], f[4]))
        elif f[0] == "T":
            t = TypeInfo(libs[-1], int(f[1]), int(f[2]), f[3], f[4], int(f[5], 16))
            libs[-1].types.append(t)
        elif f[0] == "I":
            t.impl.append((int(f[2], 16), f[3], f[4]))
        elif f[0] == "F":
            params = []
            for p in f[11:]:
                n, ty, fl = p.rsplit(":", 2)
                params.append((n, ty, int(fl, 16)))
            t.members.append(Member("F", int(f[1]), int(f[2]), int(f[3]), f[9], f[10], params))
        elif f[0] == "V":
            t.members.append(Member("V", int(f[1]), 0, int(f[3]), f[5], f[6], value=f[7] if len(f) > 7 else None))
    return libs


def by_guid() -> dict[str, TypeInfo]:
    return {t.guid: t for lib in libraries() for t in lib.types}


def coclass(progid: str) -> TypeInfo | None:
    libname, _, cls = progid.partition(".")
    for lib in libraries():
        if lib.name == libname:
            for t in lib.types:
                if t.kind == 5 and t.name == cls:
                    return t
    return None


def ocx_file(lib: Library) -> str:
    return lib.file.rsplit("\\", 1)[-1]
