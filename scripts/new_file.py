"""
Creates a new .h/.cpp pair from Projucer-style templates and stages the files in git.

Usage:
    python new_file.py
    python new_file.py --name MySlider --type component --dest src/Graphics/Components
    python new_file.py --name AudioMath --type cpp      --dest src/Core/Util
    python new_file.py --name Constants --type header   --dest src/Core/Util
"""

import argparse
import datetime
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent


# ── Helpers ───────────────────────────────────────────────────────────────────

def ask(prompt: str) -> str:
    print(prompt, end='', flush=True)
    return input().strip()


def get_timestamp() -> str:
    now = datetime.datetime.now()
    hour = now.strftime('%I').lstrip('0') or '12'
    ampm = now.strftime('%p').lower()
    return f"{now.day} {now.strftime('%b %Y')} {hour}:{now.strftime('%M:%S')}{ampm}"


def get_author() -> str:
    result = subprocess.run(
        ['git', '-C', str(PROJECT_ROOT), 'config', 'user.name'],
        capture_output=True, text=True, encoding='utf-8'
    )
    return result.stdout.strip() or 'Projektor'


def header_block(filename: str, timestamp: str, author: str) -> str:
    return (
        f'/*\n'
        f'  ==============================================================================\n'
        f'\n'
        f'    {filename}\n'
        f'    Created: {timestamp}\n'
        f'    Author:  {author}\n'
        f'\n'
        f'  ==============================================================================\n'
        f'*/'
    )


# ── Templates ─────────────────────────────────────────────────────────────────

def template_component_h(name: str, hdr: str) -> str:
    return (
        f'{hdr}\n'
        f'\n'
        f'#pragma once\n'
        f'\n'
        f'#include <JuceHeader.h>\n'
        f'\n'
        f'//==============================================================================\n'
        f'/*\n'
        f'*/\n'
        f'\n'
        f'class {name}  : public juce::Component\n'
        f'{{\n'
        f'public:\n'
        f'    {name}();\n'
        f'    ~{name}() override;\n'
        f'\n'
        f'    void paint (juce::Graphics&) override;\n'
        f'    void resized() override;\n'
        f'\n'
        f'private:\n'
        f'    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR ({name})\n'
        f'}};\n'
    )


def template_component_cpp(name: str, hdr: str) -> str:
    return (
        f'{hdr}\n'
        f'\n'
        f'#include <JuceHeader.h>\n'
        f'#include "{name}.h"\n'
        f'\n'
        f'//==============================================================================\n'
        f'\n'
        f'{name}::{name}()\n'
        f'{{\n'
        f'}}\n'
        f'\n'
        f'{name}::~{name}()\n'
        f'{{\n'
        f'}}\n'
        f'\n'
        f'void {name}::paint (juce::Graphics& g)\n'
        f'{{\n'
        f'}}\n'
        f'\n'
        f'void {name}::resized()\n'
        f'{{\n'
        f'}}\n'
    )


def template_cpp_h(name: str, hdr: str) -> str:
    return (
        f'{hdr}\n'
        f'\n'
        f'#pragma once\n'
        f'\n'
        f'//==============================================================================\n'
        f'\n'
        f'class {name}\n'
        f'{{\n'
        f'public:\n'
        f'    {name}();\n'
        f'    ~{name}();\n'
        f'\n'
        f'private:\n'
        f'}};\n'
    )


def template_cpp_cpp(name: str, hdr: str) -> str:
    return (
        f'{hdr}\n'
        f'\n'
        f'#include "{name}.h"\n'
        f'\n'
        f'//==============================================================================\n'
        f'\n'
        f'{name}::{name}()\n'
        f'{{\n'
        f'}}\n'
        f'\n'
        f'{name}::~{name}()\n'
        f'{{\n'
        f'}}\n'
    )


def template_header_h(name: str, hdr: str) -> str:
    return ( f'{hdr}\n\n#pragma once\n'
             f'\n'
             f'//==============================================================================\n'
             f'\n'
    )


# ── Directory selection ───────────────────────────────────────────────────────

def pick_dest() -> str:
    print()
    print('  [1] Existing directory')
    print('  [2] New directory (type path)')
    print()
    mode = ask('Destination mode [1/2]: ')

    if mode == '1':
        src_root = PROJECT_ROOT / 'src'
        dirs = sorted(
            str(p.relative_to(PROJECT_ROOT)).replace('\\', '/')
            for p in src_root.rglob('*')
            if p.is_dir()
        )
        print()
        for i, d in enumerate(dirs, 1):
            print(f'  [{i:2}] {d}')
        print()
        choice = ask(f'Directory [1-{len(dirs)}]: ')
        if not choice.isdigit() or not (1 <= int(choice) <= len(dirs)):
            sys.exit(f"Invalid choice '{choice}'")
        return dirs[int(choice) - 1]

    if mode == '2':
        return ask('New path (relative to project root, e.g. src/Graphics/Components): ')

    sys.exit(f"Invalid choice '{mode}'")


# ── Main ──────────────────────────────────────────────────────────────────────

def main():
    parser = argparse.ArgumentParser(description='Create a new .h/.cpp pair from project templates.')
    parser.add_argument('--name', default='')
    parser.add_argument('--type', choices=['component', 'cpp', 'header'], default='')
    parser.add_argument('--dest', default='')
    args = parser.parse_args()

    name = args.name or ask('Class name: ')

    if args.type:
        file_type = args.type
        print(f'Type: {file_type}')
    else:
        print()
        print('  [1] JUCE Component  (paint/resized, JUCE_DECLARE_NON_COPYABLE)')
        print('  [2] C++ Class       (constructor/destructor pair)')
        print('  [3] Header only     (#pragma once, no .cpp)')
        print()
        choice = ask('Type [1/2/3]: ')
        file_type = {'1': 'component', '2': 'cpp', '3': 'header'}.get(choice)
        if not file_type:
            sys.exit(f"Invalid choice '{choice}'")

    dest = args.dest or pick_dest()

    dest_path = PROJECT_ROOT / dest
    dest_path.mkdir(parents=True, exist_ok=True)

    timestamp = get_timestamp()
    author = get_author()

    h_file = dest_path / f'{name}.h'
    cpp_file = dest_path / f'{name}.cpp'

    if file_type == 'component':
        h_file.write_text(template_component_h(name, header_block(f'{name}.h', timestamp, author)), encoding='utf-8')
        cpp_file.write_text(template_component_cpp(name, header_block(f'{name}.cpp', timestamp, author)), encoding='utf-8')
        subprocess.run(['git', '-C', str(PROJECT_ROOT), 'add', str(h_file), str(cpp_file)])
        print(f'Created: {h_file}')
        print(f'Created: {cpp_file}')

    elif file_type == 'cpp':
        h_file.write_text(template_cpp_h(name, header_block(f'{name}.h', timestamp, author)), encoding='utf-8')
        cpp_file.write_text(template_cpp_cpp(name, header_block(f'{name}.cpp', timestamp, author)), encoding='utf-8')
        subprocess.run(['git', '-C', str(PROJECT_ROOT), 'add', str(h_file), str(cpp_file)])
        print(f'Created: {h_file}')
        print(f'Created: {cpp_file}')

    elif file_type == 'header':
        h_file.write_text(template_header_h(name, header_block(f'{name}.h', timestamp, author)), encoding='utf-8')
        subprocess.run(['git', '-C', str(PROJECT_ROOT), 'add', str(h_file)])
        print(f'Created: {h_file}')


if __name__ == '__main__':
    main()
