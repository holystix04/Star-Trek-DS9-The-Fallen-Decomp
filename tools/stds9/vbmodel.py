"""The program a VB5 p-code image holds, as a decompiler needs to see it.

Built from the structures (vb5.py), the constant pools (vbpool.py) and the
type libraries the project uses (vbtypes.py): what each object is, the
signatures of its public members, which interface an IID in the pool names
and which member a vtable offset on it is.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from functools import cached_property

from . import vbtypes
from .vb5 import OBJ_CLASS, OBJ_FORM, OBJ_MODULE, Procedure, VBImage, VBObject
from .vbpool import Pool

# FuncTypDesc type codes (bits 0-4), with 0x20 ByRef, 0x40 array, 0x80
# Optional. The names are VB's.
ARG_TYPES = {0x00: None, 0x01: None, 0x03: "Boolean", 0x05: "Byte", 0x06: "Integer",
             0x08: "Long", 0x0A: "Single", 0x0B: "Double", 0x0C: "Date", 0x0D: "Currency",
             0x0F: "Variant", 0x10: "String", 0x13: "Class", 0x1B: "Object", 0x1E: "this"}

# Where a form's vtable holds what (VB5): the designer interface (_Form's
# members by their own vtable offsets), then one getter per control, then
# the form's own members.
FORM_CONTROL_GETTERS = 0x2F8
FORM_OWN_MEMBERS = 0x1C + 4 * 439


@dataclass
class Param:
    name: str
    type: str | None
    byref: bool
    optional: bool = False
    array: bool = False


@dataclass
class Signature:
    name: str
    kind: str               # "Sub", "Function", "Property Get", "Property Let", "Property Set"
    params: list[Param]
    returns: str | None
    vtable: int | None = None


@dataclass
class Member:
    """What a vtable offset on an interface is."""
    name: str
    invkind: int            # 1 method, 2 get, 4 let, 8 set
    params: list[tuple[str, str, int]]   # (name, type, PARAMFLAGS) as tlbdump gives them
    ret: str
    owner: str              # the interface or object


# OLE Automation's picture and font interfaces, as VB source names them
STDOLE_NAMES = {"{7BF80981-BF32-101A-8BBB-00AA00300CAB}": "Picture",
                "{BEF6E003-A874-101A-8BBB-00AA00300CAB}": "Font"}


class Model:
    def __init__(self, img: VBImage):
        self.img = img
        self.m = img.mem
        self.pool = Pool(img)
        self._controls: dict[int, dict[int, str]] = {}

    # --- signatures of the project's own members ---------------------

    def _type_list(self, f: int, n: int) -> list[tuple[int, int]]:
        """The type list after a FuncTypDesc header: (code, descriptor)."""
        out = []
        pos = f + 0x20
        for _ in range(n):
            code = self.m.u8(pos)
            pos += 1
            desc = 0
            if code & 0x1F in (0x13, 0x14, 0x1C, 0x1D, 0x11):
                # a descriptor follows, 4-byte aligned
                pos = (pos + 3) & ~3
                desc = self.m.u32(pos)
                pos += 4
            out.append((code, desc))
        return out

    def type_name(self, code: int, desc: int) -> str | None:
        base = code & 0x1F
        if base == 0x13 and desc in self.pool.infos:
            return self.pool.infos[desc].name
        if base in (0x1C, 0x1D) and desc and self.m.ok(desc):
            # an interface reference: library, IID, ...
            iid = self.m.guid(self.m.u32(desc + 4))
            if iid in STDOLE_NAMES:
                return STDOLE_NAMES[iid]
            for lib in vbtypes.libraries():
                for t in lib.types:
                    if t.guid == iid:
                        return t.name.lstrip("_")
            return "Object"
        return ARG_TYPES.get(base, f"?{code:#x}")

    @cached_property
    def signatures(self) -> dict[tuple[int, int], Signature]:
        """(object index, method index) -> signature, for every member a
        form or class describes in its private object descriptor."""
        out = {}
        for o in self.img.objects:
            priv = self.m.u32(o.info + 0x0C)
            if priv in (0, 0xFFFFFFFF):
                continue
            ftd = self.m.u32(priv + 0x18)
            for i, name in enumerate(o.method_names):
                f = self.m.u32(ftd + 4 * i)
                if not f or name is None:
                    continue
                b0, b1 = self.m.u8(f), self.m.u8(f + 1)
                entries = b0 >> 2
                kind = {0: None, 1: "Property Get", 2: "Property Let", 3: "Property Set"}[b0 & 3]
                has_ret = bool(b1 & 1)
                n = entries - (1 if has_ret else 0)     # the return value is the last entry
                vt = self.m.u16(f + 2) & ~1
                pn = self.m.u32(f + 0x10)
                names = [self.m.cstr(self.m.u32(pn + 4 * k)) for k in range(n)] if pn and n else []
                types = self._type_list(f, entries + 1)       # this, then the entries
                params = []
                for k in range(n):
                    code, desc = types[k + 1]
                    params.append(Param(names[k] if k < len(names) and names[k] else f"p{k}",
                                        self.type_name(code, desc), bool(code & 0x20), bool(code & 0x80),
                                        bool(code & 0x40)))
                ret = None
                if has_ret:
                    code, desc = types[entries]
                    ret = self.type_name(code, desc)
                if kind is None:
                    kind = "Function" if has_ret else "Sub"
                out[(o.index, i)] = Signature(name, kind, params, ret, vt)
        return out

    # --- interfaces -------------------------------------------------

    @cached_property
    def project_iids(self) -> dict[str, VBObject]:
        """The GUIDs of the project's own objects and interfaces (VB makes
        them afresh in every build): an object's CLSID, its GUI, default
        and events interfaces, and a form's own interface."""
        return {g: o for g, (o, role) in self.project_guids.items()}

    @cached_property
    def project_guids(self) -> dict[str, tuple[VBObject, str]]:
        m = self.m
        out = {}
        for o in self.img.objects:
            if o.kind == OBJ_MODULE:
                continue
            opt = o.info + 0x38
            out[m.guid(m.u32(opt + 4))] = (o, "clsid")
            for cnt, tbl, role in ((0x00, 0x0C, "gui"), (0x10, 0x1C, "default"), (0x18, 0x14, "events")):
                n = m.u32(opt + cnt)
                t = m.u32(opt + tbl)
                for k in range(min(n, 8)):
                    p = m.u32(t + 4 * k)
                    if m.ok(p):
                        out.setdefault(m.guid(p), (o, f"{role}{k}"))
            data = self.img.form_data(o)
            if data is not None:
                for off, role in ((0x05, "form"), (0x15, "form-interface"), (0x25, "form-events")):
                    g = data[off:off + 16]
                    a, b, c = struct.unpack_from("<IHH", g)
                    out.setdefault("{%08X-%04X-%04X-%s-%s}" % (a, b, c, g[8:10].hex().upper(), g[10:].hex().upper()),
                                   (o, role))
        return out

    def iid_of(self, obj: VBObject, index: int) -> str | None:
        e = self.pool.entry(obj, index)
        if e.kind == "data":
            return self.m.guid(e.va)
        return None

    @cached_property
    def iid_names(self) -> dict[str, str]:
        """IID -> the type name VB source uses for it (_TextBox -> TextBox)."""
        out = {}
        for lib in vbtypes.libraries():
            for t in lib.types:
                if t.kind in (3, 4):
                    out.setdefault(t.guid, t.name.lstrip("_"))
        return out

    @cached_property
    def typelib_members(self) -> dict[str, dict[tuple[int, int], Member]]:
        """IID -> {(vtable offset, invkind): member} for the type
        libraries' interfaces, with the members they inherit."""
        out = {}
        by_name = {}
        for lib in vbtypes.libraries():
            for t in lib.types:
                by_name.setdefault(t.name, t)
        for lib in vbtypes.libraries():
            for t in lib.types:
                if t.kind not in (3, 4):      # TKIND_INTERFACE, TKIND_DISPATCH
                    continue
                mem = {}
                for m in t.members:
                    if m.kind == "F":
                        mem[(m.ovft, m.invkind)] = Member(m.name, m.invkind, m.params, m.ret, t.name)
                out[t.guid] = mem
        return out

    def project_member(self, obj: VBObject, offset: int, getter_hint: bool = False):
        """What vtable offset `offset` is on a project form or class:
        ("control", name), ("member", Signature, method index), or
        ("designer", Member) for a form's inherited _Form slot."""
        if obj.kind == OBJ_FORM and FORM_CONTROL_GETTERS <= offset < FORM_OWN_MEMBERS:
            idx = (offset - FORM_CONTROL_GETTERS) // 4
            return ("control", self.controls(obj).get(idx, f"control{idx}"))
        for (oi, mi), sig in self.signatures.items():
            if oi == obj.index and sig.vtable == offset:
                return ("member", sig, mi)
        proc = self.vtable_procs(obj).get(offset)
        if proc is not None:
            return ("proc", proc)
        for v in self.public_vars(obj):
            if v[1] <= offset < v[1] + v[2]:
                return ("variable", v, (offset - v[1]) // 4)
        if obj.kind == OBJ_FORM:
            iid = self.form_designer_iid(obj)
            for (ovft, inv), mem in self.typelib_members.get(iid, {}).items():
                if ovft == offset:
                    return ("designer", mem)
        return None

    def vtable_procs(self, obj: VBObject) -> dict[int, Procedure]:
        """vtable offset -> procedure, from the method link table (private
        methods have no FuncTypDesc to say where they are)."""
        m = self.m
        opt = obj.info + 0x38
        nlinks = m.u16(opt + 0x28)
        inherited = m.u16(opt + 0x2A)
        links = m.u32(opt + 0x30)
        by_stub = {p.stub: p for p in obj.procs}
        out = {}
        for k in range(nlinks):
            p = by_stub.get(m.u32(links + 4 * k))
            if p is not None:
                out[0x1C + 4 * (inherited + k)] = p
        return out

    def visibility(self, obj: VBObject) -> dict[int, str]:
        """method index -> "Public" or "Private". The vtable holds the
        public procedures in declaration order, then the others (Private,
        event handlers, Class_Initialize) in declaration order; the method
        index is the declaration order, so the private group starts where it
        drops. Without a drop either split gives the same vtable; the split
        is put before the first event handler."""
        if obj.kind == OBJ_MODULE:
            return {}
        procs = self.vtable_procs(obj)
        order = [procs[o].index for o in sorted(procs)]
        boundary = len(order)
        for k in range(1, len(order)):
            if order[k] < order[k - 1]:
                boundary = k
                break
        else:
            for k, i in enumerate(order):
                name = obj.method_names[i] if i < len(obj.method_names) else None
                if name is None or "_" in name:
                    boundary = k
                    break
        out = {}
        for k, i in enumerate(order):
            out[i] = "Public" if k < boundary else "Private"
        return out

    def form_designer_iid(self, obj: VBObject) -> str:
        """_Form's or _MDIForm's IID, by the form's GUI table type."""
        for g in self.img.gui_entries:
            if g["object"] == obj.index:
                mdi = (g["type"] & 0xF) == 0 and obj.index == 0 and "MDIForm" in self.form_class(obj)
        name = "_MDIForm" if self.form_class(obj) == "MDIForm" else "_Form"
        for lib in vbtypes.libraries():
            for t in lib.types:
                if t.name == name and lib.name == "VB":
                    return t.guid
        return ""

    def form_class(self, obj: VBObject) -> str:
        from .vbform import FormReader
        data = self.img.form_data(obj)
        if data is None:
            return ""
        ctype = data[0x5D + 4 + 1 + 2 + len(obj.name) + 1]
        return "MDIForm" if ctype == 20 else "Form"

    @cached_property
    def control_types(self) -> dict[str, dict[str, str]]:
        """form name -> {control name: its class}: a ProgID for a hosted
        control ("Threed.SSPanel"), "VB.<type>" for VB's own."""
        from . import env
        from .vbform import FormReader, property_tables
        T = property_tables(str(env.VB5_ROOT / "system" / "MSVBVM50.DLL"))
        out = {}
        for o in self.img.objects:
            data = self.img.form_data(o)
            if data is None:
                continue
            types = {}

            def walk(c):
                types[c.name] = c.progid or f"VB.{c.type_name}"
                for ch in c.children:
                    walk(ch)
            walk(FormReader(data, T).read().form)
            out[o.name] = types
        return out

    def dispatch_members(self, progid: str) -> dict[int, list]:
        """memid -> members, of a hosted control's default interface."""
        lib_name, _, cls = progid.partition(".")
        out: dict[int, list] = {}
        for lib in vbtypes.libraries():
            if lib.name != lib_name:
                continue
            byname = {t.name: t for t in lib.types}
            co = byname.get(cls)
            if co is None:
                continue
            for flags, iname, guid in co.impl:
                if flags & 1 and not flags & 2:          # default, not source
                    t = byname.get(iname)
                    if t is None:
                        continue
                    for m in t.members:
                        if m.kind in ("F", "V"):       # a dispinterface's properties are variables
                            out.setdefault(m.memid, []).append(m)
        return out

    def controls(self, obj: VBObject) -> dict[int, str]:
        """A form's controls by index: the cId of each record of its
        design (ControlInfo lists only those with event handlers)."""
        cached = self._controls.get(obj.index)
        if cached is not None:
            return cached
        from . import env
        from .vbform import FormReader, property_tables
        out = {}
        data = self.img.form_data(obj)
        if data is not None:
            T = property_tables(str(env.VB5_ROOT / "system" / "MSVBVM50.DLL"))

            def walk(c):
                if c.cid not in out and c is not form.form:
                    out[c.cid] = c.name
                for ch in c.children:
                    walk(ch)
            form = FormReader(data, T).read()
            walk(form.form)
        self._controls[obj.index] = out
        return out

    def public_vars(self, obj: VBObject) -> list[tuple[str, int, int, int, str]]:
        """A class's or form's Public variables: (name, first accessor's
        vtable offset, accessor slots in bytes, instance offset, type)."""
        priv = self.m.u32(obj.info + 0x0C)
        if priv in (0, 0xFFFFFFFF):
            return []
        n = self.m.u16(priv + 0x10)
        tbl = self.m.u32(priv + 0x20)
        out = []
        for k in range(n):
            d = self.m.u32(tbl + 4 * k)
            if not d:
                continue
            name = self.m.cstr(self.m.u32(d))
            vt = self.m.u16(d + 0x12)
            off = self.m.u32(d + 0x14)
            code = self.m.u32(d + 0x18)
            desc = self.m.u32(d + 0x1C)
            t = self.type_name(code & 0xFF, desc)
            slots = 12 if t in ("Variant", "Object") or (code & 0x1F) in (0x13, 0x1B) else 8
            out.append((name, vt, slots, off, t))
        return out
