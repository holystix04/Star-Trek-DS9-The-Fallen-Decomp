"""A module's committed config: config/<Module>/module.toml and symbols.txt.

module.toml describes how the original image was linked: its section groups
and which [start, end) address ranges each object contributed, in link order.

Two layouts:
  normal  the image is rebuilt the way it was linked: delinked objects plus
          import libraries and the toolchain's libraries (Fire.dll);
  frozen  for incrementally linked images, which a fresh link cannot lay out
          the same way: every byte of code and data is delinked
          as it stands, padding and the incremental jump table included; the
          import tables become an object of their own (kind "imports"); no
          library is linked; and the header fields a normal link writes
          differently are set afterwards from [header] (tools/fixheader).
symbols.txt names addresses (one "0x<address> <name>" per line, '#' starts a
comment).
"""

from __future__ import annotations

import hashlib
import json
import sys
import tomllib
from dataclasses import dataclass, field
from pathlib import Path

from . import env, pe

PADDING = {0x00, 0xCC, 0x90}  # what the linker and compilers fill gaps with
BUILD_ONLY = ("swapped", "cflags", "includes", "source_root", "library", "pch", "headers", "annotated_headers", "guests")  # module.toml keys the delinker ignores


@dataclass
class Unit:
    name: str
    kind: str  # "object" (delinked), "imports" or "raw" (generated), "library" or "linker"
    source: str | None
    ranges: list[tuple[int, int]]
    # What the original object had that its bytes don't show:
    comp_id: tuple[int, int] | None = None  # (product id, build) for the Rich header
    externs: list[str] = field(default_factory=list)  # references the compiler adds, e.g. __fltused
    discarded_relocs: int = 0  # DIR32 relocations in sections the linker dropped
    # True once our source holds every function of the unit:
    # the build then links our object instead of the delinked original.
    swapped: bool = False
    # A static library's member (config/<library>/library.toml): its source is
    # compiled with the library's settings, not the module's.
    library: str | None = None
    # False for a source that doesn't use the module's precompiled header.
    pch: bool = True
    # Parts of its ranges that hold another file's data: the incremental linker
    # put a new string into the padding after one of this file's.
    guests: list[tuple[int, int]] = field(default_factory=list)

    @property
    def obj_name(self) -> str:
        return f"{self.name}.obj"

    @property
    def path(self) -> Path | None:
        """The source file in this checkout (`source` is relative to src/)."""
        return env.SRC / self.source if self.source else None

    @property
    def language(self) -> str | None:
        """'cpp' or 'asm' for a unit with source, else None."""
        if not self.source:
            return None
        return "asm" if self.source.lower().endswith(".asm") else "cpp"

    def has_source(self) -> bool:
        return bool(self.source) and self.path.is_file()


@dataclass
class Group:
    name: str
    start: int
    end: int


@dataclass
class Module:
    name: str
    dir: Path
    binary: str
    base: int
    imports: list[str]
    libs: list[str]
    link: list[str]
    groups: list[Group]
    units: list[Unit]
    code_in: list[str] = field(default_factory=list)
    symbols: dict[int, str] = field(default_factory=dict)
    layout: str = "normal"  # or "frozen"
    entry: str | None = None  # entry point symbol, for frozen layouts
    header: dict = field(default_factory=dict)  # header values tools/fixheader sets
    cflags: list[str] = field(default_factory=list)  # cl.exe flags for the module's C++ sources
    includes: list[str] = field(default_factory=list)  # include directories (see include_dir)
    source_root: str = "D:\\Unreal_Src338"  # where the original build kept the tree
    # The project's precompiled header: its name and the source file that
    # creates it (/Yc). The module's other sources read it (/Yu), except a
    # unit with `pch = false`.
    pch_header: str | None = None
    pch_source: str | None = None
    headers: list[str] = field(default_factory=list)  # what tools/check_headers includes
    annotated_headers: list[str] = field(default_factory=list)  # whose // FUNCTION: lines are checked too

    @property
    def frozen(self) -> bool:
        return self.layout == "frozen"

    @property
    def objects(self) -> list[Unit]:
        """The units delinked by Ghidra."""
        return [u for u in self.units if u.kind == "object"]

    @property
    def linked(self) -> list[Unit]:
        """The units the build links, in link order."""
        return [u for u in self.units if u.kind in ("object", "imports", "raw")]

    def group_at(self, addr: int) -> Group:
        for g in self.groups:
            if g.start <= addr < g.end:
                return g
        raise KeyError(f"{addr:#x} is in no section group")

    def pch_path(self) -> Path:
        return env.REPO / "build" / self.name / "src" / f"{Path(self.pch_source).stem}.pch"

    def pch_mode(self, unit: Unit | None) -> str | None:
        """How a unit uses the module's precompiled header: "create", "use"
        or None."""
        if not self.pch_header or unit is None or unit.library or not unit.pch or unit.language != "cpp":
            return None
        return "create" if unit.source == self.pch_source else "use"

    def unit_for_source(self, path: str | Path) -> Unit | None:
        """The unit whose source is the file at `path` (absolute, or relative
        to the current directory)."""
        p = Path(path).resolve()
        for u in self.units:
            if u.source and u.path.resolve() == p:
                return u
        return None

    def binary_path(self) -> Path:
        """The original binary as matched: for DS9.exe, the retail one."""
        return env.original(self.binary)

    def config_hash(self) -> str:
        """Hash of every committed config the delinked objects depend on.
        Settings that only steer our own build (BUILD_ONLY) are left out, so
        changing them never delinks again."""
        h = hashlib.sha256()
        for p in sorted(self.dir.iterdir()):
            if not p.is_file():
                continue
            data = p.read_bytes()
            if p.name == "module.toml":
                cfg = tomllib.loads(data.decode())
                for k in BUILD_ONLY:
                    cfg["module"].pop(k, None)
                for u in cfg.get("unit", []):
                    for k in BUILD_ONLY:
                        u.pop(k, None)
                data = json.dumps(cfg, sort_keys=True).encode()
            h.update(p.name.encode() + b"\0" + data)
        return h.hexdigest()

    def check(self, img: pe.Image) -> list[str]:
        """Every byte of every section is in exactly one unit's ranges,
        except padding; every range lies inside one section group."""
        errors = []
        if img.image_base != self.base:
            errors.append(f"image base is {img.image_base:#x}, config says {self.base:#x}")
        owner: list[tuple[int, int, str]] = []
        for u in self.units:
            for s, e in u.ranges:
                if s >= e:
                    errors.append(f"{u.name}: empty range {s:#x}-{e:#x}")
                    continue
                try:
                    g = self.group_at(s)
                    if e > g.end:
                        errors.append(f"{u.name}: range {s:#x}-{e:#x} crosses the end of group {g.name}")
                except KeyError as ex:
                    errors.append(f"{u.name}: {ex.args[0]}")
                owner.append((s, e, u.name))
        owner.sort()
        for (s1, e1, n1), (s2, e2, n2) in zip(owner, owner[1:]):
            if s2 < e1:
                errors.append(f"{n1} and {n2} overlap at {s2:#x}")
        for sec in img.sections:
            if sec.name == ".reloc":
                continue
            lo, hi = self.base + sec.va, self.base + sec.va + sec.vsize
            pos = lo
            for s, e, _ in [o for o in owner if lo <= o[0] < hi] + [(hi, hi, "")]:
                if s > pos:
                    gap = img.read(pos - self.base, s - pos)
                    if set(gap) - PADDING:
                        errors.append(f"{sec.name}: {pos:#x}-{s:#x} belongs to no unit and is not padding")
                pos = max(pos, e)
        return errors


@dataclass
class Library:
    """A static library linked into several modules (C3D builds
    once). Its members are units of each module that links it; they compile
    with these settings from the library's own tree, e.g. D:\\C3D\\src."""
    name: str
    dir: str  # the directory in src/ that stands for source_root
    source_root: str  # where the original build kept the library, e.g. D:\\C3D
    cflags: list[str]
    # Include directories: ".." ones relative to the source's directory, the
    # others paths in src/, the engine tree (\\Unreal_Src338\\...).
    includes: list[str]


def load_library(name: str) -> Library:
    with open(env.CONFIG / name / "library.toml", "rb") as f:
        lib = tomllib.load(f)["library"]
    return Library(name, lib["dir"], lib["source_root"], lib.get("cflags", []), lib.get("includes", []))


@dataclass
class CompileSettings:
    source_root: str  # the original's path for tree_dir, e.g. D:\\Unreal_Src338
    tree_dir: Path  # what source_root stands for in this checkout
    cflags: list[str]
    includes: list[str]


def compile_settings(mod: Module, unit: Unit | None) -> CompileSettings:
    """How a unit's source is compiled: the module's settings, or its library's."""
    if unit is not None and unit.library:
        lib = load_library(unit.library)
        return CompileSettings(lib.source_root, env.SRC / lib.dir, lib.cflags, lib.includes)
    return CompileSettings(mod.source_root, env.SRC, mod.cflags, mod.includes)


def include_dir(inc: str, own: Path) -> Path:
    """Where an `includes` entry is on disk. ".." ones are relative to `own`
    (the source's directory), "cache:" ones to the cache (SDK headers, never
    committed), the others to src/."""
    if inc.startswith("cache:"):
        path = env.CACHE / inc.removeprefix("cache:")
        if not path.is_dir():  # or the compiler would find VC6's own, older headers
            sys.exit(f"error: {path} does not exist; run tools/setup_directx")
        return path
    return own / inc if inc.startswith("..") else env.SRC / inc


def include_flag(inc: str, engine_top: str) -> str:
    """An `includes` entry as cl.exe's /I: ".." ones as the original project
    gave them (Core's "..\\Inc" shows in its headers' __FILE__), the others as
    paths in the engine tree."""
    if inc.startswith("cache:"):
        return f"/I{env.to_windows(include_dir(inc, env.SRC))}"
    inc_win = inc.replace("/", "\\")
    return f"/I{inc_win}" if inc.startswith("..") else f"/I\\{engine_top}\\{inc_win}"


def _ranges(raw) -> list[tuple[int, int]]:
    return [(int(s), int(e)) for s, e in raw]


def load(name: str) -> Module:
    d = env.CONFIG / name
    with open(d / "module.toml", "rb") as f:
        cfg = tomllib.load(f)
    m = cfg["module"]
    base = m["base"]
    groups_raw = [(n, int(a)) for n, a in m["groups"]]
    units = [Unit(u["name"], u.get("kind", "object"), u.get("source"), _ranges(u["ranges"]),
                  tuple(u["comp_id"]) if "comp_id" in u else None, u.get("externs", []),
                  u.get("discarded_relocs", 0), u.get("swapped", False), u.get("library"), u.get("pch", True),
                  _ranges(u.get("guests", [])))
             for u in cfg["unit"]]
    mod = Module(name, d, m["binary"], base, m.get("imports", []), m.get("libs", []), m.get("link", []),
                 [], units, m.get("code_in", []), layout=m.get("layout", "normal"), entry=m.get("entry"),
                 header=cfg.get("header", {}), cflags=m.get("cflags", []), includes=m.get("includes", []),
                 headers=m.get("headers", []),
                 annotated_headers=m.get("annotated_headers", []),
                 source_root=m.get("source_root", "D:\\Unreal_Src338"),
                 pch_header=m.get("pch", {}).get("header"), pch_source=m.get("pch", {}).get("source"))
    img_sections = pe.load(mod.binary_path()).sections  # a group ends with its section at the latest
    for i, (gname, start) in enumerate(groups_raw):
        sec = next((s for s in img_sections if s.va <= start - base < s.va + s.vsize), None)
        if sec is None:
            raise ValueError(f"{name}: group {gname} at {start:#x} is in no section")
        end = base + sec.va + sec.vsize
        if i + 1 < len(groups_raw) and groups_raw[i + 1][1] < end:
            end = groups_raw[i + 1][1]
        mod.groups.append(Group(gname, start, end))
    sym = d / "symbols.txt"
    if sym.is_file():
        for n, line in enumerate(sym.read_text().splitlines(), 1):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            parts = line.split()
            if len(parts) != 2:
                raise ValueError(f"{sym}:{n}: expected '<address> <name>'")
            mod.symbols[int(parts[0], 16)] = parts[1]
    return mod


def load_all() -> list[Module]:
    """Every configured module."""
    return [load(p.parent.name) for p in sorted(env.CONFIG.glob("*/module.toml"))]
