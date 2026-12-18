#!/bin/bash
# Rebuild everything and link: game code, libraries, shim, stubs, EBOOT.
cd ~/projects/pokeplatinum || exit 1
mkdir -p build-psp
run() {
    echo "== $*"
    "$@" > build-psp/last.log 2>&1 || { echo "FAILED:"; grep -E "error|Error|undefined|multiple" build-psp/last.log | head -30; tail -5 build-psp/last.log; exit 1; }
    grep -E "^Compiled OK|^Undefined:|^Silent stubs|^Trap stubs|EBOOT" build-psp/last.log
}
run python3 psp/tools/pp_build_objs.py
run python3 psp/tools/pp_build_objs.py --libs
run python3 psp/tools/pp_build_objs.py --shim
run python3 psp/tools/pp_link_report.py
run make -f Makefile.psp 'STRIP=psp-strip --strip-debug'
ls -l EBOOT.PBP
