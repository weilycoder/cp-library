#!/usr/bin/env python3
"""Expand quoted, library-local #include directives in a C++ source file."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"(?:\s*(?://.*)?)$')
INCLUDE_DIRECTIVE_RE = re.compile(
    r'^\s*#\s*include\s*(<[^>]+>|"[^"]+")(?:\s*(?://.*|/\*.*\*/))?$'
)
INCLUDE_GUARD_RE = re.compile(r"^\s*#\s*ifndef\s+([A-Za-z_]\w*)\s*(?://.*)?$")
DEFINE_RE = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\b")
CONDITIONAL_START_RE = re.compile(r"^\s*#\s*(?:if|ifdef|ifndef)\b")
ENDIF_RE = re.compile(r"^\s*#\s*endif\b")
REPOSITORY_URL = "https://github.com/weilycoder/cp-library"


class IncludeExpansionError(Exception):
    """Raised when a local include cannot be expanded safely."""


def strip_include_guard(lines: list[tuple[str, Path, int]]) -> list[tuple[str, Path, int]]:
    """Remove a conventional outer #ifndef/#define include guard."""
    guard_index = next(
        (index for index, (line, _, _) in enumerate(lines) if line.strip()),
        None,
    )
    if guard_index is None:
        return lines

    match = INCLUDE_GUARD_RE.match(lines[guard_index][0].strip())
    if match is None:
        return lines
    guard_name = match.group(1)

    define_index = next(
        (
            index
            for index in range(guard_index + 1, len(lines))
            if lines[index][0].strip()
        ),
        None,
    )
    if define_index is None:
        return lines
    define_match = DEFINE_RE.match(lines[define_index][0].strip())
    if define_match is None or define_match.group(1) != guard_name:
        return lines

    depth = 1
    end_index = None
    for index in range(guard_index + 1, len(lines)):
        directive = lines[index][0].strip()
        if CONDITIONAL_START_RE.match(directive):
            depth += 1
        elif ENDIF_RE.match(directive):
            depth -= 1
            if depth == 0:
                end_index = index
                break

    if end_index is None or any(line.strip() for line, _, _ in lines[end_index + 1 :]):
        return lines

    return [
        item
        for index, item in enumerate(lines)
        if index not in (guard_index, define_index, end_index)
    ]


def include_sort_key(token: str) -> tuple[int, str]:
    """Sort angle-bracket includes before quoted ones, then by header name."""
    return (0 if token.startswith("<") else 1, token[1:-1])


def hoist_includes(lines: list[str]) -> str:
    """Move top-level includes to the file head, sorted and deduplicated.

    Includes inside conditional compilation blocks are left in place so that
    their surrounding conditions still apply.
    """
    includes: dict[str, str] = {}
    body: list[str] = []
    depth = 0

    for line in lines:
        directive = line.strip()
        if CONDITIONAL_START_RE.match(directive):
            depth += 1
        elif ENDIF_RE.match(directive):
            depth = max(depth - 1, 0)
        elif depth == 0:
            match = INCLUDE_DIRECTIVE_RE.match(line.rstrip("\r\n"))
            if match is not None:
                includes.setdefault(match.group(1), directive)
                continue
        body.append(line)

    if not includes:
        return "".join(body)

    first_content = next(
        (index for index, line in enumerate(body) if line.strip()),
        len(body),
    )
    body = body[first_content:]
    header = "".join(
        f"{text}\n"
        for _, text in sorted(
            includes.items(), key=lambda item: include_sort_key(item[0])
        )
    )
    if not body:
        return header

    if not body[-1].endswith(("\n", "\r")):
        body[-1] = f"{body[-1]}\n"
    return f"{header}\n{''.join(body)}"


def expand_includes(source: Path, library_dir: Path, *, sort_includes: bool = True) -> str:
    """Return source text with each quoted include expanded at most once."""
    source = source.resolve()
    library_dir = library_dir.resolve()

    def read_lines(path: Path) -> list[tuple[str, Path, int]]:
        try:
            contents = path.read_text(encoding="utf-8")
        except OSError as exc:
            raise IncludeExpansionError(f"cannot read {path}: {exc}") from exc

        return [
            (line, path, line_number)
            for line_number, line in enumerate(contents.splitlines(keepends=True), 1)
        ]

    lines = read_lines(source)
    included_paths = {source}

    while True:
        for index, (line, path, line_number) in enumerate(lines):
            match = INCLUDE_RE.match(line.rstrip("\r\n"))
            if match is None:
                continue

            include_name = match.group(1)
            candidates = (
                path.parent / include_name,
                library_dir / include_name,
            )
            included_path = next(
                (
                    candidate.resolve()
                    for candidate in candidates
                    if candidate.is_file()
                ),
                None,
            )
            if included_path is None:
                raise IncludeExpansionError(
                    f'{path}:{line_number}: cannot find quoted include "{include_name}"'
                )

            if included_path in included_paths:
                lines.pop(index)
            else:
                included_paths.add(included_path)
                replacement = strip_include_guard(read_lines(included_path))
                if (
                    line.endswith(("\n", "\r"))
                    and replacement
                    and not replacement[-1][0].endswith(("\n", "\r"))
                ):
                    last_line, last_path, last_line_number = replacement[-1]
                    replacement[-1] = (
                        f"{last_line}\n",
                        last_path,
                        last_line_number,
                    )
                lines[index : index + 1] = replacement
            break
        else:
            break

    if sort_includes:
        result = hoist_includes([line for line, _, _ in lines])
    else:
        result = "".join(line for line, _, _ in lines)
    return f"// Source repository: {REPOSITORY_URL}\n{result}"


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Expand each quoted C++ include at most once from a template library.",
        epilog=(
            "Quoted includes are searched relative to the including file, then "
            "in LIBRARY_DIR. Angle-bracket includes (such as <bits/stdc++.h>) "
            "are left unchanged. By default all includes outside conditional "
            "blocks are moved to the top of the result, sorted and deduplicated."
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
    parser.add_argument(
        "--no-sort-includes",
        dest="sort_includes",
        action="store_false",
        help="keep includes where the expanded files place them",
    )
    parser.set_defaults(sort_includes=True)
    args = parser.parse_args()

    try:
        result = expand_includes(
            args.source,
            args.library_dir,
            sort_includes=args.sort_includes,
        )
        if args.output is None:
            sys.stdout.reconfigure(newline="\n")  # type: ignore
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
