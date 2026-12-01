"""PlatformIO pre-script: defines CLARITY_VERSION from `git describe` (B-06, H-10).

Format: `git describe --tags --always --dirty`, for example `v2.0-5-gee8ed89-dirty`, or the bare short hash when
there is no tag. Falls back to "unknown" outside a git checkout. CI can override it with -D CLARITY_VERSION=...
"""
import subprocess

Import("env")  # noqa: F821 (provided by PlatformIO)


def describe():
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--always", "--dirty"],
            cwd=env.subst("$PROJECT_DIR"),  # noqa: F821
            capture_output=True,
            text=True,
            check=True,
        )
        return out.stdout.strip() or "unknown"
    except (OSError, subprocess.CalledProcessError):
        return "unknown"


already = any(
    (d[0] if isinstance(d, (list, tuple)) else d) == "CLARITY_VERSION"
    for d in env.get("CPPDEFINES", [])  # noqa: F821
)
if not already:
    env.Append(CPPDEFINES=[("CLARITY_VERSION", env.StringifyMacro(describe()))])  # noqa: F821
