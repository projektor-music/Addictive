"""
Checks src/ against the "Code comments" convention in docs/conventions.md.

Usage:
    python scripts/check_comments.py                     # whole tree
    python scripts/check_comments.py --details           # list every finding, not just the first 10
    python scripts/check_comments.py --since main        # only files changed since a git ref
    python scripts/check_comments.py --check no-block-class,empty-stub
    python scripts/check_comments.py --list              # what each check does

Exits 1 when anything is found, so it works as a gate. Needs nothing but Python and (for
--since) git: no build, no clang-tidy, no claude CLI, so a whole-tree run is instant.

This covers only the mechanically-decidable half of the convention. Whether a block actually
states the *contract*, whether a comment is contract or implementation, which of the six
contract dimensions apply, and whether prose is history belonging in the mirrored
human-documentation doc are all judgment calls -- they live in CLAUDE.md's "Code comments --
the judgment half" instead. A clean run here is not evidence that the comments are any good.

To silence a deliberate exception, put `check-comments-ignore` in a comment on the same line.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).parent.parent
SRC_ROOT = PROJECT_ROOT / 'src'

SUPPRESS_MARKER = 'check-comments-ignore'

CHECKS = {
    'banned-citation':
        'A comment whose meaning depends on opening another file (a docs path, a .md name, a '
        'section sign, "the plan", "Known Issues"). Match is on bare words, not paths: a pattern '
        'looking only for "docs/plans" misses "resizes plan §4.2".',
    'empty-stub':
        'A /* */ or /** */ block with nothing in it. Fill it or delete it.',
    'no-block-class':
        'A class or struct declared in a header with no /** */ block above it. Applies to private '
        'nested types too.',
    'missing-asterisk':
        'A prose block sits directly above a declaration but opens with /* instead of /**, so '
        'Doxygen and CLion Quick Documentation both ignore it. One asterisk decides whether the '
        'text is visible at a call site.',
    'trailing-outside-enum':
        'A comment trailing on the same line as code, outside an enum list. Enumerators are the '
        'one carve-out; everywhere else the comment goes on its own line above.',
    'param-on-class':
        '@param on a class block. It belongs on the constructor only -- one source of truth, and '
        '@param on a class is not standard Doxygen anyway.',
    'param-name-mismatch':
        'An @param names something absent from the signature it documents -- usually a parameter '
        'renamed without updating its comment.',
    'no-block-method':
        'A non-trivial method or constructor declared without a /** */ block. One-line inline '
        'accessors, bare JUCE overrides, destructors, and =default/=delete are exempt.',
}

# JUCE virtuals documented upstream in the framework itself -- overriding one adds no contract of
# its own, so it needs no block here. Only names that are unambiguously JUCE's.
JUCE_OVERRIDES = {
    'paint', 'paintOverChildren', 'resized', 'moved', 'parentSizeChanged', 'visibilityChanged',
    'lookAndFeelChanged', 'mouseDown', 'mouseUp', 'mouseDrag', 'mouseMove', 'mouseEnter',
    'mouseExit', 'mouseDoubleClick', 'mouseWheelMove', 'keyPressed', 'focusGained', 'focusLost',
    'buttonClicked', 'buttonStateChanged', 'sliderValueChanged', 'sliderDragStarted',
    'sliderDragEnded', 'timerCallback', 'valueChanged', 'parameterChanged',
    'parameterValueChanged', 'parameterGestureChanged', 'handleAsyncUpdate', 'actionListenerCallback',
    'changeListenerCallback', 'visibleAreaChanged', 'runTest', 'initialise', 'shutdown',
    'getApplicationName', 'getApplicationVersion',
    # juce::AudioProcessor's pure-virtual surface.
    'prepareToPlay', 'releaseResources', 'processBlock', 'createEditor', 'hasEditor',
    'acceptsMidi', 'producesMidi', 'isMidiEffect', 'getTailLengthSeconds', 'getNumPrograms',
    'getCurrentProgram', 'setCurrentProgram', 'getProgramName', 'changeProgramName',
    'getStateInformation', 'setStateInformation', 'isBusesLayoutSupported', 'getName',
}

# Singleton accessor mandated for every Manager by docs/conventions.md -- the pattern is the
# documentation, so repeating it on each Manager would be pure boilerplate.
BOILERPLATE_METHODS = {'getInstance'}

# Never a function name. Catches control flow that resembles a call, plus the type keywords a
# malformed parse can land on when a declaration is really a data member.
CPP_NON_NAMES = {
    'if', 'for', 'while', 'switch', 'return', 'sizeof', 'catch', 'else', 'do',
    'void', 'int', 'bool', 'char', 'float', 'double', 'auto', 'unsigned', 'signed',
    'short', 'long', 'const', 'constexpr', 'static', 'virtual', 'inline', 'explicit',
}

BANNED_CITATION = re.compile(
    r'docs/'
    r'|\.md\b'
    r'|§'
    r'|\bplans?\b'
    r'|\bchapters?\b'
    r'|\bknown issues\b'
    r'|\bgrilling\b',
    re.IGNORECASE)

DECL_START = re.compile(r'^\s*(?:template\s*<[^>]*>\s*)?(class|struct|enum\s+class|enum)\s+'
                        r'(?:\w+\s+)?(\w+)')
NODISCARD = r'(?:\[\[nodiscard\]\]\s*)?'
QUALIFIERS = r'(?:(?:static|virtual|explicit|inline|constexpr|friend)\s+)*'


class Finding:
    __slots__ = ('check', 'path', 'line', 'message')

    def __init__(self, check, path, line, message):
        self.check = check
        self.path = path
        self.line = line
        self.message = message


def split_comment(line, in_block):
    """Split a source line into (code, comment, still_in_block).

    String literals are blanked first so a "//" or "/*" inside one is never mistaken for a
    comment. Only the first comment opener on a line is honoured, which is enough for this
    codebase's style and avoids a full tokenizer.
    """
    if in_block:
        end = line.find('*/')
        if end == -1:
            return '', line, True
        return line[end + 2:], line[:end + 2], False

    blanked = re.sub(r'"(?:[^"\\]|\\.)*"', lambda m: '"' + ' ' * (len(m.group(0)) - 2) + '"', line)
    blanked = re.sub(r"'(?:[^'\\]|\\.)'", "' '", blanked)

    line_pos = blanked.find('//')
    block_pos = blanked.find('/*')

    if block_pos != -1 and (line_pos == -1 or block_pos < line_pos):
        end = blanked.find('*/', block_pos + 2)
        if end == -1:
            return line[:block_pos], line[block_pos:], True
        return line[:block_pos] + line[end + 2:], line[block_pos:end + 2], False
    if line_pos != -1:
        return line[:line_pos], line[line_pos:], False
    return line, '', False


def preceding_block(lines, index):
    """Classify the comment block directly above lines[index].

    Returns 'doxygen', 'prose', or None. Blank lines between the block and the declaration are
    tolerated -- the convention is about the documentation existing, not its exact spacing.
    """
    # The `//====` separator is mandated between the includes and the first declaration; it is
    # punctuation, not documentation, so skip it (and any blank lines) when looking upward.
    i = index - 1
    while i >= 0 and (not lines[i].strip() or re.match(r'^\s*//=+\s*$', lines[i])):
        i -= 1

    # A template head on its own line belongs to the declaration below it, so the block sits above it.
    if i >= 0 and re.match(r'^\s*template\s*<.*>\s*$', lines[i]):
        i -= 1
        while i >= 0 and not lines[i].strip():
            i -= 1
    if i < 0:
        return None

    stripped = lines[i].strip()
    if stripped.startswith('//'):
        return 'line-prose'
    if not stripped.endswith('*/'):
        return None

    # Walk back to the opener of this block.
    j = i
    while j >= 0 and '/*' not in lines[j]:
        j -= 1
    if j < 0:
        return None
    opener = lines[j][lines[j].index('/*'):]
    if re.match(r'^/\*\*+/\s*$', opener.strip()):
        return None
    return 'doxygen' if opener.startswith('/**') else 'block-prose'


def is_file_header(lines, block_start):
    """The Projucer-style banner at the very top of every file (filename, date, author) is
    mandated separately by docs/conventions.md and is not a declaration's doc block."""
    for k in range(block_start):
        if lines[k].strip():
            return False
    return True


def scan(rel_path, text, wanted):
    lines = text.split('\n')
    findings = []
    is_header = rel_path.endswith('.h')

    def add(check, lineno, message):
        if check not in wanted:
            return
        if SUPPRESS_MARKER in lines[lineno - 1]:
            return
        findings.append(Finding(check, rel_path, lineno, message))

    # --- line-oriented pass: citations, trailing comments, empty stubs, structure tracking ---
    in_block = False
    block_start = 0
    block_text = []

    brace = 0
    enum_depth = 0          # brace depth of the enum body we are inside; 0 when not in one
    pending_enum = False    # saw `enum X`, still waiting for its `{`
    class_stack = []        # [(name, body_depth)]
    pending_class = None    # class name seen, its `{` not yet reached

    for i, raw in enumerate(lines, 1):
        was_in_block = in_block
        code, comment, in_block = split_comment(raw, in_block)

        # --- comment content ---
        if comment:
            if not was_in_block and comment.lstrip().startswith('/*'):
                block_start = i
                block_text = [comment]
            elif was_in_block:
                block_text.append(comment)

            if BANNED_CITATION.search(comment):
                add('banned-citation', i, comment.strip()[:72])

            if was_in_block and not in_block:
                joined = '\n'.join(block_text)
                body = re.sub(r'^/\*+|\*+/$', '', joined.strip()).strip(' \t\n*')
                if not body and not is_file_header(lines, block_start - 1):
                    add('empty-stub', block_start, 'empty comment block')
            elif not was_in_block and not in_block and comment.lstrip().startswith('/*'):
                body = re.sub(r'^/\*+|\*+/$', '', comment.strip()).strip(' \t\n*')
                if not body:
                    add('empty-stub', i, 'empty comment block')

        # --- trailing comment placement ---
        if (comment.lstrip().startswith('//') and code.strip()
                and enum_depth == 0 and not pending_enum):
            add('trailing-outside-enum', i, raw.strip()[:72])

        if not code.strip():
            continue

        # --- declaration tracking ---
        m = DECL_START.match(code)
        if m and not code.rstrip().endswith(';'):
            kind, name = m.group(1), m.group(2)
            if kind.startswith('enum'):
                pending_enum = True
            else:
                pending_class = name
                # Applies in .cpp files too, not just headers: a file-local class (the unit-test
                # classes, FixedSizeHarness) still has a contract for whoever maintains it.
                state = preceding_block(lines, i - 1)
                if state is None:
                    add('no-block-class', i, name)
                elif state == 'block-prose':
                    add('missing-asterisk', i, f'{name}: block opens /* not /**')
                elif state == 'line-prose':
                    add('missing-asterisk', i, f'{name}: documented with //, needs /** */')

        opened = code.count('{')
        closed = code.count('}')

        if pending_class and opened:
            class_stack.append((pending_class, brace + 1))
            pending_class = None

        brace += opened - closed

        if pending_enum and opened:
            enum_depth = brace
            pending_enum = False
        elif enum_depth and brace < enum_depth:
            enum_depth = 0

        while class_stack and brace < class_stack[-1][1]:
            class_stack.pop()

        # --- method / constructor declarations ---
        # Must be at class *member* level -- brace depth equal to the class body's own depth.
        # Without that, every `;`-terminated statement inside a method body (`expect(...)`,
        # `beginTest(...)`) reads as a declaration; that alone accounted for 209 false positives.
        # In a .cpp this then only fires inside a file-local class body, since an out-of-line
        # definition (`void Foo::bar() { ... }`) is not `;`-terminated at its signature line.
        at_member_level = class_stack and brace == class_stack[-1][1]
        if at_member_level and enum_depth == 0 and code.rstrip().endswith(';'):
            name = method_name(code, class_stack[-1][0])
            if name and preceding_block(lines, i - 1) is None:
                add('no-block-method', i, name)

    # --- whole-text pass: @param placement and names ---
    # BLOCK is tempered so it can never span past its own `*/`. A plain `(.*?)` backtracks across
    # block boundaries when the tail fails to match, silently pairing one block's @param list with
    # a later declaration's signature -- which is exactly how StateColorConfig.h read as a
    # mismatch when its two are in fact identical.
    block = r'/\*\*((?:(?!\*/).)*?)\*/'

    for m in re.finditer(block + r'\s*(?:template\s*<[^>]*>\s*)?(?:class|struct)\s+\w',
                         text, re.S):
        if '@param' in m.group(1):
            add('param-on-class', text[:m.start()].count('\n') + 1, 'class block carries @param')

    # The parameter list may hold one level of nested parentheses, so a `std::function<void()>`
    # parameter does not end the list at its own `()`.
    for m in re.finditer(block + r'\s*(?P<decl>[^;{}()]*?\((?:[^;{}()]|\([^;{}()]*\))*\))', text, re.S):
        documented = re.findall(r'@param\s+(\w+)', m.group(1))
        if not documented:
            continue
        params = m.group('decl')
        # A function-pointer alias's first parenthesised group is `(*)`, not its parameter list, so
        # the list is the one FOLLOWING the match rather than anything inside it. Without this every
        # name on `using Painter = void (*)(Graphics& g, ...)` reads as a ghost.
        if re.search(r'\(\s*\*\s*\)$', params.strip()):
            following = re.match(r'\s*\((?P<params>[^;{}]*?)\)', text[m.end('decl'):], re.S)
            params = following.group('params') if following else ''
        else:
            params = params[params.index('(') + 1:params.rindex(')')]
        actual = set(re.findall(r'(\w+)\s*(?:=[^,]*?)?\s*(?:,|$)', params))
        ghost = [p for p in documented if p not in actual]
        if ghost:
            add('param-name-mismatch', text[:m.start()].count('\n') + 1,
                f'documented but not in signature: {", ".join(sorted(set(ghost)))}')

    return findings


def method_name(code, enclosing_class):
    """Return the name of a function declaration worth documenting, or None.

    Exempt: one-line inline bodies (they never end in `;`, so they never reach here), =default,
    =delete, destructors, bare JUCE overrides, and the mandated getInstance() singleton accessor.
    """
    body = code.strip().rstrip(';').strip()
    if '(' not in body or ')' not in body:
        return None
    if re.search(r'=\s*(default|delete|0)\s*$', body):
        return None
    if body.lstrip().startswith('~'):
        return None
    if re.match(r'^(?:public|private|protected|using|friend|typedef)\b', body):
        return None

    # The name is the identifier before the first paren at angle-bracket depth 0. Without the
    # depth check, `std::function<void()> onBack;` -- a data member -- reads as a method called
    # "void", because its first `(` belongs to the template argument, not a parameter list.
    open_paren = -1
    angle = 0
    for pos, ch in enumerate(body):
        if ch == '<':
            angle += 1
        elif ch == '>':
            angle = max(0, angle - 1)
        elif ch == '(' and angle == 0:
            open_paren = pos
            break
    if open_paren == -1:
        return None

    head = body[:open_paren]
    m = re.search(r'(\w+)\s*$', head)
    if not m:
        return None
    name = m.group(1)
    if name in CPP_NON_NAMES:
        return None

    if name in JUCE_OVERRIDES or name in BOILERPLATE_METHODS:
        return None
    # A constructor with no parameters carries no @param and states nothing a caller needs.
    if name == enclosing_class and not body[open_paren + 1:body.rindex(')')].strip():
        return None
    if not re.match(r'^' + NODISCARD + QUALIFIERS + r'[\w:<>,\*&\[\]\s~]*$', head):
        return None
    return name


def is_generated(path):
    """True for build output under a Generated folder, which is written by a script and never by hand."""
    return 'Generated' in path.relative_to(PROJECT_ROOT).parts


def files_since(ref):
    try:
        out = subprocess.run(['git', 'diff', '--name-only', ref],
                             cwd=str(PROJECT_ROOT), capture_output=True, text=True, check=True)
    except (subprocess.CalledProcessError, FileNotFoundError) as exc:
        sys.exit(f'Could not diff against "{ref}": {exc}')
    paths = []
    for name in out.stdout.split('\n'):
        name = name.strip()
        if name.startswith('src/') and name.endswith(('.h', '.cpp')):
            path = PROJECT_ROOT / name
            if path.exists() and not is_generated(path):
                paths.append(path)
    return paths


def main():
    parser = argparse.ArgumentParser(
        description="Check src/ against docs/conventions.md's \"Code comments\" section.")
    parser.add_argument('--since', metavar='REF',
                        help='Only files changed since this git ref (e.g. main).')
    parser.add_argument('--check', metavar='NAMES',
                        help='Comma-separated subset of checks to run.')
    parser.add_argument('--details', action='store_true',
                        help='List every finding instead of the first 10 per check.')
    parser.add_argument('--list', action='store_true', help='Describe each check and exit.')
    args = parser.parse_args()

    if args.list:
        for name, description in CHECKS.items():
            print(f'\n{name}\n    {description}')
        return

    wanted = set(CHECKS)
    if args.check:
        wanted = {c.strip() for c in args.check.split(',') if c.strip()}
        unknown = wanted - set(CHECKS)
        if unknown:
            sys.exit(f'Unknown check(s): {", ".join(sorted(unknown))}\n'
                     f'Known: {", ".join(CHECKS)}')

    if args.since:
        paths = files_since(args.since)
        scope = f'changed since {args.since}'
    else:
        paths = [p for p in sorted(SRC_ROOT.rglob('*.h')) + sorted(SRC_ROOT.rglob('*.cpp'))
                 if not is_generated(p)]
        scope = 'src/'

    if not paths:
        print(f'No .h/.cpp files to check ({scope}).')
        return

    findings = []
    for path in paths:
        rel = path.relative_to(PROJECT_ROOT).as_posix()
        findings += scan(rel, path.read_text(encoding='utf-8', errors='replace'), wanted)

    by_check = {name: [] for name in CHECKS if name in wanted}
    for f in findings:
        by_check[f.check].append(f)

    for name in CHECKS:
        hits = by_check.get(name)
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
        if name in by_check:
            print(f'{name:26} {len(by_check[name]):>6}')
    print(f'{"-" * 62}')
    print(f'{"TOTAL":26} {len(findings):>6}   ({len(paths)} files, {scope})')

    if findings:
        print('\nMechanical checks only -- a clean run is not evidence the comments are good.')
        print('See docs/conventions.md "Code comments" and CLAUDE.md "the judgment half".')
    sys.exit(1 if findings else 0)


if __name__ == '__main__':
    main()
