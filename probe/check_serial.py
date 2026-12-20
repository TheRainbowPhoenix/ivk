#!/usr/bin/env python3
"""Check all original IVK trampoline results, not just a last-line marker."""
from pathlib import Path
import re
import sys
if len(sys.argv)!=2: sys.exit("usage: check_serial.py SERIAL_LOG")
log=Path(sys.argv[1]).read_text(errors="replace").replace("\r","")
names=("add","sub","xor","tst","mull","addv","movt")
actual=[]
for line in log.splitlines():
    if line.startswith("IVK: RUN "):
        m=re.fullmatch(r"IVK: RUN \d+ (\w+)",line)
        if not m: sys.exit("malformed RUN marker: "+line)
        actual.append(("RUN",m.group(1)))
    elif line.startswith("IVK: RESULT "):
        m=re.fullmatch(r"IVK: RESULT (\w+) (PASS|FAIL) ret=([0-9a-f]{8}) "
          r"rn=([0-9a-f]{8}) rm=([0-9a-f]{8}) t=([0-9a-f]{8}) "
          r"macl=([0-9a-f]{8}) mach=([0-9a-f]{8}) "
          r"sr_before=([0-9a-f]{8}) sr_after=([0-9a-f]{8}) code=([0-9a-f]{8})",line)
        if not m: sys.exit("malformed result: "+line)
        actual.append((m.group(2),m.group(1)))
want=[pair for name in names for pair in (("RUN",name),("PASS",name))]
if actual!=want:
    print("want:",want,"got:",actual)
    sys.exit("missing, reordered, duplicate or failed IVK cases")
for marker in ("IVK: BEGIN engine=upstream-ivk tests=7\n",
               "IVK: PASS 7/7\n", "PE: APP_RETURN 00000000"):
    if marker not in log: sys.exit("missing marker: "+marker)
print("OK: 7 original IVK trampolines executed and passed.")
