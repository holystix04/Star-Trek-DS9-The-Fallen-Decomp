"""Writing a form's design as a VB5 .frm, from its compiled stream.

What VB keeps of a form in the executable is what it writes to a .frm,
encoded: every property that differs from its default, in the control's
table order. This turns it back into text. Values VB keeps in the .frx
(pictures, list contents, objects a hosted control holds) are appended to a
.frx image instead; tools/extract_frx rebuilds that file at build time from
the original executable, since its contents are the game's.

A hosted (ActiveX) control's own properties are opaque to VB: it keeps the
blob the control saved. The control itself turns the blob back into the
property-bag text VB writes (tools/vb5/ocxbag.cpp, run by `OcxConverter`).
"""

from __future__ import annotations

import struct
import subprocess
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

from . import env
from .vbform import Control, FormData, Prop

INDENT = "   "

# Menu shortcuts: the stream keeps the index into VB's shortcut list.
SHORTCUTS = ([""] + [f"^{chr(65 + i)}" for i in range(26)] + [f"{{F{i}}}" for i in range(1, 13)]
             + [f"^{{F{i}}}" for i in range(1, 13)] + [f"+{{F{i}}}" for i in range(1, 13)]
             + [f"+^{{F{i}}}" for i in range(1, 13)]
             + ["^{INSERT}", "+{INSERT}", "{DEL}", "+{DEL}", "%{BKSP}"])

BOOLEAN_SER = 4


def vb_string(s: str) -> str:
    return '"' + s.replace('"', '""') + '"'


def vb_bool(v: int) -> str:
    return "-1  'True" if v else "0   'False"


def vb_color(v: int) -> str:
    return "&H%08X&" % (v & 0xFFFFFFFF)


def vb_single(v: float) -> str:
    """A Single as VB prints it: the shortest decimal that reads back as
    the same 32-bit value, at most 7 significant digits."""
    for digits in range(1, 8):
        s = f"{v:.{digits}g}"
        if struct.unpack("<f", struct.pack("<f", float(s)))[0] == struct.unpack("<f", struct.pack("<f", v))[0]:
            break
    if "e" in s:
        s = f"{v:.7f}".rstrip("0").rstrip(".")
    return s


@dataclass
class Frx:
    """The .frx image of one form: entries appended in property order."""
    name: str
    data: bytearray = field(default_factory=bytearray)

    def add(self, raw: bytes) -> str:
        at = len(self.data)
        self.data += raw
        return f'"{self.name}":{at:04X}'


# Controls whose every property VB wrote to the .frm, defaults included: the
# RichTextBox (by CLSID) keeps a Boolean its defaults would change from -1
# to 1.
SAVE_ALL = {"{3B7C8860-D78F-101B-B9B5-04021C009402}"}


class OcxConverter:
    """Runs ocxbag in the VB5 prefix to turn hosted controls' blobs into
    property-bag lines, with the objects they hold as .frx entries. All
    the blobs a run needs are converted in one Wine process (`prepare`)."""

    def __init__(self):
        self.exe = env.VB5_ROOT / "bin" / "ocxbag.exe"
        self.cache: dict[tuple[str, bytes], tuple[list[list[str]], bytes]] = {}
        self.save_all = False

    def prepare(self, items: list[tuple[str, bytes]]) -> None:
        todo = [k for k in dict.fromkeys(items) if k not in self.cache]
        self._batch([k for k in todo if k[0] in SAVE_ALL], True)
        self._batch([k for k in todo if k[0] not in SAVE_ALL], self.save_all)

    def _batch(self, todo: list[tuple[str, bytes]], save_all: bool) -> None:
        if not todo:
            return
        with tempfile.TemporaryDirectory(dir=env.VB5_ROOT) as tmp:
            t = Path(tmp)
            lst = []
            for n, (clsid, blob) in enumerate(todo):
                (t / f"{n}.bin").write_bytes(blob)
                lst.append(f"{clsid}\t{env.to_windows(t / f'{n}.bin')}\t{env.to_windows(t / f'{n}.frx')}")
            (t / "list.txt").write_text("\r\n".join(lst) + "\r\n", newline="")
            from .vbbuild import xvfb
            r = subprocess.run([*xvfb(), "wine", env.to_windows(self.exe), *(["-a"] if save_all else []), "-b",
                                env.to_windows(t / "list.txt")],
                               env=env.vb5_env(), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                               text=True, errors="replace", timeout=600)
            groups: dict[int, list[list[str]]] = {}
            cur = None
            for line in r.stdout.splitlines():
                f = line.rstrip("\r").split("\t")
                if f[0] == "=":
                    cur = groups.setdefault(int(f[1]), [])
                elif cur is not None and line.strip():
                    cur.append(f)
            for n, key in enumerate(todo):
                lines = groups.get(n)
                if lines is None or any(l[0] == "!" for l in lines):
                    raise RuntimeError(f"ocxbag {key[0]}: {lines}")
                frx = t / f"{n}.frx"
                self.cache[key] = (lines, frx.read_bytes() if frx.is_file() else b"")

    def convert(self, clsid: str, blob: bytes) -> tuple[list[list[str]], bytes]:
        self.prepare([(clsid, blob)])
        return self.cache[(clsid, blob)]


STDFONT = bytes.fromhex("0352e30b918fce119de300aa004bb851")
STDPICTURE = bytes.fromhex("0452e30b918fce119de300aa004bb851")


def picture_streams(blob: bytes) -> list[bytes]:
    """The pictures a control's blob holds, in order: each is an `lt`
    stream (the tag, a 32-bit length and the picture file)."""
    out = []
    pos = blob.find(b"lt\0\0")
    while pos >= 0 and pos + 8 <= len(blob):
        n = struct.unpack_from("<I", blob, pos + 4)[0]
        if pos + 8 + n > len(blob):
            break
        out.append(blob[pos:pos + 8 + n])
        pos = blob.find(b"lt\0\0", pos + 8 + n)
    return out


def original_pictures(lines: list[list[str]], objs: bytes, blob: bytes) -> bytes:
    """A control that loads its own blob may re-encode its pictures (it
    loads them in run mode); VB's designer would have handed it the bytes
    as they were. Put the blob's own picture streams back into the .frx
    entries ocxbag wrote, matching them in order."""
    xs = [l for l in lines if l[0] == "X"]
    pics = picture_streams(blob)
    entries = []
    for x in xs:
        at, n = int(x[3]), int(x[4])
        entries.append((at, objs[at:at + n]))
    if len(pics) != sum(1 for _, e in entries if e[4:20] == STDPICTURE):
        return objs
    out = bytearray(objs)
    it = iter(pics)
    # rebuild from the end so earlier offsets stay valid, then fix them up
    rebuilt = bytearray()
    remap = {}
    pos = 0
    for (at, e), x in zip(entries, xs):
        rebuilt += out[pos:at]
        if e[4:20] == STDPICTURE:
            body = STDPICTURE + next(it)
            e = struct.pack("<I", len(body)) + body
        remap[x[3]] = (len(rebuilt), len(e))
        rebuilt += e
        pos = at + int(x[4])
    rebuilt += out[pos:]
    for x in xs:
        x[3], x[4] = str(remap[x[3]][0]), str(remap[x[3]][1])
    return bytes(rebuilt)


def sstab_controls(blob: bytes) -> list[list[str]]:
    """The names of the controls on each tab of an SSTab, from its blob.
    The tabs follow the font (StdFont's CLSID and stream); each is its
    caption (UTF-16, with a 16-bit byte count), a 32-bit flag, a picture
    (StdPicture's CLSID and stream), a 16-bit control count, a 32-bit flag,
    then for each control its name and 38 bytes of state."""
    pos = blob.find(STDFONT) + 16
    pos += 10                         # version, charset, flags, weight, size
    pos += 1 + blob[pos]              # name
    out = []
    while pos + 2 <= len(blob):
        pos += 2 + struct.unpack_from("<H", blob, pos)[0] + 4
        if blob[pos:pos + 16] == STDPICTURE:
            pos += 16
        if blob[pos:pos + 4] == b"lt\0\0":
            pos += 8 + struct.unpack_from("<I", blob, pos + 4)[0]
        count = struct.unpack_from("<H", blob, pos)[0]
        pos += 2 + 4
        names = []
        for _ in range(count):
            k = struct.unpack_from("<H", blob, pos)[0]
            names.append(blob[pos + 2:pos + 2 + k].decode("utf-16le"))
            pos += 2 + k + 38
        out.append(names)
    return out


def unescape(s: str) -> str:
    out = []
    i = 0
    while i < len(s):
        if s[i] == "\\" and s[i + 1] == "\\":
            out.append("\\")
            i += 2
        elif s[i] == "\\" and s[i + 1] == "x":
            out.append(chr(int(s[i + 2:i + 4], 16)))
            i += 4
        else:
            out.append(s[i])
            i += 1
    return "".join(out)


def font_lines(value, depth: int) -> list[str]:
    hdr, name = value
    charset, _pitch, flags, weight, size = struct.unpack("<HBBHI", hdr[:10])
    pad = INDENT * depth
    return [pad + "BeginProperty Font ",
            pad + INDENT + prop_line("Name", vb_string(name)),
            pad + INDENT + prop_line("Size", vb_single(size / 10000)),
            pad + INDENT + prop_line("Charset", str(charset)),
            pad + INDENT + prop_line("Weight", str(weight)),
            pad + INDENT + prop_line("Underline", vb_bool(flags & 4)),
            pad + INDENT + prop_line("Italic", vb_bool(flags & 2)),
            pad + INDENT + prop_line("Strikethrough", vb_bool(flags & 8)),
            pad + "EndProperty"]


def prop_line(name: str, value: str) -> str:
    return f"{name:<16}=   {value}"


class FormWriter:
    def __init__(self, tables: dict, ocx: OcxConverter, progids: dict[str, str]):
        """progids: ProgID -> CLSID of every hosted control class."""
        self.t = tables
        self.ocx = ocx
        self.progids = progids

    def write(self, form: FormData, frx_name: str) -> tuple[list[str], Frx]:
        frx = Frx(frx_name)
        lines: list[str] = []
        self.control(form.form, 0, lines, frx, client=None, scale=None)
        return lines, frx

    def control(self, c: Control, depth: int, out: list[str], frx: Frx, client, scale) -> None:
        """scale: the container's user scale (twips per unit across and
        down), when it has one; a Line's coordinates are in its units."""
        pad = INDENT * depth
        if c.progid:
            cls = c.progid
        elif c.type_name in ("Form", "MDIForm"):
            cls = "VB." + c.type_name
        else:
            cls = "VB." + c.type_name
        out.append(f"{pad}Begin {cls} {c.name} ")
        inner = pad + INDENT
        table = self.t["OCX" if c.progid else c.type_name]
        if c.array_index is not None:
            out.append(inner + prop_line("Index", str(c.array_index)))
        client = None
        inner_scale = None
        for p in c.props:
            if p.name == "ClientLeft" and p.kind == "client":
                client = p.value
            if p.kind == "scale" and p.value[0] == 0 and p.value[1]:
                inner_scale = p.value[1][2:]
        for p in c.props:
            self.prop(c, p, table[p.index], depth + 1, out, frx, client, scale)
        for ch in c.children:
            self.control(ch, depth + 1, out, frx, client, inner_scale)
        out.append(f"{pad}End")

    def prop(self, c: Control, p: Prop, desc, depth: int, out: list[str], frx: Frx, client, scale=None) -> None:
        pad = INDENT * depth
        name, v, k = p.name, p.value, p.kind
        ln = lambda n, s: out.append(pad + prop_line(n, s))
        if name == "_" or name == "Index":
            return                              # a submenu marker; the record's index
        if k == "bounds" or k == "bounds32":
            for n, x in zip(("Height", "Left", "Top", "Width"), (v[3], v[0], v[1], v[2])):
                ln(n, str(x))
            return
        if k == "client":
            for n, x in zip(("ClientHeight", "ClientLeft", "ClientTop", "ClientWidth"), (v[3], v[0], v[1], v[2])):
                ln(n, str(x))
            return
        if k == "scale":
            mode, scale, flags = v
            if flags & 0x20:
                ln("AutoRedraw", vb_bool(1))
            if not flags & 0x02:
                ln("FontTransparent", vb_bool(0))
            if mode == 0 and scale and client:
                sl, st, ux, uy = scale
                ln("ScaleHeight", vb_single(client[3] / uy))
                if sl:
                    ln("ScaleLeft", vb_single(sl))
                ln("ScaleMode", "0  'User")
                if st:
                    ln("ScaleTop", vb_single(st))
                ln("ScaleWidth", vb_single(client[2] / ux))
            elif mode != 1:
                ln("ScaleMode", str(mode))
            return
        if k == "font":
            out.extend(font_lines(v, depth))
            return
        if k == "picture":
            ln(name, frx.add(p.raw))
            return
        if k == "list":
            ln(name, frx.add(p.raw))
            return
        if k == "blob":
            self.ocx_props(c, v, depth, out, frx)
            return
        if k == "flag":
            return
        if c.type_name == "Line" and name in ("X1", "X2", "Y1", "Y2") and scale:
            ln(name, vb_single(v / (scale[0] if name[0] == "X" else scale[1])))
            return
        if name == "Shortcut" and c.type_name == "Menu":
            ln(name, SHORTCUTS[v])
            return
        if k in ("str", "wstr"):
            if "\r" in v or "\n" in v or len(v) > 1000:
                # an intrinsic control's text in the .frx: a byte length, or
                # 0xFF and a 16-bit length
                b = v.encode("latin-1")
                raw = bytes([len(b)]) if len(b) < 0xFF else b"\xFF" + struct.pack("<H", len(b))
                ln(name, frx.add(raw + b))
            else:
                ln(name, vb_string(v))
            return
        if k == "color":
            ln(name, vb_color(v))
            return
        if k == "single":
            ln(name, vb_single(v))
            return
        if desc.ser == BOOLEAN_SER:
            ln(name, vb_bool(v))
            return
        ln(name, str(v))

    def ocx_props(self, c: Control, blob, depth: int, out: list[str], frx: Frx) -> None:
        _tag, data = blob
        clsid = self.progids[c.progid]
        lines, objs = self.ocx.convert(clsid, data)
        objs = original_pictures(lines, objs, data)
        base = len(frx.data)
        frx.data += objs
        tabs = sstab_controls(data) if c.progid == "TabDlg.SSTab" else None
        current = next((int(f[4]) for f in lines if f[0] == "P" and f[2] == "Tab"), 0)
        for f in lines:
            if tabs is not None and f[0] == "P" and f[2].startswith("Tab(") and f[2].endswith(").ControlCount"):
                # SSTab writes its tabs' controls only when it can see them;
                # here they come from its blob.
                n = int(f[2][4:f[2].index(")")])
                pad = INDENT * (depth + int(f[1]))
                # The control reverses the lists of the tabs other than the
                # current one as it loads them.
                names = tabs[n] if n == current else tabs[n][::-1]
                for i, name in enumerate(names):
                    out.append(pad + prop_line(f"Tab({n}).Control({i})", vb_string(name)))
                    out.append(pad + prop_line(f"Tab({n}).Control({i}).Enabled", vb_bool(0)))
                out.append(pad + prop_line(f[2], str(len(tabs[n]))))
                continue
            d = int(f[1])
            pad = INDENT * (depth + d)
            if f[0] == "P":
                name, vt, val = f[2], int(f[3]), unescape(f[4])
                if vt == 8 and ("\r" in val or "\n" in val or len(val) > 1000):
                    # a property-bag string in the .frx: $, a 32-bit length
                    b = val.encode("latin-1")
                    out.append(pad + prop_line(name, "$" + frx.add(struct.pack("<I", len(b)) + b)))
                elif vt == 8:
                    out.append(pad + prop_line(name, vb_string(val)))
                elif vt == 11:
                    out.append(pad + prop_line(name, vb_bool(val not in ("0", "False"))))
                else:
                    out.append(pad + prop_line(name, val))
            elif f[0] == "B":
                out.append(f"{pad}BeginProperty {f[2]} {f[3]} ")
            elif f[0] == "E":
                out.append(pad + "EndProperty")
            elif f[0] == "X":
                at = base + int(f[3])
                out.append(pad + prop_line(f[2], f'"{frx.name}":{at:04X}'))
