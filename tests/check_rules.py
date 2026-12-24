"""Checks that the web, Python and C++ versions follow the same board rules.

    python3 tests/check_rules.py

Needs node and g++ on PATH. No window opens; tkinter is not needed.
"""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMPTY, TIGER, GOAT = 0, 1, 2

# (tigers, goats, move from, move to, allowed?)
CASES = [
    ([(0, 0)], [(0, 1)], (0, 0), (0, 2), True),    # straight capture along a row
    ([(0, 0)], [(1, 0)], (0, 0), (2, 0), True),    # straight capture along a column
    ([(0, 0)], [(1, 1)], (0, 0), (2, 2), True),    # diagonal capture from a point with diagonals
    ([(0, 0)], [(1, 0)], (0, 0), (2, 1), False),   # "knight" jump is not a line
    ([(0, 1)], [(1, 2)], (0, 1), (2, 3), False),   # (0,1) has no diagonal line
    ([(0, 0)], [(0, 1)], (0, 0), (0, 3), False),   # too far
    ([(0, 0)], [], (0, 0), (1, 1), True),          # diagonal step from an even point
    ([(1, 0)], [], (1, 0), (0, 1), False),         # diagonal step from an odd point
    ([(0, 1)], [], (0, 1), (1, 1), True),          # straight step
    ([(2, 2)], [(1, 2)], (2, 2), (0, 2), True),    # capture towards the edge
]


def board_for(tigers, goats):
    b = [[EMPTY] * 5 for _ in range(5)]
    for r, c in tigers:
        b[r][c] = TIGER
    for r, c in goats:
        b[r][c] = GOAT
    return b


def python_results():
    import types
    # The rules need no window, so a stand-in tkinter is enough (and works without Tk installed).
    tk = types.ModuleType("tkinter")
    tk.messagebox = types.ModuleType("tkinter.messagebox")
    sys.modules.setdefault("tkinter", tk)
    sys.modules.setdefault("tkinter.messagebox", tk.messagebox)
    sys.path.insert(0, ROOT)
    import run  # noqa: E402

    g = run.BaghChalTkinter.__new__(run.BaghChalTkinter)
    g.BOARD_SIZE, g.EMPTY, g.TIGER, g.GOAT = 5, EMPTY, TIGER, GOAT
    g.setup_connections()
    out = []
    for tigers, goats, f, t, _ in CASES:
        g.board = board_for(tigers, goats)
        out.append(g.is_valid_move(*f, *t))
    return out


def js_results():
    html = open(os.path.join(ROOT, "index.html"), encoding="utf-8").read()

    def fn(name):
        start = html.index(f"function {name}(")
        depth, i = 0, html.index("{", start)
        while True:
            depth += {"{": 1, "}": -1}.get(html[i], 0)
            i += 1
            if depth == 0:
                return html[start:i]

    script = (
        "const BOARD_SIZE = 5, EMPTY = 0, TIGER = 1, GOAT = 2; let connections = {}, board = [];\n"
        + fn("setupConnections") + "\n" + fn("isValidMove") + "\n"
        + "setupConnections();\n"
        + "const cases = JSON.parse(require('fs').readFileSync(0, 'utf8'));\n"
        + "console.log(JSON.stringify(cases.map(([b, f, t]) => { board = b; return isValidMove(...f, ...t); })));\n"
    )
    data = json.dumps([[board_for(tg, gt), f, t] for tg, gt, f, t, _ in CASES])
    res = subprocess.run(["node", "-e", script], input=data, capture_output=True, text=True, check=True)
    return json.loads(res.stdout)


def cpp_checks():
    """Scripted console games: a sideways capture removes the goat, bad input does not loop."""
    exe = os.path.join(tempfile.mkdtemp(), "baghchal")
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    os.path.join(ROOT, "baghchal.cpp"), "-o", exe], check=True)
    play = lambda text: subprocess.run([exe], input=text, capture_output=True, text=True, timeout=10).stdout
    out = play("0 1\n0 0 0 2\n")
    assert "Goats captured: 1/5" in out, "C++: sideways capture did not remove the goat"
    out = play("1 0\n0 0 2 1\n")
    assert "Invalid move" in out, "C++: knight jump was allowed"
    out = play("x\n")
    assert out.count("Goat Placement Phase") == 1 and len(out) < 5000, "C++: bad input loops"


def main():
    want = [c[4] for c in CASES]
    for name, got in (("Python", python_results()), ("Web", js_results())):
        bad = [i for i, (g, w) in enumerate(zip(got, want)) if g != w]
        assert not bad, f"{name}: wrong result for cases {bad}: got {got}"
    cpp_checks()
    print(f"ok: {len(CASES)} rule cases in Python and web, 3 C++ games")


if __name__ == "__main__":
    main()
