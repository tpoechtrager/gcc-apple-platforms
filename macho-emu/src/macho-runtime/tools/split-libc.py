#!/usr/bin/env python3
"""Split libc.c into one source file per global function.

A program that defines its own strcpy must not get a second one from libc.a,
and ld64 pulls whole archive members. libc.c has the parts
//@@shared (types, includes, declarations: in every unit), //@@code (functions:
every non-static function becomes a unit, static items are copied into all
units) and //@@data (the definitions of shared variables: one unit, libc_data).
usage: split-libc.py libc.c outdir
"""

import re
import sys

src = open(sys.argv[1]).read()
out = sys.argv[2]
shared = src[src.index("//@@shared") + len("//@@shared") : src.index("//@@code")]
code = src[src.index("//@@code") + len("//@@code") : src.index("//@@data")]
data = src[src.index("//@@data") + len("//@@data") :]

items, i, n = [], 0, len(code)
start = 0
depth = 0
brace = False
while i < n:
    c = code[i]
    if code.startswith("/*", i):
        i = code.index("*/", i) + 2
        continue
    if code.startswith("//", i):
        i = code.index("\n", i)
        continue
    if c == '"' or c == "'":
        j = i + 1
        while code[j] != c:
            j += 2 if code[j] == "\\" else 1
        i = j + 1
        continue
    if c == "#" and depth == 0 and code[start:i].strip() == "":
        e = code.index("\n", i)
        while code[e - 1] == "\\":
            e = code.index("\n", e + 1)
        items.append(code[start : e + 1])
        start = i = e + 1
        continue
    if c == "{":
        depth += 1
        brace = True
    elif c == "}":
        depth -= 1
        if depth == 0:
            j = i + 1
            while j < n and code[j] in " \t":
                j += 1
            if j < n and code[j] == ";":
                i = j
            items.append(code[start : i + 1])
            start = i + 1
            brace = False
    elif c == ";" and depth == 0 and not brace:
        items.append(code[start : i + 1])
        start = i + 1
    i += 1

funcs, extras = [], []
cond = []  # open #if lines: a function or declaration inside them is wrapped in the same condition
for it in items:
    d = it.strip()
    if d.startswith("#"):
        word = d[1:].split()[0] if d[1:].split() else ""
        if word in ("if", "ifdef", "ifndef"):
            cond.append(d)
            continue
        if word == "endif":
            cond.pop()
            continue
        if word in ("else", "elif"):
            sys.exit("split-libc.py: #%s inside libc.c is not supported" % word)
    wrap = lambda s: "".join(c + "\n" for c in cond) + s + "\n" + "#endif\n" * len(cond)
    body = re.sub(r"/\*.*?\*/", "", it, flags=re.S).strip()
    m = re.match(
        r"(static\s+)?[^{;=]*?\b([A-Za-z_]\w*)\s*\([^{;]*\)\s*(__attribute__\(\(.*?\)\)\s*)?\{",
        body,
        re.S,
    )
    if m and not m.group(1) and not body.startswith("typedef"):
        funcs.append((m.group(2), wrap(it)))
    else:
        extras.append(wrap(it))

prelude = (
    '#pragma clang diagnostic ignored "-Wunused-function"\n'
    + shared
    + "\n"
    + "".join(extras)
    + "\n"
)
names = []
for name, it in funcs:
    open("%s/%s.c" % (out, name), "w").write(prelude + it + "\n")
    names.append(name)
open("%s/libc_data.c" % out, "w").write(shared + data)
names.append("libc_data")
print(" ".join(names))
