"""Where the project's local caches live, and how to run the VC6 tools under Wine.

Nothing in the cache is ever committed. Every path can be
moved with the STDS9_CACHE environment variable; the default is
~/.cache/stds9. Paths must not contain spaces.
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tomllib
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CONFIG = REPO / "config"
# The source tree: what the original build kept in D:\Unreal_Src338 (and
# D:\C3D, as src/C3D). Paths in module.toml are relative to it.
SRC = REPO / "src"

CACHE = Path(os.environ.get("STDS9_CACHE", Path.home() / ".cache" / "stds9"))
TOOLCHAIN_ROOT = CACHE / "toolchain"
WINEPREFIX = CACHE / "wine"
GAME_COPY = CACHE / "game"
GAME_WINEPREFIX = CACHE / "wine-game"
BIN = CACHE / "bin"  # native helper tools (tools/setup_tools)
# The Visual Basic 5 toolchain (tools/setup_vb5): VB lives in VB5_ROOT/vb,
# which its own prefix maps as F:\msdev\vb, where the original was installed.
VB5_ROOT = CACHE / "vb5"
VB5_PREFIX = CACHE / "wine-vb5"
VB5_DRIVE = VB5_ROOT / "drive-f"  # the prefix's F: drive


def game_config() -> dict:
    with open(CONFIG / "game.toml", "rb") as f:
        return tomllib.load(f)


def game_install() -> Path:
    """The original install. Read only: never modified."""
    default = game_config()["install"]["default"]
    return Path(os.environ.get("STDS9_GAME_DIR", default)).expanduser()


def original(rel: str) -> Path:
    """The original binary at rel (e.g. "system/DS9.exe") as the build matches
    it. That is the install's file, except for DS9.exe: the install carries
    a no-CD patch, and the target is the retail exe, so a
    copy with the retail bytes restored is kept in the cache and returned."""
    import hashlib
    src = game_install() / rel
    r = game_config().get("retail_ds9", {})
    if r.get("file") != rel:
        return src
    out = CACHE / "retail" / Path(rel).name
    if out.is_file() and hashlib.sha1(out.read_bytes()).hexdigest() == r["sha1"]:
        return out
    data = bytearray(src.read_bytes())
    off, retail, patched = r["offset"], bytes.fromhex(r["retail"]), bytes.fromhex(r["patched"])
    if bytes(data[off:off + len(retail)]) == patched:
        data[off:off + len(retail)] = retail
    if hashlib.sha1(data).hexdigest() != r["sha1"]:
        sys.exit(f"error: cannot restore the retail {rel} from {src}")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(bytes(data))
    return out


def toolchain_config() -> dict:
    with open(CONFIG / "toolchain" / "toolchain.toml", "rb") as f:
        return tomllib.load(f)


def vc6_dir() -> Path:
    return TOOLCHAIN_ROOT / toolchain_config()["vc6"]["path"]


def to_windows(path: Path | str) -> str:
    """Turn a Unix path into the path Wine sees through its Z: drive."""
    return "Z:" + str(Path(path).resolve()).replace("/", "\\")


def _wine_base(prefix: Path) -> dict[str, str]:
    env = dict(os.environ)
    env.update(
        WINEPREFIX=str(prefix),
        WINEDEBUG=env.get("WINEDEBUG", "-all"),
        WINEDLLOVERRIDES="mscoree,mshtml=",  # no Mono/Gecko install prompts
    )
    return env


def wine_env(extra: dict[str, str] | None = None) -> dict[str, str]:
    """The environment for the VC6 tools: the toolchain prefix, no debug
    noise, and INCLUDE/LIB pointed at the VC6 tree."""
    vc = vc6_dir()
    env = _wine_base(WINEPREFIX)
    env.update(
        INCLUDE=";".join(to_windows(vc / d) for d in ("INCLUDE", "MFC/INCLUDE")),
        LIB=";".join(to_windows(vc / d) for d in ("LIB", "MFC/LIB")),
    )
    if extra:
        env.update(extra)
    return env


def vb5_config() -> dict:
    with open(CONFIG / "toolchain" / "vb5.toml", "rb") as f:
        return tomllib.load(f)


def vb5_env() -> dict[str, str]:
    """The environment for VB5 and the tools that load its controls: the VB5
    prefix, with Windows' OLEAUT32 over Wine's (tools/setup_vb5)."""
    env = _wine_base(VB5_PREFIX)
    env["WINEDLLOVERRIDES"] = vb5_config()["prefix"]["dll_overrides"]
    return env


def vb5_system() -> Path:
    """The VB5 prefix's folder for 32-bit system files."""
    return VB5_PREFIX / "drive_c" / "windows" / "syswow64"


def game_wine_env() -> dict[str, str]:
    """The environment for running the game: its own prefix, so game runs
    never touch the compiler's."""
    return _wine_base(GAME_WINEPREFIX)


def make_prefix(env: dict[str, str]) -> None:
    prefix = Path(env["WINEPREFIX"])
    if (prefix / "system.reg").is_file():
        return
    prefix.mkdir(parents=True, exist_ok=True)
    subprocess.run([require("wineboot"), "--init"], env=env, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def require(cmd: str) -> str:
    found = shutil.which(cmd)
    if not found:
        sys.exit(f"error: '{cmd}' is not installed")
    return found


def git(*args: str, cwd: Path | None = None) -> str:
    return subprocess.run(
        ["git", *args], cwd=cwd, check=True, capture_output=True, text=True
    ).stdout.strip()


def git_checkout(repo: str, commit: str, dest: Path, sparse: str | None = None) -> None:
    """Make `dest` a detached checkout of `commit`, cloning or fetching as
    needed. With `sparse`, only that directory is checked out."""
    if not (dest / ".git").is_dir():
        dest.parent.mkdir(parents=True, exist_ok=True)
        extra = ["--sparse"] if sparse else []
        git("clone", "--quiet", "--filter=blob:none", "--no-checkout", *extra, repo, str(dest))
    elif git("rev-parse", "HEAD", cwd=dest) == commit:
        return
    else:
        git("fetch", "--quiet", "--filter=blob:none", "origin", commit, cwd=dest)
    if sparse:
        git("sparse-checkout", "set", "--cone", sparse, cwd=dest)
    git("checkout", "--quiet", "--detach", commit, cwd=dest)


def start_wineserver(env: dict[str, str] | None = None) -> None:
    """Keep one wineserver, and the prefix's background services, alive;
    starting them on every call is slow.

    Both outlive the call that starts them and inherit its stdio. If that is
    a pipe (a captured subprocess, `| tail`, a CI log), its reader never sees
    EOF and hangs. So they are started here with stdio on /dev/null before
    any tool runs; later Wine calls find them already running."""
    env = env or wine_env()
    quiet = dict(stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run([require("wineserver"), "-p"], env=env, check=False, **quiet)
    subprocess.run([require("wine"), "wineboot"], env=env, check=False, **quiet)


def native_msvcrt() -> Path:
    """Where the toolchain prefix keeps its 32-bit msvcrt.dll."""
    windows = WINEPREFIX / "drive_c" / "windows"
    return windows / ("syswow64" if (windows / "syswow64").is_dir() else "system32") / "msvcrt.dll"


def vc6_programs() -> list[str]:
    return sorted(p.name for p in (vc6_dir() / "BIN").iterdir() if p.suffix.lower() == ".exe")


def native_msvcrt_problem() -> str | None:
    """Why the VC6 programs would not run on the pinned Windows msvcrt.dll,
    or None. A Wine upgrade puts Wine's own stub back in its place."""
    import hashlib
    want = toolchain_config()["msvcrt"]["sha256"]
    dll = native_msvcrt()
    if not dll.is_file() or hashlib.sha256(dll.read_bytes()).hexdigest() != want:
        return f"{dll} is not the pinned Windows msvcrt.dll"
    user_reg = (WINEPREFIX / "user.reg").read_text(errors="replace") if (WINEPREFIX / "user.reg").is_file() else ""
    for exe in ("cl.exe", "link.exe", "lib.exe"):
        key = f"[Software\\\\Wine\\\\AppDefaults\\\\{exe}\\\\DllOverrides]"
        at = user_reg.find(key)
        if at < 0 or '"msvcrt"="native"' not in user_reg[at:at + 200]:
            return f"{exe} is not set to load the native msvcrt.dll"
    return None


_checked = False


def run_vc6(tool: str, args: list[str], **kwargs) -> subprocess.CompletedProcess:
    """Run a program from the VC6 BIN directory (cl.exe, link.exe, lib.exe, ...)."""
    global _checked
    exe = vc6_dir() / "BIN" / tool
    if not exe.is_file():
        sys.exit(f"error: {exe} is missing; run tools/setup_toolchain")
    if not _checked:
        problem = native_msvcrt_problem()
        if problem:
            sys.exit(f"error: {problem}; run tools/setup_toolchain")
        _checked = True
    return subprocess.run([require("wine"), str(exe), *args], env=wine_env(), **kwargs)


def tool(name: str) -> Path:
    """A native helper tool installed by tools/setup_tools."""
    path = BIN / name
    if not path.is_file():
        sys.exit(f"error: {path} is missing; run tools/setup_tools")
    return path


def map_source_tree(drive: str, name: str, target: Path | None = None) -> None:
    """Make <drive>\\<name> in the toolchain prefix this checkout's source
    tree (or the directory `target` in it), so the compiler sees the paths the original
    build used: they end up in the binaries through __FILE__.
    The link is shared by every worktree; the caller holds
    source_tree_lock() while it compiles."""
    root = CACHE / "srctree"
    root.mkdir(parents=True, exist_ok=True)
    link = root / name
    dest = str(target or SRC)
    if not (link.is_symlink() and os.readlink(link) == dest):
        tmp = root / f".{name}.{os.getpid()}"
        tmp.unlink(missing_ok=True)
        tmp.symlink_to(dest)
        tmp.replace(link)
    dev = WINEPREFIX / "dosdevices" / drive.lower()
    if not (dev.is_symlink() and os.readlink(dev) == str(root)):
        dev.unlink(missing_ok=True)
        dev.symlink_to(root)


def source_tree_lock():
    """An exclusive lock on the shared source drive (see map_source_tree)."""
    import fcntl
    CACHE.mkdir(parents=True, exist_ok=True)
    f = open(CACHE / "srctree.lock", "w")
    fcntl.flock(f, fcntl.LOCK_EX)
    return f
