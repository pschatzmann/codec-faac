#!/usr/bin/env python3
"""
Downloads the original faac project for the given tag (or branch) into original/faac and
updates the Arduino library (src/ etc.) with the help of create_library.py.

The generation is first tested in a temporary directory: if the tag is not
supported, the previous version is restored and src/ is left unchanged.

Usage: python3 tools/update_original.py faac-3.1.2
       python3 tools/update_original.py --list
"""

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORIGINAL = ROOT / "original" / "faac"
CREATE_LIBRARY = Path(__file__).resolve().parent / "create_library.py"
URL = "https://github.com/FreewareAdvancedAudio/faac.git"


def git(*args) -> str:
    """Executes a git command in original/faac and returns the output"""
    return subprocess.run(["git", "-C", str(ORIGINAL), *args], check=True,
                          stdout=subprocess.PIPE, text=True).stdout.strip()


def list_tags():
    subprocess.run(["git", "-c", "versionsort.suffix=-", "ls-remote", "--tags", "--refs",
                    "--sort=version:refname", URL], check=True)


def create_library(dest: Path):
    subprocess.run([sys.executable, str(CREATE_LIBRARY), "--original", str(ORIGINAL),
                    "--dest", str(dest)], check=True)


def download(tag: str):
    """Checks out the tag; clones the project first if it is missing"""
    # without its own .git, git commands would act on the enclosing repository
    if not (ORIGINAL / ".git").exists():
        ORIGINAL.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["git", "clone", URL, str(ORIGINAL)], check=True)
    if git("status", "--porcelain"):
        sys.exit(f"{ORIGINAL} contains local changes: commit or remove them first")
    git("fetch", URL, tag)
    git("checkout", "--quiet", "--detach", "FETCH_HEAD")


def current_revision() -> str:
    """Current branch name or commit; empty if there is no checkout yet"""
    if not (ORIGINAL / ".git").exists():
        return ""
    name = git("rev-parse", "--abbrev-ref", "HEAD")
    return git("rev-parse", "HEAD") if name == "HEAD" else name


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("tag", nargs="?", help="tag or branch of the original project, e.g. faac-3.1.2 or master")
    group.add_argument("--list", action="store_true", help="list the available tags")
    args = parser.parse_args()

    try:
        if args.list:
            list_tags()
            return
        previous = current_revision()
        download(args.tag)
    except subprocess.CalledProcessError as e:
        sys.exit(f"git failed (exit code {e.returncode}): src/ was not changed")

    try:
        with tempfile.TemporaryDirectory() as tmp:
            create_library(Path(tmp))
    except subprocess.CalledProcessError:
        if previous:
            git("checkout", "--quiet", previous)
        sys.exit(f"Tag {args.tag} is not supported by create_library.py: src/ was not changed")

    create_library(ROOT)
    print(f"Updated to {args.tag} ({git('rev-parse', '--short', 'HEAD')})")


if __name__ == "__main__":
    main()
