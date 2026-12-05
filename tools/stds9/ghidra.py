"""Running Ghidra headless with the project's private settings directory.

The Ghidra project is a derived artifact, always rebuilt
from the game files plus the committed config. Ghidra refuses project paths
with any component starting with '.', so it cannot live under ~/.cache; it
defaults to /var/tmp/<user>-stds9-ghidra/ (STDS9_GHIDRA_DIR overrides). Edits made in Ghidra are exported back to config/ by a
script; Ghidra is never the source of truth.
"""

from __future__ import annotations

import getpass
import hashlib
import os
import pwd
import subprocess
import sys
import tomllib
from pathlib import Path

from . import env

GHIDRA_HOME = env.CACHE / "ghidra-home"  # XDG_CONFIG_HOME/XDG_CACHE_HOME for Ghidra
# One per checkout: Ghidra locks a project, and worktrees delink side by side.
PROJECTS = Path(os.environ.get("STDS9_GHIDRA_DIR", f"/var/tmp/{getpass.getuser()}-stds9-ghidra/"
                               + hashlib.sha1(str(env.REPO).encode()).hexdigest()[:10]))
DOWNLOADS = env.CACHE / "downloads"
SCRIPTS = env.REPO / "tools" / "ghidra_scripts"


def config() -> dict:
    with open(env.CONFIG / "ghidra.toml", "rb") as f:
        return tomllib.load(f)


def install_dir() -> Path:
    return Path(os.environ.get("GHIDRA_INSTALL_DIR", config()["ghidra"]["install"]))


def app_properties() -> dict[str, str]:
    props = {}
    for line in (install_dir() / "Ghidra" / "application.properties").read_text().splitlines():
        if "=" in line and not line.startswith("#"):
            k, v = line.split("=", 1)
            props[k.strip()] = v.strip()
    return props


def settings_dir() -> Path:
    """Where this Ghidra keeps user settings and extensions when
    XDG_CONFIG_HOME points at GHIDRA_HOME (see support/launch.properties)."""
    p = app_properties()
    # Outside the user's home directory Ghidra names the folder after the
    # user too ("<user>-ghidra"), as in a STDS9_CACHE under /var/tmp. Java
    # takes both the name and the home directory from the password database.
    user = pwd.getpwuid(os.getuid())
    config = (GHIDRA_HOME / "config").resolve()
    app = "ghidra" if config.is_relative_to(Path(user.pw_dir).resolve()) else f"{user.pw_name}-ghidra"
    return config / app / f"ghidra_{p['application.version']}_{p['application.release.name']}"


def ghidra_env() -> dict[str, str]:
    e = dict(os.environ)
    e["XDG_CONFIG_HOME"] = str(GHIDRA_HOME / "config")
    e["XDG_CACHE_HOME"] = str(GHIDRA_HOME / "cache")
    return e


def headless(project: str, args: list[str], **kwargs) -> subprocess.CompletedProcess:
    """Run analyzeHeadless on the project PROJECTS/<project>."""
    exe = install_dir() / "support" / "analyzeHeadless"
    if not exe.is_file():
        sys.exit(f"error: {exe} not found; set GHIDRA_INSTALL_DIR")
    if any(part.startswith(".") for part in PROJECTS.resolve().parts):
        sys.exit(f"error: Ghidra cannot use {PROJECTS}: no path component may start with '.'")
    PROJECTS.mkdir(parents=True, exist_ok=True)
    cmd = [str(exe), str(PROJECTS), project, "-scriptPath", str(SCRIPTS), *args]
    return subprocess.run(cmd, env=ghidra_env(), **kwargs)
