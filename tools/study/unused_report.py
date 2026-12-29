"""Count direct calls (from call_scan.py) to the static accessors of every table class
(Assets/Code/Config/TableData) and to the methods of selected classes.
Pointer tables are ignored: IL2CPP keeps a pointer to every method, so they prove nothing.
Usage: python unused_report.py <joined.json> <callscan.json> <dump.cs> <out.json> [Class ...]"""
import collections
import json
import re
import sys

rows = json.load(open(sys.argv[1], encoding="utf-8"))
calls = {int(k, 16): v for k, v in json.load(open(sys.argv[2], encoding="utf-8"))["calls"].items()}
dump = open(sys.argv[3], encoding="utf-8", errors="replace").read().splitlines()
extra = sys.argv[5:]
static_names = set()
cur = None
for ln in dump:
    m = re.match(r"^(?:public|internal)[\w ]* class (\w+) : ConfigBase", ln)
    if m:
        cur = m.group(1)
        continue
    if ln.startswith("}"):
        cur = None
    if cur and re.match(r"^\tpublic static ", ln) and "(" in ln:
        static_names.add((cur, re.search(r" (\w+)\(", ln).group(1)))
by_class = collections.defaultdict(list)
for r in rows:
    f = r["doc"] or ""
    if "/Config/TableData/" in f.replace(chr(92), "/") and r["rva"] != "0x0":
        cls = r["class"].split("/")[0]
        if (cls, r["name"]) in static_names:
            by_class[cls].append((r["name"], calls.get(int(r["rva"], 16), 0)))
tables = {c: {"static_calls": sum(n for _, n in ms), "methods": ms} for c, ms in sorted(by_class.items())}
unread = [c for c, v in tables.items() if v["static_calls"] == 0]
sel = {}
for c in extra:
    ms = [(r["name"], r["rva"], calls.get(int(r["rva"], 16), 0)) for r in rows if r["class"].split("/")[0] == c and r["rva"] != "0x0"]
    sel[c] = {"total_calls": sum(x[2] for x in ms), "methods": ms}
json.dump({"tables": tables, "tables_without_calls": unread, "classes": sel}, open(sys.argv[4], "w", encoding="utf-8"), indent=1)
print("table classes", len(tables), "without any direct call to their static accessors:", len(unread))
print(unread)
for c, v in sel.items():
    print(c, v["total_calls"], [(n, k) for n, _, k in v["methods"] if k][:8])
