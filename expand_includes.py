#!/usr/bin/env python3
"""Expand quoted, library-local #include directives in a C++ source file."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"(?:\s*(?://.*)?)$')


class IncludeExpansionError(Exception):
    """Raised when a local include cannot be expanded safely."""


def expand_includes(source: Path, library_dir: Path) -> str:
    """Return source text with quoted includes recursively expanded."""
    source = source.resolve()
    library_dir = library_dir.resolve()

    def expand(path: Path, stack: tuple[Path, ...]) -> str:
        if path in stack:
            chain = " -> ".join(str(item) for item in (*stack, path))
            raise IncludeExpansionError(f"cyclic include: {chain}")

        try:
            contents = path.read_text(encoding="utf-8")
        except OSError as exc:
            raise IncludeExpansionError(f"cannot read {path}: {exc}") from exc

        expanded_lines: list[str] = []
        for line_number, line in enumerate(contents.splitlines(keepends=True), 1):
            match = INCLUDE_RE.match(line.rstrip("\r\n"))
            if match is None:
                expanded_lines.append(line)
                continue

            include_name = match.group(1)
            candidates = (
                path.parent / include_name,
                library_dir / include_name,
            )
            included_path = next(
                (candidate.resolve() for candidate in candidates if candidate.is_file()),
                None,
            )
            if included_path is None:
                raise IncludeExpansionError(
                    f'{path}:{line_number}: cannot find quoted include "{include_name}"'
                )

            replacement = expand(included_path, (*stack, path))
            expanded_lines.append(replacement)
            if line.endswith(("\n", "\r")) and replacement and not replacement.endswith(
                ("\n", "\r")
            ):
                expanded_lines.append("\n")

        return "".join(expanded_lines)

    return expand(source, ())


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Recursively expand quoted C++ includes from a template library.",
        epilog=(
            "Quoted includes are searched relative to the including file, then "
            "in LIBRARY_DIR. Angle-bracket includes (such as <bits/stdc++.h>) "
            "are left unchanged."
        ),
    )
    parser.add_argument("source", type=Path, help="C++ source file to expand")
    parser.add_argument(
        "-I",
        "--library-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        metavar="DIR",
        help="root directory for library templates (default: script directory)",
    )
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        help="write the expanded source to this file (default: stdout)",
    )
    args = parser.parse_args()

    try:
        result = expand_includes(args.source, args.library_dir)
        if args.output is None:
            sys.stdout.reconfigure(newline="\n") # type: ignore
            sys.stdout.write(result)
        else:
            args.output.write_text(result, encoding="utf-8", newline="\n")
    except IncludeExpansionError as exc:
        parser.exit(1, f"{parser.prog}: error: {exc}\n")
    except OSError as exc:
        parser.exit(1, f"{parser.prog}: error: {exc}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
