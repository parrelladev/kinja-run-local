"""Decode the type -> class switch of EntityBehaviour.Create (ORIGINAL libil2cpp.so, plaintext range).
Follows each jump table (adrp/add base, ldrsw entries, bias from the preceding 'sub wN, wM, #k'),
and the direct 'cmp w8,#k ; b.eq target' tests; for each target, the first '<Class> .ctor' call after it.
Usage: python switch_map.py <capstone_libdir> <so> <rva-index.json> <start> <end>"""
import json
import struct
import sys

sys.path.insert(0, sys.argv[1])
import capstone  # noqa: E402

so = open(sys.argv[2], "rb").read()
idx = {int(k, 16): v for k, v in json.load(open(sys.argv[3], encoding="utf-8")).items()}
a, b = int(sys.argv[4], 16), int(sys.argv[5], 16)
md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
ins = list(md.disasm(so[a:b], a))
pos = {i.address: n for n, i in enumerate(ins)}


def ctor_after(addr):
    n = pos.get(addr)
    if n is None:
        return None
    for i in ins[n:n + 40]:
        if i.mnemonic == "bl":
            t = int(i.op_str.lstrip("#"), 16)
            name = idx.get(t, "")
            if ".ctor" in name:
                return name.split(" :: ")[0]
        if i.mnemonic in ("ret",):
            break
    return None


result = {}
for n, i in enumerate(ins):
    if i.mnemonic == "br":
        # look back for table base and bias/limit
        base = bias = limit = None
        adrp = {}
        for j in ins[max(0, n - 14):n]:
            ops = j.op_str.replace(" ", "").split(",")
            if j.mnemonic == "adrp":
                adrp[ops[0]] = int(ops[1].lstrip("#"), 16)
            elif j.mnemonic == "add" and len(ops) == 3 and ops[1] in adrp and ops[2].startswith("#"):
                base = adrp[ops[1]] + int(ops[2].lstrip("#"), 16)
            elif j.mnemonic == "sub" and ops[2].startswith("#"):
                bias = int(ops[2].lstrip("#"), 16)
            elif j.mnemonic == "mov" and ops[1].startswith("#-"):
                bias = int(ops[1][2:], 16)   # mov wX, #-k ; add wX, w8, wX  ==> index = type - k
            elif j.mnemonic == "cmp" and ops[1].startswith("#"):
                limit = int(ops[1].lstrip("#"), 16)
        if base is None or limit is None:
            continue
        bias = bias or 0
        for k in range(limit + 1):
            off = struct.unpack_from("<i", so, base + 4 * k)[0]
            tgt = base + off
            result.setdefault(bias + k, ctor_after(tgt))
    if i.mnemonic == "cmp" and n + 1 < len(ins) and ins[n + 1].mnemonic == "b.eq":
        ops = i.op_str.replace(" ", "").split(",")
        if ops[1].startswith("#"):
            k = int(ops[1].lstrip("#"), 16)
            tgt = int(ins[n + 1].op_str.lstrip("#"), 16)
            result.setdefault(k, ctor_after(tgt))
    if i.mnemonic == "cmp" and n + 1 < len(ins) and ins[n + 1].mnemonic == "b.ne":
        ops = i.op_str.replace(" ", "").split(",")
        if ops[1].startswith("#"):
            k = int(ops[1].lstrip("#"), 16)
            result.setdefault(k, ctor_after(ins[n + 2].address))
for k in sorted(result):
    print(k, result[k])
