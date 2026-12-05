"""Running VB5 under Wine: `VB5.EXE /make` on a project on the F: drive.

The project must live under env.VB5_DRIVE, the VB5 prefix's F: drive: the
original was built as F:\\Unreal\\EdSrc\\UnrealEd.vbp with VB at F:\\msdev\\vb,
and both paths end up in the executable.
"""

from __future__ import annotations

import subprocess
from pathlib import Path

from . import env


def win_path(path: Path) -> str:
    """The F: path of a file under env.VB5_DRIVE."""
    rel = Path(path).resolve().relative_to(env.VB5_DRIVE.resolve())
    return "F:\\" + str(rel).replace("/", "\\")


# VB limits a form's size to the screen's when it loads it, so the virtual
# screen must be larger than any form (frmMain is 1064 pixels wide).
SCREEN = "2048x1536x24"


def xvfb() -> list[str]:
    return [env.require("xvfb-run"), "-a", "-s", f"-screen 0 {SCREEN}"]


def make(vbp: Path, timeout: int = 900, vb: str = "F:\\msdev\\vb\\VB5.EXE") -> tuple[bool, str]:
    """Build a project. Returns whether VB reported success, and what it
    reported (its /out file, and any .log files it wrote for forms that
    failed to load)."""
    vbp = Path(vbp)
    out = vbp.with_suffix(".out")
    out.unlink(missing_ok=True)
    for log in vbp.parent.glob("*.log"):
        log.unlink()
    env.make_prefix(env.vb5_env())
    cmd = [*xvfb(), env.require("wine"), vb,
           "/make", win_path(vbp), "/out", win_path(out)]
    try:
        subprocess.run(cmd, env=env.vb5_env(), timeout=timeout,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except subprocess.TimeoutExpired:
        return False, f"VB5 did not finish within {timeout} s"
    text = out.read_text(encoding="latin-1") if out.is_file() else "(no output)"
    for log in sorted(vbp.parent.glob("*.log")):
        text += f"\n--- {log.name}\n" + log.read_text(encoding="latin-1")
    return "succeeded" in text, text.strip()
