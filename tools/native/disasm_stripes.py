"""Annotated ARM64 disassembler and GOT/RELA xref helper for libil2cpp.stripes.so (1.9.1).

Uses capstone from tools/native/python-libs and symbol/literal tables from
analysis/il2cpp/script.json to disassemble methods from analysis/metadata/libil2cpp.stripes.so
with automatic resolution of R_AARCH64_RELATIVE GOT relocations (strings, TypeInfo,
and generic MethodInfo pointers).

Usage:
  python tools/native/disasm_stripes.py dis <rva_hex> [rva_hex ...]
  python tools/native/disasm_stripes.py find <regex>
  python tools/native/disasm_stripes.py meta <regex>
  python tools/native/disasm_stripes.py got-xrefs <meta_addr_hex>
"""
import bisect
import json
import pathlib
import re
import struct
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "native" / "python-libs"))
from capstone import CS_ARCH_ARM64, CS_MODE_ARM, Cs  # noqa: E402

SO_PATH = REPO / "analysis" / "metadata" / "libil2cpp.stripes.so"
SCRIPT_JSON = REPO / "analysis" / "il2cpp" / "script.json"


def load_elf_info(data):
    e_phoff = struct.unpack_from("<Q", data, 0x20)[0]
    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_phentsize = struct.unpack_from("<H", data, 0x36)[0]
    e_phnum = struct.unpack_from("<H", data, 0x38)[0]
    e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
    e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
    segs = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags, p_offset, p_vaddr, _paddr, p_filesz, _memsz, _align = struct.unpack_from(
            "<IIQQQQQQ", data, off
        )
        if p_type == 1:  # PT_LOAD
            segs.append((p_vaddr, p_vaddr + p_filesz, p_offset, p_flags))
    rela = {}
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        _name, sh_type, _flags, _addr, sh_offset, sh_size, _link, _info, _align, _entsz = struct.unpack_from(
            "<IIQQQQIIQQ", data, off
        )
        if sh_type == 4:  # SHT_RELA
            for j in range(sh_size // 24):
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", data, sh_offset + j * 24)
                if (r_info & 0xFFFFFFFF) == 1027:  # R_AARCH64_RELATIVE
                    rela[r_offset] = r_addend
    return segs, rela


def vaddr_to_off(segs, va):
    for start, end, foff, _flags in segs:
        if start <= va < end:
            return foff + (va - start)
    return None


def load_symbols():
    sj = json.loads(SCRIPT_JSON.read_text(encoding="utf-8"))
    methods = {m["Address"]: m["Name"] for m in sj.get("ScriptMethod", [])}
    sorted_addrs = sorted(methods.keys())
    meta = {}
    for s in sj.get("ScriptString", []):
        meta[s["Address"]] = f'STR("{s["Value"]}")'
    for m in sj.get("ScriptMetadata", []):
        meta[m["Address"]] = f'META({m["Name"]})'
    for m in sj.get("ScriptMetadataMethod", []):
        meta[m["Address"]] = f'METAMETHOD({m["Name"]})'
    return methods, sorted_addrs, meta


def resolve_addr(addr, rela, meta):
    if addr in meta:
        return meta[addr]
    if addr in rela and rela[addr] in meta:
        return meta[rela[addr]]
    return None


def disasm(data, segs, rela, methods, sorted_addrs, meta, start_va):
    name = methods.get(start_va, "")
    idx = bisect.bisect_right(sorted_addrs, start_va)
    end_va = sorted_addrs[idx] if idx < len(sorted_addrs) else start_va + 0x1000
    size = min(end_va - start_va, 0x2000)
    print(f"\n=== {name} @ 0x{start_va:x}..0x{start_va + size:x} ({size} bytes) ===")
    foff = vaddr_to_off(segs, start_va)
    if foff is None:
        print("  [invalid VA]")
        return
    pro = data[foff : foff + 16]
    print("  prologue16:", " ".join(f"{b:02x}" for b in pro))
    md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    code = data[foff : foff + size]
    adrp_regs = {}
    skip_init = False
    for insn in md.disasm(code, start_va):
        mnem = insn.mnemonic
        ops = insn.op_str
        note = ""
        if mnem == "adrp":
            parts = [p.strip() for p in ops.split(",")]
            if len(parts) == 2 and parts[1].startswith("#0x"):
                adrp_regs[parts[0]] = int(parts[1][1:], 16)
        elif mnem in ("ldr", "add"):
            m = re.match(r"([xw]\d+),\s*\[([xw]\d+),\s*#(0x[0-9a-fA-F]+|\d+)\]", ops)
            if not m:
                m = re.match(r"([xw]\d+),\s*([xw]\d+),\s*#(0x[0-9a-fA-F]+|\d+)", ops)
            if m:
                dst, base, imm = m.group(1), m.group(2), int(m.group(3), 0)
                if base in adrp_regs:
                    addr = adrp_regs[base] + imm
                    r = resolve_addr(addr, rela, meta)
                    if r:
                        note = f"  ; {r}"
                    elif addr in rela:
                        note = f"  ; RELA->0x{rela[addr]:x}"
                if dst in adrp_regs and dst != base:
                    del adrp_regs[dst]
        elif mnem in ("bl", "b"):
            if ops.startswith("#0x"):
                tgt = int(ops[1:], 16)
                if tgt == 0xE07FA4:
                    skip_init = True
                    continue
                if tgt in methods:
                    note = f"  ; {methods[tgt]}"
        if skip_init and mnem in ("adrp", "ldr") and ops.startswith("x0,"):
            continue
        skip_init = False
        print(f"  0x{insn.address:07x}: {mnem:8s} {ops:38s}{note}")


def got_xrefs(data, segs, rela, methods, sorted_addrs, meta_addr):
    slots = [off for off, addend in rela.items() if addend == meta_addr]
    print(f"GOT slots for 0x{meta_addr:x}: {[hex(s) for s in slots]}")
    for slot in slots:
        target_page = slot & ~0xFFF
        imm12 = (slot & 0xFFF) >> 3
        for p_vaddr, p_end, p_offset, p_flags in segs:
            if not (p_flags & 1):
                continue
            p_filesz = p_end - p_vaddr
            for pos in range(0, p_filesz, 4):
                insn = struct.unpack_from("<I", data, p_offset + pos)[0]
                if (insn & 0xFFC00000) == 0xF9400000 and ((insn >> 10) & 0xFFF) == imm12:
                    rn = (insn >> 5) & 0x1F
                    va = p_vaddr + pos
                    for back in range(1, 7):
                        if pos - back * 4 < 0:
                            break
                        prev = struct.unpack_from("<I", data, p_offset + pos - back * 4)[0]
                        if (prev & 0x9F000000) == 0x90000000 and (prev & 0x1F) == rn:
                            immlo = (prev >> 29) & 3
                            immhi = (prev >> 5) & 0x7FFFF
                            imm = (immhi << 2) | immlo
                            if imm & (1 << 20):
                                imm -= 1 << 21
                            page = ((va - back * 4) & ~0xFFF) + (imm << 12)
                            if page == target_page:
                                idx = bisect.bisect_right(sorted_addrs, va) - 1
                                fn = methods[sorted_addrs[idx]] if idx >= 0 else "?"
                                print(f"  0x{va:x} in {fn} (0x{sorted_addrs[idx]:x})")
                            break


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    cmd = sys.argv[1]
    methods, sorted_addrs, meta = load_symbols()
    if cmd == "find":
        rx = re.compile(sys.argv[2], re.I)
        for addr in sorted_addrs:
            if rx.search(methods[addr]):
                print(f"0x{addr:x}: {methods[addr]}")
        return
    if cmd == "meta":
        rx = re.compile(sys.argv[2], re.I)
        for addr, desc in sorted(meta.items()):
            if rx.search(desc):
                print(f"0x{addr:x}: {desc}")
        return
    data = SO_PATH.read_bytes()
    segs, rela = load_elf_info(data)
    if cmd == "dis":
        for arg in sys.argv[2:]:
            disasm(data, segs, rela, methods, sorted_addrs, meta, int(arg, 16))
    elif cmd == "got-xrefs":
        got_xrefs(data, segs, rela, methods, sorted_addrs, int(sys.argv[2], 16))
    else:
        raise SystemExit(f"Unknown command: {cmd}")


if __name__ == "__main__":
    main()
