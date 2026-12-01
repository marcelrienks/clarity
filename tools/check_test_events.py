#!/usr/bin/env python3
"""Test event check (restructure.md 2.9, A-11): every '[T] ...' string a Wokwi scenario waits for must be printable
by a constant in include/utilities/test_events.h, and log_t() may only be called with such a constant.

A wait-serial string matches a test event format when the format, with each printf conversion standing for any text, can
produce a line that starts with the awaited text (Wokwi matches the start of a line).

Usage: tools/check_test_events.py [--ignore PATH ...]
  --ignore PATH  leave a source file out, to check that code about to be deleted is not the only emitter
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE_DIRS = ("src", "include")
SCENARIOS = "test/wokwi/scenario_automated_*.yaml"
EVENTS_HEADER = "include/utilities/test_events.h"
EVENT_CONSTANT = re.compile(r'inline\s+constexpr\s+char\s+(\w+)\s*\[\s*\]\s*=\s*((?:"(?:[^"\\\n]|\\.)*"\s*)+);')

WAIT_SERIAL = re.compile(r"""^\s*-\s*wait-serial:\s*(['"])(.*)\1\s*$""")
STRING_LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
CONVERSION = re.compile(r"%[-+ #0]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z|j|t)?[diouxXeEfgGcsp]|%%")


def awaited_strings():
    """Returns {text: [(file, line)]} for every '[T] ' wait-serial in the scenarios, without the prefix."""
    found = {}
    for path in sorted(ROOT.glob(SCENARIOS)):
        for number, line in enumerate(path.read_text().splitlines(), 1):
            match = WAIT_SERIAL.match(line)
            if match and match.group(2).startswith("[T] "):
                text = match.group(2)[len("[T] "):]
                if match.group(1) == "'":
                    text = text.replace("''", "'")
                found.setdefault(text, []).append((path.relative_to(ROOT), number))
    return found


def strip_comments(source):
    """Removes // and /* */ comments (the logging header documents log_t with example calls), keeping literals."""
    token = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'', re.DOTALL)
    return token.sub(lambda match: " " if match.group().startswith("/") else match.group(), source)


def first_argument(source, start):
    """Returns the first argument of the call whose '(' is at 'start', skipping string and char literals."""
    depth = 0
    i = start
    while i < len(source):
        char = source[i]
        if char in "\"'":
            end = source.index(char, i + 1)
            while source[end - 1] == "\\" and source[end - 2] != "\\":
                end = source.index(char, end + 1)
            i = end
        elif char in "([{":
            depth += 1
        elif char in ")]}" or (char == "," and depth == 1):
            depth -= 1
            if depth == 0:
                return source[start + 1:i]
        i += 1
    return ""


def event_formats():
    """Returns {name: format} for every constant in test_events.h (adjacent literals joined)."""
    source = strip_comments((ROOT / EVENTS_HEADER).read_text())
    events = {}
    for match in EVENT_CONSTANT.finditer(source):
        literal = "".join(STRING_LITERAL.findall(match.group(2)))
        events[match.group(1)] = bytes(literal, "utf-8").decode("unicode_escape")
    return events


def log_t_calls(ignored):
    """Returns [(first argument, file, line)] for every log_t() call in the sources (the header excluded)."""
    calls = []
    for directory in SOURCE_DIRS:
        for path in sorted((ROOT / directory).rglob("*")):
            relative = path.relative_to(ROOT).as_posix()
            if path.suffix not in (".h", ".cpp") or relative in ignored or relative == EVENTS_HEADER:
                continue
            if relative == "include/utilities/logging.h":
                continue
            source = strip_comments(path.read_text())
            for call in re.finditer(r"\blog_t\s*\(", source):
                line = source.count("\n", 0, call.start()) + 1
                calls.append((first_argument(source, call.end() - 1), relative, line))
    return calls


def format_pattern(fmt):
    """Regex for the lines a printf format can produce."""
    parts = []
    last = 0
    for conversion in CONVERSION.finditer(fmt):
        parts.append(re.escape(fmt[last:conversion.start()]))
        parts.append("%" if conversion.group() == "%%" else ".*")
        last = conversion.end()
    parts.append(re.escape(fmt[last:]))
    return "".join(parts)


def can_start_with(fmt, text):
    """True if some output of 'fmt' starts with 'text'."""
    # 'text' may end anywhere in the output: try each prefix of the format that does not split a conversion and has
    # literal text (a bare leading "%s" would match every awaited string)
    inside_conversion = set()
    for conversion in CONVERSION.finditer(fmt):
        inside_conversion.update(range(conversion.start() + 1, conversion.end()))
    cuts = [cut for cut in range(1, len(fmt) + 1)
            if cut not in inside_conversion and CONVERSION.sub("", fmt[:cut])]
    return any(re.fullmatch(format_pattern(fmt[:cut]), text, re.DOTALL) for cut in cuts)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--ignore", action="append", default=[], help="source file to leave out (repo-relative)")
    args = parser.parse_args()

    awaited = awaited_strings()
    events = event_formats()
    calls = log_t_calls(set(args.ignore))
    failed = False

    # Every log_t() argument is a test_events:: constant (or a ternary of them), never a literal
    used = set()
    for argument, path, line in calls:
        names = re.findall(r"\btest_events::(\w+)", argument)
        stray = STRING_LITERAL.search(argument)
        unknown = [name for name in names if name not in events]
        if stray or not names or unknown:
            reason = "string literal" if stray else f"unknown event {unknown[0]}" if unknown else "no test_events constant"
            print(f"check_test_events: {path}:{line}: log_t() must use a test_events:: constant ({reason})",
                  file=sys.stderr)
            failed = True
        used.update(names)

    for name in sorted(set(events) - used):
        print(f"check_test_events: test_events::{name} is never used by log_t()", file=sys.stderr)
        failed = True

    missing = {text: where for text, where in awaited.items() if not any(can_start_with(f, text) for f in events.values())}
    for text, where in sorted(missing.items()):
        locations = ", ".join(f"{path}:{line}" for path, line in where)
        print(f"check_test_events: no test event for '[T] {text}' ({locations})", file=sys.stderr)
    if missing or failed:
        return 1
    print(f"check_test_events: OK ({len(awaited)} awaited strings, {len(events)} events, {len(calls)} log_t calls)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
