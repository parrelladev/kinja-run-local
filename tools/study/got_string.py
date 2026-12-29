"""Resolve a GOT/data slot of the ORIGINAL libil2cpp.so to the IL2CPP string literal it points to
(via the R_AARCH64_RELATIVE addend in .rela.dyn, then stringliteral.json). Read-only.
Usage: python got_string.py <so> <stringliteral.json> 0xSLOT [...]"""
import json
import struct
import sys

so = open(sys.argv[1], "rb").read()
lits = {int(x["address"], 16): x["value"] for x in json.load(open(sys.argv[2], encoding="utf-8"))}
RELA_START, RELA_END = 0x2E140, 0xAFA070  # .rela.dyn (file offset == VA in LOAD0)
want = {int(a, 16) for a in sys.argv[3:]}
found = {}
for off in range(RELA_START, RELA_END, 24):
    r_off, r_info, r_add = struct.unpack_from("<QQq", so, off)
    if r_off in want:
        found[r_off] = (r_info & 0xFFFFFFFF, r_add)
for a in sorted(want):
    t, add = found.get(a, (None, None))
    print(hex(a), "type", t, "addend", hex(add) if add is not None else None, "->", repr(lits.get(add)) if add else "?")
