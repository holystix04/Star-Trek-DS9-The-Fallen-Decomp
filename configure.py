#!/usr/bin/env python3
"""Generate build.ninja from the module configs.

    ./configure.py && ninja

For each config/<Module>/module.toml:
  build/<Module>/orig/<unit>.obj   the delinked original objects (tools/delink)
  build/lib/<Dep>.lib              import libraries from config/<Dep>/<Dep>.def
  build/<Module>/<binary>          the module, linked by the original linker
  build/<Module>/compare.ok        written when tools/compare_image passes

A unit with a source file in src/ is also built from it, into
build/<Module>/src/<unit>.obj, and scored against its original. A unit
marked `swapped` in module.toml links that object instead of the delinked
one.

    ninja release

builds the game's binaries from our sources alone, into build/release/system/:
every module whose source files are all swapped in is linked the ordinary
way (not incrementally, no frozen layout) from its compiled objects, the
toolchain's libraries and the import libraries the release links of the
modules it imports from produce. The C runtime, import thunks and import
tables come from the linker and the toolchain, as in any build. A module
whose files are not all swapped in yet is left out (configure says which).
Only what we have no source for comes from the local game files, at build
time: resources (tools/extract_res) and the units config/release.toml lists
(Engine's third-party S3TC); that file also names extra libraries.
tools/check_release then checks each binary's exports and imports against
the original. The layout differs from the original's; the code of every
function is the same.
"""

from __future__ import annotations

import hashlib
import sys
import tomllib
from pathlib import Path

REPO = Path(__file__).resolve().parent
sys.path.insert(0, str(REPO / "tools"))

from stds9 import env, ghidra, hashes, module, pe  # noqa: E402


def win(path: str) -> str:
    """A repo-relative path as the VC6 tools want it."""
    return path.replace("/", "\\")


def cache_file(entry: str) -> str:
    """A "cache:" path (an SDK file in the local cache, never committed) as
    the VC6 tools want it."""
    path = env.CACHE / entry.removeprefix("cache:")
    if not path.is_file():
        sys.exit(f"configure: {path} does not exist; run tools/setup_directx")
    return env.to_windows(path)


def release_build(modules: list[str], out: list[str]) -> tuple[list[str], list[str]]:
    """Add the release build's edges (see the module docstring) to `out`.
    Returns the release targets and the modules left out of it."""
    targets: list[str] = []
    skipped: list[str] = []
    ready: set[str] = set()
    mods = {name: module.load(name) for name in modules}
    with open(REPO / "config" / "release.toml", "rb") as f:
        settings = tomllib.load(f)
    unknown = set(settings) - set(modules)
    if unknown:
        sys.exit(f"configure: config/release.toml names no module: {', '.join(sorted(unknown))}")
    # Dependencies first: a module links the import libraries its imports'
    # release links write.
    order: list[str] = []
    def visit(name: str) -> None:
        if name in order:
            return
        for dep in mods[name].imports:
            visit(dep)
        order.append(name)
    for name in modules:
        visit(name)
    for name in order:
        mod = mods[name]
        units = [u for u in mod.linked if u.kind == "object"]
        if any(u.source and not (u.swapped and u.has_source()) for u in units) or \
                any(dep not in ready for dep in mod.imports):
            skipped.append(name)
            continue
        release = settings.get(name, {})
        original = release.get("original", [])
        missing = set(original) - {u.name for u in units}
        if missing:
            sys.exit(f"configure: {name}: release.original names no unit: {', '.join(sorted(missing))}")
        cfg = [f"config/{name}/{p.name}" for p in sorted(mod.dir.iterdir()) if p.is_file()]
        objs = [f"build/{name}/src/{u.obj_name}" if u.source else f"build/{name}/orig/{u.obj_name}"
                for u in units if u.source or u.name in original]
        res = []
        if pe.load(mod.binary_path()).directories[pe.DIR_RESOURCE][1]:
            res = [f"build/release/res/{name}.res"]
            out += [f"build {res[0]}: extract_res {mod.binary_path()} | tools/extract_res tools/stds9/rsrc.py",
                    f"  module = {name}", ""]
        libs = [f"build/release/lib/{dep}.lib" for dep in mod.imports]
        for dll in release.get("dll_imports", []):
            lib = f"build/release/lib/{Path(dll).stem}.lib"
            libs.append(lib)
            out += [f"build {lib}: stub_implib {mod.binary_path()} | tools/stub_implib",
                    f"  module = {name}", f"  dll = {dll}", ""]
        # Toolchain libraries: the release's own first, then the module's.
        # The C3D objects ask for the static C runtime (LIBC); a module on the
        # DLL runtime (msvcrt.lib) must not mix it in.
        syslibs = [cache_file(lib) if lib.startswith("cache:") else lib
                   for lib in release.get("libs", [])] + mod.libs
        if any(lib.lower() == "msvcrt.lib" for lib in mod.libs):
            syslibs.append("/NODEFAULTLIB:libc.lib")
        binary = f"build/release/system/{Path(mod.binary).name}"
        implib = f"build/release/lib/{name}.lib"
        deffile = mod.dir / f"{name}.def"
        flags = ["/nologo", *mod.link, "/INCREMENTAL:NO", f"/BASE:{mod.base:#x}", f"/OUT:{win(binary)}",
                 f"/IMPLIB:{win(implib)}", f"/MAP:build\\release\\map\\{name}.map",
                 *([f"/DEF:{win(str(deffile.relative_to(REPO)))}"] if deffile.is_file() else []),
                 *[win(o) for o in objs + res + libs], *syslibs]
        out += [
            f"build {binary} | {implib} build/release/lib/{name}.exp build/release/map/{name}.map: "
            f"release_link {' '.join(objs + res + libs)} | {' '.join(cfg)} config/release.toml tools/msvc "
            "tools/stds9/env.py",
            f"  flags = {' '.join(flags)}",
            "",
            f"build build/release/{name}.ok: check_release {binary} | tools/check_release tools/stds9/pe.py",
            f"  module = {name}",
            "",
        ]
        targets += [binary, f"build/release/{name}.ok"]
        ready.add(name)
    return targets, skipped


def check_game() -> None:
    """The game install is there and its binaries are the ones config/ was
    made from (config/game.sha1; DS9.exe as retail, restored if patched)."""
    install = env.game_install()
    if not (install / "system").is_dir():
        sys.exit(f"configure: no game install at {install}; set STDS9_GAME_DIR (README.md)")
    retail = env.game_config().get("retail_ds9", {})
    for rel, digest in hashes.read_list(REPO / "config" / "game.sha1").items():
        if rel == retail.get("file"):
            path, digest = env.original(rel), retail["sha1"]
        else:
            path = install / rel
        if not path.is_file():
            sys.exit(f"configure: {path} is missing")
        if hashlib.sha1(path.read_bytes()).hexdigest() != digest:
            sys.exit(f"configure: {path} is not the version this decompilation is made from (config/game.sha1)")


def main() -> None:
    check_game()
    modules = sorted(p.parent.name for p in (REPO / "config").glob("*/module.toml"))
    tools = sorted(str(p.relative_to(REPO)) for p in (REPO / "tools").rglob("*")
                   if p.is_file() and "__pycache__" not in p.parts)
    # What the delinked objects depend on (tools/delink keys its cache on the same).
    delink_tools = ["tools/delink", *[f"tools/stds9/{m}.py" for m in (
        "coff", "delinked", "env", "ghidra", "hashes", "idata", "libmap", "linkorder", "module",
        "pe", "vc6qsort")]]
    out = [
        "# Generated by configure.py; do not edit.",
        "ninja_required_version = 1.10",
        "",
        "# Ghidra wants several GB of memory: one delink at a time.",
        "pool ghidra",
        "  depth = 1",
        "",
        "# VC6's linker names its temporary files lnk1, lnk2, ... in the Wine",
        "# prefix's one temp directory, so two links at once can take the same",
        "# name (LNK1104). Wine ignores a TEMP set from outside, so links (and",
        "# lib.exe, the same program) run one at a time.",
        "pool vc6link",
        "  depth = 1",
        "",
        "rule configure",
        "  command = ./configure.py",
        "  description = CONFIGURE",
        "  generator = 1",
        "",
        "rule delink",
        "  command = tools/delink $module --out $outdir",
        "  description = DELINK $module",
        "  pool = ghidra",
        "  restat = 1",
        "",
        "rule compile",
        "  command = tools/compile $module $in $out",
        "  description = COMPILE $in",
        "",
        "rule place",
        "  command = tools/place $module $unit $in $out",
        "  description = PLACE $out",
        "",
        "rule implib",
        "  command = tools/implib $in $out",
        "  description = IMPLIB $out",
        "  pool = vc6link",
        "",
        "rule link",
        "  command = tools/msvc link.exe @$out.rsp",
        "  rspfile = $out.rsp",
        "  rspfile_content = $flags",
        "  description = LINK $out",
        "  pool = vc6link",
        "",
        "rule fixheader",
        "  command = tools/fixheader $module $in $out",
        "  description = FIXHEADER $out",
        "",
        "rule compare",
        "  command = tools/compare_image $module $in && touch $out",
        "  description = COMPARE $module",
        "",
        "rule extract_res",
        "  command = tools/extract_res $module $out",
        "  description = RESOURCES $module",
        "",
        "rule stub_implib",
        "  command = tools/stub_implib $module $dll $out",
        "  description = IMPLIB $out",
        "  pool = vc6link",
        "",
        "# The .def lists again exports the objects declare (LNK4197, one per",
        "# name): expected, so not shown.",
        "rule release_link",
        "  command = tools/msvc --hide LNK4197 --hide 'Creating library' link.exe @$out.rsp",
        "  rspfile = $out.rsp",
        "  rspfile_content = $flags",
        "  description = LINK $out",
        "  pool = vc6link",
        "",
        "rule check_release",
        "  command = tools/check_release $module $in && touch $out",
        "  description = CHECK release $module",
        "",
        "build build.ninja: configure configure.py config/release.toml " + " ".join(
            f"config/{m}/module.toml" for m in modules),
        "",
    ]

    implibs: set[str] = set()
    checks = []
    for name in modules:
        mod = module.load(name)
        cfg = [f"config/{name}/{p.name}" for p in sorted(mod.dir.iterdir()) if p.is_file()]
        java = [str(p.relative_to(REPO)) for p in sorted(ghidra.SCRIPTS.glob("*.java"))]
        delinked = [f"build/{name}/orig/{u.obj_name}" for u in mod.linked]
        sources = [u for u in mod.units if u.has_source()]
        def unit_headers(u: module.Unit) -> list[str]:
            """Headers a unit's source may include: its include directories
            (the module's, or its library's), its own directory and those below
            (Src/Res)."""
            cs = module.compile_settings(mod, u)
            own = u.path.parent
            dirs = [module.include_dir(inc, own) for inc in cs.includes]
            found = {p for d in dirs for p in d.resolve().glob("*") if p.is_file()}
            found |= set(own.rglob("*.h"))
            # (Headers outside the checkout, in the cache, by their full path.)
            return sorted(str(p.relative_to(REPO) if p.is_relative_to(REPO) else p)
                          for p in (f.resolve() for f in found))
        for u in sources:
            deps = unit_headers(u) if u.language == "cpp" else sorted(
                str(p.relative_to(REPO)) for p in u.path.parent.glob("*.inc"))
            if u.library:
                deps.append(f"config/{u.library}/library.toml")
            mode = mod.pch_mode(u)
            pch = str(mod.pch_path().relative_to(REPO)) if mode else ""
            if mode == "use":
                deps.append(pch)
            extra_out = f" | {pch}" if mode == "create" else ""
            out += [f"build build/{name}/src/{u.obj_name}{extra_out}: compile {u.path.relative_to(REPO)} | "
                    f"{' '.join(deps + cfg)} tools/compile tools/stds9/env.py", f"  module = {name}", ""]
        for u in mod.linked:
            if u.swapped and not u.has_source():
                sys.exit(f"configure: {name}/{u.name} is swapped but {u.path.relative_to(REPO)} does not exist")
        # A frozen layout links a swapped unit (C++ or assembly) laid out at
        # the original's addresses (tools/place).
        def linked_obj(u: module.Unit) -> str:
            if not u.swapped:
                return f"build/{name}/orig/{u.obj_name}"
            if mod.frozen:
                return f"build/{name}/src/{u.name}.placed.obj"
            return f"build/{name}/src/{u.obj_name}"
        objs = [linked_obj(u) for u in mod.linked]
        for u in mod.linked:
            if u.swapped and mod.frozen:
                out += [f"build build/{name}/src/{u.name}.placed.obj: place build/{name}/src/{u.obj_name} | "
                        f"{' '.join(delinked)} {' '.join(cfg)} tools/place tools/stds9/place.py "
                        f"tools/stds9/coff.py tools/stds9/score.py",
                        f"  module = {name}", f"  unit = {u.name}", ""]
        out += [
            f"build {' '.join(delinked)}: delink | {' '.join(cfg + delink_tools + java)} {mod.binary_path()}",
            f"  module = {name}",
            f"  outdir = build/{name}/orig",
            "",
        ]
        libs = []
        for dep in ([] if mod.frozen else mod.imports):
            lib = f"build/lib/{dep}.lib"
            libs.append(lib)
            if lib not in implibs:
                implibs.add(lib)
                out += [f"build {lib}: implib config/{dep}/{dep}.def | tools/implib tools/stds9/env.py", ""]
        binary = Path(mod.binary).name
        target = f"build/{name}/{binary}"
        stem = target.rsplit(".", 1)[0]
        # A frozen layout links nothing but its own objects, then gets the
        # header fields a normal link writes differently (tools/fixheader).
        linked = f"{stem}.link{Path(binary).suffix}" if mod.frozen else target
        extra = ["/NODEFAULTLIB", f"/ENTRY:{mod.entry.lstrip('_')}"] if mod.frozen else []
        deffile = f"config/{name}/{name}.def"
        flags = ["/nologo", *mod.link, *extra, f"/BASE:{mod.base:#x}", f"/OUT:{win(linked)}",
                 f"/MAP:{win(stem)}.map", *([f"/DEF:{win(deffile)}"] if not mod.frozen else []),
                 *[win(o) for o in objs], *[win(lib) for lib in libs], *([] if mod.frozen else mod.libs)]
        out += [
            f"build {linked} | {stem}.lib {stem}.exp {stem}.map: link {' '.join(objs + libs)} "
            f"| {' '.join(cfg)} tools/msvc tools/stds9/env.py",
            f"  flags = {' '.join(flags)}",
            "",
        ]
        if mod.frozen:
            out += [f"build {target}: fixheader {linked} | {' '.join(cfg)} tools/fixheader tools/stds9/module.py",
                    f"  module = {name}", ""]
        out += [
            f"build build/{name}/compare.ok: compare {target} | {' '.join(cfg + tools)}",
            f"  module = {name}",
            "",
        ]
        checks.append(f"build/{name}/compare.ok")
        # Partial source units still need fresh objects for tools/score even
        # though the relink uses their delinked originals.
        checks += [f"build/{name}/src/{u.obj_name}" for u in sources if not u.swapped]
        # tools/score compares each unit with source against its delinked
        # original, which a module whose units are all swapped never links.
        checks += [f"build/{name}/orig/{u.obj_name}" for u in mod.objects if u.source and u.swapped]

    release, skipped = release_build(modules, out)
    if skipped:
        print(f"configure: no release build for {', '.join(skipped)} (source files not all swapped in)")
    out += ["build release: phony " + " ".join(release), ""]
    out += [f"default {' '.join(checks)}", ""]
    (REPO / "build.ninja").write_text("\n".join(out))
    print(f"configure: wrote build.ninja for {', '.join(modules)} (cache: {env.CACHE})")


if __name__ == "__main__":
    main()
