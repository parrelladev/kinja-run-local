"""Join the portable PDB (Roslyn build) with the IL2CPP 1.9.1 metadata method list.

Two differences between the DLL described by the PDB and the one compiled by IL2CPP:
1. IFix injected methods (<>iFixBaseProxy_*) and types (IFix.*) after compilation.
2. Type order: Roslyn emits TypeDefs breadth-first (all top-level types, then their nested
   types through a queue); the post-processed DLL (Cecil) lists nested types depth-first,
   right after their parent. Method RIDs follow type order, so we rebuild Roslyn's order.

Usage: python join_pdb.py <game-method-map.json> <game-types.json> <pdb-map.json> <out.json>"""
import collections
import json
import sys

mm = json.load(open(sys.argv[1], encoding="utf-8"))
types = json.load(open(sys.argv[2], encoding="utf-8"))
pdb = json.load(open(sys.argv[3], encoding="utf-8"))
out = sys.argv[4]

IMG = "Assembly-CSharp.dll"
types = sorted((t for t in types if t["image"] == IMG), key=lambda t: t["type_index"])
byval = {t["byval_type_index"]: t["type_index"] for t in types}
tinfo = {t["type_index"]: t for t in types}


def is_ifix_type(t):
    return t["namespace"] == "IFix" or t["name"].startswith("IFix")


def is_ifix_method(m):
    return "iFix" in m["name"]


children = collections.defaultdict(list)
top = []
for t in types:
    if is_ifix_type(t):
        continue
    parent = byval.get(t["declaring_type_index"])
    if parent is None:
        top.append(t["type_index"])
    else:
        children[parent].append(t["type_index"])

# breadth-first, like Roslyn's MetadataWriter
order = []
q = collections.deque(top)
while q:
    ti = q.popleft()
    order.append(ti)
    q.extend(children[ti])

methods_by_type = collections.defaultdict(list)
for m in mm:
    if m["image"] == IMG and not is_ifix_method(m):
        methods_by_type[m["type_index"]].append(m)
for v in methods_by_type.values():
    v.sort(key=lambda m: int(m["token"], 16))

seq = [m for ti in order for m in methods_by_type.get(ti, [])]
print("types", len(order), "methods in roslyn order", len(seq), "pdb rows", pdb["methodDebugRows"])

docs = {d["rid"]: d["name"] for d in pdb["docs"]}
by_rid = {m["rid"]: m for m in pdb["methods"]}


def fullname(ti):
    t = tinfo[ti]
    parent = byval.get(t["declaring_type_index"])
    if parent is not None:
        return fullname(parent) + "/" + t["name"]
    return (t["namespace"] + "." if t["namespace"] else "") + t["name"]


rows = []
for i, m in enumerate(seq, 1):
    p = by_rid.get(i)
    doc = docs.get(p["doc"]) if p and p["doc"] else None
    rows.append({
        "pdb_rid": i, "token": m["token"], "type_index": m["type_index"],
        "class": fullname(m["type_index"]), "name": m["name"], "rva": m["native_address"],
        "doc": doc, "first": p["first"] if p else 0, "last": p["last"] if p else 0,
        "locals": p["locals"] if p else None,
    })
json.dump(rows, open(out, "w", encoding="utf-8"))
print("written", len(rows))
