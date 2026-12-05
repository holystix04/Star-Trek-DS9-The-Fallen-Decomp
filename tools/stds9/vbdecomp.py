"""Decompiling VB5 p-code procedures to Visual Basic source.

The p-code VB5 emits is a direct translation of the source: an evaluation
stack, the x87 stack for floating point, and Pr, the "current object"
register member accesses go through. Simulating those over each straight
run of instructions rebuilds the expressions; the branches VB generates for
If, loops, For and Select Case are regular enough to put the structure back.

The output is meant to compile back to the same p-code. Where something is
not understood, the procedure gets a visible `'!` comment and a body that
still compiles, so the rest of the project can be built and measured.
"""

from __future__ import annotations

import dataclasses
import re
import struct
from dataclasses import dataclass, field

from .vb5 import OBJ_CLASS, OBJ_FORM, OBJ_MODULE, Insn, Procedure, VBImage, VBObject
from .vbdata import SCALAR_SIZE as SCALAR_SIZES, Block, Shapes, Slot, VType, public_bytes, scalar, slot_size
from .vbmodel import Model, Param, Signature
from .vbnames import bucket

# Frame layout: locals start below this offset ([ebp-0x84] and up belong to
# the engine); arguments start at [ebp+0x0C] ([ebp+8] is Me or the module).
LOCALS_TOP = -0x84
ARGS_START = 0x0C

# --- types ---------------------------------------------------------------

# Opcode type suffixes and the VB type of the value they move.
SUFFIX_TYPES = {"I2": "Integer", "I4": "Long", "R4": "Single", "R8": "Double", "Str": "String",
                "Var": "Variant", "Ad": "Object", "UI1": "Byte", "Cy": "Currency", "Bool": "Boolean",
                "FPR4": "Single", "FPR8": "Double", "Date": "Date", "Pr": "Object"}

# Operator precedence, high binds tighter.
PREC = {"^": 14, "neg": 13, "*": 12, "/": 12, "\\": 11, "Mod": 10, "+": 9, "-": 9, "&": 8,
        "=": 7, "<>": 7, "<": 7, ">": 7, "<=": 7, ">=": 7, "Like": 7, "Is": 7,
        "Not": 6, "And": 5, "Or": 4, "Xor": 3, "Eqv": 2, "Imp": 1}
ATOM = 100


@dataclass
class E:
    """An expression: its source text, precedence and VB type. `ref` marks
    the address of a variable (what ByRef passes), `temp` a frame temp."""
    text: str
    type: str | None = None
    prec: int = ATOM
    ref: bool = False
    obj: str | None = None       # the class of an object expression, when known
    slots: int = 1               # evaluation stack slots the value takes
    base: tuple | None = None    # (object, offset): Pr holds the address of a module's data
    var: "Var | None" = None     # the variable this expression reads, when it is one
    vt: "VType | None" = None    # its declared shape, for records and arrays
    implicit: bool = False       # Me, left out of the source
    case: str | None = None      # a Select Case test: the Case clause it is
    toff: int | None = None      # read from this frame temp
    parent: tuple | None = None  # a record field: (the record's text, its type, the offset)

    def __str__(self) -> str:
        return self.text


def paren(e: E, prec: int, right: bool = False) -> str:
    if e.prec < prec or (right and e.prec == prec):
        return f"({e.text})"
    return e.text


def binop(a: E, op: str, b: E, typ: str | None) -> E:
    p = PREC[op]
    return E(f"{paren(a, p)} {op} {paren(b, p, right=True)}", typ, p)


def vb_literal_string(s: str) -> str:
    parts = []
    buf = ""
    for ch in s:
        if ch in "\r\n\t" or ord(ch) < 0x20:
            if buf:
                parts.append('"' + buf.replace('"', '""') + '"')
                buf = ""
            parts.append(f"Chr({ord(ch)})")
        else:
            buf += ch
    if buf or not parts:
        parts.append('"' + buf.replace('"', '""') + '"')
    return " & ".join(parts)


def vb_number(v: float) -> str:
    if float(v).is_integer() and abs(v) < 1e15:
        return f"{int(v)}#"
    s = repr(float(v))
    return s


# --- variables -----------------------------------------------------------

@dataclass
class Var:
    name: str
    type: str | None = None
    kind: str = "local"         # local, param, temp, global, member
    offset: int = 0
    byref: bool = False
    array: bool = False
    used: bool = False
    vt: object = None
    optional: bool = False


ARGTYPE_CLASSES = set()


class SlotVar:
    """A data slot seen as a variable: its type is a type name."""

    def __init__(self, slot: Slot):
        self.slot = slot
        self.kind = "global"
        self.byref = False

    @property
    def name(self) -> str:
        return self.slot.name

    @property
    def type(self) -> str | None:
        t = self.slot.type
        return t.name if t.kind == "scalar" else ("record" if t.kind == "record" else "array")

    @type.setter
    def type(self, value: str | None) -> None:
        if self.slot.type.kind == "scalar" and value not in (None, "record", "array"):
            self.slot.type = VType("scalar", value, slot_size(scalar(value)) if value in
                                   ("Integer", "Long", "Single", "Double", "String", "Object", "Variant",
                                    "Boolean", "Byte", "Currency", "Date") else 4)


class Frame:
    """The variables of one procedure's frame, by offset."""

    def __init__(self):
        self.vars: dict[int, Var] = {}
        self.names: dict[int, str] = {}     # locals named to order the cleanup table

    def get(self, off: int, kind: str = "local", typ: str | None = None) -> Var:
        v = self.vars.get(off)
        if v is None:
            if off >= ARGS_START:
                name = f"Arg{(off - ARGS_START) // 4 + 1}"
                kind = "param"
            else:
                name = self.names.get(off, f"Local{-off:X}")
            v = self.vars[off] = Var(name, typ, kind, off)
        if typ and not v.type:
            v.type = typ
        v.used = True
        return v


# --- statements ----------------------------------------------------------

@dataclass
class St:
    """A statement: `kind` is one of assign, set, call, raw, branch, cbranch,
    label, exit, for, next, onerror, resume, select-subject."""
    kind: str
    text: str = ""
    cond: E | None = None
    target: int | None = None     # branch target (offset)
    at: int = 0                   # offset of the first instruction
    end: int = 0                  # offset after the last instruction
    extra: object = None


NO_EFFECT = {"LargeBos", "Bos", "FFree1Ad", "FFree1Str", "FFree1Var", "FFreeAd", "FFreeStr", "FFreeVar",
             "GetLastError", "ZeroRetVal", "ZeroRetValVar"}


def nest_at(vt: VType, off: int, want: VType) -> list[str] | None:
    """Make the record type `want` the field of `vt` at `off`; the field
    names leading to it, or None where it cannot be."""
    if vt is None or vt.kind != "record" or off + want.size > vt.size:
        return None
    f = vt.fields.get(off)
    if f is not None and f.type is want:
        return [f.name]
    if f is not None and f.type.kind == "record":
        sub = nest_first(f.type, want)
        return None if sub is None else [f.name] + sub
    name = f.name if f is not None else f"F{off:X}"
    for o in [o for o in vt.fields if off <= o < off + want.size]:
        old = vt.fields.pop(o)
        if o - off not in want.fields and old.type.kind == "scalar" and old.type.name != WEAK:
            want.fields[o - off] = Slot(o - off, old.name if o != off else f"F{o - off:X}", old.type)
    vt.fields[off] = Slot(off, name, want)
    return [name]


def nest_first(vt: VType, want: VType) -> list[str] | None:
    """Make the record type `want` the first field of `vt` (or of the
    record at its start), taking over the scalars it covers; the field
    names leading to it, or None where it cannot be."""
    path = []
    for _ in range(4):
        if vt is want:
            return path
        if vt is None or vt.kind != "record" or want.size > vt.size:
            return None
        f = vt.fields.get(0)
        if f is None or f.type.kind != "record":
            for o in [o for o in vt.fields if o < want.size]:
                old = vt.fields.pop(o)
                if o not in want.fields and old.type.kind == "scalar" and old.type.name != WEAK:
                    want.fields[o] = Slot(o, old.name, old.type)
            f = vt.fields[0] = Slot(0, "F0", want)
        path.append(f.name)
        vt = f.type
    return None


# The properties and methods VB's extender adds to every hosted control,
# by DISPID (from test compiles; Align from its use on MDI panels)
EXTENDER = {0x80010000: "Name", 0x80010001: "Index", 0x80010003: "Left", 0x80010004: "Top",
            0x80010005: "Width", 0x80010006: "Height", 0x80010007: "Visible", 0x80010008: "Parent",
            0x80010009: "DragMode", 0x8001000A: "DragIcon", 0x8001000B: "Tag", 0x8001000D: "Enabled",
            0x8001000F: "TabIndex", 0x8001001C: "Object", 0x8001003B: "Align", 0x80010046: "WhatsThisHelpID",
            0x80010047: "Container", 0x8001004A: "ToolTipText", 0x80011000: "SetFocus"}


# The type characters a variable used without a Dim can carry
IMPLICIT_SUFFIX = {"Variant": "", "Integer": "%", "Long": "&", "Single": "!", "Double": "#", "String": "$",
                   "Currency": "@"}


class _NotSelect(Exception):
    def __init__(self, slots):
        super().__init__("not Select Case subjects")
        self.slots = slots


class Unhandled(Exception):
    pass


WEAK = "Long?"      # 4 bytes moved: a Long, a String or an object; usage decides


def strong(t: str | None) -> str | None:
    return None if t == WEAK else t


def hint(e: "E", typ: str | None) -> None:
    """`e` is used as a `typ`: if it reads a variable whose type is not
    known better, it is one."""
    v = getattr(e, "var", None)
    if v is None or typ is None or typ == WEAK:
        return
    if v.type in (None, WEAK) or (v.type in ("Object", "Variant") and typ not in ("Object", "Variant", "Long",
                                                                             "Integer", "String", "Single",
                                                                             "Double", "Boolean", "Byte")):
        if not (v.type == "Variant" and typ != "Variant" and v.kind != "global"):
            v.type = typ


BASIC_TYPES = {"Object", "Variant", "Long", "Integer", "String", "Single", "Double", "Boolean", "Byte",
               "Currency", "Date", WEAK, "record", "call"}


def exact(e: "E", typ: str | None) -> None:
    """`e` is passed to a ByRef parameter of type `typ`: VB accepts only a
    variable of exactly that type there, so a plain variable is one."""
    v = getattr(e, "var", None)
    if v is None or typ in (None, WEAK) or e.text != v.name or getattr(v, "vt", None) is not None:
        return
    if isinstance(v, SlotVar) and v.slot.type.kind != "scalar":
        return
    if v.kind == "local" or v.type in (None, WEAK, "Variant") or (v.type == "Object" and typ not in BASIC_TYPES):
        v.type = typ


def type_of_suffix(name: str) -> str | None:
    for suf in sorted(SUFFIX_TYPES, key=len, reverse=True):
        if name.endswith(suf):
            return SUFFIX_TYPES[suf]
    return None


# tlbdump's type strings: VARTYPE numbers, "N*" pointers, "@Name" references.
VT_NAMES = {2: "Integer", 3: "Long", 4: "Single", 5: "Double", 6: "Currency", 7: "Date",
            8: "String", 9: "Object", 10: "Long", 11: "Boolean", 12: "Variant", 13: "Object",
            17: "Byte", 24: None, 25: "Long"}


def tl_type(t: str) -> tuple[str | None, bool]:
    """(VB type, by reference) of a tlbdump type string."""
    byref = t.endswith("*")
    base = t.rstrip("*")
    if base.startswith("@"):
        return ("Object" if base[1:].startswith(("I", "_")) or base[1:] in ("Font", "Picture") else "Long"), byref
    if base.endswith("()"):
        return "Variant", True
    try:
        return VT_NAMES.get(int(base), "Variant"), byref
    except ValueError:
        return None, byref


def tl_slots(t: str) -> int:
    typ, byref = tl_type(t)
    if byref:
        return 1
    return {"Double": 2, "Currency": 2, "Date": 2, "Variant": 4}.get(typ, 1)


def sig_slots(p) -> int:
    if p.byref or p.array:
        return 1
    return {"Double": 2, "Currency": 2, "Date": 2, "Variant": 4}.get(p.type, 1)


# --- the project as the decompiler names it ---------------------------------

class Project:
    """Names and types shared between procedures: module variables, object
    members, procedures and declares, filled in as procedures are read."""

    def __init__(self, img: VBImage):
        self.img = img
        self.model = Model(img)
        self.pool = self.model.pool
        self.globals: dict[tuple[int, int], Var] = {}      # (object index, offset)
        self.proc_names: dict[tuple[int, int], str] = {}
        self.proc_info: dict[tuple[int, int], dict] = {}   # kind, returns, params
        self.declares: dict[int, dict] = {}                # stub VA -> info
        self.headers: dict[tuple[int, int], tuple[str, str]] = {}   # first and last lines of decompiled procedures
        self.arg_types: dict[tuple[int, int], dict] = {}
        self.param_records: dict[tuple[int, int], dict] = {}   # callee -> arg index -> record types passed
        self.param_choice: dict[tuple, VType] = {}             # (callee, arg index) -> its record type
        self.param_types: dict[tuple, tuple] = {}              # (callee, arg index) -> (type, by reference)
        self.param_fields: dict[tuple, list] = {}              # (callee, arg index) -> [(record type, offset)] passed
        self.param_links: dict[tuple, set] = {}                # parameters passed straight on to others
        self.implicit_objects: set[int] = set()                # objects with variables used without a Dim   # callee -> arg index -> {(type, ref)}
        self.blocks: dict[int, Block] = {}
        self.shapes = Shapes()
        # how callers call each module procedure (ImpAdCall suffixes)
        self.call_kinds: dict[tuple[int, int], set] = {}
        for o in img.objects:
            for p in o.procs:
                for i in img.disassemble(p):
                    if i.name.startswith("ImpAdCall"):
                        e = self.pool.entry(o, i.args[0][0])
                        if e.kind == "proc":
                            self.call_kinds.setdefault((e.value.obj.index, e.value.index), set()).add(i.name)

    def static_blocks(self, obj: VBObject) -> dict[int, int]:
        """Slots of a form's or class's data that point at one procedure's
        Static variables: reached only as [Me + slot] then a member, in
        one procedure, and described nowhere (VB allocates them after the
        object's own variables)."""
        cache = self.__dict__.setdefault("_statics", {})
        if obj.index in cache:
            return cache[obj.index]
        out: dict[int, int] = {}
        if obj.kind != OBJ_MODULE:
            described = {e.offset for e in public_bytes(self.img.mem, obj).entries}
            users: dict[int, set] = {}
            bad: set[int] = set()
            for p in obj.procs:
                ins = self.img.disassemble(p)
                for k, i in enumerate(ins):
                    if i.name.startswith("FMem") and i.args and i.args[0] == 8:
                        x = i.args[1] & 0xFFFF
                        if i.name != "FMemLdPr" or k + 1 >= len(ins) or not ins[k + 1].name.startswith("Mem"):
                            bad.add(x)
                        else:
                            users.setdefault(x, set()).add(p.index)
            for x, procs in users.items():
                if len(procs) == 1 and x not in bad and x not in described:
                    out[x] = next(iter(procs))
        cache[obj.index] = out
        return out

    def settle_records(self) -> None:
        """After a pass: each record a caller passes where a smaller record
        type is expected holds one as its first field."""
        for (ckey, k), want in self.param_choice.items():
            for vt in self.param_records.get(ckey, {}).get(k, []):
                if vt is not want:
                    nest_first(vt, want)
            for vt, off in self.param_fields.get((ckey, k), []):
                nest_at(vt, off, want)

    # --- data: modules' variables, objects' members, record fields ------

    def block(self, obj: VBObject) -> Block:
        """An object's data, seeded from its descriptor (the variables that
        need initialising or releasing) and its public variables."""
        b = self.blocks.get(obj.index)
        if b is None:
            layout = public_bytes(self.img.mem, obj)
            b = self.blocks[obj.index] = Block(layout.size)
            for e in layout.entries:
                t = self.shapes.type_from_entry(e, obj)
                b.slots[e.offset] = Slot(e.offset, self.slot_name(obj, e.offset), t)
            if obj.kind != OBJ_MODULE:
                for name, vt, slots, inst, typ in self.model.public_vars(obj):
                    sl = b.slots.get(inst)
                    if sl is None:
                        sl = b.slots[inst] = Slot(inst, name, scalar(typ or "Long"))
                    sl.name = name
                    sl.public = True
                    if typ and sl.type.kind == "scalar":
                        sl.type = scalar(typ) if typ not in ARGTYPE_CLASSES else VType("scalar", typ, 4)
        return b

    def slot_name(self, obj: VBObject, off: int) -> str:
        return f"g{obj.name}_{off:X}" if obj.kind == OBJ_MODULE else f"m{off:X}"

    def access(self, obj: VBObject, off: int, typ: str | None) -> tuple[str, "SlotVar", VType]:
        """The variable (and record field) at `off` in an object's data."""
        b = self.block(obj)
        slot, inner = b.locate(off)
        if slot is None:
            slot = b.slots[off] = Slot(off, self.slot_name(obj, off), scalar(typ or WEAK))
            inner = 0
        slot.used = True
        return self.field_path(slot.name, slot, inner, typ)

    def record_access(self, obj: VBObject, base: int, off: int, typ: str | None):
        """A field of the record variable at `base` in an object's data
        (VB reaches one as the record's address plus the field's offset).
        A record that needs no initialising has no descriptor: its type
        grows with the fields the code uses."""
        b = self.block(obj)
        slot = b.slots.get(base)
        if slot is None or (slot.type.kind == "scalar" and slot.type.name in (WEAK, "Integer", "Long", "Single",
                                                                               "Double", "Byte", "Boolean")):
            old = slot
            t = self.shapes.record(None, 0, obj)
            slot = b.slots[base] = Slot(base, old.name if old else self.slot_name(obj, base), t)
            if old is not None:
                t.fields[0] = Slot(0, "F0", old.type)
                t.size = slot_size(old.type)
            # module variables the record covers were its fields
            for o2 in [o2 for o2 in b.slots if base < o2 < base + 0x10000 and b.slots[o2].type.kind == "scalar"
                       and o2 - base < t.size]:
                f = b.slots.pop(o2)
                t.fields[o2 - base] = Slot(o2 - base, f"F{o2 - base:X}", f.type)
        slot.used = True
        if slot.type.kind != "record":
            return self.access(obj, base + off, typ)
        return self.field_path(slot.name, slot, off, typ if typ != "record" else None)

    def field_path(self, text: str, slot: Slot, inner: int, typ: str | None):
        t = slot.type
        if t.kind == "record" and (inner or (typ and typ != "record")
                                   or (typ == "record" and 0 in t.fields and t.fields[0].type.kind == "record")):
            fb = t.fields
            fslot = fb.get(inner)
            sub_inner = 0
            if fslot is None:
                for o, f in fb.items():
                    if o < inner < o + max(slot_size(f.type), 1) and f.type.kind == "record":
                        fslot, sub_inner = f, inner - o
                        break
            if fslot is None:
                fslot = fb[inner] = Slot(inner, f"F{inner:X}", scalar(typ if typ and typ != "record" else WEAK))
            if not t.layout_va and fslot.type.kind != "array" and inner + max(slot_size(fslot.type), 1) > t.size:
                t.size = inner + max(slot_size(fslot.type), 1)      # a record known only by its use
            fslot.used = True
            sub = self.field_path(fslot.name, fslot, sub_inner, typ)
            return f"{text}.{sub[0]}", sub[1], sub[2]
        if t.kind == "scalar" and typ and t.name == WEAK and typ not in (WEAK, "record"):
            slot.type = scalar(typ)
        elif t.kind == "scalar" and t.name == "Long" and typ in ("Integer", "Byte") and not slot.public:
            slot.type = scalar(typ)         # a 2-byte access proves what a hint guessed
        return text, SlotVar(slot), slot.type

    def var(self, obj: VBObject, off: int, typ: str | None = None) -> Var:
        key = (obj.index, off)
        v = self.globals.get(key)
        if v is None and obj.kind != OBJ_MODULE:
            for name, vt, slots, inst, t in self.model.public_vars(obj):
                if inst == off:
                    v = self.globals[key] = Var(name, t, "public", off)
        if v is None:
            kind = "global" if obj.kind == OBJ_MODULE else "member"
            prefix = "g" if kind == "global" else "m"
            v = self.globals[key] = Var(f"{prefix}{obj.name}_{off:X}" if kind == "global" else f"m{off:X}",
                                        typ, kind, off)
        if typ and not v.type:
            v.type = typ
        v.used = True
        return v

    def proc_name(self, p: Procedure) -> str:
        key = (p.obj.index, p.index)
        if key not in self.proc_names:
            self.proc_names[key] = p.name or f"{p.obj.name}_Proc{p.index}"
        return self.proc_names[key]


# The runtime functions, as calls: (VB name, argument slots, result kind).
# result kind: "fpu" (ST0), "i2", "i4", "str", "var" (a Variant out), None.
RUNTIME = {
    "rtcMsgBox": ("MsgBox", None, "i4"), "rtcSin": ("Sin", None, "fpu"), "rtcCos": ("Cos", None, "fpu"),
    "rtcAtn": ("Atn", None, "fpu"), "rtcSqr": ("Sqr", None, "fpu"), "rtcR8ValFromBstr": ("Val", None, "fpu"),
    "rtcAnsiValueBstr": ("Asc", None, "i2"), "rtcCommandBstr": ("Command$", None, "str"),
    "rtcIsMissing": ("IsMissing", None, "i2"), "rtcSendKeys": ("SendKeys", None, None),
    "rtcTrimVar": ("Trim", None, "var"), "rtcMidCharBstr": ("Mid$", None, "str"),
    "rtcMidCharVar": ("Mid", None, "var"), "rtcSpaceVar": ("Space", None, "var"),
    "rtcUpperCaseBstr": ("UCase$", None, "str"), "rtcUpperCaseVar": ("UCase", None, "var"),
    "rtcVarBstrFromAnsi": ("Chr", None, "var"), "rtcChangeDir": ("ChDir", None, None),
    "rtcChangeDrive": ("ChDrive", None, None), "rtcBeep": ("Beep", None, None),
    "rtcFreeFile": ("FreeFile", None, "i2"), "rtcEndOfFile": ("EOF", None, "i2"),
    "rtcImmediateIf": ("IIf", None, "var"), "rtcVarStrFromVar": ("Str", None, "var"),
    "rtcLeftCharBstr": ("Left$", None, "str"), "rtcLeftCharVar": ("Left", None, "var"),
    "rtcRightCharVar": ("Right", None, "var"),
}


class ProcDecompiler:
    def __init__(self, proj: Project, proc: Procedure):
        self.proj = proj
        self.model = proj.model
        self.img = proj.img
        self.p = proc
        self.obj = proc.obj
        self.insns = self.img.disassemble(proc)
        self.frame = Frame()
        self.temps: dict[int, E] = {}        # frame temp -> the value it holds
        self.stack: list[E] = []
        self.fpu: list[E] = []
        self.pr: E | None = None
        self.stmts: list[St] = []
        self.notes: list[str] = []
        self.targets = set()
        for i in self.insns:
            for f, a in zip(i.op.fmt, i.args):
                if f == "%l" and a != 0xFFFF:
                    self.targets.add(a)
        self.cleanup_types = self._cleanup_tables()
        self.with_temps: set[int] = set()

    # --- the frame -----------------------------------------------------

    def _cleanup_tables(self) -> dict[int, tuple[str, str]]:
        """frame offset -> (type, "local"|"temp") from the ProcDscInfo's
        two tables: the first lists the locals to release on exit (and
        the arrays and records to set up), the second the temporaries."""
        from .vbdata import read_entries
        m = self.img.mem
        d = self.p.pdi
        out = {}
        self.local_shapes: dict[int, VType] = {}
        total = m.u16(d + 0x0A)
        self.local_order: list[int] = []
        for base, kind in ((d + 0x18, "local"), (d + total, "temp")):
            count = m.u16(base + 6)
            try:
                entries = read_entries(m, base + 0x0C, count)
            except Exception:
                entries = []
            for e in entries:
                off = e.offset - 0x10000 if e.offset >= 0x8000 else e.offset
                typ = {1: "String", 2: "Variant", 3: "Object"}.get(e.type & 0x0F)
                out[off] = (typ, kind)
                if kind == "local":
                    self.local_order.append(off)
                if kind == "local" and (e.type & 0x0F) in (5, 9):
                    self.local_shapes[off] = self.proj.shapes.type_from_entry(e, self.obj)
        return out

    def me(self) -> E:
        if self.obj.kind == OBJ_MODULE:
            return E("<module>", None)
        return E("Me", self.obj.name, obj=self.obj.name)

    def fvar(self, off: int, typ: str | None = None) -> Var:
        v = self.frame.get(off, typ=typ)
        shape = self.local_shapes.get(off)
        if shape is not None and getattr(v, "vt", None) is None:
            v.vt = shape
            v.type = shape.name if shape.kind == "record" else "array"
        return v

    def is_temp(self, off: int) -> bool:
        return (off in self.temps or self.cleanup_types.get(off, (None, ""))[1] == "temp"
                or off in getattr(self, "hoisted", ()))

    def record_local(self, off: int):
        """(record local's offset, its shape) when `off` falls inside a
        local record, or None."""
        for base, vt in self.local_shapes.items():
            if vt.kind == "record" and base <= off < base + max(vt.size, 1):
                return base, vt
        return None

    def frame_field(self, off: int, typ: str | None, ref: bool = False) -> E | None:
        hit = self.record_local(off)
        if hit is None:
            return None
        base, vt = hit
        v = self.fvar(base)
        holder = Slot(0, v.name, vt)
        if off == base and typ in (None, "record"):
            return E(v.name, vt.name, ref=ref, var=v, vt=vt)
        text, var, fvt = self.proj.field_path(v.name, holder, off - base, typ or "record")
        e = self.data_expr(text, var, fvt, typ)
        e.ref = ref
        return e

    def load_frame(self, off: int, typ: str | None) -> E:
        if off == 8:
            return self.me()
        self.__dict__.get("pending_calls", {}).pop(off, None)
        if off in self.temps:
            return dataclasses.replace(self.temps[off], toff=off)
        f = self.frame_field(off, typ)
        if f is not None:
            return f
        v = self.fvar(off, typ)
        return E(v.name, v.type or typ, obj=v.type, var=v, vt=v.vt)

    def ref_frame(self, off: int, typ: str | None = None) -> E:
        self.__dict__.get("pending_calls", {}).pop(off, None)
        f = self.frame_field(off, None, ref=True) if off not in self.temps else None
        if f is not None:
            return f
        if off in self.temps:
            t = self.temps[off]
            if t.var is not None and t.text == t.var.name and off in getattr(self, "copies", set()):
                # a variable copied to a temporary to be passed: (x)
                return E(f"({t.text})", t.type, ATOM, ref=True, obj=t.obj, toff=off)
            return E(t.text, t.type, t.prec, ref=False, obj=t.obj, toff=off)
        v = self.fvar(off, typ)
        return E(v.name, v.type or typ, ref=True, var=v, vt=v.vt)

    # --- the stack -----------------------------------------------------

    def push(self, e: E) -> None:
        self.stack.append(e)

    def pop(self) -> E:
        if not self.stack:
            raise Unhandled("stack underflow")
        return self.stack.pop()

    def pop_value(self, slots: int = 1) -> E:
        """Pop a value that occupies `slots` stack slots (a Variant or a
        Double pushed by value)."""
        e = self.pop()
        n = e.slots
        while n < slots:
            e2 = self.pop()
            n += e2.slots
        return e

    def stmt(self, kind: str, text: str = "", at: int = 0, **kw) -> None:
        """Emit a statement. It starts where the previous one ended (each
        VB statement starts with an empty stack) and ends after the
        current instruction."""
        st = St(kind, text, at=self.st_start, **kw)
        st.end = self.cur.offset + self.cur.length
        st.op = self.cur.offset
        self.stmts.append(st)
        self.st_start = st.end

    # --- operands ------------------------------------------------------

    def pool(self, index: int):
        return self.model.pool.entry(self.obj, index)

    def global_expr(self, entry, typ: str | None = None, ref: bool = False, base: bool = False) -> E:
        if entry.kind == "instance":
            return E(entry.value.name, entry.value.name, obj=entry.value.name, ref=ref)
        if entry.kind == "vbglobal":
            return E("<Global>", "Object", obj="Global", ref=ref)
        if entry.kind == "global" and entry.value:
            o, off = entry.value
            if base:
                return E(f"<{o.name}+{off:X}>", None, base=(o, off))
            text, var, vt = self.proj.access(o, off, typ)
            e = self.data_expr(text, var, vt, typ)
            e.ref = ref
            return e
        raise Unhandled(f"pool entry {entry} as a variable")

    def member_expr(self, off: int, typ: str | None = None, base: E | None = None) -> E:
        """[Me + off] in a form or class, [module data + off] in a module,
        or a field of the record `base` points at."""
        off &= 0xFFFF
        if base is not None and base.text not in ("Me", "<module>"):
            e = self.record_field(base, off, typ)
            if base.toff is not None and base.toff in self.with_temps:
                e = E("." + e.text[len(base.text) + 1:], e.type, obj=e.obj, var=e.var, vt=e.vt)
            return e
        text, var, vt = self.proj.access(self.obj, off, typ)
        return self.data_expr(text, var, vt, typ)

    def _with_slot(self, base: E):
        for off in self.with_temps:
            if self.temps.get(off) is base:
                return off
        return None

    def data_expr(self, text: str, var, vt: VType, typ: str | None) -> E:
        t = vt.name if vt.kind == "scalar" else None
        return E(text, t or typ, obj=t, var=var, vt=vt)

    def first_field_as(self, x: E, want: VType) -> E:
        """A record passed where a smaller record type is expected: what is
        passed is its first field, which is one of those."""
        path = nest_first(x.vt, want)
        if path is None:
            return x
        return E(x.text + "".join("." + n for n in path), None, var=x.var, vt=want, ref=True)

    def record_field(self, base: E, off: int, typ: str | None) -> E:
        """A field of the record `base` is (an array element, a With
        object, a record variable)."""
        vt = base.vt
        if vt is not None and vt.kind == "array" and off == 0:
            return E(base.text, None, var=base.var, vt=vt)       # the array variable itself
        if vt is not None and vt.kind == "scalar" and off == 0:
            # an element of an array of numbers or strings: VB reaches it
            # the way it reaches a record's first field
            if vt.name == WEAK and typ not in (None, WEAK, "record"):
                vt.name = typ
            t = vt.name if vt.name != WEAK else typ
            return E(base.text, t if t != "record" else None, obj=t, var=base.var, vt=vt)
        if vt is not None and vt.kind == "record":
            holder = Slot(0, base.text, vt)
            text, var, fvt = self.proj.field_path(base.text, holder, off, typ or "record")
            return self.data_expr(text, var, fvt, typ)
        return E(f"{paren(base, ATOM)}.F{off:X}", typ)

    # --- simulation ----------------------------------------------------

    def simulate(self) -> None:
        self.st_start = 0
        self.selects = self.select_slots() - getattr(self, "no_select", set())
        # (a slot the cleanup table lists as a local is a declared variable)
        declared = {off for off, (t, k) in self.cleanup_types.items() if k == "local"}
        self.hoisted = self.hoisted_temps() - self.selects - declared
        skip = self.prologue_offsets()
        for ins in self.insns:
            self.cur = ins
            if ins.offset in skip:
                self.st_start = ins.offset + ins.length
                continue
            if ins.offset in self.targets and (self.stack or self.fpu):
                # a value live across a branch target: an IIf-like shape
                # this decompiler does not rebuild
                raise Unhandled(f"stack not empty at label {ins.offset:#x}")
            self.step(ins)
            if (not self.stack and not self.fpu and self.st_start == ins.offset
                    and ins.name in NO_EFFECT and ins.offset + ins.length not in ()):
                # cleanup after a statement belongs to it; the next one
                # starts after it (branch targets say so)
                self.st_start = ins.offset + ins.length

    def step(self, ins: Insn) -> None:
        n = ins.name
        a = ins.args
        at = ins.offset
        h = getattr(self, "op_" + n.replace("=", "_eq"), None)
        if h:
            return h(ins)
        # --- families by name -----------------------------------------
        if n in ("FFree1Var", "FFreeVar", "FFree1Str", "FFreeStr", "FFree1Ad", "FFreeAd"):
            # a call's result freed unread: the call was a statement
            offs = [a[0]] if n.startswith("FFree1") and a else \
                [struct.unpack_from("<h", ins.payload, j)[0] for j in range(0, len(ins.payload or b"") - 1, 2)]
            for off in offs:
                pend = self.__dict__.get("pending_calls", {}).pop(off, None)
                if pend is not None and not self.stack:
                    self.stmt("call", ("Call " if pend.text.endswith(")") else "") + pend.text, at=at)
            return
        if n in ("LargeBos", "Bos", "GetLastError", "ZeroRetVal", "ZeroRetValVar"):
            return
        if n.startswith("ExitProc"):
            return self.stmt("exit", at=at)
        m = re.fullmatch(r"FLd(I2|I4|R4|UI1|Var|R8|Str)", n)
        if m:
            typ = SUFFIX_TYPES.get(m.group(1)) if m.group(1) not in ("I4", "R4") else WEAK
            e = self.load_frame(a[0], typ)
            if m.group(1) in ("Var", "R8"):
                e = E(e.text, e.type, e.prec, obj=e.obj, slots=4 if m.group(1) == "Var" else 2)
            return self.push(e)
        m = re.fullmatch(r"FLdFP(R4|R8)", n)
        if m:
            return self.fpu.append(self.load_frame(a[0], SUFFIX_TYPES[m.group(1)]))
        m = re.fullmatch(r"ILd(I2|I4|UI1|Str)", n)
        if m:
            return self.push(self.deref(a[0], SUFFIX_TYPES.get(m.group(1)) if m.group(1) != "I4" else WEAK))
        m = re.fullmatch(r"ILdFP(R4|R8)", n)
        if m:
            return self.fpu.append(self.deref(a[0], SUFFIX_TYPES[m.group(1)]))
        m = re.fullmatch(r"ISt(I2|I4|Str|StrCopy|Ad|UI1)", n)
        if m:
            v = self.pop()
            return self.assign(self.deref(a[0], type_of_suffix(m.group(1)) if m.group(1) != "StrCopy" else "String"),
                               v, set_=m.group(1) == "Ad", at=at)
        m = re.fullmatch(r"IStFP(R4|R8)", n)
        if m:
            return self.assign(self.deref(a[0], SUFFIX_TYPES[m.group(1)]), self.fpu.pop(), at=at)
        m = re.fullmatch(r"FSt(I2|I4|R4|UI1|Str|StrCopy|Var|VarCopy|VarCopyObj|Ad|AdFunc)(NoPop)?", n)
        if m:
            kind = m.group(1)
            v = self.stack[-1] if m.group(2) else self.pop()
            typ = {"I2": "Integer", "I4": "Long", "UI1": "Byte", "Str": "String", "StrCopy": "String",
                   "Var": "Variant", "VarCopy": "Variant", "VarCopyObj": "Variant", "Ad": "Object",
                   "AdFunc": "Object"}.get(kind)
            if kind == "I2" and v.type == "Boolean":
                typ = "Boolean"             # (2 bytes either way: the value tells)
            return self.store_frame(a[0], v, typ, set_=kind in ("Ad", "AdFunc"), nopop=bool(m.group(2)), at=at)
        m = re.fullmatch(r"FStFP(R4|R8)", n)
        if m:
            return self.store_frame(a[0], self.fpu.pop(), SUFFIX_TYPES[m.group(1)], at=at)
        m = re.fullmatch(r"FMemLd(I2|I4|R4|Str|UI1|Var|FPR4|FPR8|Rf|Pr)", n)
        if m:
            k = m.group(1)
            if k == "Pr" and a[0] == 8 and self.proj.static_blocks(self.obj).get(a[1] & 0xFFFF) == self.p.index:
                self.pr = E("<static>", None)
                return
            base = None if a[0] == 8 else self.load_frame(a[0], None)
            e = self.member_expr(a[1], (type_of_suffix(k) if k not in ("R4", "Rf", "Pr", "I4", "Str") else
                                        (WEAK if k in ("R4", "I4", "Str") else None)), base)
            if k == "Pr":
                self.pr = e
            elif k.startswith("FP"):
                self.fpu.append(e)
            else:
                if k == "Rf":
                    e.ref = True
                self.push(e)
            return
        m = re.fullmatch(r"FMemSt(I2|I4|R4|Str|StrCopy|UI1|Var|Ad|FPR4|FPR8)", n)
        if m:
            k = m.group(1)
            v = self.fpu.pop() if k.startswith("FP") else self.pop()
            base = None if a[0] == 8 else self.load_frame(a[0], None)
            typ = "String" if k == "StrCopy" else (type_of_suffix(k) if k != "R4" else None)
            return self.assign(self.member_expr(a[1], typ, base), v, set_=k == "Ad", at=at)
        m = re.fullmatch(r"MemLd(I2|I4|R4|Str|UI1|Var|FPR4|FPR8|RfVar|Pr)", n)
        if m:
            k = m.group(1)
            e = self.pr_member(a[0], (type_of_suffix(k) if k not in ("R4", "RfVar", "Pr", "I4", "Str") else
                                      (WEAK if k in ("R4", "I4", "RfVar", "Str") else "record")))
            if k == "Pr":
                self.pr = e
            elif k.startswith("FP"):
                self.fpu.append(e)
            else:
                if k == "RfVar":
                    e.ref = True
                    b = self.pr
                    if b is not None and b.vt is not None and b.vt.kind == "record" and b.base is None:
                        e.parent = (b.text, b.vt, a[0] & 0xFFFF)
                self.push(e)
            return
        m = re.fullmatch(r"MemSt(I2|I4|R4|Str|StrCopy|UI1|Var|Ad|AdFunc|FPR4|FPR8|VarAd)", n)
        if m:
            k = m.group(1)
            v = self.fpu.pop() if k.startswith("FP") else self.pop()
            typ = "String" if k == "StrCopy" else (type_of_suffix(k) if k not in ("R4",) else None)
            return self.assign(self.pr_member(a[0], typ), v, set_=k in ("Ad", "AdFunc", "VarAd"), at=at)
        m = re.fullmatch(r"ImpAdLd(I2|I4|R4|Str|UI1|Var|FPR4|FPR8|Rf|Pr)", n)
        if m:
            k = m.group(1)
            e = self.global_expr(self.pool(a[0]), (type_of_suffix(k) if k not in ("R4", "Rf", "Pr", "I4", "Str") else
                                                   (WEAK if k in ("R4", "I4", "Str") else None)),
                                 ref=k == "Rf", base=k == "Pr")
            if k == "Pr":
                self.pr = e
            elif k.startswith("FP"):
                self.fpu.append(e)
            else:
                self.push(e)
            return
        m = re.fullmatch(r"ImpAdSt(I2|I4|R4|Str|StrCopy|UI1|Var|Ad|AdFunc|FPR4|FPR8)", n)
        if m:
            k = m.group(1)
            v = self.fpu.pop() if k.startswith("FP") else self.pop()
            typ = "String" if k == "StrCopy" else (type_of_suffix(k) if k not in ("R4",) else None)
            return self.assign(self.global_expr(self.pool(a[0]), typ), v, set_=k in ("Ad", "AdFunc"), at=at)
        m = re.fullmatch(r"(Add|Sub|Mul|Mod|Div|IDv|And|Or|Xor)(I2|I4|UI1)", n)
        if m:
            b, x = self.pop(), self.pop()
            op = {"Add": "+", "Sub": "-", "Mul": "*", "Mod": "Mod", "Div": "/", "IDv": "\\",
                  "And": "And", "Or": "Or", "Xor": "Xor"}[m.group(1)]
            if op == "And" and x.case and b.case and x.case.startswith("Is >= ") and b.case.startswith("Is <= "):
                clause = f"{x.case[6:]} To {b.case[6:]}"
                return self.push(E(clause, "Boolean", case=clause))
            hint(x, SUFFIX_TYPES[m.group(2)]); hint(b, SUFFIX_TYPES[m.group(2)])
            return self.push(binop(x, op, b, SUFFIX_TYPES[m.group(2)]))
        m = re.fullmatch(r"(Add|Sub|Mul|Div|Pwr)(R4|R8|R8R8)", n)
        if m:
            b, x = self.fpu.pop(), self.fpu.pop()
            op = {"Add": "+", "Sub": "-", "Mul": "*", "Div": "/", "Pwr": "^"}[m.group(1)]
            return self.fpu.append(binop(x, op, b, "Double"))
        m = re.fullmatch(r"(Add|Sub|Mul|Div|Mod|IDv|Concat|And|Or|Xor|Pwr)Var", n)
        if m:
            b, x = self.pop(), self.pop()
            op = {"Add": "+", "Sub": "-", "Mul": "*", "Div": "/", "Mod": "Mod", "IDv": "\\", "Concat": "&",
                  "And": "And", "Or": "Or", "Xor": "Xor", "Pwr": "^"}[m.group(1)]
            return self.push(binop(x, op, b, "Variant"))
        if n == "ConcatStr":
            b, x = self.pop(), self.pop()
            hint(x, "String"); hint(b, "String")
            return self.push(binop(x, "&", b, "String"))
        m = re.fullmatch(r"(Eq|Ne|Lt|Gt|Le|Ge)(I2|I4|UI1|Str|R4|R8|Var|VarBool|Cy)", n)
        if m:
            op = {"Eq": "=", "Ne": "<>", "Lt": "<", "Gt": ">", "Le": "<=", "Ge": ">="}[m.group(1)]
            if m.group(2) in ("R4", "R8"):
                b, x = self.fpu.pop(), self.fpu.pop()
            else:
                b, x = self.pop(), self.pop()
                t = {"I2": "Integer", "I4": "Long", "Str": "String", "UI1": "Byte"}.get(m.group(2))
                hint(x, t); hint(b, t)
            if x.case == "subject":
                clause = b.text if op == "=" else f"Is {op} {b.text}"
                return self.push(E(clause, "Boolean", case=clause))
            return self.push(binop(x, op, b, "Boolean" if m.group(2) != "Var" else "Variant"))
        if n == "ObjIs":
            b, x = self.pop(), self.pop()
            return self.push(binop(x, "Is", b, "Boolean"))
        m = re.fullmatch(r"Not(I4|I2|Var|UI1)", n)
        if m:
            x = self.pop()
            return self.push(E(f"Not {paren(x, PREC['Not'])}", x.type, PREC["Not"], var=x.var))
        m = re.fullmatch(r"UMi(I2|I4|Var)", n)
        if m:
            x = self.pop()
            return self.push(E(f"-{paren(x, PREC['neg'])}", x.type, PREC["neg"]))
        if n in ("UMiR8", "UMiR4"):
            x = self.fpu.pop()
            return self.fpu.append(E(f"-{paren(x, PREC['neg'])}", x.type, PREC["neg"]))
        m = re.fullmatch(r"Fn(Int|Abs|Fix)(R8|R4)", n)
        if m:
            x = self.fpu.pop()
            return self.fpu.append(E(f"{m.group(1)}({x.text})", "Double"))
        m = re.fullmatch(r"Fn(Int|Abs|Fix)Var", n)
        if m:
            x = self.pop()
            return self.push(E(f"{m.group(1)}({x.text})", "Variant"))
        # --- conversions: implicit in the source ---------------------
        m = re.fullmatch(r"C(I2|I4|UI1|Bool|Str|R4|R8|Var|Ad|Cy|Date)(I2|I4|UI1|Bool|BoolI2|Str|R4|R8|Var|VarNull|VarTmp|VarVal|Ad|Cy|Date|Ansi|Uni)", n)
        if m:
            return self.convert(ins, m.group(1), m.group(2))
        if n in ("CastAd", "CastAdVar"):
            # a cast to the interface of the type the value goes to
            x = self.pop()
            t = self.cast_type(a[0])
            return self.push(E(x.text, t or "Object", x.prec, x.ref, t or x.obj))
        if n == "HardType":
            x = self.pop()
            return self.push(E(x.text, "Object", x.prec, x.ref, x.obj))
        raise Unhandled(f"{n} at {at:#x}")

    # --- helpers for the handlers --------------------------------------

    def cast_type(self, index: int) -> str | None:
        """The VB type name of the interface a pool entry's IID names."""
        from .vbmodel import STDOLE_NAMES
        iid = self.model.iid_of(self.obj, index)
        if not iid or iid == "{00020400-0000-0000-C000-000000000046}":      # IDispatch: Object
            return None
        if iid in self.model.project_iids:
            return self.model.project_iids[iid].name
        return STDOLE_NAMES.get(iid) or self.model.iid_names.get(iid)

    def deref(self, off: int, typ: str | None) -> E:
        """What the pointer at [ebp+off] points to: a ByRef parameter, or
        the record a With block holds."""
        if off < 0 and off in self.temps:
            return self.temps[off]
        v = self.fvar(off, typ if not (v_ := self.frame.vars.get(off)) or v_.vt is None else None)
        if off >= ARGS_START:
            v.byref = True
        if v.vt is not None and v.vt.kind == "record":
            return E(v.name, None, var=v, vt=v.vt, ref=True)
        return E(v.name, v.type or typ, obj=v.type, var=v)

    def pr_member(self, off: int, typ: str | None) -> E:
        off &= 0xFFFF
        base = self.pr
        if base is None:
            raise Unhandled("member access with no Pr")
        if base.text in ("<module>", "Me"):
            return self.member_expr(off, typ)
        if base.text == "<static>":
            return self.static_expr(off, typ)
        if base.base is not None:
            o, boff = base.base
            if typ == "record" and off == 0:
                # an object variable's methods are called through it
                text, var, vt = self.proj.access(o, boff, typ)
            else:
                # a field of a record variable of the module
                text, var, vt = self.proj.record_access(o, boff, off, typ)
            return self.data_expr(text, var, vt, typ)
        return self.record_field(base, off, typ)

    def store_frame(self, off: int, v: E, typ: str | None, set_: bool = False, nopop: bool = False,
                    at: int = 0) -> None:
        if v.ref and v.vt is not None and v.vt.kind == "record" and not set_:
            # With <record>: the slot holds its address
            self.with_temps.add(off)
            self.temps[off] = E(v.text, v.type, vt=v.vt, var=v.var)
            self.stmt("raw", f"With {v.text}", at=at)
            self.with_open = getattr(self, "with_open", 0) + 1
            return
        if off in self.with_temps and v.text in ("0", "0&", "Nothing"):
            # the end of the With block clears the slot
            self.stmt("raw", "End With", at=at)
            return
        if off in getattr(self, "selects", ()) and not nopop:
            self.temps[off] = E("<case>", v.type, case="subject")
            self.stmt("select", v.text, at=at)
            return
        retv = self.frame.vars.get(off)
        if (self.is_temp(off) or nopop or off in self.with_temps) and not (retv is not None and retv.kind == "return"):
            self.temps[off] = v
            if self.cur.name in ("FStStrCopy", "FStVarCopy") and v.var is not None and v.text == v.var.name:
                self.__dict__.setdefault("copies", set()).add(off)
            return
        f = self.frame_field(off, typ)
        if f is not None:
            return self.assign(f, v, set_=set_, at=at)
        var = self.fvar(off, typ)
        self.assign(E(var.name, var.type or typ, obj=var.type, var=var), v, set_=set_, at=at)

    def assign(self, lhs: E, v: E, set_: bool = False, at: int = 0) -> None:
        pend = self.__dict__.get("pending_calls", {})
        if v.text == lhs.text and pend and not self.stack:
            # the copy-back after a call whose result nobody reads
            off, call = pend.popitem()
            self.stmt("call", ("Call " if call.text.endswith(")") else "") + call.text, at=at)
            return
        if v.text == lhs.text and self.stmts and self.stmts[-1].kind == "call" and not self.stack:
            # a variable passed by reference through a temporary is copied
            # back after the call: part of the call
            self.stmts[-1].end = self.st_start = self.cur.offset + self.cur.length
            return
        if lhs.type and lhs.type != WEAK:
            hint(v, lhs.type)
        if v.type and v.type != WEAK:
            hint(lhs, v.type)
        if set_ or (v.type == "Object" and lhs.type in (None, "Object", "Variant") and v.text != "Nothing"
                    and False):
            self.stmt("assign", f"Set {lhs.text} = {v.text}", at=at)
        else:
            self.stmt("assign", f"{lhs.text} = {v.text}", at=at)

    def convert(self, ins: Insn, to: str, frm: str) -> None:
        tt = SUFFIX_TYPES.get(to, to)
        if frm in ("R4", "R8"):
            x = self.fpu.pop()
        else:
            x = self.pop()
            hint(x, {"I4": "Long", "Str": "String", "I2": "Integer", "UI1": "Byte"}.get(frm))
            v = x.var
            if frm in ("BoolI2", "Bool") and isinstance(v, Var) and v.kind == "local" and v.type == "Integer":
                v.type = "Boolean"          # VB converts it as the Boolean it is
        k = self.insns.index(ins) + 1
        nxt = self.insns[k].name if k < len(self.insns) else ""
        if to == frm == "R4":
            # rounding a Single to a Single: CSng (CDbl has an opcode of its
            # own), unless the value is an operand of a comparison, which
            # VB rounds itself
            compared = False
            for j in range(k, min(k + 8, len(self.insns))):
                nm = self.insns[j].name
                if re.match(r"(Eq|Ne|Lt|Gt|Le|Ge)R", nm):
                    compared = True
                    break
                if nm.startswith(("FSt", "ISt", "MemSt", "ImpAdSt", "Branch", "VCall", "ImpAdCall", "PopFP")):
                    break
            if not compared:
                x = E(f"CSng({x.text})", tt, ATOM)
        if frm == "Str" and to in ("I2", "I4"):
            k = self.insns.index(ins) + 1
            nxt = ""
            for j in range(k, min(k + 8, len(self.insns))):
                nm = self.insns[j].name
                if re.match(r"(Add|Sub|Mul|Div|IDv|Mod|And|Or|Xor|Eq|Ne|Lt|Gt|Le|Ge)", nm) or \
                        nm.startswith(("FSt", "ISt", "MemSt", "ImpAdSt", "Branch", "VCall", "ImpAdCall", "Ary")):
                    nxt = nm
                    break
            if re.match(r"(Add|Sub|Mul|Div|IDv|Mod|And|Or|Xor|Eq|Ne|Lt|Gt|Le|Ge)(I2|I4)$", nxt):
                # a String made a number for arithmetic: VB would use a
                # Double on its own, so the source said which
                x = E(f"{'CInt' if to == 'I2' else 'CLng'}({x.text})", tt, ATOM)
        if to == "Var" and frm == "I2" and x.type == "Boolean":
            # a Boolean made an Integer: CInt, which costs no code of its own
            x = E(f"CInt({x.text})", "Integer", ATOM)
        e = E(x.text, tt, x.prec, obj=x.obj)
        if to in ("R4", "R8"):
            self.fpu.append(e)
        elif to == "Var":
            if ins.args:
                self.temps[ins.args[0]] = e
            self.push(E(x.text, "Variant", x.prec, obj=x.obj))
        else:
            self.push(e)

    # --- literals --------------------------------------------------------

    def op_LitI2_Byte(self, ins):
        v = ins.args[0]
        self.push(E(str(v - 256 if v > 127 else v), "Integer", PREC["neg"] if v > 127 else ATOM))

    def op_LitI2(self, ins):
        v = ins.args[0]
        self.push(E(str(v), "Integer", PREC["neg"] if v < 0 else ATOM))

    def op_LitI4(self, ins):
        # a number that fits an Integer is a Long only when marked (or
        # where VB converted it to the Long it goes to: the mark does not
        # change that)
        v = ins.args[0]
        self.push(E(f"{v}&" if -32768 <= v <= 32767 else str(v), "Long", PREC["neg"] if v < 0 else ATOM))

    def op_LitStr(self, ins):
        e = self.pool(ins.args[0])
        if e.kind != "string":
            raise Unhandled(f"LitStr of {e}")
        self.push(E(vb_literal_string(e.value), "String"))

    def op_LitNothing(self, ins):
        self.push(E("Nothing", "Object"))

    def op_LitDate(self, ins):
        lo, hi = ins.args
        v = struct.unpack("<d", struct.pack("<II", lo & 0xFFFFFFFF, hi & 0xFFFFFFFF))[0]
        self.fpu.append(E(vb_number(v), "Double", PREC["neg"] if v < 0 else ATOM))

    def op_LitVar_Missing(self, ins):
        self.temps[ins.args[0]] = E("<missing>", "Variant")
        self.push(E("<missing>", "Variant"))

    def op_LitVarI2(self, ins):
        self.push(E(str(ins.args[1]), "Variant"))

    def op_LitVarI4(self, ins):
        # a number that fits an Integer is one unless it is marked Long
        n = ins.args[1]
        self.push(E(f"{n}&" if -32768 <= n <= 32767 else str(n), "Variant", ATOM if n >= 0 else PREC["neg"]))

    def op_LitVarStr(self, ins):
        e = self.pool(ins.args[1])
        self.push(E(vb_literal_string(e.value) if e.kind == "string" else f"<{e}>", "Variant"))

    def op_LitVar_TRUE(self, ins):
        self.push(E("True", "Variant"))

    def op_LitVar_FALSE(self, ins):
        self.push(E("False", "Variant"))

    # --- frame access ------------------------------------------------------

    def op_FLdRfVar(self, ins):
        self.push(self.ref_frame(ins.args[0]))

    def op_FLdZeroAd(self, ins):
        self.push(self.load_frame(ins.args[0], None))

    def op_ILdRf(self, ins):
        off = ins.args[0]
        if off >= ARGS_START:
            v = self.fvar(off)
            return self.push(E(v.name, v.type, ref=v.byref, obj=v.type, var=v, vt=v.vt))
        self.push(self.load_frame(off, None))

    def op_ILdRfDarg(self, ins):
        v = self.fvar(ins.args[0], "Variant")
        v.byref = True
        self.push(E(v.name, "Variant", ref=True))

    def op_CVarRef(self, ins):
        """A variable passed where a Variant is expected, by reference; the
        operand is the VARTYPE it is wrapped as."""
        x = self.pop()
        t = VT_NAMES.get(ins.args[1] & 0xFFF) if len(ins.args) > 1 else None
        if t and t not in ("Object", "Variant"):
            hint(x, t)
            v = x.var
            if isinstance(v, Var) and x.text == v.name and v.type in ("Integer", "Boolean", "Long", WEAK, None):
                v.type = t                  # the VARTYPE is the variable's own type
            if x.type in (None, WEAK) or isinstance(v, Var):
                x.type = t
        self.push(E(x.text, x.type, x.prec, ref=x.ref, obj=x.obj, var=x.var))

    def op_CDargRef(self, ins):
        x = self.pop()
        self.push(E(x.text, x.type, x.prec, ref=x.ref, obj=x.obj, var=x.var, slots=4))

    def op_CStr2Ansi(self, ins):
        """A String passed ByVal to a Declare: an ANSI copy in a temp."""
        dest = self.pop()
        src = self.pop()
        hint(src, "String")
        src = dataclasses.replace(src, type="String")     # passed as one, whatever else is known
        if dest.toff is not None:
            self.temps[dest.toff] = src
            return
        for off, v in list(self.frame.vars.items()):
            if v.name == dest.text and off < 0:
                self.frame.vars.pop(off)
                self.temps[off] = src
                return
        for off, t in self.temps.items():
            if t.text == dest.text:
                self.temps[off] = src
                return

    def op_CStr2Uni(self, ins):
        """After the call, the ANSI copy is copied back into the String:
        part of the call's statement. A Declare's String result is
        converted the same way, into a temporary that then holds it."""
        dest = self.pop()
        src = self.pop()
        k = self.insns.index(ins) if ins in self.insns else 0
        prev = self.insns[k - 1] if k else None
        src_ins = self.insns[k - 2] if k > 1 else None
        ansi = set()
        for j, i in enumerate(self.insns[:k]):
            if i.name == "CStr2Ansi" and j and self.insns[j - 1].name == "FLdRfVar":
                ansi.add(self.insns[j - 1].args[0])
        if prev is not None and prev.name == "FLdRfVar" and not (src_ins is not None and src_ins.args
                                                                and src_ins.args[0] in ansi):
            self.temps[prev.args[0]] = E(src.text, "String", src.prec)
            va = getattr(self, "last_declare", None)
            if va in self.proj.declares:
                self.proj.declares[va]["returns"] = "String"
            return
        if not self.stack and self.stmts:
            self.stmts[-1].end = self.st_start = ins.offset + ins.length

    def op_PopAdLdVar(self, ins):
        x = self.pop()
        self.push(E(x.text, x.type, x.prec, obj=x.obj, slots=4))

    def op_PopAd(self, ins):
        x = self.pop()
        if x.type == "call":
            self.stmt("call", x.text, at=ins.offset)
        elif getattr(x, "late", False) and not self.stack and self.freed_next(ins):
            # what is left of Debug.Print: VB drops the print but still
            # evaluates a late-bound expression
            k = self.insns.index(ins) + 1
            nxt = self.insns[k]
            n = len(nxt.payload) // 2 if nxt.name == "FFreeVar" and nxt.payload else 1
            # concatenations leave their Variant temporaries behind, their
            # code gone (and their text with it): "" stands for the text
            text = {1: x.text, 2: f'{x.text} & ""'}.get(n, '"" & ' + x.text + ' & ""' * (n - 2))
            self.stmt("call", f"Debug.Print {text}", at=ins.offset)

    def freed_next(self, ins) -> bool:
        """The instruction after `ins` frees a Variant temporary (and so
        nothing reads the value left in it)."""
        k = self.insns.index(ins)
        return k + 1 < len(self.insns) and self.insns[k + 1].name in ("FFree1Var", "FFreeVar")

    def op_PopFPR4(self, ins):
        x = self.fpu.pop()
        self.push(x)

    def op_PopFPR8(self, ins):
        x = self.fpu.pop()
        self.push(E(x.text, x.type, x.prec, slots=2))

    def op_PopTmpLdAd2(self, ins):
        self._tmp(ins)

    def op_PopTmpLdAdStr(self, ins):
        self._tmp(ins)

    def op_PopTmpLdAd8(self, ins):
        self._tmp(ins)

    def op_PopTmpLdAdFPR4(self, ins):
        x = self.fpu.pop()
        self.temps[ins.args[0]] = x
        self.push(E(f"({x.text})" if x.prec == ATOM else x.text, x.type, ATOM if x.prec == ATOM else x.prec, ref=True))

    def op_PopTmpLdAdFPR8(self, ins):
        self.op_PopTmpLdAdFPR4(ins)

    def _tmp(self, ins):
        """A value passed ByRef: it goes into a temp and its address is
        passed. A plain variable passed this way was parenthesised."""
        x = self.pop()
        self.temps[ins.args[0]] = x
        if ins.name == "PopTmpLdAdStr" and x.toff is not None and ins.args[0] == x.toff - 4 \
                and re.search(r"\.(Text|Caption)$", x.text) and x.text.count(".") >= 2 \
                and self.insns.index(ins) + 1 < len(self.insns) \
                and self.insns[self.insns.index(ins) + 1].name.startswith(("FLdZeroAd", "PopTmp", "ILdRf", "FLdRf")):
            # a control's default property, the control itself passed for
            # a String: VB takes the copy's slot as it evaluates it
            # (`.Text` written out, it takes it after every argument)
            self.push(E(re.sub(r"\.(Text|Caption)$", "", x.text), "String", ATOM, ref=True))
            return
        self.push(E(f"({x.text})" if x.prec == ATOM and not x.text[0].isdigit() and not x.text.startswith('"')
                    else x.text, x.type, ATOM if x.prec == ATOM else x.prec, obj=x.obj, ref=True))

    # --- Pr ----------------------------------------------------------------

    def op_FLdPr_eq(self, ins):
        self.pr = self.load_frame(ins.args[0], "Object")

    def op_FLdPrThis(self, ins):
        self.pr = E("Me", self.obj.name, obj=self.obj.name, implicit=True)

    def op_ILdPr(self, ins):
        self.pr = self.deref(ins.args[0], "Object")

    def op_NewIfNullPr(self, ins):
        x = self.pop()
        e = self.pool(ins.args[0])
        v = x.var
        if e.kind == "object" and v is not None and getattr(v, "kind", "") != "param" \
                and e.value != getattr(self.obj, "name", None) and x.text == v.name:
            # created on first use: declared As New
            v.type = f"New {e.value}"
        self.pr = E(x.text, x.type, x.prec, obj=e.value if e.kind == "object" else x.obj)

    def op_NewIfNullAd(self, ins):
        x = self.pop()
        self.push(E(x.text, x.type, x.prec, obj=x.obj))

    def op_LdPrVar(self, ins):
        x = self.pop()
        self.pr = E(x.text, "Object", x.prec)
        self.pr.through_variant = True

    # --- branches ------------------------------------------------------

    def op_BranchF(self, ins):
        c = self.pop()
        self.stmt("cbranch", at=ins.offset, cond=c, target=ins.args[0], extra=False)

    def op_BranchT(self, ins):
        c = self.pop()
        self.stmt("cbranch", at=ins.offset, cond=c, target=ins.args[0], extra=True)

    def op_Branch(self, ins):
        self.stmt("branch", at=ins.offset, target=ins.args[0])

    def op_OnErrorGoto(self, ins):
        self.stmt("onerror", at=ins.offset, target=ins.args[0])

    def op_Resume(self, ins):
        self.stmt("resume", at=ins.offset, target=ins.args[0])

    def op_End(self, ins):
        self.stmt("raw", "End", at=ins.offset)

    def _for(self, ins, step: bool):
        stp = self.pop() if step else None
        limit = self.pop()
        counter = self.pop()
        start = self.pop()
        t = {"I2": "Integer", "I4": "Long", "Var": "Variant", "UI1": "Byte", "R4": "Single", "R8": "Double"}.get(
            ins.name.replace("ForStep", "").replace("For", ""))
        if t:
            exact(counter, t)           # the loop's kind is the counter's type
        self.stmt("for", at=ins.offset, target=ins.args[1],
                  extra=(counter.text, start.text, limit.text, stp.text if stp else None))

    def op_ForI2(self, ins): self._for(ins, False)
    def op_ForI4(self, ins): self._for(ins, False)
    def op_ForStepI2(self, ins): self._for(ins, True)
    def op_ForStepI4(self, ins): self._for(ins, True)

    def op_ForVar(self, ins):
        self._for(ins, False)

    def op_ForStepVar(self, ins):
        self._for(ins, True)

    def _next(self, ins):
        c = self.pop()
        self.stmt("next", at=ins.offset, target=ins.args[1], extra=c.text)

    op_NextI2 = _next
    op_NextI4 = _next
    op_NextStepI2 = _next
    op_NextStepI4 = _next
    op_NextStepVar = _next
    op_NextVar = _next

    # --- arrays ------------------------------------------------------------

    def static_expr(self, off: int, typ: str | None) -> E:
        """A Static variable of this procedure, by its offset in the
        procedure's static block."""
        blk = self.__dict__.setdefault("statics", {})
        slot = blk.get(off)
        if slot is None:
            slot = blk[off] = Slot(off, f"Static{off:X}", scalar(typ if typ and typ != "record" else WEAK))
        elif slot.type.kind == "scalar" and slot.type.name == WEAK and typ not in (None, WEAK, "record"):
            slot.type = scalar(typ)
        return self.data_expr(slot.name, SlotVar(slot), slot.type, typ if typ != "record" else None)

    def note_index(self, arr: E, idx: E) -> None:
        """Literal indices of a Static array: they bound it."""
        v = arr.var
        if isinstance(v, SlotVar) and v.slot in self.__dict__.get("statics", {}).values():
            t = idx.text.rstrip("&")
            if t.lstrip("-").isdigit():
                seen = self.__dict__.setdefault("static_idx", {}).setdefault(v.slot.offset, [])
                seen.append(int(t))

    def static_lines(self) -> list[str]:
        out = []
        for off, slot in sorted(self.__dict__.get("statics", {}).items()):
            t = slot.type
            if t.kind == "array":
                idx = self.__dict__.get("static_idx", {}).get(off, [0])
                lo = 1 if min(idx) >= 1 else 0
                hi = max(idx)
                el = t.elem.name if t.elem.kind == "scalar" else t.elem.name
                bounds = f"({hi})" if lo == 0 else f"({lo} To {hi})"
                out.append(f"    Static {slot.name}{bounds} As {'Long' if el == WEAK else el}")
            else:
                out.append(f"    Static {slot.name} As {strong(t.name) or 'Long'}")
        return out

    def _ary_ld(self, ins, typ):
        arr = self.pop()
        idx = self.pop()
        self.note_index(arr, idx)
        self.mark_array(arr, typ)
        elem = arr.vt.elem if arr.vt is not None and arr.vt.kind == "array" else None
        t = elem.name if elem is not None and elem.kind == "scalar" else typ
        return E(f"{arr.text}({idx.text})", t, vt=elem, obj=t)

    def mark_array(self, arr: E, elem_type: str | None) -> None:
        """`arr` is indexed: if its variable was not known to be an array
        (a dynamic one has no descriptor entry), it is one."""
        v = arr.var
        if isinstance(v, SlotVar) and v.slot.type.kind == "scalar":
            v.slot.type = VType("array", elem=scalar(elem_type or "Variant"), bounds=None)
            arr.vt = v.slot.type

    def op_Ary1LdI2(self, ins): self.push(self._ary_ld(ins, "Integer"))
    def op_Ary1LdI4(self, ins): self.push(self._ary_ld(ins, "Long"))
    def op_Ary1LdUI1(self, ins): self.push(self._ary_ld(ins, "Byte"))

    def op_Ary1LdRf(self, ins):
        e = self._ary_ld(ins, None)
        e.ref = True
        self.push(e)

    def op_Ary1LdRfVar(self, ins):
        e = self._ary_ld(ins, "Variant")
        e.ref = True
        self.push(e)

    def op_Ary1LdPr(self, ins):
        """Pr: an element of an array of records (or objects)."""
        arr = self.stack[-1]
        if arr.vt is None or arr.vt.kind != "array":
            v = arr.var
            if isinstance(v, SlotVar) and v.slot.type.kind == "scalar":
                v.slot.type = VType("array", elem=self.proj.shapes.record(None, 0, self.obj), bounds=None)
                arr.vt = v.slot.type
        self.pr = self._ary_ld(ins, None)

    def _ary_st(self, ins, set_=False):
        arr = self.pop()
        idx = self.pop()
        self.note_index(arr, idx)
        v = self.pop()
        self.mark_array(arr, {"Ary1StI2": "Integer", "Ary1StI4": "Long", "Ary1StUI1": "Byte",
                              "Ary1StStrCopy": "String", "Ary1StVarAd": "Variant"}.get(ins.name))
        self.assign(E(f"{arr.text}({idx.text})", None), v, set_=set_, at=ins.offset)

    def op_Ary1StI2(self, ins): self._ary_st(ins)
    def op_Ary1StI4(self, ins): self._ary_st(ins)
    def op_Ary1StUI1(self, ins): self._ary_st(ins)
    def op_Ary1StStrCopy(self, ins): self._ary_st(ins)
    def op_Ary1StVarAd(self, ins): self._ary_st(ins, set_=True)

    def inline_array(self, ref: E, elem_size: int, dims: int, bounds=None) -> E:
        """The array an address points at: a record's first array field
        (an address inside a record is that of its first field), or an
        array variable."""
        vt = ref.vt
        text = ref.text
        v = ref.var
        if isinstance(v, SlotVar) and v.slot.type.kind == "scalar":
            # a fixed array in a record: no descriptor entry describes one
            # whose elements need no cleanup
            elem = self.proj.shapes.record(None, elem_size, self.obj) if elem_size not in (1, 2, 4, 8, 16) else \
                scalar({1: "Byte", 2: "Integer", 4: WEAK, 8: "Double", 16: "Variant"}[elem_size])
            v.slot.type = VType("array", elem=elem, bounds=bounds or [(0, 0)] * dims)
            return E(text, None, vt=v.slot.type, var=v)
        while vt is not None and vt.kind == "record":
            f = vt.fields.get(0)
            if f is None:
                elem = self.proj.shapes.record(None, elem_size, self.obj) if elem_size not in (1, 2, 4, 8, 16) else \
                    scalar({1: "Byte", 2: "Integer", 4: "Long", 8: "Double", 16: "Variant"}[elem_size])
                f = vt.fields[0] = Slot(0, "F0", VType("array", elem=elem, bounds=[(0, 0)]))
            text = f"{text}.{f.name}"
            vt = f.type
        return E(text, None, vt=vt, var=ref.var)

    def _ary_in_rec(self, ins):
        e = self.pool(ins.args[0])
        desc = bytes(e.value) if e.kind == "data" else b""
        dims = ins.args[1]
        elem_size = struct.unpack_from("<I", desc, 4)[0] if len(desc) >= 8 else 0
        bounds = None
        if e.kind == "data":
            # a SAFEARRAY template: cDims, fFeatures, cbElements, cLocks,
            # pvData, then (cElements, lLbound) per dimension, last first
            raw = self.proj.img.mem.read(e.va, 16 + 8 * dims)
            bounds = [(lo, lo + n - 1) for n, lo in
                      reversed([struct.unpack_from("<Ii", raw, 16 + 8 * k) for k in range(dims)])]
        ref = self.pop()
        idx = [self.pop().text for _ in range(dims)]
        arr = self.inline_array(ref, elem_size, dims, bounds)
        elem = arr.vt.elem if arr.vt is not None and arr.vt.kind == "array" else None
        return E(f"{arr.text}({', '.join(idx)})", elem.name if elem is not None and elem.kind == "scalar" else None,
                 vt=elem)

    def op_AryInRecLdPr(self, ins):
        self.pr = self._ary_in_rec(ins)

    def op_AryInRecLdRf(self, ins):
        x = self._ary_in_rec(ins)
        x.ref = True
        self.push(x)

    def op_Redim(self, ins):
        dims = ins.args[0]
        arr = self.pop()
        kind, size = ins.args[1], ins.args[2]
        v = arr.var
        vt = arr.vt if arr.vt is not None else (getattr(v, "vt", None))
        if kind in (-1, 0xFFFF) and vt is not None and vt.kind == "array" and size in (1, 2, 8) and \
                (vt.elem.kind == "record" and not vt.elem.fields or vt.elem.kind == "scalar"
                 and vt.elem.name in (WEAK, "Long", "Integer", "Byte", "Double")):
            # numbers: the element size tells which
            vt.elem = scalar({1: "Byte", 2: "Integer", 8: "Double"}[size])
        bounds = []
        for _ in range(dims):
            hi = self.pop()
            lo = self.pop()
            bounds.append(hi.text if lo.text in ("0", "0&") else f"{lo.text} To {hi.text}")
        self.stmt("raw", f"ReDim {arr.text}({', '.join(reversed(bounds))})", at=ins.offset)

    # --- string functions ----------------------------------------------

    def op_FnLenStr(self, ins):
        x = self.pop()
        hint(x, "String")
        self.push(E(f"Len({x.text})", "Long"))

    def op_FnLenVar(self, ins):
        x = self.pop()
        self.push(E(f"Len({x.text})", "Variant"))

    def _instr(self, typ):
        cmp = self.pop()
        s2 = self.pop()
        s1 = self.pop()
        hint(s1, "String"); hint(s2, "String")
        start = self.pop()
        args = [s1.text, s2.text]
        if start.text != "1" or cmp.text != "0":
            args = [start.text] + args
        if cmp.text != "0":
            args.append(cmp.text)
        return E(f"InStr({', '.join(args)})", typ)

    def op_FnInStr4(self, ins): self.push(self._instr("Long"))
    def op_FnInStr4Var(self, ins): self.push(self._instr("Variant"))

    # --- calls ---------------------------------------------------------------

    def obj_text(self, e: E) -> str:
        if e.text == "<Global>" or e.implicit:
            return ""
        return paren(e, ATOM)

    def note_args(self, ckey: tuple, args: list) -> None:
        """What is passed to one of the project's procedures: it tells the
        parameters' types, and the parameters' types tell the variables
        passed by reference."""
        recs = self.proj.param_records.setdefault(ckey, {})
        for k, x in enumerate(args):
            want = self.proj.param_choice.get((ckey, k))
            if x.parent is not None and (x.vt is None or x.vt.kind == "scalar"):
                # a field's address where a record is expected: the field
                # is one
                self.proj.param_fields.setdefault((ckey, k), []).append(x.parent[1:])
                if want is not None:
                    path = nest_at(x.parent[1], x.parent[2], want)
                    if path is not None:
                        args[k] = E(".".join([x.parent[0]] + path), None, vt=want, ref=True)
                continue
            if x.vt is not None and x.vt.kind == "record":
                recs.setdefault(k, []).append(x.vt)
                want = self.proj.param_choice.get((ckey, k))
                if want is not None and want is not x.vt:
                    args[k] = self.first_field_as(x, want)
        for k, x in enumerate(args):
            pt = self.proj.param_types.get((ckey, k))
            if pt and pt[1]:
                exact(x, pt[0])
        for k, x in enumerate(args):
            v = x.var
            if isinstance(v, Var) and v.kind == "param" and x.text == v.name:
                # a parameter passed straight on: the two share a type
                mine = (self.obj.index, self.p.index)
                self.proj.param_links.setdefault((ckey, k), set()).add((mine, v.offset))
                self.proj.param_links.setdefault((mine, v.offset), set()).add((ckey, k))
        seen = self.proj.arg_types.setdefault(ckey, {})
        for k, x in enumerate(args):
            if x.type and x.type not in ("call",):
                d = seen.setdefault(k, {})
                key = (x.type, bool(x.ref))
                d[key] = d.get(key, 0) + 1

    def member_call(self, objx: E, name: str, invkind: int, params: list, at: int,
                    is_retval=lambda p: False, slots_of=lambda p: 1, typed=lambda p: None,
                    callee: tuple | None = None) -> None:
        """Pop a vtable call's arguments (first parameter on top) and turn
        it into a statement, or a value its [out, retval] temp receives."""
        args = []
        ret_temp = None
        ret_param = None
        for p in params:
            if is_retval(p):
                r = self.pop()
                ret_temp = r
                ret_param = p
                continue
            x = self.pop_value(slots_of(p))
            t = p[1] if len(p) > 1 else None
            if isinstance(t, Param):
                if t.byref and not t.array:
                    exact(x, t.type)
                else:
                    hint(x, t.type)
            elif isinstance(t, str):
                pt, byref = tl_type(t)
                if byref and pt not in ("Object",):
                    exact(x, pt)
                elif pt == "Boolean" and isinstance(x.var, Var) and x.var.type == "Integer" and x.text == x.var.name:
                    x.var.type = "Boolean"      # used as one with no conversion
            args.append(x)
        if callee is not None:
            self.note_args(callee, args)
        base = self.obj_text(objx)
        full = f"{base}.{name}" if base else name
        texts = [("" if x.text == "<missing>" else x.text) for x in args]
        while texts and texts[-1] == "":
            texts.pop()
        if invkind in (4, 8):
            value = texts.pop() if texts else "?"
            lhs = f"{full}({', '.join(texts)})" if texts else full
            self.stmt("assign", f"{'Set ' if invkind == 8 else ''}{lhs} = {value}", at=at)
            return
        call = f"{full}({', '.join(texts)})" if texts else full
        if ret_temp is not None:
            t = typed(ret_temp)
            if ret_param is not None and len(ret_param) > 1 and isinstance(ret_param[1], str):
                # a type library member's result is its [out, retval]
                # parameter's type (the function itself returns an HRESULT)
                t = tl_type(ret_param[1])[0] or t
            self.set_result(ret_temp, E(call, t, obj=t))
            return
        if invkind == 2:
            self.push(E(call, None))
            return
        self.stmt("call", f"{full} {', '.join(texts)}".rstrip(), at=at)

    def set_result(self, ref: E, value: E) -> None:
        """A call wrote its result through `ref`: the address of a temp."""
        if "(" in value.text or "." in value.text:
            # until something reads it, the call may stand for itself
            off = ref.toff
            if off is None:
                off = next((o for o, v in self.frame.vars.items() if v.name == ref.text and o < 0), None)
            if off is not None:
                self.__dict__.setdefault("pending_calls", {})[off] = value
        if ref.toff is not None and ref.toff in self.temps:
            self.temps[ref.toff] = value
            return
        for off, v in list(self.frame.vars.items()):
            if v.name == ref.text and off < 0:
                self.frame.vars.pop(off)
                self.temps[off] = value
                return
        for off, t in self.temps.items():
            if t.text == ref.text:
                self.temps[off] = value
                return
        raise Unhandled(f"call result into {ref.text}")

    def type_object(self, objx: E, name: str) -> None:
        """The object a call goes through is of type `name`: if it is a
        variable whose type is not known more precisely, say so."""
        v = objx.var
        if v is not None and v.type in (None, "Object", "Long", "Variant") and v.kind != "param":
            v.type = name
        elif v is not None and v.kind == "param" and v.type in (None, "Object", "Long"):
            v.type = name

    def resolve_vcall(self, objx: E, off: int, iid_index: int | None, at: int) -> None:
        iid = self.model.iid_of(self.obj, iid_index) if iid_index is not None else None
        if iid == "{00000000-0000-0000-0000-000000000000}" and off == 0x40:
            # an element of a control array: the array object's Item(Index)
            idx = self.pop()
            ret = self.pop()
            return self.set_result(ret, E(f"{self.obj_text(objx)}({idx.text})", "Object", obj=objx.obj))
        if iid:
            if iid in self.model.project_iids:
                self.type_object(objx, self.model.project_iids[iid].name)
            else:
                tname = self.model.iid_names.get(iid)
                if tname:
                    self.type_object(objx, tname)
        members = self.model.typelib_members.get(iid) if iid else None
        if members is not None:
            found = [m for (o, inv), m in members.items() if o == off]
            if not found:
                raise Unhandled(f"no member at {off:#x} of {iid}")
            m = found[0]
            return self.member_call(objx, m.name, m.invkind, m.params, at,
                                    is_retval=lambda p: p[2] & 0x8,
                                    slots_of=lambda p: tl_slots(p[1]),
                                    typed=lambda p: tl_type(m.ret)[0])
        target = self.model.project_iids.get(iid) if iid else None
        if target is None and objx.obj:
            target = next((o for o in self.img.objects if o.name == objx.obj), None)
        if target is None:
            raise Unhandled(f"vtable call {off:#x} on unknown interface {iid}")
        what = self.model.project_member(target, off)
        if what is None:
            raise Unhandled(f"vtable {off:#x} of {target.name}")
        if what[0] == "control":
            ctype = self.model.control_types.get(target.name, {}).get(what[1])
            base = self.obj_text(objx)
            self.push(E(f"{base}.{what[1]}" if base else what[1], "Object", obj=ctype or what[1]))
            return
        if what[0] == "designer":
            m = what[1]
            return self.member_call(objx, m.name, m.invkind, m.params, at,
                                    is_retval=lambda p: p[2] & 0x8, slots_of=lambda p: tl_slots(p[1]),
                                    typed=lambda p: tl_type(m.ret)[0])
        if what[0] == "variable":
            name, vt0, slots, inst, typ = what[1]
            which = what[2]           # 0 get, 1 let, 2 set
            if which == 0:
                r = self.pop()
                return self.set_result(r, E(f"{self.obj_text(objx)}.{name}", typ, obj=typ))
            v = self.pop_value(4 if typ == "Variant" else 1)
            return self.stmt("assign", f"{'Set ' if which == 2 else ''}{self.obj_text(objx)}.{name} = {v.text}", at=at)
        if what[0] == "proc":
            proc = what[1]
            info = self.proj.proc_info.get((proc.obj.index, proc.index), {})
            name = self.proj.proc_name(proc)
            plist = []
            for off, d in sorted(info.get("params", {}).items()):
                n = 1 if d["byref"] else {"Double": 2, "Currency": 2, "Date": 2, "Variant": 4}.get(d["type"], 1)
                plist.append((f"p{off}", None, 0, n))
            if info.get("returns"):
                plist.append(("ret", None, 8, 1))
            return self.member_call(objx, name, 1, plist, at, is_retval=lambda p: p[2] & 0x8,
                                    slots_of=lambda p: p[3], typed=lambda p: info.get("returns"),
                                    callee=(proc.obj.index, proc.index))
        sig, mi = what[1], what[2]
        kind = sig.kind
        params = list(sig.params)
        inv = {"Property Get": 2, "Property Let": 4, "Property Set": 8}.get(kind, 1)
        has_ret = sig.returns is not None and kind in ("Function", "Property Get")
        plist = [(p.name, p, 0) for p in params] + ([("ret", None, 8)] if has_ret else [])
        return self.member_call(objx, sig.name, inv, plist, at,
                                is_retval=lambda p: p[2] & 0x8,
                                slots_of=lambda p: sig_slots(p[1]) if p[1] else 1,
                                typed=lambda p: sig.returns)

    def op_VCallHresult(self, ins):
        off, iid = ins.args[0]
        if self.pr is None:
            raise Unhandled("VCallHresult with no Pr")
        self.resolve_vcall(self.pr, off, iid, ins.offset)

    def op_ThisVCallHresult(self, ins):
        off, iid = ins.args[0]
        self.resolve_vcall(E("Me", self.obj.name, obj=self.obj.name, implicit=True), off, iid, ins.offset)

    def op_VCallAd(self, ins):
        if self.pr is None:
            raise Unhandled("VCallAd with no Pr")
        self.resolve_vcall(self.pr, ins.args[0], None, ins.offset)

    def op_New(self, ins):
        e = self.pool(ins.args[0])
        self.push(E(f"New {e.value if e.kind == 'object' else '?'}", "Object"))

    def callee_info(self, entry) -> dict:
        if entry.kind == "proc":
            return self.proj.proc_info.get((entry.value.obj.index, entry.value.index), {})
        return {}

    def _impad_call(self, ins, result: str | None):
        idx, argbytes = ins.args[0]
        entry = self.pool(idx)
        slots = argbytes // 4
        if entry.kind == "proc":
            name = self.proj.proc_name(entry.value)
            info = self.callee_info(entry)
        elif entry.kind == "runtime":
            name = RUNTIME.get(entry.value, (entry.value,))[0]
            info = {"returns": RUNTIME.get(entry.value, (None, None, None))[2]}
        elif entry.kind == "declare":
            name = self.proj.declares.setdefault(entry.va, {"lib": entry.value[0], "fn": entry.value[1],
                                                               "name": entry.value[1].lstrip("_").split("@")[0]})["name"]
            info = {}
        else:
            raise Unhandled(f"call through {entry}")
        args = []
        while slots > 0:
            x = self.pop()
            slots -= x.slots
            args.append(x)
        if entry.kind == "runtime" and entry.value == "rtcIsMissing":
            for x in args:
                if isinstance(x.var, Var) and x.var.kind == "param":
                    x.var.optional = True
        if entry.kind == "runtime" and info.get("returns") == "var" and args:
            # a runtime function returning a Variant writes it through a
            # hidden first argument
            target = args.pop(0)
            texts = [("" if x.text == "<missing>" else x.text) for x in args]
            while texts and texts[-1] == "":
                texts.pop()
            self.set_result(target, E(f"{name}({', '.join(texts)})", "Variant"))
            return
        if entry.kind == "declare":
            d = self.proj.declares[entry.va]
            argl = d.setdefault("args", [])
            while len(argl) < len(args):
                argl.append(set())
            for k, x in enumerate(args):
                argl[k].add((x.type if x.type not in ("call",) else None, bool(x.ref)))
            d.setdefault("returns", {"I2": "Integer", "I4": "Long", "Str": "String"}.get(result))
            self.last_declare = entry.va
        if entry.kind == "proc":
            # what the caller passes tells the callee's parameter types
            self.note_args((entry.value.obj.index, entry.value.index), args)
        texts = [("" if x.text == "<missing>" else x.text) for x in args]
        while texts and texts[-1] == "":
            texts.pop()
        call = f"{name}({', '.join(texts)})" if texts or result else name
        ret = info.get("returns")
        if result == "fpu":
            if ret in ("fpu", "Single", "Double"):
                self.fpu.append(E(call, "Double"))
            else:
                self.stmt("call", f"Call {name}({', '.join(texts)})" if texts else f"Call {name}", at=ins.offset)
            return
        typ = {"I2": "Integer", "I4": "Long", "Str": "String", "Var": "Variant", "Ad": "Object"}.get(result)
        self.push(E(call, typ, obj=typ))

    def op_ImpAdCallFPR4(self, ins): self._impad_call(ins, "fpu")
    def op_ImpAdCallI2(self, ins): self._impad_call(ins, "I2")
    def op_ImpAdCallI4(self, ins): self._impad_call(ins, "I4")
    def op_ImpAdCallStr(self, ins): self._impad_call(ins, "Str")
    def op_ImpAdCallAd(self, ins): self._impad_call(ins, "Ad")

    # --- late-bound --------------------------------------------------------

    def _late_name(self, ins, pool_arg):
        e = self.pool(pool_arg)
        if e.kind not in ("name", "string"):
            raise Unhandled(f"late-bound name {e}")
        return e.value

    # by DISPID: a hosted control's member, named by its type library

    def _dispid(self, dispid: int, invkinds: tuple) -> str:
        if dispid == 0:
            return ""                   # the default member: obj(args)
        if dispid & 0xFFFFFFFF in EXTENDER:
            return EXTENDER[dispid & 0xFFFFFFFF]
        cls = self.pr.obj if self.pr is not None else None
        if not cls or "." not in cls or cls.startswith("VB."):
            raise Unhandled(f"late-bound DISPID {dispid} on {cls}")
        mems = self.model.dispatch_members(cls).get(dispid & 0xFFFFFFFF if dispid >= 0 else dispid, [])
        if not mems:
            mems = self.model.dispatch_members(cls).get(dispid, [])
        if not mems:
            raise Unhandled(f"DISPID {dispid} of {cls}")
        return mems[0].name

    def late_result(self, dest: int, e: E) -> None:
        """A late-bound call's Variant result: it is left in a temp too,
        which a later instruction may read."""
        e.late = bool(getattr(self.pr, "through_variant", False))
        self.temps[dest] = e
        self.push(e)

    def member_text(self, name: str) -> str:
        base = self.obj_text(self.pr)
        return base if not name else f"{base}.{name}"

    def op_LateIdLdVar(self, ins):
        name = self._dispid(ins.args[1], (2,))
        self.late_result(ins.args[0], E(self.member_text(name), "Variant"))

    def op_LateIdSt(self, ins):
        name = self._dispid(ins.args[0], (4,))
        v = self.pop_value(4)
        self.stmt("assign", f"{self.member_text(name)} = {v.text}", at=ins.offset)

    def op_LateIdCall(self, ins):
        name = self._dispid(ins.args[0], (1,))
        args = self._late_args(ins.args[1])
        self.stmt("call", f"{self.member_text(name)} {', '.join(args)}".rstrip(), at=ins.offset)

    def op_LateIdCallLdVar(self, ins):
        name = self._dispid(ins.args[1], (1,))
        args = self._late_args(ins.args[2])
        self.late_result(ins.args[0], E(f"{self.member_text(name)}({', '.join(args)})", "Variant"))

    def op_LateMemCallSt(self, ins):
        """pr.Name(args) = value"""
        name = self._late_name(ins, ins.args[0])
        v = self.pop_value(4)
        args = self._late_args(ins.args[1])
        self.stmt("assign", f"{self.obj_text(self.pr)}.{name}({', '.join(args)}) = {v.text}", at=ins.offset)

    def op_LateIdCallSt(self, ins):
        name = self._dispid(ins.args[0], (4,))
        v = self.pop_value(4)
        args = self._late_args(ins.args[1])
        self.stmt("assign", f"{self.obj_text(self.pr)}.{name}({', '.join(args)}) = {v.text}", at=ins.offset)

    def op_LateIdStAd(self, ins):
        name = self._dispid(ins.args[0], (8,))
        v = self.pop_value(4)
        self.stmt("assign", f"Set {self.obj_text(self.pr)}.{name} = {v.text}", at=ins.offset)

    # --- file I/O --------------------------------------------------------------

    def op_OpenFile(self, ins):
        """Open path For mode [Access ...] As #n [Len = r]: %2 holds the mode
        (1 Input, 2 Output, 4 Random, 8 Append, 0x20 Binary) and the access
        (0x100 Read, 0x200 Write)."""
        reclen = self.pop()
        num = self.pop()
        path = self.pop()
        flags = ins.args[0]
        mode = {1: "Input", 2: "Output", 4: "Random", 8: "Append", 0x20: "Binary"}.get(flags & 0xFF)
        if mode is None:
            raise Unhandled(f"Open mode {flags:#x}")
        access = {0: "", 0x100: " Access Read", 0x200: " Access Write", 0x300: " Access Read Write"}.get(flags & 0xF00)
        if access is None or flags & ~0xFFF:
            raise Unhandled(f"Open flags {flags:#x}")
        text = f"Open {path.text} For {mode}{access} As #{num.text}"
        if reclen.text not in ("255", "-1"):
            text += f" Len = {reclen.text}"
        self.stmt("raw", text, at=ins.offset)

    def op_Close(self, ins):
        self.stmt("raw", f"Close #{self.pop().text}", at=ins.offset)

    def op_CloseAll(self, ins):
        self.stmt("raw", "Close", at=ins.offset)

    def _print_items(self, ins, word: str) -> None:
        """Print # / Write #: the pool descriptor has a count, then a byte
        per item: its type in the low bits (0 none), and what follows it in
        the high ones (0x80 the end of the line, 0x40 ';', else ',')."""
        e = self.pool(ins.args[0])
        n = self.img.mem.u16(e.va)
        codes = self.img.mem.read(e.va + 2, n)
        num = self.pop()
        parts = []
        for c in codes:
            item = ""
            if c & 0x1F:
                x = self.pop()
                t = VT_NAMES.get(c & 0x1F)
                if t in ("Boolean", "Integer", "Long", "Single", "Double", "String"):
                    if x.vt is not None and x.vt.kind == "scalar" and x.vt.name in (WEAK, "Integer", "Long") \
                            and SCALAR_SIZES.get(t) == SCALAR_SIZES.get(x.vt.name, 4):
                        x.vt.name = t           # the element's type, as Print # was told
                    hint(x, t)
                item = x.text
            sep = "" if c & 0x80 else (";" if c & 0x40 else ",")
            parts.append(f"{item}{sep}")
        # items are separated as VB writes them: "a; b", "a, b"
        body = "".join((p + " ") if p.endswith((";", ",")) else p for p in parts).rstrip()
        self.stmt("raw", f"{word} #{num.text}, {body}".rstrip() if body else f"{word} #{num.text},", at=ins.offset)

    def op_PrintFile(self, ins): self._print_items(ins, "Print")
    def op_WriteFile(self, ins): self._print_items(ins, "Write")

    def op_InputFile(self, ins):
        e = self.pool(ins.args[0])
        n = self.img.mem.u16(e.va)
        num = self.pop()
        items = [self.pop().text for _ in range(n)]
        self.stmt("raw", f"Input #{num.text}, {', '.join(items)}", at=ins.offset)

    def op_SeekFile(self, ins):
        pos = self.pop()
        num = self.pop()
        self.stmt("raw", f"Seek #{num.text}, {pos.text}", at=ins.offset)

    def _rec3(self, ins, word: str) -> None:
        """Get # / Put # without a record number: the file number, the
        variable's address, then its size."""
        self.pop()
        var = self.pop()
        num = self.pop()
        self.stmt("raw", f"{word} #{num.text}, , {var.text}", at=ins.offset)

    def op_GetRec3(self, ins): self._rec3(ins, "Get")
    def op_PutRec3(self, ins): self._rec3(ins, "Put")

    def op_LineInputStr(self, ins):
        dest = self.pop()
        num = self.pop()
        hint(dest, "String")
        self.stmt("raw", f"Line Input #{num.text}, {dest.text}", at=ins.offset)

    def op_LineInputVar(self, ins):
        dest = self.pop()
        num = self.pop()
        self.stmt("raw", f"Line Input #{num.text}, {dest.text}", at=ins.offset)

    def op_CopyBytes(self, ins):
        """A record assigned to another: dest = src."""
        dest = self.pop()
        src = self.pop()
        self.assign(dest, src, at=ins.offset)

    def op_SetVarVar(self, ins):
        dest = self.pop()
        src = self.pop()
        self.stmt("assign", f"Set {dest.text} = {src.text}", at=ins.offset)

    def op_FnCSngVar(self, ins):
        x = self.pop()
        self.fpu.append(E(f"CSng({x.text})", "Single"))

    def op_FDupVar(self, ins):
        """A Variant copied into a temp."""
        pass

    def op_AryLock(self, ins):
        """For Each / With over an array element: the array stays on the
        stack, locked while the block runs."""
        self.temps[ins.args[0]] = self.stack[-1]

    def op_AryUnlock(self, ins):
        pass

    def op_LateMemLdVar(self, ins):
        name = self._late_name(ins, ins.args[1])
        self.late_result(ins.args[0], E(self.member_text(name), "Variant"))

    def op_LateMemSt(self, ins):
        name = self._late_name(ins, ins.args[0])
        v = self.pop_value(4)
        self.stmt("assign", f"{self.member_text(name)} = {v.text}", at=ins.offset)

    def op_LateMemStAd(self, ins):
        name = self._late_name(ins, ins.args[0])
        v = self.pop_value(4)
        self.stmt("assign", f"Set {self.obj_text(self.pr)}.{name} = {v.text}", at=ins.offset)

    def _late_args(self, argc):
        """A late-bound call's arguments: pushed first to last."""
        return list(reversed([self.pop_value(4).text for _ in range(argc)]))

    def op_LateMemCall(self, ins):
        name = self._late_name(ins, ins.args[0])
        args = self._late_args(ins.args[1])
        self.stmt("call", f"{self.member_text(name)} {', '.join(args)}".rstrip(), at=ins.offset)

    def op_LateMemCallLdVar(self, ins):
        name = self._late_name(ins, ins.args[1])
        args = self._late_args(ins.args[2])
        self.late_result(ins.args[0], E(f"{self.member_text(name)}({', '.join(args)})", "Variant"))

    # --- structure -----------------------------------------------------------

    def norm(self, off: int) -> int:
        """An offset moved past instructions that do nothing there."""
        by_off = getattr(self, "_by_off", None)
        if by_off is None:
            by_off = self._by_off = {i.offset: i for i in self.insns}
        while off in by_off and by_off[off].name in NO_EFFECT:
            off += by_off[off].length
        return off

    def structure(self) -> list[str]:
        for st in self.stmts:
            st.at = self.norm(st.at)
            st.end = self.norm(st.end)
            if st.target is not None and st.target not in (0xFFFF, 0xFFFE):
                st.target = self.norm(st.target)
        self.targets = {self.norm(t) for t in self.targets}
        self.labels_needed: set[int] = set()
        self.by_start = {}
        for k, st in enumerate(self.stmts):
            self.by_start.setdefault(st.at, k)
        self.loop_exits: list[tuple[int, str]] = []
        self.label_emitted: set[int] = set()
        self.loop_heads_done: set[int] = set()
        lines = self.block(0, len(self.stmts), 1)
        out = []
        for l in lines:
            if l.startswith("\0"):
                if int(l[2:-1], 16) in self.labels_needed:
                    out.append(l[1:])
            else:
                out.append(l)
        return out

    def idx_at(self, off: int) -> int:
        """Index of the statement that starts at `off` (or the end), past
        any instructions that do nothing there."""
        by_off = getattr(self, "_by_off", None)
        if by_off is None:
            by_off = self._by_off = {i.offset: i for i in self.insns}
        while off not in self.by_start and off in by_off and by_off[off].name in NO_EFFECT:
            off += by_off[off].length
        if off in self.by_start:
            return self.by_start[off]
        if off >= (self.stmts[-1].end if self.stmts else 0):
            return len(self.stmts)
        raise Unhandled(f"branch into the middle of a statement at {off:#x}")

    def block(self, lo: int, hi: int, depth: int) -> list[str]:
        out: list[str] = []
        pad = "    " * depth
        k = lo
        while k < hi:
            st = self.stmts[k]
            if st.at in self.targets and st.at not in self.label_emitted:
                self.label_emitted.add(st.at)
                out.append(f"\0L{st.at:X}:")
            # Do ... Loop [While|Until]: a later branch back to this statement
            backs = [j for j in range(k + 1, hi) if self.stmts[j].kind in ("cbranch", "branch")
                     and self.stmts[j].target == st.at]
            # several jumps back to one statement: a label and GoTos
            back = backs[0] if len(backs) == 1 else None
            if back is not None and self.stmts[back].kind == "branch" and back - 1 > k \
                    and self.stmts[back - 1].kind == "cbranch" \
                    and self.stmts[back - 1].target == self.stmts[back].end:
                back = None             # If c Then GoTo top: no VB loop compiles so
            if back is not None and st.at not in self.loop_heads_done:
                b = self.stmts[back]
                top_test = (st.kind == "cbranch" and b.kind == "branch" and st.target == b.end)
                if not top_test:
                    self.loop_heads_done.add(st.at)
                    out.append(f"{pad}Do")
                    self.loop_exits.append((b.end, "Do"))
                    out += self.block(k, back, depth + 1)
                    self.loop_exits.pop()
                    if b.kind == "branch":
                        out.append(f"{pad}Loop")
                    else:
                        out.append(f"{pad}Loop {'While' if b.extra else 'Until'} {b.cond.text}")
                    k = back + 1
                    continue
            if st.kind == "select":
                k = self.select_block(k, hi, depth, out)
                continue
            if st.kind == "for":
                nk = next((j for j in range(k + 1, hi) if self.stmts[j].kind == "next"
                           and self.stmts[j].end == st.target), None)
                if nk is None:
                    raise Unhandled("For without its Next")
                counter, start, limit, step = st.extra
                out.append(f"{pad}For {counter} = {start} To {limit}" + (f" Step {step}" if step else ""))
                self.loop_exits.append((st.target, "For"))
                out += self.block(k + 1, nk, depth + 1)
                self.loop_exits.pop()
                out.append(f"{pad}Next {counter}")
                k = nk + 1
                continue
            if st.kind == "cbranch" and st.target > st.op:
                tk = self.idx_at(st.target)
                if tk > hi:
                    # a jump out of the enclosing block: If c Then GoTo L
                    # (BranchT jumps when the condition holds)
                    cond = st.cond.text if st.extra else f"Not ({st.cond.text})"
                    ex = self.is_loop_exit(st.target)
                    if ex:
                        out.append(f"{pad}If {cond} Then Exit {ex}")
                    else:
                        out.append(f"{pad}If {cond} Then GoTo L{st.target:X}")
                        self.labels_needed.add(st.target)
                        self.targets.add(st.target)
                    k += 1
                    continue
                last = self.stmts[tk - 1] if tk - 1 > k else None
                # Do While: the block ends with a branch back to the test
                if last is not None and last.kind == "branch" and last.target == st.at:
                    cond = st.cond.text if not st.extra else f"Not ({st.cond.text})"
                    out.append(f"{pad}Do While {cond}")
                    self.loop_exits.append((st.target, "Do"))
                    out += self.block(k + 1, tk - 1, depth + 1)
                    self.loop_exits.pop()
                    out.append(f"{pad}Loop")
                    k = tk
                    continue
                cond = st.cond.text if not st.extra else f"Not ({st.cond.text})"
                # If ... Else ... End If: the then-part ends with a branch
                # past the else-part
                if (last is not None and last.kind == "branch" and last.target > st.target
                        and not self.is_loop_exit(last.target)):
                    ek = self.idx_at(last.target)
                    if ek <= hi:
                        out.append(f"{pad}If {cond} Then")
                        out += self.block(k + 1, tk - 1, depth + 1)
                        els = self.block(tk, ek, depth + 1)
                        if (len(els) >= 1 and els[0].startswith(pad + "    If ") and els[-1] == pad + "    End If"
                                and self.single_if(els, pad + "    ")):
                            out.append(f"{pad}ElseIf {els[0].strip()[3:]}")
                            out += [l[4:] if l.startswith(pad + "    ") else l for l in els[1:-1]]
                        else:
                            out.append(f"{pad}Else")
                            out += els
                        out.append(f"{pad}End If")
                        k = ek
                        continue
                out.append(f"{pad}If {cond} Then")
                out += self.block(k + 1, tk, depth + 1)
                out.append(f"{pad}End If")
                k = tk
                continue
            if st.kind == "cbranch" and st.target <= st.op:
                hk = self.idx_at(st.target)
                if hk < lo:
                    raise Unhandled("loop back out of its block")
                # handled by the Do at hk: should not get here
                raise Unhandled("Loop While/Until without its Do")
            if st.kind == "branch":
                ex = self.is_loop_exit(st.target)
                if ex:
                    out.append(f"{pad}Exit {ex}")
                    k += 1
                    continue
                out.append(f"{pad}GoTo L{st.target:X}")
                self.labels_needed.add(st.target)
                k += 1
                continue
            if st.kind == "exit":
                if k != len(self.stmts) - 1:
                    out.append(f"{pad}Exit {self.kind_word}")
                k += 1
                continue
            if st.kind == "onerror":
                if st.target == 0xFFFF:
                    out.append(f"{pad}On Error Resume Next")
                elif st.target == 0xFFFE or st.target == 0:
                    out.append(f"{pad}On Error GoTo 0")
                else:
                    out.append(f"{pad}On Error GoTo L{st.target:X}")
                    self.labels_needed.add(st.target)
                k += 1
                continue
            if st.kind == "resume":
                out.append(f"{pad}Resume Next" if st.target == 0xFFFF else f"{pad}Resume L{st.target:X}")
                k += 1
                continue
            out.append(pad + st.text)
            k += 1
        return out

    def select_block(self, k: int, hi: int, depth: int, out: list[str]) -> int:
        """Select Case: the subject, then per case its tests (BranchT to the
        body for all but the last value, BranchF past it for the last),
        the body, and a branch to the end; Case Else is what follows."""
        pad = "    " * depth
        st = self.stmts[k]
        out.append(f"{pad}Select Case {st.text}")
        i = k + 1
        end = None
        while i < hi:
            values = []
            nxt = None
            while i < hi and self.stmts[i].kind == "cbranch" and self.stmts[i].cond is not None \
                    and self.stmts[i].cond.case:
                c = self.stmts[i]
                values.append(c.cond.case)
                i += 1
                if not c.extra:          # BranchF: past this case
                    nxt = c.target
                    break
            if not values:
                # Case Else: up to the end
                stop = self.idx_at(end) if end is not None else hi
                out.append(f"{pad}Case Else")
                out += self.block(i, stop, depth + 1)
                i = stop
                break
            if nxt is None:
                raise Unhandled("Case without its test")
            nk = self.idx_at(nxt)
            body_end = nk
            last = self.stmts[nk - 1] if nk - 1 >= i else None
            if last is not None and last.kind == "branch" and last.target > last.op:
                end = last.target if end is None else end
                if last.target == end:
                    body_end = nk - 1
            out.append(f"{pad}Case {', '.join(values)}")
            out += self.block(i, body_end, depth + 1)
            i = nk
            if end is not None and nxt == end:
                break
            if end is not None and self.idx_at(end) <= i:
                break
        out.append(f"{pad}End Select")
        return i if end is None else max(i, self.idx_at(end))

    def single_if(self, lines: list[str], pad: str) -> bool:
        """Whether `lines` is one If block at `pad` (for ElseIf)."""
        depth = 0
        for n, l in enumerate(lines):
            if l.startswith(pad + "If ") and l.endswith(" Then"):
                depth += 1
            elif l == pad + "End If":
                depth -= 1
                if depth == 0 and n != len(lines) - 1:
                    return False
        return depth == 0

    def is_loop_exit(self, target: int) -> str | None:
        for off, word in reversed(self.loop_exits):
            if off == target:
                return word
        return None

    # --- the procedure ----------------------------------------------------------

    RET_SLOTS = {"ExitProcI2": ("Integer", -0x86), "ExitProcR4": ("Single", -0x88),
                 "ExitProcR8": ("Double", -0x8C), "ExitProcCy": ("Currency", -0x8C),
                 "ExitProcUI1": ("Byte", -0x85)}

    def analyze(self) -> dict:
        """Sub or Function, the return type and slot, and the parameters,
        for a procedure no FuncTypDesc describes (a module's)."""
        names = {i.name for i in self.insns}
        ret = None
        slot = None
        for n, (t, off) in self.RET_SLOTS.items():
            if n in names:
                ret, slot = t, off
        if self.obj.kind != OBJ_MODULE:
            # a form's or class's method returns through its [out, retval]
            # parameter: ExitProcCbHresult copies n bytes from the top of
            # the locals into it
            ret = slot = None
            for i in self.insns:
                if i.name == "ExitProcCbHresult":
                    n = i.args[1]
                    slot = -0x84 - n
                    ret = {2: "Integer", 4: "Long", 8: "Double", 16: "Variant"}.get(n, "Long")
                    for j in self.insns:
                        if j.args and j.op.fmt and j.op.fmt[0] == "%a" and j.args[0] == slot \
                                and j.name.startswith("FSt"):
                            ret = {"FStStrCopy": "String", "FStStr": "String", "FStAd": "Object",
                                   "FStAdFunc": "Object", "FStI2": "Integer", "FStFPR4": "Single",
                                   "FStFPR8": "Double", "FStVar": "Variant"}.get(j.name.replace("NoPop", ""), ret)
                            break
            names = set()
        call_kinds = self.proj.call_kinds.get((self.obj.index, self.p.index), set())
        if ret is None and self.obj.kind == OBJ_MODULE and call_kinds and call_kinds <= {"ImpAdCallFPR4"}:
            pass                        # every caller calls it as a Sub
        elif ret is None and self.obj.kind == OBJ_MODULE:
            # ExitProc returns [ebp-0x88]: a Long, String or object
            # function writes it; a Sub never does
            for i in self.insns:
                if i.args and i.op.fmt and i.op.fmt[0] == "%a" and i.args[0] == -0x88 and i.name.startswith("FSt"):
                    ret = {"FStStrCopy": "String", "FStStr": "String", "FStAd": "Object",
                           "FStAdFunc": "Object", "FStI4": "Long", "FStR4": "Long"}.get(i.name.replace("NoPop", ""), "Long")
                    slot = -0x88
                    break
            # a String, object or Variant result is released through the
            # cleanup table, whose header flags it (byte +0x0B): without the
            # flag, the slot is an ordinary local of a Sub
            if ret in ("String", "Object") and not call_kinds - {"ImpAdCallFPR4"}:
                if self.img.mem.u8(self.p.pdi + 0x18 + 0x0B) == 0:
                    ret = slot = None
            # a local in the return slot's upper half means there is none
            if ret is not None and not call_kinds - {"ImpAdCallFPR4"}:
                for i in self.insns:
                    if i.args and i.op.fmt and i.op.fmt[0] == "%a" and i.args[0] in (-0x86, -0x85):
                        ret = slot = None
                        break
            for i in self.insns:
                if "Cb" in i.name and i.name.startswith("ExitProc"):
                    ret, slot = "Variant", -0x94
        nslots = self.p.arg_size // 4 - 1
        params = {}
        for off, local in self.byval_copies().items():
            params[off] = {"byref": False, "type": "String", "copy": local}
        for i in self.insns:
            if i.offset in self.prologue_offsets() or i.name == "ExitProcCbHresult":
                continue                # (its operand is the [out, retval] pointer)
            for f, a in zip(i.op.fmt, i.args):
                if f == "%a" and a >= ARGS_START:
                    byref = i.name.startswith(("ILd", "ISt")) or i.name == "ILdRfDarg"
                    typ = type_of_suffix(i.name) if not i.name.endswith(("Rf", "R4", "Pr", "I4")) else None
                    cur = params.setdefault(a, {"byref": False, "type": None})
                    if "copy" in cur:
                        continue
                    cur["byref"] |= byref
                    if typ and not cur["type"]:
                        cur["type"] = typ
        # parameters the body never touches still take their slots
        end = ARGS_START + 4 * (nslots - (1 if ret is not None and self.obj.kind != OBJ_MODULE else 0))
        off = ARGS_START
        while off < end:
            d = params.get(off)
            if d is None:
                params[off] = d = {"byref": True, "type": None}
            size = 4 if d["byref"] else {"Double": 8, "Currency": 8, "Date": 8, "Variant": 16}.get(d["type"], 4)
            off += size
        return {"returns": ret, "slot": slot, "params": params, "nslots": nslots}

    def byval_copies(self) -> dict[int, int]:
        """param offset -> local: VB copies each ByVal String argument into
        a local as the procedure starts (ILdRf arg; FStStrCopy local), and
        that local is the parameter from then on."""
        out = {}
        k = 0
        ins = self.insns
        while k + 1 < len(ins) and ins[k].name == "ILdRf" and ins[k].args[0] >= ARGS_START \
                and ins[k + 1].name == "FStStrCopy" and ins[k + 1].args[0] < 0:
            out[ins[k].args[0]] = ins[k + 1].args[0]
            k += 2
        return out

    def select_slots(self) -> set[int]:
        """Frame slots that hold a Select Case subject: stored once, read
        right after, and only ever read to be compared with something,
        the comparison deciding a branch."""
        ins = self.insns
        stores, loads, other = {}, {}, set()
        for k, i in enumerate(ins):
            if i.op.fmt[:1] == ("%a",) and i.args and i.args[0] < 0:
                if i.name.startswith("FSt"):
                    stores.setdefault(i.args[0], []).append(k)
                elif i.name.startswith(("FLd", "ILd")) and not i.name.startswith(("FLdPr", "FLdRfVar")):
                    loads.setdefault(i.args[0], []).append(k)
                elif i.name not in NO_EFFECT:
                    other.add(i.args[0])        # passed by reference, ...: a variable
        out = set()
        for slot, st in stores.items():
            if len(st) != 1 or slot not in loads or slot in other:
                continue
            k = st[0] + 1
            while k < len(ins) and ins[k].name in NO_EFFECT:     # the subject's own temporaries freed
                k += 1
            if k >= len(ins) or k not in loads[slot]:
                continue
            ok = True
            for j in loads[slot]:
                m = j + 1
                while m < len(ins) and not re.match(r"(Eq|Ne|Lt|Gt|Le|Ge)", ins[m].name) and m - j < 8:
                    if ins[m].name.startswith(("FSt", "ISt", "Branch", "ExitProc", "ImpAdCall", "VCall", "Ary")):
                        ok = False
                        break
                    m += 1
                if not ok or m >= len(ins) or m - j >= 8:
                    ok = False
                    break
                n = m + 1
                if n < len(ins) and ins[n].name in ("AndI4", "OrI4"):
                    n += 1
                while n < len(ins) and ins[n].name in NO_EFFECT:
                    n += 1
                if n >= len(ins) or ins[n].name not in ("BranchF", "BranchT") and not re.match(
                        r"(Eq|Ne|Lt|Gt|Le|Ge)|FLd|ILd|Lit", ins[n].name):
                    ok = False
                    break
            if ok:
                out.add(slot)
        return out

    def hoisted_temps(self) -> set[int]:
        """Slots VB uses to park a call's result while it evaluates the
        rest of an expression: stored once, right after the call, and read
        once later."""
        ins = self.insns
        stores, loads = {}, {}
        for k, i in enumerate(ins):
            if i.op.fmt[:1] == ("%a",) and i.args and i.args[0] < 0:
                if i.name.startswith("FSt"):
                    stores.setdefault(i.args[0], []).append(k)
                elif i.name.startswith(("FLd", "ILd")) and i.name not in ("FLdPr=", "FLdPrThis"):
                    loads.setdefault(i.args[0], []).append(k)
        out = set()
        calls = ("ImpAdCall", "VCall", "ThisVCall", "Late", "Fn")
        for slot, st in stores.items():
            ld = loads.get(slot, [])
            if len(st) != len(ld) or not st or st[0] == 0:
                continue
            # every store right after a call, and read once before the next
            ok = all(ins[k - 1].name.startswith(calls) for k in st)
            bounds = st[1:] + [len(ins)]
            ok = ok and all(s_ < l_ < b_ for s_, l_, b_ in zip(st, ld, bounds))
            # read straight back: `t = f(...)` then a statement using t
            # (hoisting evaluates the rest of the expression in between)
            ok = ok and (len(st) == 1 or all(l_ != s_ + 1 for s_, l_ in zip(st, ld)))
            if ok and (len(st) == 1 or ins[st[0]].name.startswith("FStFP")):
                out.add(slot)
        return out

    def top_temp(self) -> int | None:
        """The end of the highest temporary in the frame, when the locals
        declared at the top end above it."""
        temps = getattr(self, "temp_offsets", set())
        if not temps:
            return None
        sizes: dict[int, int] = {}
        for off, (typ, kind) in self.cleanup_types.items():
            if kind == "temp":
                sizes[off] = 16 if typ == "Variant" else 4
        for i in self.insns:
            for f, a in zip(i.op.fmt, i.args):
                if f == "%a" and a in temps and a not in sizes:
                    n = i.name
                    sizes[a] = 16 if ("Var" in n and "RfVar" not in n) or n.endswith("Darg") \
                        or n.startswith(("CVar", "LitVar")) else 8 if n.endswith(("R8", "FPR8")) \
                        else 4 if n.startswith(("For", "Next")) \
                        else 2 if n.endswith(("I2", "Bool", "Ad2")) else 4
        moved = getattr(self, "moved_dims", set())
        locals_top = [off for off, v in self.frame.vars.items() if off < 0 and off not in self.temps
                      and off not in moved]
        hi = max(t + sizes.get(t, 4) for t in temps)
        self.top_is_variant = sizes.get(max(temps), 4) == 16 and hi == max(temps) + 16
        if locals_top and hi > min(locals_top):
            return None
        return hi

    def dim_text(self, v) -> str:
        if v.vt is not None and v.vt.kind == "array":
            el = v.vt.elem
            et = el.name if el.kind != "array" else "Variant"
            return f"Dim {v.name}{v.vt.bounds_text()} As {'Long' if et == WEAK else et}"
        if v.vt is not None and v.vt.kind == "record":
            return f"Dim {v.name} As {v.vt.name}"
        return f"Dim {v.name} As {strong(v.type) or ('Long' if v.type == WEAK else 'Variant')}"

    def place_dims(self) -> None:
        """VB gives a local its frame slot where its Dim is, and a
        temporary its slot where a statement first needs one: a local
        below temporaries that earlier statements use was declared after
        those statements."""
        import bisect
        self.moved_dims: set[int] = set()
        self.temp_offsets: set[int] = set()
        self.renames: dict[str, str] = {}
        if not self.stmts:
            return
        starts = [st.at for st in self.stmts]

        def stmt_of(x):
            return max(0, bisect.bisect_right(starts, x) - 1)
        ranges = []
        for off, v in self.frame.vars.items():
            if off < 0 and off not in self.temps:
                ranges.append((off, off + max(self.local_size(v), 1), v))
        refs: dict[int, int] = {}                   # offset -> first statement
        for i in self.insns:
            offs = [a for f, a in zip(i.op.fmt, i.args) if f == "%a" and isinstance(a, int) and a < 0]
            if i.name in ("FFreeVar", "FFreeStr", "FFreeAd") and i.payload:
                # (the temporaries freed: some are named nowhere else)
                offs += [struct.unpack_from("<h", i.payload, j)[0] for j in range(0, len(i.payload) - 1, 2)]
            for a in offs:
                k = stmt_of(i.offset)
                if a not in refs or k < refs[a]:
                    refs[a] = k
        local_first: dict[int, int] = {}
        temps: dict[int, int] = {}
        for a, k in refs.items():
            hit = next((r for r in ranges if r[0] <= a < r[1]), None)
            if hit is None:
                temps[a] = k
            else:
                local_first[hit[0]] = min(local_first.get(hit[0], k), k)
        self.temp_offsets = set(temps)
        inserts: dict[int, list] = {}
        for lo, hi, v in ranges:
            if v.kind != "local":
                continue
            above = [k for t, k in temps.items() if t > lo]
            if not above:
                continue
            after = max(above)
            below = [k for t, k in temps.items() if t < lo]
            before = min([local_first.get(lo, len(self.stmts))] + below)
            suffix = IMPLICIT_SUFFIX.get(strong(v.type) or "Variant")
            if after == local_first.get(lo) and after <= min(below + [after]) and suffix is not None \
                    and v.vt is None:
                # below the temporaries of its own first statement: a
                # variable used without a Dim (VB makes it as it compiles
                # that statement: a Variant, or what its type character says)
                self.moved_dims.add(lo)
                if v.type in (None, WEAK):
                    v.type = "Variant"
                if suffix:
                    self.renames[v.name] = v.name + suffix
                self.proj.implicit_objects.add(self.obj.index)
                continue
            if after < before:
                inserts.setdefault(after + 1, []).append(v)
                self.moved_dims.add(lo)
        for k in sorted(inserts, reverse=True):
            at = self.stmts[k - 1].end
            for v in sorted(inserts[k], key=lambda v: v.offset):
                st = St("raw", self.dim_text(v), at=at, end=at)
                st.op = at
                self.stmts.insert(k, st)

    def plan_local_names(self) -> None:
        """VB lists the variables a procedure releases in the order of
        their names' hash modulo 16, the later declared first within a
        bucket. Name the locals so that the order is the original's: the
        parameters' and the result's names are fixed, a local gets a
        letter after its offset where its plain name falls wrong."""
        # (a Variant For loop's state is listed too, nameless: only the
        # variables take part)
        hidden = set()
        for i in self.insns:
            if i.name in ("ForVar", "ForStepVar") and i.args:
                hidden |= set(range(i.args[0], i.args[0] + 0x30))
        order = [off for off in self.local_order if off not in hidden]
        # (a function's result is listed first, flagged in the header: it
        # takes no part in the order)
        if order and self.img.mem.u8(self.p.pdi + 0x18 + 0x0B) == 1:
            order = order[1:]
        if len(order) < 2:
            return
        fixed = {off: v.name for off, v in self.frame.vars.items() if off in order and v.kind in ("param", "return")}

        def decl(off):
            # the result, then the parameters, then the locals downwards
            v = self.frame.vars.get(off)
            if v is not None and v.kind == "return":
                return -2000
            if v is not None and v.kind == "param":
                return -1000 + v.offset
            return -off

        def default(off):
            return fixed.get(off, f"Local{-off:X}")

        def fits(names):
            want = sorted(order, key=lambda o: (bucket(names[o]), -decl(o)))
            return want == order
        names = {off: default(off) for off in order}
        if fits(names):
            return
        prev_b, prev = -1, None
        for off in order:
            lo = prev_b if prev is not None and decl(off) < decl(prev) else prev_b + 1
            if off in fixed:
                b = bucket(fixed[off])
                if b < lo:
                    return                      # cannot be met by naming
            else:
                b = bucket(names[off])
                if b < lo or b > lo + 1:
                    b = lo
                    if b > 15:
                        return
                    base = default(off)
                    for suffix in [""] + [chr(c) for c in range(65, 91)] + \
                            [chr(a) + chr(c) for a in range(65, 91) for c in range(65, 91)]:
                        if bucket(base + suffix) == b:
                            names[off] = base + suffix
                            break
            prev_b, prev = b, off
        if fits(names):
            for off in order:
                if off not in fixed:
                    self.frame.names[off] = names[off]

    def local_size(self, v) -> int:
        if v.vt is not None and v.vt.kind in ("array", "record"):
            return slot_size(v.vt)
        if v.kind == "param":
            return 4                        # a ByVal String's copy
        t = strong(v.type) or ("Long" if v.type == WEAK else "Variant")
        return {"Integer": 2, "Boolean": 2, "Byte": 2, "Double": 8, "Currency": 8, "Date": 8,
                "Variant": 16}.get(t, 4)       # (a Byte local takes 2 bytes of frame)

    def prologue_offsets(self) -> set[int]:
        n = len(self.byval_copies()) * 2
        return {i.offset for i in self.insns[:n]}

    def run(self) -> list[str]:
        try:
            return self._run()
        except _NotSelect as e:
            # a variable compared in an If/ElseIf chain, not a Select Case
            # subject: decompile again without taking it for one
            fresh = ProcDecompiler(self.proj, self.p)
            fresh.no_select = e.slots
            return fresh._run()

    def _run(self) -> list[str]:
        sig = self.model.signatures.get((self.obj.index, self.p.index))
        info = self.proj.proc_info.get((self.obj.index, self.p.index)) or self.analyze()
        self.kind_word = "Sub"
        ret = None
        if sig:
            self.kind_word = {"Sub": "Sub", "Function": "Function"}.get(sig.kind, "Property")
            ret = sig.returns
        elif info["returns"]:
            self.kind_word = "Function"
            ret = info["returns"]
        name = self.proj.proc_name(self.p)
        # parameters
        plist = []
        if sig:
            off = ARGS_START
            for prm in sig.params:
                v = self.frame.get(off, typ=prm.type)
                v.name = prm.name
                v.kind = "param"
                v.byref = prm.byref
                v.optional = prm.optional
                plist.append(v)
                off += 4 * sig_slots(prm)
        else:
            seen = self.proj.arg_types.get((self.obj.index, self.p.index), {})
            for k, off in enumerate(sorted(info["params"])):
                d = info["params"][off]
                v = self.frame.get(off, typ=d["type"])
                v.byref = d["byref"]
                v.caller_types = seen.get(k, {})
                recs = self.proj.param_records.get((self.obj.index, self.p.index), {}).get(k)
                if recs and not d["type"]:
                    # the smallest record callers pass (a larger one holds it
                    # as its first field)
                    t = min(recs, key=lambda r: (r.size, recs.count(r) * -1))
                    self.proj.param_choice[((self.obj.index, self.p.index), k)] = t
                    v.vt, v.type, v.byref = t, t.name, True
                plist.append(v)
        for poff, local in self.byval_copies().items():
            pv = self.frame.get(poff, typ="String")
            pv.byref = False
            pv.type = "String"
            self.frame.vars[local] = pv
        retslot = info.get("slot") if (not sig or ret) else None
        if retslot is not None:
            self.frame.vars[retslot] = Var(name, ret, "return", retslot)
        self.plan_local_names()
        failed = None
        try:
            self.simulate()
            # a local the cleanup table lists that no instruction touches
            # was declared and never used (the others are temporaries VB
            # lists there too: For counters' limits, Select subjects)
            touched = {a for i in self.insns for f, a in zip(i.op.fmt, i.args) if f == "%a"}
            for i in self.insns:
                if i.name in ("ForVar", "ForStepVar") and i.args:
                    # a Variant loop keeps its state in a block of temporaries
                    touched |= set(range(i.args[0], i.args[0] + 0x30))
            for off in self.local_order:
                if off not in self.frame.vars and off not in self.temps and off not in touched:
                    self.fvar(off, self.cleanup_types.get(off, (None,))[0])
            # a "Select Case subject" the locals cleanup table lists, or that
            # lies between declared variables, is a variable of its own
            # (VB would have copied a variable subject to a temporary)
            local_offs = [o for o, v in self.frame.vars.items() if o < 0 and v.kind == "local"
                          and o not in self.temps]
            bad = {sl for sl in self.selects
                   if self.cleanup_types.get(sl, (None, ""))[1] == "local"
                   or (any(o > sl for o in local_offs) and any(o < sl for o in local_offs))}
            if bad and not getattr(self, "no_select", None):
                raise _NotSelect(bad)
            # the cleanup table states the type of what it releases
            for off, (t, kind) in self.cleanup_types.items():
                v = self.frame.vars.get(off)
                if kind != "local" or v is None or v.kind != "local" or v.vt is not None or t is None:
                    continue
                if t == "String" and v.type != "String":
                    v.type = "String"
                elif t == "Variant" and v.type != "Variant":
                    v.type = "Variant"
                elif t == "Object" and v.type in (None, WEAK, "Variant", "String", "Long", "Integer"):
                    v.type = "Object"
            self.place_dims()
            body = self.structure()
            for old_name, new_name in getattr(self, "renames", {}).items():
                body = [re.sub(rf"\b{re.escape(old_name)}\b", new_name, l) for l in body]
        except Unhandled as e:
            # the header still comes out of what was learnt, for the stub
            failed = e
        for v in plist:
            # the body's own use decides; failing that, what callers pass
            # (a variable passed by reference must have the exact type)
            seen_types = getattr(v, "caller_types", None)
            if v.type in (None, WEAK, "Object"):
                # a parameter passed straight on to (or from) one of a class
                mine = (self.obj.index, self.p.index)
                linked = set(self.proj.param_links.get((mine, v.offset), ())) | \
                    set(self.proj.param_links.get((mine, plist.index(v)), ()))
                for other in linked:
                    key, which = other
                    t = None
                    if isinstance(which, int) and which >= ARGS_START:
                        # (a caller's parameter, by offset)
                        info2 = self.proj.proc_info.get(key, {})
                        offs = sorted(info2.get("params", {}))
                        if which in offs:
                            t = self.proj.param_types.get((key, offs.index(which)), (None,))[0]
                    else:
                        t = self.proj.param_types.get((key, which), (None,))[0]
                    if t and t not in BASIC_TYPES:
                        v.type = t
                        break
            if v.type == "Object" and seen_types:
                classes = {t[0] for t in seen_types if t[0] and t[0] not in BASIC_TYPES}
                if len(classes) == 1:
                    v.type = classes.pop()
            if strong(v.type) is None and seen_types:
                votes: dict[str, int] = {}
                for t, r in seen_types.items() if isinstance(seen_types, dict) else ((x, 1) for x in seen_types):
                    if t[0] and t[0] != WEAK:
                        votes[t[0]] = votes.get(t[0], 0) + (100 if t[1] else 1) * r
                if votes:
                    v.type = max(sorted(votes), key=votes.get)
        # header
        ps = []
        opt = False
        for k, v in enumerate(plist):
            opt |= v.optional
            t = v.vt.name if v.vt is not None and v.vt.kind == "record" else \
                strong(v.type) or ("Long" if v.type == WEAK else "Variant")
            self.proj.param_types[((self.obj.index, self.p.index), k)] = (t, v.byref)
            ps.append(f"{'Optional ' if opt else ''}{'' if v.byref else 'ByVal '}{v.name} As {t}")
        vis = self.model.visibility(self.obj).get(self.p.index)
        prefix = f"{vis} " if vis else ""
        head = f"{prefix}{self.kind_word} {name}({', '.join(ps)})"
        if self.kind_word == "Function" and ret:
            head += f" As {ret}"
        if sig and self.kind_word == "Property":
            head = f"{prefix}{sig.kind} {name}({', '.join(ps)})" + (f" As {ret}" if sig.kind == "Property Get" and ret else "")
        end = f"End {self.kind_word if self.kind_word != 'Property' else 'Property'}"
        self.proj.headers[(self.obj.index, self.p.index)] = (head, end)
        if failed is not None:
            raise failed
        dims = []
        pos = -0x84             # locals go down from here, in declaration order
        for off in sorted((o for o in self.frame.vars if o < 0), reverse=True):
            v = self.frame.vars[off]
            if off in self.temps:
                continue
            # an unused local still takes its slot: a gap above this one
            # that alignment does not explain
            size = self.local_size(v)
            align = 4 if size >= 4 else size or 1
            top = pos - (pos % align)
            if off + size < top and not any(off + size <= t < top for t in getattr(self, "temp_offsets", ())):
                gap_hi, gap_lo = top, off + size
                at = gap_hi
                while at > gap_lo:
                    n = 4 if at - gap_lo >= 4 and at % 4 == 0 else 2 if at - gap_lo >= 2 else 1
                    at -= n
                    dims.append(f"    Dim Unused{-at:X} As {({4: 'Long', 2: 'Integer', 1: 'Byte'})[n]}")
            pos = min(pos, off)
            if v.kind in ("return", "param") or off in getattr(self, "moved_dims", ()):
                continue
            dims.append("    " + self.dim_text(v))
        # unused locals at the bottom of a frame no temporary uses: the
        # original's frame size tells how much room they take
        if not getattr(self, "temp_offsets", None):
            lowest = min([o for o in self.frame.vars if o < 0] + [-0x84])
            ours = -lowest - 0x84
            extra = self.p.frame_size - ((ours + 3) & ~3)
            at = lowest
            while extra >= 4:
                at -= 4
                dims.append(f"    Dim Unused{-at:X} As Long")
                extra -= 4
        dims += self.static_lines()
        # unused locals between the declared ones and the first temporary
        top_temp = self.top_temp()
        # (a larger gap is VB's own: a temporary it set aside and did not use)
        if top_temp is not None and pos == -0x84 and self.top_is_variant and 16 < -0x84 - top_temp <= 20:
            # no locals and a Variant first temporary: VB leaves 16 bytes
            # above it, so what is left over is an unused local
            top_temp += 16
        if top_temp is not None and 0 < (pos - (pos % 4)) - top_temp <= 4:
            top = pos - (pos % 4) if top_temp % 4 == 0 else pos - (pos % 2)
            at = top
            while at > top_temp:
                n = 4 if at - top_temp >= 4 and at % 4 == 0 else 2 if at - top_temp >= 2 else 1
                at -= n
                dims.append(f"    Dim Unused{-at:X} As {({4: 'Long', 2: 'Integer', 1: 'Byte'})[n]}")
        if not dims and not body:
            # VB leaves out an event procedure with nothing in it; one
            # that holds a comment is compiled
            body = ["    ' (empty)"]
        return [head] + dims + body + [end]


def decompile_all(img: VBImage) -> tuple[Project, dict]:
    proj = Project(img)
    results = {}
    for o in img.objects:
        for p in o.procs:
            d = ProcDecompiler(proj, p)
            proj.proc_info[(o.index, p.index)] = d.analyze()
    # a first pass collects what callers pass to each procedure
    for o in img.objects:
        for p in o.procs:
            try:
                ProcDecompiler(proj, p).run()
            except Exception:
                pass
    proj.settle_records()
    for o in img.objects:
        for p in o.procs:
            d = ProcDecompiler(proj, p)
            try:
                results[p.label] = ("ok", d.run())
            except Unhandled as e:
                results[p.label] = ("fail", str(e))
            except Exception as e:
                results[p.label] = ("error", f"{type(e).__name__}: {e}")
    return proj, results
