"""Tell whether a method's bytes lie entirely in a PLAINTEXT part of the original libil2cpp.so.
Layout (RECOVERY.md, matches observed entropy): section il2cpp starts 0xe90c28; cipher start 0xe92000;
[0xe92000,0xe96000) AES; from 0xea2000 the first 16 KiB of every 64 KiB block is XOR+permuted.
.rodata: start 0x3700440, cipher start 0x3702000, stripes from 0x3712000.
Method end = next method start (from the 1.9.1 method map).
Usage: python readable.py <joined.json> Class::Method [...]   (or Class to list all its methods)"""
import bisect
import json
import sys


def stripe(a, base):
    return a >= base and (a - base) % 0x10000 < 0x4000


def code_ok(a, b):
    if a < 0xE96000:
        return a >= 0xE90C28 and b <= 0xE92000 or a >= 0xE96000
    x = a
    while x < b:
        if 0xE92000 <= x < 0xE96000 or stripe(x, 0xEA2000):
            return False
        x += 4
    return True


def rodata_ok(a):
    return not (0x3702000 <= a < 0x3706000 or stripe(a, 0x3712000))


if __name__ == "__main__":
    rows = json.load(open(sys.argv[1], encoding="utf-8"))
    starts = sorted({int(r["rva"], 16) for r in rows if r["rva"] != "0x0"})
    for q in sys.argv[2:]:
        cls, _, meth = q.partition("::")
        for r in rows:
            if r["class"] == cls and (not meth or r["name"] == meth) and r["rva"] != "0x0":
                a = int(r["rva"], 16)
                i = bisect.bisect_right(starts, a)
                b = starts[i] if i < len(starts) else a + 0x400
                print(f"{'CLARO ' if code_ok(a, b) else 'LISTRA'} {r['class']}::{r['name']} {hex(a)}-{hex(b)} ({b - a} bytes) linhas {r['first']}-{r['last']} locais={r['locals']}")
