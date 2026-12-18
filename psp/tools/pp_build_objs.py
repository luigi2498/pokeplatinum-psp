#!/usr/bin/env python3
"""Compile the decomp's game code to PSP object files (warnings on), then report
(1) warnings/errors by category and (2) symbols referenced but not defined in the game
code, grouped by area.   Usage: pp_build_objs.py [-j N] [--nm-only] [path-substring ...]"""
import argparse, collections, concurrent.futures as cf, functools, glob, json, os, re, shlex, subprocess

ap = argparse.ArgumentParser()
ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
ap.add_argument("--nm-only", action="store_true", help="skip compiling; re-scan existing objects")
ap.add_argument("--libs", action="store_true", help="compile SDK/library sources instead of src/")
ap.add_argument("--shim", action="store_true", help="compile psp/shim/src/*.c with the game flags")
ap.add_argument("only", nargs="*", help="compile only files whose path contains one of these")
args = ap.parse_args()

CC, NM = os.environ.get("CC", "psp-gcc"), os.environ.get("NM", "psp-nm")
ROOT = os.path.expanduser("~/projects/pokeplatinum")
OUT = os.path.join(ROOT, "build-psp")
OBJ = os.path.join(OUT, "obj")
COMPAT = os.path.join(ROOT, "psp", "shim", "psp_compat.h")
ENV = dict(os.environ, LC_ALL="C")
os.makedirs(OBJ, exist_ok=True)

db = json.load(open(os.path.join(ROOT, "build", "compile_commands.json")))
for e in db:
    e["file"] = os.path.normpath(os.path.join(e["directory"], e["file"]))
if args.libs:
    SKIP = ("NitroDWC", "NitroWiFi", "libvct", "libsyscall", "/lib/crypto/", "/lib/gds/", "/lib/ppwlobby/",
            "/tools/", "/libraries/wm/", "/libraries/wbt/", "/libraries/wfs/", "/libraries/wvr/",
            "/libraries/mb/", "/libraries/utest/", "/libraries/mcs/",
            "/mi/src/mi_dma.c", "/gx/src/gx_load3d.c",
            "/libraries/fs/", "/libraries/card/", "/libraries/ctrdg/")
    entries, seen = [], set()
    for e in db:
        f, cmd = e["file"], (e.get("command") or " ".join(e.get("arguments", [])))
        if not f.endswith(".c") or f in seen or f.startswith(ROOT + "/src/") or f.startswith(ROOT + "/build/"):
            continue
        if any(k in f for k in SKIP) or "-DSDK_ARM7" in cmd:
            continue
        seen.add(f)
        entries.append(e)
elif args.shim:
    base_e = next(e for e in db if e["file"] == ROOT + "/src/main.c")
    entries = []
    for f in sorted(glob.glob(os.path.join(ROOT, "psp", "shim", "src", "*.c"))):
        e = dict(base_e)
        e["file"] = f
        entries.append(e)
else:
    entries = [e for e in db if e["file"].endswith(".c") and e["file"].startswith(ROOT + "/src/")]
if args.only:
    entries = [e for e in entries if any(o in e["file"] for o in args.only)]

def toks(e):
    return list(e["arguments"]) if "arguments" in e else shlex.split(e["command"])

@functools.lru_cache(maxsize=None)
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

BASE = [CC, "-c", "-O1", "-G0", "-std=gnu11", "-fno-strict-aliasing", "-fno-short-enums",
        "-fsigned-char", "-fms-extensions", "-fmax-errors=10",
        "-Wimplicit-function-declaration", "-Wint-conversion",
        "-Wincompatible-pointer-types", "-Wreturn-type",
        "-Wno-error=implicit-int", "-Wno-error=int-conversion",
        "-Wno-error=incompatible-pointer-types", "-Wno-error=implicit-function-declaration"]

def objpath(e):
    return os.path.join(OBJ, os.path.relpath(e["file"], ROOT)[:-2] + ".o")

def compile_one(e):
    o = objpath(e)
    os.makedirs(os.path.dirname(o), exist_ok=True)
    r = subprocess.run(BASE + flags_for(e) + ["-o", o, e["file"]], capture_output=True,
                       text=True, cwd=e["directory"], env=ENV)
    return e["file"], r.returncode, r.stderr

W = re.compile(r"^(\S+?):(\d+):\d+: warning: (.*) \[-W([\w=+-]+)\]$", re.M)
E = re.compile(r"^(\S+?):(\d+):\d+: (?:fatal )?error: .*$", re.M)
A = re.compile(r"^.*Error: .*$", re.M)
rel = lambda p: os.path.relpath(p, ROOT) if p.startswith(ROOT) else p

if not args.nm_only:
    print(f"Compiling {len(entries)} files with {args.j} parallel jobs...", flush=True)
    results = []
    with cf.ThreadPoolExecutor(args.j) as ex:
        for i, r in enumerate(ex.map(compile_one, entries), 1):
            results.append(r)
            if i % 100 == 0:
                print(f"  {i}/{len(entries)}", flush=True)
    warn, examples, implicit, fails = collections.Counter(), collections.defaultdict(list), collections.Counter(), []
    with open(os.path.join(OUT, "compile.log"), "w") as log:
        for f, rc, err in results:
            log.write(f"=== {f} rc={rc}\n{err}\n")
            for m in W.finditer(err):
                flag, msg = m.group(4), m.group(3)
                warn[flag] += 1
                if len(examples[flag]) < 3:
                    examples[flag].append(f"{rel(m.group(1))}:{m.group(2)}: {msg[:110]}")
                im = re.search(r"implicit declaration of function '(\w+)'", msg)
                if im:
                    implicit[im.group(1)] += 1
            if rc:
                m = E.search(err) or A.search(err)
                fails.append((rel(f), (m.group(0) if m else err)[:220].strip()))
    print(f"\nCompiled OK: {len(results) - len(fails)}   FAILED: {len(fails)}")
    for f, msg in fails[:25]:
        print(f"  FAIL {f}\n       {msg}")
    if args.libs:
        lkey = lambda f: (re.match(r"^(subprojects/[^/]+/libraries/[^/]+|lib/[^/]+)", rel(f)) or re.match(r"^(.*?/[^/]+)", rel(f))).group(1)
        per = collections.defaultdict(lambda: [0, 0, ""])
        for f, rc, err in results:
            st = per[lkey(f)]
            st[0] += 1
            if rc:
                st[1] += 1
                if not st[2]:
                    m = E.search(err) or A.search(err)
                    st[2] = (m.group(0) if m else err)[:170].strip()
        print("\n--- per-library scorecard (files, failed, first failure) ---")
        for k, (n, bad, msg) in sorted(per.items()):
            print(f"{k}: {n} files, {bad} failed" + (f"\n      {msg}" if bad else ""))
    print("\n--- warnings by type ---")
    for flag, c in warn.most_common(12):
        print(f"{c:6d}  -W{flag}")
        for ex_ in examples[flag]:
            print(f"          {ex_}")
    print("\n--- implicitly declared functions (top 40 by uses) ---")
    for name, c in implicit.most_common(40):
        print(f"{c:5d}  {name}")
    print(f"\nFull compiler log: {os.path.join(OUT, 'compile.log')}")

# ---- undefined symbols across all object files ----
objs = sorted(glob.glob(OBJ + "/**/*.o", recursive=True))
undef, defined = collections.Counter(), set()
for i in range(0, len(objs), 200):
    r = subprocess.run([NM, "-A", "-P", "-g"] + objs[i:i + 200], capture_output=True, text=True)
    for line in r.stdout.splitlines():
        parts = line.split()
        if len(parts) < 3:
            continue
        name, typ = parts[1], parts[2]
        if typ == "U":
            undef[name] += 1
        elif typ not in ("w", "v"):
            defined.add(name)
missing = {s: c for s, c in undef.items() if s not in defined}

AREAS = [
    ("3D geometry (G3 / NNS_G3D)", r"^(G3_|G3X_|G3B_|G3BS_|G3i_|NNS_G3|NNSi_G3|NNS_Gfd)"),
    ("2D engine and sprites (G2 / NNS_G2D)", r"^(G2_|G2S_|G2x_|NNS_G2|NNSi_G2)"),
    ("Display / VRAM setup (GX)", r"^(GX_|GXS_|GXi_|GXx_)"),
    ("Sound (SND / NNS_Snd)", r"^(SND_|SNDi_|SNDEX|NNS_Snd|NNSi_Snd)"),
    ("NitroSystem heaps and lists (NNS_Fnd)", r"^(NNS_Fnd|NNSi_Fnd)"),
    ("Memory / DMA / decompression (MI)", r"^(MI_|MIi_)"),
    ("OS / threads / interrupts / SVC", r"^(OS_|OSi_|SVC_)"),
    ("Files / cartridge (FS / CARD)", r"^(FS_|FSi_|CARD_|CARDi_|CTRDG_)"),
    ("Input / clock / power (PAD TP MIC RTC PM SPI)", r"^(PAD_|TP_|TPi_|MIC_|RTC_|RTCi_|PM_|SPI_)"),
    ("Wireless / network (WM DWC SOC ...)", r"^(WM_|WMi_|WCM_|DWC_|DWCi_|SOC_|SO_|CPS|NHTTP|SSL_|AC_|gs|gt2|ghttp|gp[A-Z]|sake|natneg|qr2)"),
    ("Fixed-point math (FX MTX VEC MATH)", r"^(FX_|FXi_|MTX_|VEC_|QUAT_|MATH_|PSMTX)"),
    ("Strings / utility (STD CP EXI)", r"^(STD_|CP_|EXI_)"),
]
def area(sym):
    for name, rx in AREAS:
        if re.match(rx, sym):
            return name
    return "Other / unclassified"

groups = collections.defaultdict(list)
for s, c in missing.items():
    groups[area(s)].append((c, s))
print(f"\n=== Undefined symbols: {len(missing)} unique (scanned {len(objs)} object files) ===")
for name in [a[0] for a in AREAS] + ["Other / unclassified"]:
    items = sorted(groups.get(name, []), reverse=True)
    if not items:
        continue
    print(f"\n{name}: {len(items)} symbols, {sum(c for c, _ in items)} references")
    print("   " + ", ".join(f"{s}({c})" for c, s in items[:8]))
with open(os.path.join(OUT, "undefined_symbols.txt"), "w") as fh:
    for name in sorted(groups):
        for c, s in sorted(groups[name], reverse=True):
            fh.write(f"{name}\t{c}\t{s}\n")
print(f"\nFull list: {os.path.join(OUT, 'undefined_symbols.txt')}")
if args.only:
    print("(partial run: only the selected files were compiled)")
