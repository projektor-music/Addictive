"""
Creates a new .h/.cpp pair from Projucer-style templates and stages the files in git.

Usage:
    python new_file.py
    python new_file.py --name MySlider --type component --dest src/Graphics/Components
    python new_file.py --name AudioMath --type cpp      --dest src/Core/Util
    python new_file.py --name Constants --type header   --dest src/Core/Util

--type component triggers an interactive config-scaffolding interview (see
docs_old/plans/2026-07-04_new-file-config-scaffolding.md, the plan that built this interview,
since archived): it also generates the matching <Name>Config.h and wires
ConfigKeys.h / ConfigFactory.h / ConfigFactory.cpp.
"""

from __future__ import annotations

import argparse
import datetime
import json
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent

CONFIG_KEYS_PATH = PROJECT_ROOT / 'src' / 'Graphics' / 'Configs' / 'ConfigKeys.h'
CONFIG_FACTORY_H_PATH = PROJECT_ROOT / 'src' / 'Graphics' / 'Configs' / 'ConfigFactory.h'
CONFIG_FACTORY_CPP_PATH = PROJECT_ROOT / 'src' / 'Graphics' / 'Configs' / 'ConfigFactory.cpp'
COLOR_MANAGER_H_PATH = PROJECT_ROOT / 'src' / 'Core' / 'Managers' / 'ColorManager.h'
STATE_COLOR_CONFIG_H_PATH = PROJECT_ROOT / 'src' / 'Graphics' / 'Configs' / 'Shared' / 'StateColorConfig.h'
DEFAULT_SKIN_PATH = PROJECT_ROOT / 'res' / 'Skins' / 'Default.json'


class ScaffoldError(Exception):
    """Raised when an insertion point can't be found with confidence. No files are
    touched when this is raised - see compute_all_edits()."""


# ── Helpers ───────────────────────────────────────────────────────────────────

def ask(prompt: str) -> str:
    print(prompt, end='', flush=True)
    return input().strip()


def get_timestamp() -> str:
    now = datetime.datetime.now()
    hour = now.strftime('%I').lstrip('0') or '12'
    ampm = now.strftime('%p').lower()
    return f"{now.day} {now.strftime('%b %Y')} {hour}:{now.strftime('%M:%S')}{ampm}"


# The file-header banner's author, fixed rather than read from git. It used to come from
# `git config user.name`, which is the GitHub handle "projektor-music" -- so every generated file
# disagreed with the hand-written ones, and by 2026-08-20 the generated form was the majority (47
# files to 28). Settled that day: "Projektor" is the name in the source tree, the handle is for git.
AUTHOR = 'Projektor'


def get_author() -> str:
    """The author name stamped into a new file's header banner. Deliberately not git's user.name."""
    return AUTHOR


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


def _enable_windows_ansi() -> None:
    if sys.platform == 'win32':
        import os
        os.system('')


# ── Templates (plain component / cpp / header — unchanged) ────────────────────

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
    return (f'{hdr}\n\n#pragma once\n'
            f'\n'
            f'//==============================================================================\n'
            f'\n'
            )


# ── Part D — component templates (config wiring only) ─────────────────────────

def template_component_h(name: str, hdr: str, type_enum: str, config_class: str, config_include: str) -> str:
    return (
        f'{hdr}\n\n#pragma once\n\n#include <JuceHeader.h>\n\n'
        f'#include "Graphics/Configs/ConfigKeys.h"\n'
        f'#include "{config_include}"\n\n'
        f'//==============================================================================\n\n'
        f'class {name}  : public juce::Component\n{{\n'
        f'public:\n'
        f'    explicit {name}(ConfigKeys::{type_enum} key);\n'
        f'    ~{name}() override;\n\n'
        f'    void paint (juce::Graphics&) override;\n'
        f'    void resized() override;\n\n'
        f'private:\n'
        f'    const {config_class}& config;\n\n'
        f'    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR ({name})\n'
        f'}};\n'
    )


def template_component_cpp(name: str, hdr: str, type_enum: str, getter_name: str) -> str:
    return (
        f'{hdr}\n\n#include <JuceHeader.h>\n#include "{name}.h"\n\n'
        f'#include "Graphics/Configs/ConfigFactory.h"\n\n'
        f'//==============================================================================\n\n'
        f'{name}::{name}(ConfigKeys::{type_enum} key)\n'
        f'    : config(ConfigFactory::getInstance().{getter_name}(key))\n{{\n}}\n\n'
        f'{name}::~{name}()\n{{\n}}\n\n'
        f'void {name}::paint (juce::Graphics& g)\n{{\n}}\n\n'
        f'void {name}::resized()\n{{\n}}\n'
    )


# ── Part E — config template ───────────────────────────────────────────────────

def template_config_h(name: str, component_name: str, hdr: str, roles: list['ColorRole']) -> str:
    ctor_params = ', '.join(f'ConfigKeys::StateColorType {r.field_name}Key' for r in roles)
    ctor_params = f'{ctor_params}, bool resizes' if ctor_params else 'bool resizes'
    init_list = ', '.join(f'{r.field_name}Key({r.field_name}Key)' for r in roles)
    init_list = f'{init_list}, resizable(resizes)' if init_list else 'resizable(resizes)'

    doc_lines = [f'        {f"@param {r.field_name}Key".ljust(20)} {r.description}' for r in roles]
    doc_lines.append(f'        {"@param resizes".ljust(20)} '
                      f'Whether the element rescales with its parent (true) or keeps a fixed shape (false).')
    doc_block = '\n'.join(doc_lines)

    getters = '\n'.join(
        f'    [[nodiscard]] ConfigKeys::StateColorType get{r.role_name}Key() const {{ return {r.field_name}Key; }}'
        for r in roles
    )
    fields = '\n'.join(f'    ConfigKeys::StateColorType {r.field_name}Key;' for r in roles)

    return (
        f'{hdr}\n\n#pragma once\n\n'
        f'#include "Graphics/Configs/ConfigKeys.h"\n\n'
        f'//==============================================================================\n\n'
        f'/**\n'
        f'    Visual style data for a {component_name}.\n'
        f'\n'
        f'{doc_block}\n'
        f'*/\n'
        f'class {name}\n'
        f'{{\n'
        f'public:\n'
        f'    /**\n'
        f'{doc_block}\n'
        f'    */\n'
        f'    {name}({ctor_params})\n'
        f'        : {init_list}\n'
        f'    {{\n'
        f'    }}\n\n'
        f'{getters}\n'
        f'    [[nodiscard]] bool isResizable() const {{ return resizable; }}\n\n'
        f'private:\n'
        f'{fields}\n'
        f'    bool resizable;\n'
        f'}};\n'
    )


# ── Directory selection (unchanged) ────────────────────────────────────────────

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


# ── Part B — colour picker (numbered list + ANSI swatch) ──────────────────────

def load_skin_colors() -> dict[str, tuple[int, int, int]]:
    """Parses res/Skins/Default.json's Graphics.Colours object into {TypeName: (r,g,b)}."""
    data = json.loads(DEFAULT_SKIN_PATH.read_text(encoding='utf-8'))
    colours = data['Graphics']['Colours']
    return {name: (int(hexval[0:2], 16), int(hexval[2:4], 16), int(hexval[4:6], 16))
            for name, hexval in colours.items()}


def all_color_manager_types() -> list[str]:
    """Parses ColorManager.h's Type enum for the full, authoritative name list (includes
    Transparent, which Default.json deliberately omits)."""
    text = COLOR_MANAGER_H_PATH.read_text(encoding='utf-8')
    match = re.search(r'enum Type[^\n{]*\n\s*\{(.*?)\};', text, re.DOTALL)
    if not match:
        raise ScaffoldError("Could not find 'enum Type { ... };' in ColorManager.h")
    names = []
    for line in match.group(1).splitlines():
        line = line.split('//')[0].strip().rstrip(',').strip()
        if line:
            names.append(line)
    return names


def all_state_color_states() -> list[str]:
    """Parses StateColorConfig.h's State enum for the full, authoritative interaction-state
    list (today Hover/Select; grows additively as new interaction states are added)."""
    text = STATE_COLOR_CONFIG_H_PATH.read_text(encoding='utf-8')
    match = re.search(r'enum class State[^\n{]*\n\s*\{(.*?)\};', text, re.DOTALL)
    if not match:
        raise ScaffoldError("Could not find 'enum class State { ... };' in StateColorConfig.h")
    names = []
    for line in match.group(1).splitlines():
        line = line.split('//')[0].strip().rstrip(',').strip()
        if line:
            names.append(line)
    return names


def print_color_picker(prompt: str, allow_blank_fallback: str | None = None) -> str | None:
    """Numbered list; swatch is a truecolor ANSI block for any name present in
    load_skin_colors(), else '(no swatch)'. Returns the chosen ColorManager::Type name,
    or None if allow_blank_fallback is set and the user left the prompt blank."""
    _enable_windows_ansi()
    types = all_color_manager_types()
    swatches = load_skin_colors()
    print()
    for i, name in enumerate(types, 1):
        if name in swatches:
            r, g, b = swatches[name]
            swatch = f'\x1b[48;2;{r};{g};{b}m  \x1b[0m'
        else:
            swatch = '(no swatch)'
        print(f'  [{i:2}] {swatch} {name}')
    print()
    suffix = f' (blank = {allow_blank_fallback})' if allow_blank_fallback else ''
    choice = ask(f'{prompt}{suffix}: ')
    if not choice:
        if allow_blank_fallback is not None:
            return None
        print('A value is required here.')
        return print_color_picker(prompt, allow_blank_fallback)
    if not choice.isdigit() or not (1 <= int(choice) <= len(types)):
        print(f"Invalid choice '{choice}'")
        return print_color_picker(prompt, allow_blank_fallback)
    return types[int(choice) - 1]


def search_existing_state_color_keys(search: str) -> str | None:
    """Filters existing StateColorType entries by substring match (case-insensitive)."""
    lines = CONFIG_KEYS_PATH.read_text(encoding='utf-8').splitlines()
    blocks, units_marker = parse_type_enum_pools(lines)
    state_color_block = find_enum_block(blocks, 'StateColorType')
    keys = []
    key_re = re.compile(r'^\s*(\w+),')
    for i in range(state_color_block.start_line + 2, state_color_block.end_line):
        m = key_re.match(lines[i])
        if m:
            keys.append(m.group(1))

    matches = [k for k in keys if search.lower() in k.lower()]
    if not matches:
        print('No matches.')
        return None
    print()
    for i, k in enumerate(matches, 1):
        print(f'  [{i:2}] {k}')
    print()
    choice = ask(f'Pick [1-{len(matches)}] (blank = cancel): ')
    if not choice:
        return None
    if not choice.isdigit() or not (1 <= int(choice) <= len(matches)):
        print(f"Invalid choice '{choice}'")
        return search_existing_state_color_keys(search)
    return matches[int(choice) - 1]


# ── Data model ──────────────────────────────────────────────────────────────────

@dataclass
class ColorRole:
    role_name: str                     # e.g. "Background"
    description: str                   # one-line description, used in docs + enum comment
    is_new_key: bool                   # True if this role needs a new StateColorType entry
    key: str                           # resolved StateColorType key name (existing or new)
    base: str | None = None            # ColorManager::Type name (only if is_new_key)
    states: dict[str, str] = field(default_factory=dict)
                                        # StateColorConfig::State name -> ColorManager::Type name.
                                        # States left out resolve to base (see StateColorConfig.h).

    @property
    def field_name(self) -> str:
        return self.role_name[0].lower() + self.role_name[1:]


@dataclass
class ScaffoldPlan:
    name: str                          # class name, e.g. "FooComponent"
    dest: str                          # relative dest dir, e.g. "src/Graphics/Components"
    group: str                         # "Components" or "Units"
    config_dir: str                    # e.g. "src/Graphics/Configs/Components"
    initial_key: str                   # e.g. "Foo"
    roles: list[ColorRole] = field(default_factory=list)
    resizable: bool = False


@dataclass
class Edit:
    file: Path
    insert_after_line: int             # 0-indexed line number in the CURRENT (original) file content
    text: str                          # text to insert, already newline-terminated


@dataclass
class EnumBlock:
    name: str
    start_line: int                    # index of 'enum Name' line
    end_line: int                      # index of the '};' line closing this enum


# ── Part A — interview flow ────────────────────────────────────────────────────

def ask_menu(prompt: str, options: list[str]) -> int:
    print()
    for i, opt in enumerate(options, 1):
        print(f'  [{i}] {opt}')
    print()
    choice = ask(f'{prompt}: ')
    if not choice.isdigit() or not (1 <= int(choice) <= len(options)):
        print(f"Invalid choice '{choice}'")
        return ask_menu(prompt, options)
    return int(choice)


def ask_multi_select(prompt: str, options: list[str]) -> list[int]:
    """Numbered list; returns the 1-indexed picks for a comma-separated input, or an empty
    list if left blank (i.e. base only, no extra states)."""
    print()
    for i, opt in enumerate(options, 1):
        print(f'  [{i}] {opt}')
    print()
    choice = ask(f'{prompt} (comma-separated, blank = base only): ')
    if not choice:
        return []
    picks = []
    for part in choice.split(','):
        part = part.strip()
        if not part.isdigit() or not (1 <= int(part) <= len(options)):
            print(f"Invalid choice '{part}'")
            return ask_multi_select(prompt, options)
        picks.append(int(part))
    return picks


def run_color_role_loop() -> list[ColorRole]:
    roles: list[ColorRole] = []
    state_names = all_state_color_states()
    while True:
        role_name = ask('Colour role name (blank to stop): ')
        if not role_name:
            break
        description = ask('One-line description: ')
        state_picks = ask_multi_select('Which interaction states does this role define a colour for?',
                                        state_names)
        share_choice = ask_menu('Colour key', ['Share an existing key', 'Create a new key'])

        if share_choice == 1:
            search = ask('Search: ')
            key = search_existing_state_color_keys(search) if search else None
            if key is None:
                print('No key selected — falling back to "create new".')
                share_choice = 2
            else:
                roles.append(ColorRole(role_name, description, False, key))
                continue

        # Create a new key
        base = print_color_picker('Pick base color')
        states: dict[str, str] = {}
        for i in state_picks:
            state_name = state_names[i - 1]
            color = print_color_picker(f'Pick {state_name} color', allow_blank_fallback='same as base')
            if color:
                states[state_name] = color
        roles.append(ColorRole(role_name, description, True, '', base, states))
    return roles


def run_component_interview(name: str, dest: str) -> ScaffoldPlan:
    dest_norm = dest.replace('\\', '/').rstrip('/')
    if dest_norm.startswith('src/Graphics/Components'):
        group = 'Components'
    elif dest_norm.startswith('src/Graphics/Units'):
        group = 'Units'
    else:
        choice = ask_menu(f"'{dest}' isn't under Graphics/Components or Graphics/Units — which config group?",
                           ['Components', 'Units'])
        group = 'Components' if choice == 1 else 'Units'

    config_dir = f'src/Graphics/Configs/{group}'

    initial_key = ask(f'Initial key name [{name}]: ') or name

    print(f"\nColour role loop for '{name}' (blank role name ends it):")
    roles = run_color_role_loop()
    for r in roles:
        if r.is_new_key:
            r.key = f'{initial_key}_{r.role_name}'

    resizable = ask('Resizable (rescales with parent)? [y/N]: ').lower().startswith('y')

    print('\n-- Summary --------------------------------------')
    print(f'  Class:        {name}')
    print(f'  Destination:  {dest}')
    print(f'  Config group: {group}')
    print(f'  Initial key:  {initial_key}')
    for r in roles:
        if r.is_new_key:
            states_str = ', '.join(f'{state}={color}' for state, color in r.states.items()) or 'base only'
            print(f'  Role: {r.role_name} (NEW key {r.key}) base={r.base} {states_str}')
        else:
            print(f'  Role: {r.role_name} (shared key {r.key})')
    print(f'  Resizable:    {resizable}')
    print('---------------------------------------------------\n')

    proceed = ask('Proceed? [Y/n]: ')
    if proceed.lower().startswith('n'):
        sys.exit('Aborted.')

    return ScaffoldPlan(name=name, dest=dest, group=group, config_dir=config_dir,
                         initial_key=initial_key, roles=roles, resizable=resizable)


# ── Part C1 — ConfigKeys.h parsing & edits ─────────────────────────────────────

ENUM_DECL_RE = re.compile(r'^\s*enum\s+(\w+)\s*$')
KEY_LINE_RE = re.compile(r'^\s*(\w+),')


def parse_type_enum_pools(lines: list[str]) -> tuple[list[EnumBlock], int]:
    """Returns (all enum blocks in file order, index of the '//Units' marker line)."""
    blocks: list[EnumBlock] = []
    units_marker = None
    i, n = 0, len(lines)
    while i < n:
        if lines[i].strip() == '//Units':
            units_marker = i
        m = ENUM_DECL_RE.match(lines[i])
        if m:
            enum_name = m.group(1)
            brace_line = i + 1
            if brace_line >= n or lines[brace_line].strip() != '{':
                raise ScaffoldError(f"Expected '{{' after 'enum {enum_name}' at ConfigKeys.h:{i + 1}")
            depth = 1
            j = brace_line + 1
            while j < n and depth > 0:
                depth += lines[j].count('{') - lines[j].count('}')
                j += 1
            end_line = j - 1
            if end_line < 0 or '};' not in lines[end_line]:
                raise ScaffoldError(f"Could not find closing '}};' for enum {enum_name} in ConfigKeys.h")
            blocks.append(EnumBlock(enum_name, i, end_line))
            i = end_line + 1
            continue
        i += 1
    if units_marker is None:
        raise ScaffoldError("Could not find '//Units' marker in ConfigKeys.h")
    return blocks, units_marker


def split_pools(blocks: list[EnumBlock], units_marker: int) -> tuple[list[EnumBlock], list[EnumBlock]]:
    components_pool = [b for b in blocks if b.start_line < units_marker]
    units_pool = [b for b in blocks if b.start_line > units_marker]
    for pool_name, pool in (('Components', components_pool), ('Units', units_pool)):
        names = [b.name for b in pool]
        if names != sorted(names):
            raise ScaffoldError(f"{pool_name} enum pool in ConfigKeys.h is not alphabetically sorted: {names}")
    return components_pool, units_pool


def find_enum_block(blocks: list[EnumBlock], name: str) -> EnumBlock:
    for b in blocks:
        if b.name == name:
            return b
    raise ScaffoldError(f"Could not find enum {name} in ConfigKeys.h")


def find_namespace_open(lines: list[str]) -> int:
    for i, l in enumerate(lines):
        if l.strip() == 'namespace ConfigKeys' and i + 1 < len(lines) and lines[i + 1].strip() == '{':
            return i + 1
    raise ScaffoldError("Could not find 'namespace ConfigKeys { ... }' in ConfigKeys.h")


def compute_type_enum_edit(lines: list[str], blocks: list[EnumBlock], units_marker: int,
                            components_pool: list[EnumBlock], units_pool: list[EnumBlock],
                            plan: ScaffoldPlan) -> Edit:
    new_name = f'{plan.name}Type'
    if any(b.name == new_name for b in blocks):
        raise ScaffoldError(f"'{new_name}' already exists in ConfigKeys.h")

    pool = components_pool if plan.group == 'Components' else units_pool
    blank_after_each = plan.group == 'Components'

    prev = None
    for b in pool:
        if b.name < new_name:
            prev = b
        else:
            break

    if prev is not None:
        insert_after = prev.end_line + (1 if blank_after_each else 0)
    elif plan.group == 'Units':
        insert_after = units_marker
    else:
        insert_after = find_namespace_open(lines)

    initial_comment = f'The default {plan.name} configuration'
    text = (
        f'    enum {new_name}\n'
        f'    {{\n'
        f'        {plan.initial_key},  // {initial_comment}\n'
        f'    }};\n'
    )
    if blank_after_each:
        text += '\n'
    return Edit(CONFIG_KEYS_PATH, insert_after, text)


def parse_state_color_groups(lines: list[str], state_color_block: EnumBlock) -> tuple[list[str], dict[str, int]]:
    groups_order: list[str] = []
    last_line: dict[str, int] = {}
    for i in range(state_color_block.start_line + 2, state_color_block.end_line):
        m = KEY_LINE_RE.match(lines[i])
        if not m:
            continue
        key = m.group(1)
        prefix = key.split('_', 1)[0]
        if prefix not in last_line:
            groups_order.append(prefix)
        last_line[prefix] = i
    if groups_order != sorted(groups_order):
        raise ScaffoldError(f"StateColorType groups in ConfigKeys.h are not alphabetically ordered: {groups_order}")
    return groups_order, last_line


def compute_state_color_keys_edit(lines: list[str], blocks: list[EnumBlock], plan: ScaffoldPlan) -> Edit | None:
    new_roles = [r for r in plan.roles if r.is_new_key]
    if not new_roles:
        return None

    state_color_block = find_enum_block(blocks, 'StateColorType')
    groups_order, last_line = parse_state_color_groups(lines, state_color_block)

    new_prefix = plan.initial_key
    if new_prefix in groups_order:
        raise ScaffoldError(f"StateColorType prefix '{new_prefix}' already exists in ConfigKeys.h")

    anchor = state_color_block.start_line + 1  # the '{' line
    for prefix in groups_order:
        if prefix < new_prefix:
            anchor = last_line[prefix]
        else:
            break

    body = ''.join(
        f'        {r.key},  // {r.description}\n'
        for r in new_roles
    )
    return Edit(CONFIG_KEYS_PATH, anchor, body)


def compute_config_keys_edits(plan: ScaffoldPlan) -> list[Edit]:
    lines = CONFIG_KEYS_PATH.read_text(encoding='utf-8').splitlines()
    blocks, units_marker = parse_type_enum_pools(lines)
    components_pool, units_pool = split_pools(blocks, units_marker)

    edits = [compute_type_enum_edit(lines, blocks, units_marker, components_pool, units_pool, plan)]
    state_color_edit = compute_state_color_keys_edit(lines, blocks, plan)
    if state_color_edit is not None:
        edits.append(state_color_edit)
    return edits


def type_to_group_map(plan: ScaffoldPlan) -> dict[str, str]:
    lines = CONFIG_KEYS_PATH.read_text(encoding='utf-8').splitlines()
    blocks, units_marker = parse_type_enum_pools(lines)
    components_pool, units_pool = split_pools(blocks, units_marker)
    mapping = {b.name: 'Components' for b in components_pool}
    mapping.update({b.name: 'Units' for b in units_pool})
    mapping[f'{plan.name}Type'] = plan.group
    return mapping


# ── Part C2 — ConfigFactory.h parsing & edits ──────────────────────────────────

INCLUDE_RE = re.compile(r'^#include "Graphics/Configs/(Components|Units|Shared)/(\w+)\.h"$')
GETTER_DECL_RE = re.compile(r'get(\w+)Config\(ConfigKeys::(\w+) key\);')
SETTER_DECL_RE = re.compile(r'set(\w+)Config\(ConfigKeys::(\w+) key,')
MAP_DECL_RE = re.compile(r'std::map<ConfigKeys::(\w+),\s*(\w+)>\s*(\w+);')


@dataclass
class ConfigTableEntry:
    type_name: str
    class_name: str
    field_name: str


def parse_config_entries(lines: list[str]) -> list[ConfigTableEntry]:
    entries = []
    for l in lines:
        m = MAP_DECL_RE.search(l)
        if m:
            entries.append(ConfigTableEntry(m.group(1), m.group(2), m.group(3)))
    if not entries:
        raise ScaffoldError("Could not find any 'std::map<ConfigKeys::...>' declarations in ConfigFactory.h")
    return entries


def bisect_by_type(pool: list[tuple[str, int]], new_type_name: str, block_label: str) -> int:
    """pool: (type_name, line_idx) pairs for the SAME group as the new entry, in file order.
    Returns insert_after_line. Raises ScaffoldError if pool isn't sorted or is empty with no anchor."""
    names = [t for t, _ in pool]
    if names != sorted(names):
        raise ScaffoldError(f"{block_label} is not alphabetically sorted within its group: {names}")
    if new_type_name in names:
        raise ScaffoldError(f"'{new_type_name}' already present in {block_label}")
    prev_line = None
    for t, idx in pool:
        if t < new_type_name:
            prev_line = idx
        else:
            break
    if prev_line is not None:
        return prev_line
    if not pool:
        raise ScaffoldError(f"{block_label}: target group pool is empty, cannot determine insertion anchor")
    return pool[0][1] - 1


def compute_include_edit(lines: list[str], plan: ScaffoldPlan) -> Edit:
    new_filename = f'{plan.name}Config.h'
    matches = [(m.group(1), m.group(2) + '.h', i) for i, l in enumerate(lines) if (m := INCLUDE_RE.match(l))]
    group_pool = [(fname, i) for grp, fname, i in matches if grp == plan.group]
    filenames = [f for f, _ in group_pool]
    if filenames != sorted(filenames):
        raise ScaffoldError(f"{plan.group} includes in ConfigFactory.h are not alphabetically sorted: {filenames}")
    if new_filename in filenames:
        raise ScaffoldError(f"'{new_filename}' is already included in ConfigFactory.h")

    prev_line = None
    for fname, idx in group_pool:
        if fname < new_filename:
            prev_line = idx
        else:
            break
    if prev_line is None:
        if not group_pool:
            raise ScaffoldError(f"No existing '{plan.group}' includes found in ConfigFactory.h to anchor against")
        prev_line = group_pool[0][1] - 1

    text = f'#include "Graphics/Configs/{plan.group}/{new_filename}"\n'
    return Edit(CONFIG_FACTORY_H_PATH, prev_line, text)


def compute_getter_setter_map_edits(lines: list[str], plan: ScaffoldPlan, type_to_group: dict[str, str]) -> list[Edit]:
    new_type = f'{plan.name}Type'
    new_class = f'{plan.name}Config'
    new_field = plan.name[0].lower() + plan.name[1:] + 'Configs'

    def pool_for(regex: re.Pattern) -> list[tuple[str, int]]:
        pool = []
        for i, l in enumerate(lines):
            m = regex.search(l)
            if m:
                type_name = m.group(2) if regex is not MAP_DECL_RE else m.group(1)
                if type_name == 'StateColorType':
                    continue  # pinned last, never touched
                if type_to_group.get(type_name) == plan.group:
                    pool.append((type_name, i))
        return pool

    getter_pool = pool_for(GETTER_DECL_RE)
    getter_line = bisect_by_type(getter_pool, new_type, 'ConfigFactory.h getter declarations')
    getter_text = f'    [[nodiscard]] const {new_class}& get{plan.name}Config(ConfigKeys::{new_type} key);\n'

    setter_pool = pool_for(SETTER_DECL_RE)
    setter_line = bisect_by_type(setter_pool, new_type, 'ConfigFactory.h setter declarations')
    setter_text = f'    void set{plan.name}Config(ConfigKeys::{new_type} key, const {new_class}& config);\n'

    map_pool = []
    for i, l in enumerate(lines):
        m = MAP_DECL_RE.search(l)
        if m and m.group(1) != 'StateColorType' and type_to_group.get(m.group(1)) == plan.group:
            map_pool.append((m.group(1), i))
    map_line = bisect_by_type(map_pool, new_type, 'ConfigFactory.h private map declarations')
    map_text = f'    std::map<ConfigKeys::{new_type},  {new_class}>  {new_field};\n'

    return [
        Edit(CONFIG_FACTORY_H_PATH, getter_line, getter_text),
        Edit(CONFIG_FACTORY_H_PATH, setter_line, setter_text),
        Edit(CONFIG_FACTORY_H_PATH, map_line, map_text),
    ]


def compute_config_factory_h_edits(plan: ScaffoldPlan, type_to_group: dict[str, str]) -> list[Edit]:
    lines = CONFIG_FACTORY_H_PATH.read_text(encoding='utf-8').splitlines()
    parse_config_entries(lines)  # validates the file has the expected map-declaration shape
    return [compute_include_edit(lines, plan)] + compute_getter_setter_map_edits(lines, plan, type_to_group)


# ── Part C3 — ConfigFactory.cpp parsing & edits ────────────────────────────────

EMPLACE_START_RE = re.compile(r'^\s*(\w+)Configs\.emplace\((\w+),')


def find_matching_close(lines: list[str], start_line: int, open_ch: str, close_ch: str) -> int:
    depth = 0
    started = False
    j = start_line
    n = len(lines)
    while j < n:
        depth += lines[j].count(open_ch) - lines[j].count(close_ch)
        if lines[j].count(open_ch) or lines[j].count(close_ch):
            started = True
        if started and depth == 0:
            return j
        j += 1
    raise ScaffoldError(f"Could not find matching '{close_ch}' starting from line {start_line + 1}")


def scan_emplace_entries(lines: list[str], start: int, end_exclusive: int) -> list[tuple[str, str, int, int]]:
    """Returns (field_root, key, start_line, end_line) tuples within [start, end_exclusive)."""
    entries = []
    i = start
    while i < end_exclusive:
        m = EMPLACE_START_RE.match(lines[i])
        if m:
            end_line = find_matching_close(lines, i, '(', ')')
            entries.append((m.group(1), m.group(2), i, end_line))
            i = end_line + 1
            continue
        i += 1
    return entries


def find_constructor_body(lines: list[str]) -> tuple[int, int]:
    for i, l in enumerate(lines):
        if re.match(r'^ConfigFactory::ConfigFactory\(\)\s*$', l):
            if i + 1 >= len(lines) or lines[i + 1].strip() != '{':
                raise ScaffoldError("Expected '{' after 'ConfigFactory::ConfigFactory()' in ConfigFactory.cpp")
            end = find_matching_close(lines, i + 1, '{', '}')
            return i + 2, end
    raise ScaffoldError("Could not find 'ConfigFactory::ConfigFactory()' body in ConfigFactory.cpp")


def compute_state_color_emplace_edit(lines: list[str], ctor_start: int, ctor_end: int,
                                      plan: ScaffoldPlan) -> Edit | None:
    new_roles = [r for r in plan.roles if r.is_new_key]
    if not new_roles:
        return None

    state_color_entries = [e for e in scan_emplace_entries(lines, ctor_start, ctor_end) if e[0] == 'stateColor']
    groups_order: list[str] = []
    last_line: dict[str, int] = {}
    for _, key, _, end_line in state_color_entries:
        prefix = key.split('_', 1)[0]
        if prefix not in last_line:
            groups_order.append(prefix)
        last_line[prefix] = end_line
    if groups_order != sorted(groups_order):
        raise ScaffoldError(f"stateColorConfigs.emplace groups in ConfigFactory.cpp are not sorted: {groups_order}")

    new_prefix = plan.initial_key
    if new_prefix in groups_order:
        raise ScaffoldError(f"stateColorConfigs group '{new_prefix}' already exists in ConfigFactory.cpp")

    anchor = state_color_entries[0][2] - 1 if state_color_entries else ctor_start - 1
    for prefix in groups_order:
        if prefix < new_prefix:
            anchor = last_line[prefix]
        else:
            break

    lines_out = []
    for r in new_roles:
        if r.states:
            states_literal = ', '.join(f'{{{state}, ColorManager::{color}}}' for state, color in r.states.items())
            ctor_args = f'ColorManager::{r.base}, {{ {states_literal} }}'
        else:
            ctor_args = f'ColorManager::{r.base}'
        lines_out.append(
            f'    stateColorConfigs.emplace({r.key},\n'
            f'        StateColorConfig({ctor_args}));\n'
        )
    text = '\n' + ''.join(lines_out)
    return Edit(CONFIG_FACTORY_CPP_PATH, anchor, text)


def compute_main_emplace_edit(lines: list[str], ctor_start: int, ctor_end: int, plan: ScaffoldPlan,
                               entries: list[ConfigTableEntry], type_to_group: dict[str, str]) -> Edit:
    field_to_type = {e.field_name[:-len('Configs')]: e.type_name for e in entries}

    all_entries = [e for e in scan_emplace_entries(lines, ctor_start, ctor_end) if e[0] != 'stateColor']
    group_pool = []
    for field_root, key, start_line, end_line in all_entries:
        type_name = field_to_type.get(field_root)
        if type_name is None:
            raise ScaffoldError(f"Could not map '{field_root}Configs' back to a ConfigKeys type")
        if type_to_group.get(type_name) == plan.group:
            group_pool.append((type_name, end_line, start_line))

    names = [t for t, _, _ in group_pool]
    if names != sorted(names):
        # The constructor's raw .emplace() call sequence is not required to match
        # ConfigKeys.h's alphabetical order for correctness (map insertion order doesn't
        # matter at runtime) — e.g. menuItemConfigs.emplace precedes menuDropdownConfigs.emplace
        # today, out of alphabetical order, likely because MenuDropdownConfig's constructor
        # references a MenuItemType key. Insert by best-effort bisection and let the
        # unstaged git diff (Part F) catch anything that lands somewhere odd.
        print(f'  note: {plan.group} emplace calls in ConfigFactory.cpp are not fully '
              f'alphabetical ({names}) — inserting by best-effort position; check the diff.')

    new_type = f'{plan.name}Type'
    prev_end = None
    for type_name, end_line, start_line in group_pool:
        if type_name < new_type:
            prev_end = end_line
        else:
            break
    if prev_end is not None:
        anchor = prev_end
    elif group_pool:
        anchor = group_pool[0][2] - 1
    else:
        raise ScaffoldError(f"No existing '{plan.group}' config emplace calls found in ConfigFactory.cpp to anchor against")

    ctor_args = ', '.join(r.key for r in plan.roles)
    ctor_args = f'{ctor_args}, {str(plan.resizable).lower()}' if ctor_args else str(plan.resizable).lower()
    field_name = plan.name[0].lower() + plan.name[1:] + 'Configs'
    text = (
        f'\n    {field_name}.emplace({plan.initial_key},\n'
        f'        {plan.name}Config({ctor_args}));\n'
    )
    return Edit(CONFIG_FACTORY_CPP_PATH, anchor, text)


GETTER_DEF_RE = re.compile(r'^const (\w+)& ConfigFactory::get(\w+)Config\(ConfigKeys::(\w+) key\)$')
SETTER_DEF_RE = re.compile(r'^void ConfigFactory::set(\w+)Config\(ConfigKeys::(\w+) key, const (\w+)& config\)$')


def compute_getter_setter_def_edits(lines: list[str], plan: ScaffoldPlan, type_to_group: dict[str, str]) -> list[Edit]:
    new_type = f'{plan.name}Type'
    new_class = f'{plan.name}Config'
    new_field = plan.name[0].lower() + plan.name[1:] + 'Configs'

    def block_pool(def_re: re.Pattern, type_group_index: int) -> list[tuple[str, int, int]]:
        pool = []
        i = 0
        while i < len(lines):
            m = def_re.match(lines[i])
            if m:
                type_name = m.group(type_group_index)
                end_line = find_matching_close(lines, i + 1, '{', '}')
                if type_name != 'StateColorType' and type_to_group.get(type_name) == plan.group:
                    pool.append((type_name, i, end_line))
                i = end_line + 1
                continue
            i += 1
        return pool

    getter_pool = block_pool(GETTER_DEF_RE, 3)
    getter_names = [t for t, _, _ in getter_pool]
    if getter_names != sorted(getter_names):
        raise ScaffoldError(f"ConfigFactory.cpp getter definitions are not sorted within group: {getter_names}")
    prev_end = None
    for t, s, e in getter_pool:
        if t < new_type:
            prev_end = e
        else:
            break
    if prev_end is not None:
        getter_anchor = prev_end
    elif getter_pool:
        getter_anchor = getter_pool[0][1] - 1
    else:
        raise ScaffoldError("No existing getter definitions found in ConfigFactory.cpp to anchor against")

    setter_pool = block_pool(SETTER_DEF_RE, 2)
    setter_names = [t for t, _, _ in setter_pool]
    if setter_names != sorted(setter_names):
        raise ScaffoldError(f"ConfigFactory.cpp setter definitions are not sorted within group: {setter_names}")
    prev_end = None
    for t, s, e in setter_pool:
        if t < new_type:
            prev_end = e
        else:
            break
    if prev_end is not None:
        setter_anchor = prev_end
    elif setter_pool:
        setter_anchor = setter_pool[0][1] - 1
    else:
        raise ScaffoldError("No existing setter definitions found in ConfigFactory.cpp to anchor against")

    getter_text = (
        f'\nconst {new_class}& ConfigFactory::get{plan.name}Config(ConfigKeys::{new_type} key)\n'
        f'{{\n'
        f'    return {new_field}.at(key);\n'
        f'}}\n'
    )
    setter_text = (
        f'\nvoid ConfigFactory::set{plan.name}Config(ConfigKeys::{new_type} key, const {new_class}& config)\n'
        f'{{\n'
        f'    {new_field}.insert_or_assign(key, config);\n'
        f'}}\n'
    )
    return [
        Edit(CONFIG_FACTORY_CPP_PATH, getter_anchor, getter_text),
        Edit(CONFIG_FACTORY_CPP_PATH, setter_anchor, setter_text),
    ]


def compute_config_factory_cpp_edits(plan: ScaffoldPlan, entries: list[ConfigTableEntry],
                                      type_to_group: dict[str, str]) -> list[Edit]:
    lines = CONFIG_FACTORY_CPP_PATH.read_text(encoding='utf-8').splitlines()
    ctor_start, ctor_end = find_constructor_body(lines)

    edits = []
    sc_edit = compute_state_color_emplace_edit(lines, ctor_start, ctor_end, plan)
    if sc_edit is not None:
        edits.append(sc_edit)
        # Re-scan against the ORIGINAL lines for the main emplace edit — its anchor search
        # only reads lines before ctor_end and doesn't overlap the stateColor edit's insertion
        # point ordering-wise since apply_edits() applies bottom-up against original offsets.
    edits.append(compute_main_emplace_edit(lines, ctor_start, ctor_end, plan, entries, type_to_group))
    edits.extend(compute_getter_setter_def_edits(lines, plan, type_to_group))
    return edits


# ── All-or-nothing computation & write ─────────────────────────────────────────

@dataclass
class NewFile:
    path: Path
    content: str


def compute_all_edits(plan: ScaffoldPlan) -> tuple[list[Edit], list[NewFile]]:
    """Raises ScaffoldError (no files touched) if any insertion point is ambiguous or missing."""
    h_file = PROJECT_ROOT / plan.dest / f'{plan.name}.h'
    cpp_file = PROJECT_ROOT / plan.dest / f'{plan.name}.cpp'
    config_file = PROJECT_ROOT / plan.config_dir / f'{plan.name}Config.h'
    for p in (h_file, cpp_file, config_file):
        if p.exists():
            raise ScaffoldError(f"'{p}' already exists — aborting before touching any file")

    type_to_group = type_to_group_map(plan)
    factory_h_lines = CONFIG_FACTORY_H_PATH.read_text(encoding='utf-8').splitlines()
    entries = parse_config_entries(factory_h_lines)

    edits = []
    edits += compute_config_keys_edits(plan)
    edits += compute_config_factory_h_edits(plan, type_to_group)
    edits += compute_config_factory_cpp_edits(plan, entries, type_to_group)

    timestamp = get_timestamp()
    author = get_author()
    type_enum = f'{plan.name}Type'
    config_class = f'{plan.name}Config'
    config_include = f'Graphics/Configs/{plan.group}/{config_class}.h'
    getter_name = f'get{plan.name}Config'

    new_files = [
        NewFile(h_file, template_component_h(plan.name, header_block(f'{plan.name}.h', timestamp, author),
                                              type_enum, config_class, config_include)),
        NewFile(cpp_file, template_component_cpp(plan.name, header_block(f'{plan.name}.cpp', timestamp, author),
                                                  type_enum, getter_name)),
        NewFile(config_file, template_config_h(config_class, plan.name,
                                                header_block(f'{config_class}.h', timestamp, author),
                                                plan.roles)),
    ]
    return edits, new_files


def apply_edits(path: Path, edits: list[Edit]) -> None:
    lines = path.read_text(encoding='utf-8').splitlines(keepends=True)
    for e in sorted(edits, key=lambda e: e.insert_after_line, reverse=True):
        lines.insert(e.insert_after_line + 1, e.text)
    path.write_text(''.join(lines), encoding='utf-8')


def run_component_scaffold(name: str, dest: str) -> None:
    plan = run_component_interview(name, dest)

    try:
        edits, new_files = compute_all_edits(plan)
    except ScaffoldError as e:
        sys.exit(f'Scaffold aborted, no files touched: {e}')

    for nf in new_files:
        nf.path.parent.mkdir(parents=True, exist_ok=True)
        nf.path.write_text(nf.content, encoding='utf-8')

    edits_by_file: dict[Path, list[Edit]] = {}
    for e in edits:
        edits_by_file.setdefault(e.file, []).append(e)
    for file_path, file_edits in edits_by_file.items():
        apply_edits(file_path, file_edits)

    subprocess.run(['git', '-C', str(PROJECT_ROOT), 'add'] + [str(nf.path) for nf in new_files])

    # ── Part F — output & reminders ──
    print('\nCreated (staged):')
    for nf in new_files:
        print(f'  {nf.path.relative_to(PROJECT_ROOT)}')
    print('\nModified (NOT staged — review with git diff):')
    for file_path in edits_by_file:
        print(f'  {file_path.relative_to(PROJECT_ROOT)}')
    print("\nRemember to update docs/structure.md and docs/conventions.md's \"Coverage\" list.")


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
        print('  [1] JUCE Component  (paint/resized, JUCE_DECLARE_NON_COPYABLE, config-scaffolded)')
        print('  [2] C++ Class       (constructor/destructor pair)')
        print('  [3] Header only     (#pragma once, no .cpp)')
        print()
        choice = ask('Type [1/2/3]: ')
        file_type = {'1': 'component', '2': 'cpp', '3': 'header'}.get(choice)
        if not file_type:
            sys.exit(f"Invalid choice '{choice}'")

    dest = args.dest or pick_dest()

    if file_type == 'component':
        run_component_scaffold(name, dest)
        return

    dest_path = PROJECT_ROOT / dest
    dest_path.mkdir(parents=True, exist_ok=True)

    timestamp = get_timestamp()
    author = get_author()

    h_file = dest_path / f'{name}.h'
    cpp_file = dest_path / f'{name}.cpp'

    if file_type == 'cpp':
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
