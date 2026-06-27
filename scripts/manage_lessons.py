"""
Add, list, and search entries in docs/lessons.md.

Usage:
    python manage_lessons.py                                             # interactive menu
    python manage_lessons.py --action list
    python manage_lessons.py --action list   --tags cpp
    python manage_lessons.py --action search --query map
    python manage_lessons.py --action add    --tags "cpp clang-tidy" --files "HeaderConfig.h" --desc "..."
"""

import argparse
import datetime
import re
import sys
from pathlib import Path

PROJECT_ROOT  = Path(__file__).parent.parent
LESSONS_FILE  = PROJECT_ROOT / 'docs' / 'lessons.md'


# ── Helpers ───────────────────────────────────────────────────────────────────

def ask(prompt: str) -> str:
    print(prompt, end='', flush=True)
    return input().strip()


def get_entries() -> list[str]:
    text = LESSONS_FILE.read_text(encoding='utf-8')
    blocks = re.split(r'(?=^### \d{4}-\d{2}-\d{2})', text, flags=re.MULTILINE)
    return [b for b in blocks if re.match(r'^### \d{4}-\d{2}-\d{2}', b)]


# ── Actions ───────────────────────────────────────────────────────────────────

def add_lesson(date: str, tags: str, files: str, desc: str):
    if not date:
        date = datetime.date.today().isoformat()
    if not tags:
        tags = ask('Tags (space-separated, no #): ')
    if not files:
        files = ask('Files (comma-separated, or "project-wide"): ')
    if not desc:
        desc = ask('Description: ')

    tag_str = ' '.join(f'#{t}' for t in tags.split() if t)
    entry = f'\n### {date} · {tag_str} · {files}\n{desc}\n'

    with open(LESSONS_FILE, 'a', encoding='utf-8') as f:
        f.write(entry)

    print(f'\nAdded: ### {date} · {tag_str} · {files}')


def show_entries(filter_tag: str = '', query: str = ''):
    entries = get_entries()
    shown = 0

    for entry in entries:
        if filter_tag and not re.search(rf'#{re.escape(filter_tag)}\b', entry):
            continue
        if query and query.lower() not in entry.lower():
            continue
        print(entry.strip())
        print()
        shown += 1

    if shown == 0:
        print('(no matches)')
    else:
        print(f'── {shown} result(s) ──')


# ── Interactive menu ──────────────────────────────────────────────────────────

def interactive_menu():
    while True:
        print()
        print('  [1] Add lesson')
        print('  [2] List all')
        print('  [3] Filter by tag')
        print('  [4] Search by keyword')
        print('  [Q] Quit')
        print()
        choice = ask('Choice: ').upper()

        if choice == '1':
            add_lesson('', '', '', '')
        elif choice == '2':
            show_entries()
        elif choice == '3':
            tag = ask('Tag (without #): ')
            show_entries(filter_tag=tag)
        elif choice == '4':
            kw = ask('Keyword: ')
            show_entries(query=kw)
        elif choice == 'Q':
            sys.exit(0)
        else:
            print('Invalid choice.')


# ── Entry point ───────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(description='Manage docs/lessons.md.')
    parser.add_argument('--action', choices=['add', 'list', 'search'])
    parser.add_argument('--date',  default='')
    parser.add_argument('--tags',  default='')
    parser.add_argument('--files', default='')
    parser.add_argument('--desc',  default='')
    parser.add_argument('--query', default='')
    args = parser.parse_args()

    if args.action == 'add':
        add_lesson(args.date, args.tags, args.files, args.desc)
    elif args.action == 'list':
        show_entries(filter_tag=args.tags)
    elif args.action == 'search':
        show_entries(filter_tag=args.tags, query=args.query)
    else:
        interactive_menu()


if __name__ == '__main__':
    main()
