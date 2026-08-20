"""
Checks every markdown link under docs/ against the filesystem.

Usage:
    python scripts/check_doc_links.py              # whole docs/ tree
    python scripts/check_doc_links.py --details    # list every finding, not just the first 10
    python scripts/check_doc_links.py --list       # what each check does

Exits 1 when anything is found, so it works as a gate. Needs nothing but Python: no build, no
git, so a whole-tree run is instant.

CLAUDE.md requires a link check after any src/ move, because the docs/human-documentation/ tree
mirrors src/ 1:1 and links into it -- a folder reorganisation breaks those links with no compiler
error and no failing test. A 2026-07-06 move left 22 broken links unnoticed for three weeks. Until
this script existed the check was rewritten by hand each time, which is why it kept being skipped.

Existence alone is not enough, and that is established rather than theoretical: a 2026-07-25 pass
reported the tree "0 broken" while the developer was looking at links that did not work. So the
three assertions the documentation process specifies are all made here -- case-exact resolution,
no raw spaces, no `.`/`/` prefix.

Not checked: `#anchor` fragments (the path is resolved, the fragment is ignored) and external
`http(s)://`/`mailto:` targets, which are the internet's business rather than the repo's. A
`](path "title")` target is not parsed as a title either -- nothing in the tree uses that form,
and it would surface as a raw-space finding rather than being silently accepted.

Fenced code blocks are skipped: a link inside a fence is an illustration, not a link -- the
process doc's own "Linking" chapter deliberately shows two *wrong* forms that way. To silence a
live one-off, put `check-doc-links-ignore` on the same line, mirroring check_comments.py's
`check-comments-ignore`.
"""

import argparse
import re
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
DOCS_ROOT = PROJECT_ROOT / 'docs'

SUPPRESS_MARKER = 'check-doc-links-ignore'

CHECKS = {
    'missing':
        'The target does not exist. Either the file moved (see CLAUDE.md on src/ moves) or the '
        'link was written against a path that never existed.',
    'case-mismatch':
        'The target exists but is cased differently on disk. Windows resolves it and GitHub does '
        'not, so this is invisible on the machine that writes it and broken for everyone else.',
    'raw-space':
        'The target contains a raw space, which ends the link early in most renderers. This is '
        'why docs/ folder names use hyphens.',
    'bad-prefix':
        'The target starts with "." or "/" -- a file-relative or absolute path. Every target is a '
        'path from the project root (docs/conventions.md, "Markdown links in docs"), because that '
        'is what Obsidian resolves and what survives being copied between docs of different depths.',
}

# Matches an inline link and an image alike: the leading `!` of an image is outside the match.
LINK_RE = re.compile(r'\]\(([^)]*)\)')
# A run of backticks and its matching closing run -- one inline code span.
CODE_SPAN_RE = re.compile(r'(`+)(?:.*?)\1')
EXTERNAL_PREFIXES = ('http://', 'https://', 'mailto:')

# Directory -> {lowercased name: real name}, so a case-exact walk lists each directory only once.
_listing_cache = {}


class Finding:
    """One failed assertion about one link: which check, where it is, and what to say about it."""

    def __init__(self, check, path, line, message):
        self.check = check
        self.path = path
        self.line = line
        self.message = message


def directory_listing(directory):
    """Lowercased-name -> real-name map for `directory`, cached. Empty when it is not a directory."""
    key = str(directory)
    if key not in _listing_cache:
        try:
            _listing_cache[key] = {entry.name.lower(): entry.name for entry in directory.iterdir()}
        except (OSError, ValueError):
            _listing_cache[key] = {}
    return _listing_cache[key]


def resolve_case_exact(target):
    """Walks `target`'s components from the project root, comparing each against the real directory
    listing rather than asking the filesystem to resolve the whole path.

    Windows is case-insensitive, so Path.exists() cannot tell `Tests/` from `tests/` -- and that
    difference is exactly what breaks a link on GitHub. Walking component by component is what makes
    the mismatch visible, and it also yields the on-disk spelling to print in the message.

    Returns (exists, actual_path_from_project_root_or_None).
    """
    current = PROJECT_ROOT
    actual_parts = []
    for part in target.split('/'):
        if not part or part == '.':
            continue
        real = directory_listing(current).get(part.lower())
        if real is None:
            return False, None
        actual_parts.append(real)
        current = current / real
    return True, '/'.join(actual_parts)


def code_span_ranges(line):
    """(start, end) of every inline code span in `line`.

    Docs about linking quote link syntax as prose -- `](target)` appears six times across the tree
    as a literal example -- and a checker that reports those is 20% signal. Backticked text is code,
    not a link, for the same reason a fenced block is.

    Only a *match start* inside one of these ranges is skipped, never a whole line: an unpaired
    backtick (a code span wrapping onto the next line, which the tree does contain) would otherwise
    swallow a real link sitting after it. Masking a genuine break is the one failure this checker
    cannot afford, since nothing else in the project would surface it.
    """
    return [(m.start(), m.end()) for m in CODE_SPAN_RE.finditer(line)]


def scan(rel_path, text):
    """Collects every finding in one markdown file's `text`, skipping fenced blocks and marked lines."""
    findings = []
    in_fence = False

    for number, line in enumerate(text.split('\n'), start=1):
        if line.lstrip().startswith(('```', '~~~')):
            in_fence = not in_fence
            continue
        if in_fence or SUPPRESS_MARKER in line:
            continue

        spans = code_span_ranges(line)

        for match in LINK_RE.finditer(line):
            if any(start <= match.start() < end for start, end in spans):
                continue

            target = match.group(1).strip()
            if not target or target.startswith('#'):
                continue
            if target.lower().startswith(EXTERNAL_PREFIXES):
                continue

            if ' ' in target:
                findings.append(Finding('raw-space', rel_path, number, f'raw space in "{target}"'))
            if target.startswith(('.', '/')):
                findings.append(Finding('bad-prefix', rel_path, number,
                                        f'not root-relative: "{target}"'))
                continue

            path_part = target.split('#', 1)[0]
            if not path_part:
                continue

            exists, actual = resolve_case_exact(path_part)
            if not exists:
                findings.append(Finding('missing', rel_path, number, f'no such file: "{path_part}"'))
            elif actual != path_part.strip('/'):
                findings.append(Finding('case-mismatch', rel_path, number,
                                        f'"{path_part}" is "{actual}" on disk'))

    return findings


def main():
    parser = argparse.ArgumentParser(description='Check every markdown link under docs/.')
    parser.add_argument('--details', action='store_true',
                        help='List every finding instead of the first 10 per check.')
    parser.add_argument('--list', action='store_true', help='Describe each check and exit.')
    args = parser.parse_args()

    if args.list:
        for name, description in CHECKS.items():
            print(f'\n{name}\n    {description}')
        return

    paths = sorted(DOCS_ROOT.rglob('*.md'))
    if not paths:
        sys.exit(f'No .md files found under {DOCS_ROOT}')

    findings = []
    for path in paths:
        rel = path.relative_to(PROJECT_ROOT).as_posix()
        findings += scan(rel, path.read_text(encoding='utf-8', errors='replace'))

    by_check = {name: [] for name in CHECKS}
    for f in findings:
        by_check[f.check].append(f)

    for name in CHECKS:
        hits = by_check[name]
        if not hits:
            continue
        print(f'\n=== {name} ({len(hits)}) ===')
        shown = hits if args.details else hits[:10]
        for f in shown:
            print(f'  {f.path}:{f.line}  {f.message}')
        if len(hits) > len(shown):
            print(f'  ... and {len(hits) - len(shown)} more (--details to list)')

    print(f'\n{"-" * 62}')
    print(f'{"CHECK":26} {"HITS":>6}')
    print(f'{"-" * 62}')
    for name in CHECKS:
        print(f'{name:26} {len(by_check[name]):>6}')
    print(f'{"-" * 62}')
    print(f'{"TOTAL":26} {len(findings):>6}   ({len(paths)} files, docs/)')

    sys.exit(1 if findings else 0)


if __name__ == '__main__':
    main()
