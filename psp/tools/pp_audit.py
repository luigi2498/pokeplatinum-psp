#!/usr/bin/env python3
"""Syntax-check a sample of the decomp's game code with psp-gcc; report FIRST error per file."""
import collections, glob, json, os, re, shlex, subprocess, sys

CC = os.environ.get("CC", "psp-gcc")
N = int(sys.argv[1]) if len(sys.argv) > 1 else 60
ROOT = os.path.expanduser("~/projects/pokeplatinum")
LOG = os.path.expanduser("~/projects/pp_audit.log")
COMPAT = os.path.join(ROOT, "psp", "shim", "psp_compat.h")

db = json.load(open(os.path.join(ROOT, "build", "compile_commands.json")))
for e in db:
    e["file"] = os.path.normpath(os.path.join(e["directory"], e["file"]))
entries = [e for e in db if e["file"].endswith(".c") and e["file"].startswith(ROOT + "/src/")]
only = sys.argv[2:]
if only:
    entries = [e for e in entries if any(o in e["file"] for o in only)]
print(f"{len(entries)} game-code entries (of {len(db)} total)")
if not entries:
    sys.exit("No src/*.c entries found.")

def toks(e):
    return list(e["arguments"]) if "arguments" in e else shlex.split(e["command"])

def find_pch_header(name):
    stem = os.path.basename(name)
    if stem.endswith(".mch"):
        stem = stem[:-4]
    hits = glob.glob(os.path.join(ROOT, "subprojects", "*", "include", "**", stem), recursive=True)
    hits += glob.glob(os.path.join(ROOT, "include", "**", stem), recursive=True)
    return hits[0] if hits else None

def flags_for(e):
    t, d, out, pch, i = toks(e), e["directory"], [], None, 0
    while i < len(t):
        a, p = t[i], None
        if a == "-I" and i + 1 < len(t):
            i += 1
            p = t[i]
        elif a.startswith("-I") and len(a) > 2:
            p = a[2:]
        if p is not None:
            full = os.path.normpath(os.path.join(d, p))
            if os.path.isdir(full):
                out.append("-I" + full)
        elif a.startswith("-D"):
            out.append(a)
        elif a.endswith(".mch"):
            pch = find_pch_header(a) or pch
        i += 1
    if pch:
        out += ["-include", pch]
    return ["-I" + os.path.dirname(COMPAT), "-include", COMPAT] + out

step = max(1, len(entries) // N)
sample = entries[::step][:N]
base = [CC, "-fsyntax-only", "-std=gnu11", "-w", "-fno-strict-aliasing",
        "-fno-short-enums", "-fsigned-char", "-fms-extensions", "-fmax-errors=10",
        "-Wno-error=implicit-int", "-Wno-error=int-conversion",
        "-Wno-error=incompatible-pointer-types", "-Wno-error=implicit-function-declaration"]
env = dict(os.environ, LC_ALL="C")
firsts, missing = collections.Counter(), collections.Counter()
ok = fail = 0
first_example = {}

with open(LOG, "w") as log:
    for e in sample:
        r = subprocess.run(base + flags_for(e) + [e["file"]], capture_output=True,
                           text=True, cwd=e["directory"], env=env)
        log.write(f"=== {e['file']} rc={r.returncode}\n{r.stderr}\n")
        if r.returncode == 0:
            ok += 1
            continue
        fail += 1
        fm = re.search(r"^(\S+?):(\d+):\d+: (?:fatal )?error: (.*)$", r.stderr, re.M)
        if fm:
            path = fm.group(1)
            if path.startswith(ROOT):
                path = os.path.relpath(path, ROOT)
            msg = fm.group(3)
            mh = re.match(r"([\w./+-]+): No such file or directory", msg)
            if mh:
                missing[mh.group(1)] += 1
            key = f"{path}:{fm.group(2)}: {msg}"
            firsts[key] += 1
            first_example.setdefault(key, os.path.relpath(e["file"], ROOT))

print(f"Compiler: {CC} | sampled {len(sample)} files | OK: {ok} | FAILED: {fail}")
print("\n--- FIRST error per failing file (grouped, top 20) ---")
for k, c in firsts.most_common(20):
    print(f"{c:5d}  {k}\n         e.g. {first_example[k]}")
if missing:
    print("\n--- missing headers ---")
    for h, c in missing.most_common(15):
        print(f"{c:5d}  {h}")
print(f"\nFull log: {LOG}")
