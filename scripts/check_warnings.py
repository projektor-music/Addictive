"""
Runs clang-tidy on C++ files changed since the main branch (or another ref),
then calls Claude to judge each warning and write a dated fix plan.

Usage:
    python scripts/check_warnings.py                  # diff against main
    python scripts/check_warnings.py --all            # every .h/.cpp under src/ (first run)
    python scripts/check_warnings.py --since HEAD~3   # last 3 commits
    python scripts/check_warnings.py --since HEAD     # unstaged changes only

Dependencies:
    clang-tidy  -- bundled with CLion at:
                   C:\\Program Files\\JetBrains\\CLion*\\bin\\clang\\win\\x64\\bin\\clang-tidy.exe
                   or install LLVM from https://llvm.org/releases/
    cmake       -- bundled with CLion at:
                   C:\\Program Files\\JetBrains\\CLion*\\bin\\cmake\\win\\x64\\bin\\cmake.exe
                   or install from cmake.org
    ninja       -- bundled with CLion at:
                   C:\\Program Files\\JetBrains\\CLion*\\bin\\ninja\\win\\x64\\ninja.exe
    VS 2022     -- for the MSVC fallback configure path (JUCE 8 does not support MinGW on Windows)
    claude      -- standalone Claude Code CLI. Install (PowerShell):
                       irm https://claude.ai/install.ps1 | iex
                   Installs to ~/.local/bin/claude.exe and adds it to PATH.
                   Found via PATH, then ~/.local/bin, then the Desktop app bundle.
                   The script checks `claude auth status` on every run and, if not signed in,
                   launches `claude auth login` (interactive browser flow) before doing any work.

compile_commands.json strategy:
    1. Use cmake-build-debug/compile_commands.json if it exists (CLion's Ninja+MSVC build).
       This is always the preferred source -- it's already there if you've built in CLion.
    2. Fall back to configuring cmake-build-clang-tidy/ with Ninja + MSVC via vcvarsall.bat,
       then building it once so juceaide generates JuceHeader.h / BinaryData.h (clang-tidy
       can't resolve JUCE includes without them). This build dir is owned entirely by this
       script and is safe to wipe at any time; the build only runs on first configure.

Troubleshooting:
    If clang-tidy fails with "unknown argument" errors for MSVC flags, add this line
    to the subprocess.run call in run_clang_tidy():
        '--extra-arg=--driver-mode=cl',
    This switches clang-tidy to MSVC-compatible parsing mode.
"""

# Required on this machine: Python is 3.9.5, where PEP 604 annotations (`dict | None`) are a
# runtime TypeError at import rather than a syntax the interpreter understands. Without this
# the whole script fails before main() runs. new_file.py carries the same line.
from __future__ import annotations

import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

PROJECT_ROOT    = Path(__file__).parent.parent
CLION_BUILD_DIR = PROJECT_ROOT / 'cmake-build-debug'
TIDY_BUILD_DIR  = PROJECT_ROOT / 'cmake-build-clang-tidy'
DOCS_DIR        = PROJECT_ROOT / 'docs' / 'clang-tidy-check'


# ---------------------------------------------------------------------------
# Tool discovery
# ---------------------------------------------------------------------------

def _clion_glob(pattern: str) -> list[str]:
    """Glob inside Program Files\\JetBrains, newest CLion version first."""
    return sorted(
        glob.glob(rf'C:\Program Files\JetBrains\**\{pattern}', recursive=True),
        reverse=True
    )


def find_cmake() -> str:
    exe = shutil.which('cmake')
    if exe:
        return exe
    matches = _clion_glob(r'cmake\win\x64\bin\cmake.exe')
    if matches:
        print(f'Using cmake from CLion:      {matches[0]}')
        return matches[0]
    sys.exit(
        'cmake not found.\n'
        '  Add CLion\'s bundled cmake to PATH:\n'
        '    C:\\Program Files\\JetBrains\\CLion*\\bin\\cmake\\win\\x64\\bin\\\n'
        '  or install from https://cmake.org/download/'
    )


def find_ninja() -> str:
    exe = shutil.which('ninja')
    if exe:
        return exe
    matches = _clion_glob(r'ninja\win\x64\ninja.exe')
    if matches:
        print(f'Using ninja from CLion:      {matches[0]}')
        return matches[0]
    sys.exit(
        'ninja not found.\n'
        '  Add CLion\'s bundled ninja to PATH:\n'
        '    C:\\Program Files\\JetBrains\\CLion*\\bin\\ninja\\win\\x64\\'
    )


def find_claude() -> str:
    # 1. On PATH -- the standard case once the native installer's ~/.local/bin has propagated.
    exe = shutil.which('claude')
    if exe:
        return exe

    # 2. Native install location (stable, version-less path; PATH may not have propagated yet).
    native = Path.home() / '.local' / 'bin' / 'claude.exe'
    if native.exists():
        print(f'Using claude from native install: {native}')
        return str(native)

    # 3. Last resort: the Claude Desktop app's bundled copy. The path is version-stamped,
    #    so pick the most recently modified rather than string-sorting (semver strings
    #    don't sort lexically: "2.1.9" > "2.1.187").
    desktop = Path(os.environ.get('APPDATA', '')) / 'Claude' / 'claude-code'
    if desktop.exists():
        candidates = sorted(desktop.glob('*/claude.exe'),
                            key=lambda p: p.stat().st_mtime, reverse=True)
        if candidates:
            print(f'Using claude from Desktop bundle: {candidates[0]}')
            return str(candidates[0])

    sys.exit(
        'claude CLI not found.\n'
        '  Install the standalone CLI (PowerShell):\n'
        '    irm https://claude.ai/install.ps1 | iex\n'
        '  It installs to ~/.local/bin/claude.exe and adds that dir to PATH.\n'
        '  Open a new terminal afterward so PATH takes effect.'
    )


def find_clang_tidy() -> str:
    exe = shutil.which('clang-tidy')
    if exe:
        return exe
    matches = _clion_glob(r'clang\win\x64\bin\clang-tidy.exe')
    if matches:
        print(f'Using clang-tidy from CLion: {matches[0]}')
        return matches[0]
    sys.exit(
        'clang-tidy not found.\n'
        '  Add CLion\'s bundled clang-tidy to PATH:\n'
        '    C:\\Program Files\\JetBrains\\CLion*\\bin\\clang\\win\\x64\\bin\\\n'
        '  or install LLVM from https://llvm.org/releases/'
    )


# ---------------------------------------------------------------------------
# Authentication
# ---------------------------------------------------------------------------

def _is_logged_in(claude: str) -> bool:
    """True if `claude auth status` reports an authenticated session."""
    result = subprocess.run(
        [claude, 'auth', 'status'],
        capture_output=True, text=True, encoding='utf-8',
        cwd=str(PROJECT_ROOT)
    )
    # `auth status` prints a JSON blob like {"loggedIn": true, "authMethod": ...}; the
    # loggedIn field is the authoritative signal, so trust it when the output parses.
    try:
        return bool(json.loads(result.stdout).get('loggedIn'))
    except (json.JSONDecodeError, AttributeError):
        # Output wasn't JSON (different CLI version): fall back to the exit code.
        return result.returncode == 0


def ensure_logged_in(claude: str) -> None:
    """Guarantee the CLI is authenticated, launching an interactive login if not.

    Called up front (before the multi-minute configure/build/clang-tidy work) so we never
    burn that time only to have `claude --print` refuse at the end with "Not logged in".
    """
    if _is_logged_in(claude):
        return

    print('Claude CLI is not logged in -- starting interactive login (a browser will open)...')
    # `auth login` is interactive (opens a browser, waits for the OAuth callback), so let it
    # inherit this terminal's stdio instead of capturing it.
    login = subprocess.run([claude, 'auth', 'login'], cwd=str(PROJECT_ROOT))
    if login.returncode != 0 or not _is_logged_in(claude):
        sys.exit(
            'Claude login did not complete. Sign in manually with:\n'
            f'    "{claude}" auth login\n'
            '  then re-run this script.'
        )
    print('Claude CLI authenticated.')


# ---------------------------------------------------------------------------
# compile_commands.json
# ---------------------------------------------------------------------------

def _get_msvc_env() -> dict | None:
    """Source vcvarsall.bat x64 and return the resulting environment as a dict."""
    matches = glob.glob(
        r'C:\Program Files\Microsoft Visual Studio\2022\**\vcvarsall.bat',
        recursive=True
    )
    if not matches:
        return None
    vcvarsall = matches[0]
    # Run vcvarsall, suppress its own banner, then dump the resulting env with `set`
    result = subprocess.run(
        f'"{vcvarsall}" x64 > nul 2>&1 && set',
        shell=True, capture_output=True, text=True, encoding='utf-8'
    )
    env = {}
    for line in result.stdout.splitlines():
        if '=' in line:
            key, _, val = line.partition('=')
            env[key.strip()] = val.strip()
    return env if env else None


def _configure_tidy_build() -> None:
    """Configure cmake-build-clang-tidy with Ninja + MSVC to produce compile_commands.json."""
    if TIDY_BUILD_DIR.exists():
        print(f'Wiping stale {TIDY_BUILD_DIR.name}...')
        shutil.rmtree(str(TIDY_BUILD_DIR))

    cmake = find_cmake()
    ninja = find_ninja()

    # JUCE 8 on Windows explicitly blocks MinGW (#error in juce_TargetPlatform.h:113).
    # We must use MSVC. Source the VS 2022 developer environment to get cl.exe in PATH.
    print('Sourcing VS 2022 x64 developer environment...')
    env = _get_msvc_env()
    if not env:
        sys.exit(
            'Visual Studio 2022 not found.\n'
            'JUCE 8 on Windows requires MSVC -- MinGW is explicitly unsupported.\n'
            'Install VS 2022 with the "Desktop development with C++" workload,\n'
            'or open CLion and build once so cmake-build-debug/compile_commands.json exists.'
        )

    print('Configuring cmake-build-clang-tidy (Ninja + MSVC) for compile_commands.json...')
    result = subprocess.run(
        [
            cmake,
            '-G', 'Ninja',
            f'-DCMAKE_MAKE_PROGRAM={ninja}',
            '-DCMAKE_C_COMPILER=cl',
            '-DCMAKE_CXX_COMPILER=cl',
            '-DCMAKE_BUILD_TYPE=Debug',
            '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON',
            '-S', str(PROJECT_ROOT),
            '-B', str(TIDY_BUILD_DIR),
        ],
        cwd=str(PROJECT_ROOT),
        env=env
    )

    tidy_cc = TIDY_BUILD_DIR / 'compile_commands.json'
    if result.returncode != 0 or not tidy_cc.exists():
        sys.exit(
            'cmake configure failed -- compile_commands.json was not generated.\n'
            'See cmake output above for details.'
        )
    print('compile_commands.json ready.')

    # clang-tidy needs JUCE's generated headers (JuceHeader.h, BinaryData.h) to resolve
    # includes. juceaide produces them at BUILD time, not configure time -- so without a
    # build, every file errors with "'JuceHeader.h' file not found". Build the default target
    # once; the codegen runs as a dependency. (We build everything rather than a named target
    # because JUCE's ninja target names don't map cleanly to cmake --build --target.) This is
    # a one-time cost; later runs reuse this dir, since ensure_compile_commands() returns early
    # once both compile_commands.json and JuceHeader.h are present.
    print('Building once so juceaide generates JuceHeader.h / BinaryData.h (first run only, may take a few minutes)...')
    build = subprocess.run(
        [cmake, '--build', str(TIDY_BUILD_DIR)],
        cwd=str(PROJECT_ROOT),
        env=env
    )
    if build.returncode != 0:
        sys.exit(
            'Build failed -- JuceHeader.h was likely not generated,\n'
            'so clang-tidy would report "JuceHeader.h file not found".\n'
            'See build output above for details.'
        )
    print('Generated sources ready.')


def ensure_compile_commands() -> Path:
    """Return a path to a usable compile_commands.json, configuring if needed."""
    # Prefer the existing CLion Ninja build -- already configured with MSVC, no extra work needed.
    clion_cc = CLION_BUILD_DIR / 'compile_commands.json'
    if clion_cc.exists():
        print(f'Using compile_commands.json from {CLION_BUILD_DIR.name}/')
        return clion_cc

    # Reuse the dedicated tidy build dir only if it's both configured (compile_commands.json)
    # AND built (JuceHeader.h generated). A configure-only dir would make clang-tidy fail on
    # every file with "'JuceHeader.h' file not found", so treat that as not-ready and rebuild.
    tidy_cc = TIDY_BUILD_DIR / 'compile_commands.json'
    if tidy_cc.exists() and any(TIDY_BUILD_DIR.rglob('JuceHeader.h')):
        return tidy_cc

    # Nothing usable yet -- configure + build from scratch with MSVC.
    _configure_tidy_build()
    return TIDY_BUILD_DIR / 'compile_commands.json'


# ---------------------------------------------------------------------------
# Core logic
# ---------------------------------------------------------------------------

def get_all_cpp_files() -> list[str]:
    """Every .h/.cpp under src/, as forward-slash paths relative to the project root."""
    src = PROJECT_ROOT / 'src'
    return sorted(
        str(p.relative_to(PROJECT_ROOT)).replace('\\', '/')
        for p in src.rglob('*')
        if p.suffix in ('.h', '.cpp')
    )


def get_changed_cpp_files(since: str) -> list[str]:
    if since == 'HEAD':
        cmd = ['git', 'diff', '--name-only']
    else:
        cmd = ['git', 'diff', '--name-only', f'{since}...HEAD']

    result = subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8',
                            cwd=str(PROJECT_ROOT))
    if result.returncode != 0:
        print(f'git error: {result.stderr.strip()}', file=sys.stderr)
        return []

    return [
        f for f in result.stdout.strip().splitlines()
        if f.endswith(('.h', '.cpp')) and (PROJECT_ROOT / f).exists()
    ]


def run_clang_tidy(clang_tidy: str, files: list[str], compile_commands: Path) -> str:
    all_output: list[str] = []
    for rel_path in files:
        abs_path = str(PROJECT_ROOT / rel_path)
        print(f'       {Path(rel_path).name}')
        result = subprocess.run(
            [
                clang_tidy,
                abs_path,
                f'-p={compile_commands}',
                # '--extra-arg=--driver-mode=cl',  # uncomment if MSVC-flag errors appear
            ],
            capture_output=True, text=True, encoding='utf-8',
            cwd=str(PROJECT_ROOT)
        )
        output = (result.stdout + result.stderr).strip()
        if output:
            all_output.append(f'=== {rel_path} ===\n{output}')

    return '\n\n'.join(all_output) if all_output else '(no warnings found)'


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description='Run clang-tidy on changed C++ files and write a Claude fix plan.'
    )
    parser.add_argument(
        '--since', default='main',
        help="Git ref to diff against (default: main). Use HEAD for unstaged changes only."
    )
    parser.add_argument(
        '--all', action='store_true',
        help="Review every .h/.cpp under src/ instead of only changed files. "
             "Use for the first run, when there is no baseline to diff against."
    )
    args = parser.parse_args()

    # Resolve + authenticate Claude before any slow work: configure/build/clang-tidy can take
    # minutes, and there's no point spending that only to be blocked by a login prompt at the end.
    claude = find_claude()
    ensure_logged_in(claude)

    compile_commands = ensure_compile_commands()

    if args.all:
        scope_desc = 'all source files under src/'
        files = get_all_cpp_files()
        if not files:
            print('No .h/.cpp files found under src/. Nothing to review.')
            sys.exit(0)
    else:
        scope_desc = f"changed files (diff against '{args.since}')"
        files = get_changed_cpp_files(args.since)
        if not files:
            print(f"No changed C++ files found (diff against '{args.since}'). "
                  f"Nothing to review. (Use --all to review the whole codebase.)")
            sys.exit(0)

    DOCS_DIR.mkdir(parents=True, exist_ok=True)
    clang_tidy = find_clang_tidy()

    print(f'[1/3] Running clang-tidy on {len(files)} file(s)...')
    warnings = run_clang_tidy(clang_tidy, files, compile_commands)

    if warnings == '(no warnings found)':
        print('\nNo warnings found. Nothing to fix -- skipping Claude review.')
        sys.exit(0)

    date      = datetime.now().strftime('%Y-%m-%d')
    out_file  = DOCS_DIR / f'{date}_warning-fix-plan.md'
    file_list = '\n'.join(f'  - {f}' for f in files)

    prompt = (
        f"You are reviewing clang-tidy output for the Addictive JUCE 8 audio plugin "
        f"(MSVC / CMake / C++20 / Windows). Date: {date}.\n\n"
        f"C++ files reviewed ({scope_desc}):\n{file_list}\n\n"
        f"clang-tidy output:\n```\n{warnings}\n```\n\n"
        f"For each diagnostic:\n"
        f"1. Assign a verdict -- Valid | False positive | Low priority\n"
        f"2. State the exact fix in one sentence\n\n"
        f"False positives to always mark as such:\n"
        f"- Spell-checker typos on framework names (JUCE, Projucer) or camelCase identifiers\n"
        f"- Warnings inside JUCE headers (outside src/)\n\n"
        f"Write the results to: {out_file}\n\n"
        f"Required structure:\n"
        f"# Warning Fix Plan -- {date}\n\n"
        f"## Files reviewed\n[list]\n\n"
        f"## Warning analysis\n"
        f"| File | Line | Warning | Verdict | Fix |\n"
        f"|------|------|---------|---------|-----|\n"
        f"[one row per diagnostic]\n\n"
        f"## Fix plan (in order)\n"
        f"[numbered list -- bugs first, style last; false positives excluded]\n\n"
        f"Use your Write tool to save the file. Print the output path when done."
    )

    print('\n--- Prompt sent to Claude ---')
    print(prompt)
    print('--- End prompt ---\n')

    print('[2/3] Asking Claude to analyze and write fix plan...')
    # Pass the prompt via stdin, not argv: the clang-tidy dump easily exceeds Windows'
    # ~32 KB command-line limit, which raises "WinError 206: filename or extension too long".
    # --allowedTools Write pre-approves the file write; without it the non-interactive `--print`
    # call stalls on a permission prompt it can't surface, and the plan is never saved.
    subprocess.run([claude, '--print', '--allowedTools', 'Write'],
                   input=prompt, text=True, encoding='utf-8',
                   cwd=str(PROJECT_ROOT))

    if out_file.exists():
        print(f'\n[3/3] Fix plan saved: docs/clang-tidy-check/{out_file.name}')
    else:
        print(
            f'\n[3/3] Claude finished. If no file was created, run interactively:\n'
            f'  claude\n'
            f'and paste the prompt manually, or check Claude Code tool permissions.'
        )


if __name__ == '__main__':
    main()
