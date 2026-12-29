"""For call sites of one function in the ORIGINAL libil2cpp.so, show the containing method and the
last 'mov w1, ...' before the call (first int argument). Refuses sites in protected stripes.
Usage: python callsite_args.py <capstone_libdir> <so> <rva-index.json> 0xSITE [...]"""
import bisect
import json
import sys

sys.path.insert(0, sys.argv[1])
import capstone  # noqa: E402

sys.path.insert(0, __file__.replace("\\", "/").rsplit("/", 1)[0])
from readable import code_ok  # noqa: E402

so = open(sys.argv[2], "rb").read()
idx = {int(k, 16): v for k, v in json.load(open(sys.argv[3], encoding="utf-8")).items()}
keys = sorted(idx)
md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
for s in sys.argv[4:]:
    a = int(s, 16)
    j = bisect.bisect_right(keys, a) - 1
    owner = idx[keys[j]]
    if not code_ok(a - 0x40, a + 4):
        print(s, "LISTRA", owner)
        continue
    arg = "?"
    for ins in md.disasm(so[a - 0x40:a + 4], a - 0x40):
        if ins.op_str.startswith("w1,") and ins.mnemonic in ("mov", "orr", "ldr", "ldrb"):
            arg = f"{ins.mnemonic} {ins.op_str}"
    print(s, "w1 =", arg, "|", owner[:110])
