#!/usr/bin/env python3
"""
Search for an assembly pattern across all reconstructed (complete) functions
in start.exe, egame.exe, and end.exe. Shows matching disassembly context and
the corresponding C source file/function.

Usage:
    python3 tools/find_pattern.py "rcl DX"
    python3 tools/find_pattern.py "sbb.*0"
    python3 tools/find_pattern.py "call far ptr"

The pattern is a case-insensitive regex matched against disassembly lines.

Needs the listings of the unpacked originals, exported from Ghidra as ASCII to
ghidra/start.exe.txt, egame.exe.txt and end.exe.txt. They are not in the
repository, as they contain the original code.
"""
import sys
import re
import os
import glob


os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Each executable's reconstructed C lives in src/ under a per-exe filename prefix
# (st* for start, eg* for egame, en* for end), plus shared util files.
EXECUTABLES = [
    {
        'name': 'start',
        'map': 'map/start.map',
        'disasm': 'ghidra/start.exe.txt',
        'c_files': sorted(glob.glob('src/st*.c') + glob.glob('src/shared/*.c')),
    },
    {
        'name': 'egame',
        'map': 'map/egame.map',
        'disasm': 'ghidra/egame.exe.txt',
        'c_files': sorted(glob.glob('src/eg*.c') + glob.glob('src/shared/*.c')),
    },
    {
        'name': 'end',
        'map': 'map/end.map',
        'disasm': 'ghidra/end.exe.txt',
        'c_files': sorted(glob.glob('src/en*.c') + glob.glob('src/shared/*.c')),
    },
]


def parse_complete_ranges(map_path):
    """Parse the map file for functions marked 'complete'. Returns list of (name, start, end)."""
    ranges = []
    if not os.path.isfile(map_path):
        return ranges
    with open(map_path) as f:
        for line in f:
            if ' complete' not in line:
                continue
            # Format: "name: seg NEAR start-end Rstart-end complete"
            m = re.match(r'(\S+):\s+\S+\s+\S+\s+([0-9a-fA-F]+)-([0-9a-fA-F]+)', line)
            if m:
                ranges.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
    return ranges


def find_function_for_offset(offset, ranges):
    """Find which function contains a given offset."""
    for name, start, end in ranges:
        if start <= offset <= end:
            return name, start, end
    return None, None, None


def find_c_source(func_name, c_files):
    """Find the C source for a function by searching for its definition."""
    # Build list of name variants to search
    names = [func_name]
    # If map name is like routine_XXX, also try sub_1XXXX patterns
    # If it looks like a human-readable name, search for it directly
    patterns = []
    for name in names:
        patterns.append(re.compile(r'(void|int|unsigned|long|char|uint\d+)\s+' + re.escape(name) + r'\s*\('))
        patterns.append(re.compile(r'^\w+\s+' + re.escape(name) + r'\s*\(', re.MULTILINE))
        patterns.append(re.compile(re.escape(name) + r'\s*\([^)]*\)\s*\{'))
    for c_file in c_files:
        if not os.path.isfile(c_file):
            continue
        with open(c_file) as f:
            lines = f.readlines()
        for i, line in enumerate(lines):
            for pat in patterns:
                if pat.search(line):
                    # Return a few lines of context
                    start = max(0, i - 1)
                    end = min(len(lines), i + 20)
                    return c_file, i + 1, lines[start:end]
    return None, None, None


def search_disasm(disasm_path, pattern_re, complete_ranges, c_files, exe_name):
    """Search disassembly for pattern within complete function ranges."""
    if not os.path.isfile(disasm_path):
        print(f"{disasm_path} is missing, skipping {exe_name}.exe")
        return []

    results = []
    with open(disasm_path) as f:
        lines = f.readlines()

    for i, line in enumerate(lines):
        # Normalize whitespace for matching (disasm has variable spacing)
        normalized = re.sub(r'\s+', ' ', line)
        if not pattern_re.search(normalized):
            continue
        # Extract offset from line like "CODE_0:1000:1a88xxxx  INSTR"
        m = re.match(r'CODE_\d+:1000:([0-9a-fA-F]{4})', line)  # the C code is in the first segment
        if not m:
            continue
        offset = int(m.group(1), 16)

        # Check if this offset is within a completed function
        func_name, func_start, func_end = find_function_for_offset(offset, complete_ranges)
        if func_name is None:
            continue

        # Get context (5 lines before and after)
        ctx_start = max(0, i - 5)
        ctx_end = min(len(lines), i + 6)
        context = lines[ctx_start:ctx_end]

        # Find corresponding C source
        c_file, c_line, c_context = find_c_source(func_name, c_files)

        results.append({
            'exe': exe_name,
            'func': func_name,
            'offset': offset,
            'func_range': (func_start, func_end),
            'asm_context': context,
            'asm_line': i + 1,
            'c_file': c_file,
            'c_line': c_line,
            'c_context': c_context,
        })

    return results


def main():
    if len(sys.argv) < 2:
        print(__doc__.strip())
        sys.exit(1)

    pattern = sys.argv[1]
    try:
        pattern_re = re.compile(pattern, re.IGNORECASE)
    except re.error as e:
        print(f"Invalid regex: {e}")
        sys.exit(1)

    print(f"Searching for pattern: {pattern}")
    print(f"{'=' * 70}")

    total_hits = 0
    for exe_info in EXECUTABLES:
        ranges = parse_complete_ranges(exe_info['map'])
        if not ranges:
            continue

        results = search_disasm(
            exe_info['disasm'], pattern_re, ranges,
            exe_info['c_files'], exe_info['name']
        )

        if not results:
            continue

        # Deduplicate by function (show each function only once)
        seen_funcs = set()
        for r in results:
            if r['func'] in seen_funcs:
                continue
            seen_funcs.add(r['func'])
            total_hits += 1

            print(f"\n{'─' * 70}")
            print(f"  {r['exe']}.exe :: {r['func']} ({r['func_range'][0]:#06x}-{r['func_range'][1]:#06x})")
            print(f"  ASM ({exe_info['disasm']} line {r['asm_line']}):")
            for line in r['asm_context']:
                marker = ">>>" if pattern_re.search(re.sub(r'\s+', ' ', line)) else "   "
                print(f"    {marker} {line.rstrip()}")

            if r['c_file']:
                print(f"  C source ({r['c_file']}:{r['c_line']}):")
                for line in (r['c_context'] or []):
                    print(f"    {line.rstrip()}")
            else:
                print(f"  C source: not found (check src/ manually)")

    print(f"\n{'=' * 70}")
    print(f"Total: {total_hits} completed function(s) contain this pattern.")


if __name__ == '__main__':
    main()
