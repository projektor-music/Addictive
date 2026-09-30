"""
Writes the enum name tables the console and skins read, one EnumNameTable specialisation per enum.

Run by CMake as a custom command whenever a source header changes; never by hand.

Usage:
    python scripts/generate_enum_names.py --out src/Core/Reflection/Generated/EnumNames.generated.h
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent

CONFIG_KEYS = PROJECT_ROOT / 'src' / 'Graphics' / 'Configs' / 'ConfigKeys.h'
COLOR_MANAGER = PROJECT_ROOT / 'src' / 'Core' / 'Managers' / 'ColorManager.h'
FONT_MANAGER = PROJECT_ROOT / 'src' / 'Core' / 'Managers' / 'FontManager.h'

ENUM_PATTERN = re.compile(r'enum\s+(class\s+)?(\w+)\s*\{([^}]*)\}')


def strip_comments(text: str) -> str:
    """The header text with every /* */ block and // line comment removed."""
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.DOTALL)
    return re.sub(r'//[^\n]*', '', text)


def parse_enums(path: Path) -> list[tuple[str, list[str]]]:
    """Every enum in the header as (name, enumerators), in file order."""
    enums = []

    for match in ENUM_PATTERN.finditer(strip_comments(path.read_text(encoding='utf-8'))):
        values = []

        for item in match.group(3).split(','):
            identifier = item.split('=')[0].strip()
            if identifier:
                values.append(identifier)

        enums.append((match.group(2), values))

    return enums


def find_enum(enums: list[tuple[str, list[str]]], name: str, source: Path) -> list[str]:
    """The enumerators of the enum called `name`; exits 1 when the header has none."""
    for enum_name, values in enums:
        if enum_name == name:
            return values

    print(f'error: enum {name} not found in {source.name}', file=sys.stderr)
    sys.exit(1)


def specialisation(qualified_type: str, qualifier: str, type_name: str, values: list[str]) -> str:
    """One EnumNameTable specialisation, entries aligned in one column."""
    width = max(len(qualifier + value) for value in values) + 1
    lines = [
        'template <>',
        f'struct EnumNameTable<{qualified_type}>',
        '{',
        f'    static constexpr const char* typeName = "{type_name}";',
        f'    static constexpr std::array<EnumName<{qualified_type}>, {len(values)}> entries {{ {{',
    ]

    for value in values:
        lines.append(f'        {{ {(qualifier + value + ",").ljust(width)} "{value}" }},')

    lines += ['    } };', '};', '']
    return '\n'.join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description='Writes the generated enum name tables.')
    parser.add_argument('--out', required=True, help='The header to (re)write.')
    args = parser.parse_args()

    blocks = []

    for name, values in parse_enums(CONFIG_KEYS):
        blocks.append(specialisation(f'ConfigKeys::{name}', 'ConfigKeys::', name, values))

    color_values = find_enum(parse_enums(COLOR_MANAGER), 'Type', COLOR_MANAGER)
    blocks.append(specialisation('ColorManager::Type', 'ColorManager::', 'ColorType', color_values))

    font_values = find_enum(parse_enums(FONT_MANAGER), 'Type', FONT_MANAGER)
    blocks.append(specialisation('FontManager::Type', 'FontManager::', 'FontType', font_values))

    header = '\n'.join([
        '// Generated from ConfigKeys.h, ColorManager.h and FontManager.h by generate_enum_names.py. Do not edit.',
        '#pragma once',
        '',
        '#include "Graphics/Configs/ConfigKeys.h"',
        '#include "Core/Managers/ColorManager.h"',
        '#include "Core/Managers/FontManager.h"',
        '',
        '#include <array>',
        '',
    ]) + '\n' + '\n'.join(blocks)

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(header, encoding='utf-8')


if __name__ == '__main__':
    main()
