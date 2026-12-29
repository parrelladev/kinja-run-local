"""Scan every BL/B instruction in the PLAINTEXT parts of the original libil2cpp.so (.text + il2cpp sections)
and collect call targets; also collect 64-bit pointers in .data.rel.ro/.data that equal a method RVA
(vtables, delegates, method pointers). Then report, for chosen classes, which methods are never targeted.
Absence is evidence of non-use only for the ~75% of code that is readable (stripes stay closed).
Usage: python call_scan.py <so> <joined.json> <rva-index.json> <out.json>"""
import json
import struct
import sys

sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from readable import stripe  # noqa: E402

so = open(sys.argv[1], "rb").read()
rows = json.load(open(sys.argv[2], encoding="utf-8"))
idx = {int(k, 16): v for k, v in json.load(open(sys.argv[3], encoding="utf-8")).items()}
starts = set(idx) | {int(r["rva"], 16) for r in rows if r["rva"] != "0x0"}
targets = {}
lo, hi = 0xAFF250, 0x3700440
a = lo
while a < hi:
    if 0xE92000 <= a < 0xE96000 or stripe(a, 0xEA2000) or (a < 0xE90C28 and 0xB01000 <= a < 0xB05000):
        a += 4
        continue
    w = struct.unpack_from("<I", so, a)[0]
    op = w >> 26
    if op in (0x25, 0x05):  # BL / B
        imm = w & 0x3FFFFFF
        if imm & 0x2000000:
            imm -= 0x4000000
        t = a + imm * 4
        if t in starts:
            targets[t] = targets.get(t, 0) + 1
    a += 4
# pointers in data segments (file offset = VA - 0x455b5b8 + 72660408 for LOAD1)
ptrs = {}
seg_va, seg_off, seg_size = 0x455B5B8, 72660408, 5428992
for off in range(0, seg_size - 8, 8):
    v = struct.unpack_from("<Q", so, seg_off + off)[0]
    if v in starts:
        ptrs[v] = ptrs.get(v, 0) + 1
# relocated pointers (RELATIVE addends) also count
for off in range(0x2E140, 0xAFA070, 24):
    r_off, r_info, r_add = struct.unpack_from("<QQq", so, off)
    if (r_info & 0xFFFFFFFF) == 1027 and r_add in starts:
        ptrs[r_add] = ptrs.get(r_add, 0) + 1
json.dump({"calls": {hex(k): v for k, v in targets.items()}, "ptrs": {hex(k): v for k, v in ptrs.items()}},
          open(sys.argv[4], "w"))
print("call targets", len(targets), "pointer targets", len(ptrs))
