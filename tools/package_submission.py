#!/usr/bin/env python3
"""Check and package the Group 4 project without build products or credentials."""

import argparse
from pathlib import Path
import re
import tempfile
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile


ROOT = Path(__file__).resolve().parents[1]
INCLUDE = {
    "src": {".cpp", ".h"},
    "tests": {".cpp", ".h", ".sh"},
    "data": {".csv"},
    "model": {".onnx"},
    "slide": {".pptx", ".pdf"},
    "third_party/onnxruntime/include": {".h"},
    "tools": {".py"},
}
TOP_LEVEL = ("Makefile", "README.md", "setup_onnxruntime.sh")


def slide_count(path: Path) -> int:
    with ZipFile(path) as deck:
        return sum(bool(re.fullmatch(r"ppt/slides/slide\d+\.xml", name))
                   for name in deck.namelist())


def files_to_submit() -> list[Path]:
    files = [ROOT / name for name in TOP_LEVEL]
    for folder, suffixes in INCLUDE.items():
        directory = ROOT / folder
        if not directory.is_dir():
            raise FileNotFoundError(f"Missing project directory: {directory}")
        files.extend(path for path in directory.rglob("*")
                     if path.is_file() and not path.is_symlink()
                     and path.suffix.lower() in suffixes)
    files = sorted(set(files))
    for path in files:
        if not path.is_file():
            raise FileNotFoundError(f"Missing required file: {path}")
    return files


def check(files: list[Path]) -> None:
    decks = [path for path in files if path.suffix.lower() == ".pptx"]
    if len(decks) != 1:
        raise ValueError(f"Expected one final PowerPoint, found {len(decks)}")
    count = slide_count(decks[0])
    print(f"PowerPoint slides: {count}", flush=True)
    if not 10 <= count <= 15:
        raise ValueError("Presentation must contain 10–15 slides. Update slide/ first.")

    if not any(path.suffix == ".pdf" for path in files):
        raise ValueError("Missing PDF export in slide/")
    if not any(path.suffix == ".onnx" for path in files):
        raise ValueError("Missing ONNX model in model/")
    if not any(path.parent == ROOT / "src/part4" and path.name == "FinalProject.cpp"
               for path in files):
        raise ValueError("Missing integrated C++ entry point")
    print(f"Project files selected: {len(files)}")
    print("Excluded by the allowlist: Git history, credentials, object files, executables, and ONNX shared libraries.")


def package(files: list[Path], team: int) -> Path:
    name = f"TeamProjectSubmission_Team_{team}"
    destination = ROOT / "dist" / f"{name}.zip"
    destination.parent.mkdir(exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=destination.parent, suffix=".zip", delete=False) as temp:
        temporary = Path(temp.name)
    try:
        with ZipFile(temporary, "w", compression=ZIP_DEFLATED) as archive:
            for path in files:
                archive.write(path, f"{name}/{path.relative_to(ROOT).as_posix()}")
        with ZipFile(temporary) as archive:
            bad_file = archive.testzip()
            if bad_file:
                raise ValueError(f"ZIP verification failed: {bad_file}")
            if len(archive.namelist()) != len(files):
                raise ValueError("ZIP file count differs from selected source files")
        temporary.replace(destination)
    finally:
        temporary.unlink(missing_ok=True)
    print(f"Verified archive: {destination}")
    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--team", type=int, default=4, help="assigned team number (default: 4)")
    parser.add_argument("--check", action="store_true", help="validate without creating a ZIP")
    args = parser.parse_args()
    if args.team <= 0:
        parser.error("team number must be positive")
    try:
        files = files_to_submit()
        check(files)
        if not args.check:
            package(files, args.team)
    except (OSError, ValueError, BadZipFile) as error:
        parser.exit(1, f"Submission check failed: {error}\n")


if __name__ == "__main__":
    main()
