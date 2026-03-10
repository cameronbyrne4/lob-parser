import sys
from pathlib import Path


def pytest_configure() -> None:
    """
    Ensure local imports work when running pytest from this directory.

    - `lob_viz` lives at the repo root.
    - `pyitch` is built by CMake into `build/debug` (default dev workflow).
    """
    repo_root = Path(__file__).resolve().parents[2]
    build_debug = repo_root / "build" / "debug"

    # Put them at the front so local code wins over any site-packages.
    sys.path.insert(0, str(repo_root))
    if build_debug.exists():
        sys.path.insert(0, str(build_debug))

