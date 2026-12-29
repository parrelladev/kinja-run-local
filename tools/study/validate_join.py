"""Validate the PDB join: for every top-level class that has a source file of the same name,
check that most of its methods (nested types included) map to that file."""
import collections
import json
import sys

rows = json.load(open(sys.argv[1], encoding="utf-8"))
pdb = json.load(open(sys.argv[2], encoding="utf-8"))


def stem(p):
    return p.replace("\\", "/").rsplit("/", 1)[-1].rsplit(".", 1)[0]


stems = set(stem(d["name"]) for d in pdb["docs"])
by = collections.defaultdict(collections.Counter)
for r in rows:
    if r["doc"]:
        outer = r["class"].split("/")[0].rsplit(".", 1)[-1].split("`")[0]
        by[outer][stem(r["doc"])] += 1
tested = good = 0
bad = []
for c, cnt in by.items():
    if c in stems:
        tested += 1
        if cnt.most_common(1)[0][0] == c:
            good += 1
        else:
            bad.append((c, cnt.most_common(2)))
print("top-level classes with a same-named file", tested, "agree", good)
for b in bad[:25]:
    print("  ", b)
for want in sys.argv[3:]:
    print(want, by[want].most_common(3))
