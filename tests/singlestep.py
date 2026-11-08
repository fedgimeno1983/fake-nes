#!/usr/bin/env python3
"""Run SingleStepTests/65x02 NES JSON files against the CPU and its bus."""
import json
import subprocess
import sys


def values(state):
    return [state[key] for key in ("pc", "s", "a", "x", "y", "p")]


def run(runner, filename):
    with open(filename, encoding="utf-8") as source:
        tests = json.load(source)
    lines = [str(len(tests))]
    for test in tests:
        initial, final = test["initial"], test["final"]
        data = values(initial) + [len(initial["ram"])]
        data += [n for pair in initial["ram"] for n in pair]
        data += values(final) + [len(test["cycles"])]
        for address, value, operation in test["cycles"]:
            data += [address, value, int(operation == "write")]
        data += [len(final["ram"])] + [n for pair in final["ram"] for n in pair]
        lines.append(" ".join(map(str, data)))
    print(filename, flush=True)
    result = subprocess.run([runner], input="\n".join(lines) + "\n", text=True, check=False)
    return result.returncode


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit("Usage: singlestep.py RUNNER FILE.json [FILE.json ...]")
    for path in sys.argv[2:]:
        if run(sys.argv[1], path):
            sys.exit(1)
