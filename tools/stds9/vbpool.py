"""What a VB5 object's constant pool entries are.

P-code names everything outside the procedure through the pool of the
procedure's object: string literals, the addresses of other modules'
variables, procedures, `Declare`d functions, runtime functions, the
interfaces vtable calls go through, and the classes `New` creates.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass
from functools import cached_property

from . import env, pe
from .vb5 import VBImage, VBObject

# The runtime functions UnrealEd imports, as VB source names them. The
# runtime exports them as rtc*; the VBA type library maps the names.
RUNTIME_NAMES = {
    "rtcSin": "Sin", "rtcCos": "Cos", "rtcAtn": "Atn", "rtcAnsiValueBstr": "Asc",
    "rtcCommandBstr": "Command$", "rtcIsMissing": "IsMissing", "rtcMsgBox": "MsgBox",
    "rtcSendKeys": "SendKeys", "rtcTrimVar": "Trim", "rtcMidCharBstr": "Mid$",
    "rtcMidCharVar": "Mid", "rtcSpaceVar": "Space", "rtcUpperCaseBstr": "UCase$",
    "rtcUpperCaseVar": "UCase", "rtcVarBstrFromAnsi": "Chr", "rtcChangeDir": "ChDir",
    "rtcChangeDrive": "ChDrive", "rtcBeep": "Beep", "rtcFreeFile": "FreeFile",
    "rtcEndOfFile": "EOF", "rtcImmediateIf": "IIf", "rtcVarStrFromVar": "Str",
    "rtcSqr": "Sqr", "rtcLeftCharBstr": "Left$", "rtcLeftCharVar": "Left",
    "rtcRightCharVar": "Right", "rtcR8ValFromBstr": "Val",
}


@dataclass
class PoolEntry:
    kind: str       # string, global, object, iid, runtime, declare, proc, data, unknown
    va: int
    value: object = None

    def __repr__(self) -> str:
        return f"<{self.kind} {self.value!r}>"


class Pool:
    def __init__(self, img: VBImage):
        self.img = img
        self.m = img.mem

    @cached_property
    def iat(self) -> dict[int, str]:
        """IAT slot VA -> import name (MSVBVM50 imports by ordinal)."""
        rt = pe.load(env.VB5_ROOT / "system" / "MSVBVM50.DLL")
        _, ex = rt.exports()
        byord = {e.ordinal: e.name for e in ex}
        img = pe.load(self.img.path)
        out = {}
        for imp in img.imports():
            out[img.image_base + imp.iat_rva] = imp.name or byord.get(imp.ordinal, f"#{imp.ordinal}")
        return out

    @cached_property
    def data_owners(self) -> list[tuple[int, VBObject]]:
        """(start of the object's data, object). An object's project data
        block is followed by its data: a module's variables, or the
        variable that holds a form's predeclared instance."""
        out = []
        for o in self.img.objects:
            out.append((self.m.u32(o.info + 0x1C) + 8, o))
        return sorted(out, key=lambda x: x[0])

    @cached_property
    def infos(self) -> dict[int, VBObject]:
        return {o.info: o for o in self.img.objects}

    @cached_property
    def stubs(self) -> dict[int, object]:
        return {p.stub: p for p in self.img.procedures()}

    @cached_property
    def declares(self) -> dict[int, tuple[str, str]]:
        """Declare stub VA -> (library, function), from the external table."""
        m = self.m
        out = {}
        tbl = m.u32(self.img.project + 0x234)
        n = m.u32(self.img.project + 0x238)
        for k in range(n):
            e = tbl + 8 * k
            kind, ptr = m.u32(e), m.u32(e + 4)
            if kind != 7:
                continue
            lib, fn = m.cstr(m.u32(ptr)), m.cstr(m.u32(ptr + 4))
            # The descriptor's stub follows it: mov eax, [cache]; ...;
            # push <descriptor>; call DllFunctionCall.
            out[ptr + 0x10] = (lib, fn)
        return out

    @cached_property
    def global_objects(self) -> dict[int, str]:
        """.data slot -> IID of the VB global objects the external table
        lists (kind 6): VB's own `Global` object, whose members App,
        Screen, Forms ... are."""
        m = self.m
        data, dsize = m.section(".data")
        out = {}
        tbl = m.u32(self.img.project + 0x234)
        n = m.u32(self.img.project + 0x238)
        for k in range(n):
            e = tbl + 8 * k
            if m.u32(e) != 6:
                continue
            ptr = m.u32(e + 4)
            guid = None
            slot = None
            for w in range(0, 0x20, 4):
                v = m.u32(ptr + w)
                if data <= v < data + dsize:
                    slot = v
                elif m.ok(v) and guid is None and w == 0:
                    guid = m.guid(v)
            if slot:
                out[slot] = guid
        return out

    def entry(self, obj: VBObject, index: int) -> PoolEntry:
        m = self.m
        va = m.u32(obj.constants + 4 * index)
        if not m.ok(va):
            return PoolEntry("unknown", va)
        if va in self.infos:
            return PoolEntry("object", va, self.infos[va].name)
        if va in self.stubs:
            return PoolEntry("proc", va, self.stubs[va])
        text, tsize = m.section(".text")
        data, dsize = m.section(".data")
        if va in self.global_objects:
            return PoolEntry("vbglobal", va, self.global_objects[va])
        if data <= va < data + dsize:
            owner = None
            for start, o in self.data_owners:
                if start <= va:
                    owner = (o, va - start)
            if owner and owner[0].kind != "module" and owner[1] == 0:
                return PoolEntry("instance", va, owner[0])
            return PoolEntry("global", va, owner)
        # an import thunk: jmp [iat]
        if m.read(va, 2) == b"\xFF\x25" and m.u32(va + 2) in self.iat:
            return PoolEntry("runtime", va, self.iat[m.u32(va + 2)])
        if va in self.declares:
            return PoolEntry("declare", va, self.declares[va])
        # a BSTR literal: length prefix, UTF-16 text, NUL
        n = m.u32(va - 4)
        if 0 <= n < 0x4000 and n % 2 == 0 and m.u16(va + n) == 0:
            s = m.read(va, n).decode("utf-16le", "replace")
            if all(0x20 <= ord(c) < 0x7F or c in "\r\n\t" for c in s):
                return PoolEntry("string", va, s)
        # a member name for a late-bound call: UTF-16, NUL-terminated
        w = m.wstr(va, 256)
        if w and all(c.isascii() and (c.isalnum() or c == "_") for c in w):
            return PoolEntry("name", va, w)
        return PoolEntry("data", va, m.read(va, 16))
