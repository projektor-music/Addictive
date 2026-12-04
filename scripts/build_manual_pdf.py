"""
Builds the manual PDF from res/manual/** with pandoc and the Typst engine.

Usage:
    python scripts/build_manual_pdf.py

Reads res/manual/contents.md with the same rule the plugin uses -- a line of two spaces per depth,
"- " and a file name -- concatenates the files in that order into build/manual/manual.md, and renders
"build/manual/Addictive Manual.pdf". Each heading is pushed down by its file's depth, and the band
headings are dropped so an element's bands read as consecutive paragraphs. Images are found in
res/manual/images/ by file name, as the plugin finds them, and sized to the text column.

Needs pandoc and typst on PATH; exits 1 with an install hint when either is missing, and otherwise
with pandoc's own exit code.
"""

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
MANUAL_ROOT = PROJECT_ROOT / 'res' / 'manual'
OUTPUT_DIR = PROJECT_ROOT / 'build' / 'manual'
COMBINED = OUTPUT_DIR / 'manual.md'
PDF = OUTPUT_DIR / 'Addictive Manual.pdf'

CONTENTS_LINE = re.compile(r'^((?:  )*)- (\S+\.md)\s*$')
HEADING = re.compile(r'^(#+) (.*)$')
BAND_HEADING = re.compile(r'^### (Beginner|Advanced|Expert)\s*$')
IMAGE_LINE = re.compile(r'^!\[([^\]]*)\]\(([^)\s]+\.png)\)\s*$')

# A picture this many pixels wide fills the text column; narrower ones keep their proportion of it.
FULL_WIDTH_PIXELS = 1000


def require(tool, hint):
    """Exits 1 with `hint` when `tool` is not on PATH."""
    if shutil.which(tool) is None:
        print(f'error: {tool} was not found on PATH; install it: {hint}', file=sys.stderr)
        sys.exit(1)


def read_contents():
    """The (file name, depth) pairs contents.md lists, in order."""
    files = []
    for line in (MANUAL_ROOT / 'contents.md').read_text(encoding='utf-8').splitlines():
        match = CONTENTS_LINE.match(line)
        if match:
            files.append((match.group(2), len(match.group(1)) // 2))
    return files


def find_file(name):
    """The file called `name` anywhere under res/manual, since the plugin flattens paths."""
    matches = list(MANUAL_ROOT.rglob(name))
    if not matches:
        print(f'error: contents.md names {name}, which does not exist', file=sys.stderr)
        sys.exit(1)
    return matches[0]


def png_width(path):
    """The pixel width a PNG's header records."""
    with open(path, 'rb') as file:
        header = file.read(24)
    return int.from_bytes(header[16:20], 'big')


def sized_image(alt, name):
    """An image line with a width, since Typst would otherwise place a screenshot at its pixel size."""
    percent = min(100, round(100 * png_width(find_file(name)) / FULL_WIDTH_PIXELS))
    return f'![{alt}]({name}){{width={percent}%}}'


def rewrite(text, depth):
    """One file's text with its headings pushed down by `depth` and its band headings dropped."""
    lines = []
    in_fence = False
    for line in text.splitlines():
        # A '#' inside a code block is code, not a heading.
        if line.startswith('```'):
            in_fence = not in_fence
            lines.append(line)
            continue

        if not in_fence:
            if BAND_HEADING.match(line):
                continue

            image = IMAGE_LINE.match(line)
            if image:
                line = sized_image(image.group(1), image.group(2))

            heading = HEADING.match(line)
            if heading:
                line = '#' * min(6, len(heading.group(1)) + depth) + ' ' + heading.group(2)

        lines.append(line)
    return '\n'.join(lines)


def main():
    """Concatenates the manual and runs pandoc over it."""
    require('pandoc', 'https://pandoc.org/installing.html')
    require('typst', 'winget install --id Typst.Typst')

    parts = [rewrite(find_file(name).read_text(encoding='utf-8'), depth) for name, depth in read_contents()]

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    COMBINED.write_text('\n\n'.join(parts) + '\n', encoding='utf-8')

    result = subprocess.run(['pandoc', str(COMBINED), '--from', 'markdown', '--pdf-engine=typst', '--toc',
                             f'--resource-path={os.pathsep.join([str(MANUAL_ROOT), str(MANUAL_ROOT / "images")])}', '--metadata', 'title=Addictive Manual',
                             '-o', str(PDF)],
                            cwd=str(PROJECT_ROOT))

    if result.returncode == 0:
        print(PDF)
    sys.exit(result.returncode)


if __name__ == '__main__':
    main()
