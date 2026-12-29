"""Write a per-file inventory of game code (Assets/Code) from the joined PDB/metadata data.
Outputs a compact text listing (folder -> file(method count)) and a CSV with every method:
source file, line, class, method, token, RVA and local variable names."""
import collections
import csv
import json
import re
import sys

rows = json.load(open(sys.argv[1], encoding="utf-8"))
out_txt, out_csv = sys.argv[2], sys.argv[3]
prefix = sys.argv[4] if len(sys.argv) > 4 else "Assets/Code"
BS = chr(92)
PRE_RE = re.compile(r"^/Users/[^/]+/\.jenkins/workspace/Kinjarun_Android/HTProject_V/Client/trunk/X01/")


def rel(n):
    n = n.replace(BS, "/")
    return PRE_RE.sub("", n)


# assign doc-less methods (abstract, interface, compiler-generated) to the file of their top-level type
type_doc = collections.defaultdict(collections.Counter)
for r in rows:
    if r["doc"]:
        type_doc[r["class"].split("/")[0]][rel(r["doc"])] += 1
for r in rows:
    r["file"] = rel(r["doc"]) if r["doc"] else None
    if not r["file"]:
        c = type_doc.get(r["class"].split("/")[0])
        r["file"] = c.most_common(1)[0][0] if c else "(sem arquivo)"
        r["file_inferred"] = True

byfolder = collections.defaultdict(collections.Counter)
for r in rows:
    f = r["file"]
    if not f.startswith(prefix):
        continue
    folder, name = f.rsplit("/", 1)
    byfolder[folder][name[:-3]] += 1
with open(out_txt, "w", encoding="utf-8") as fh:
    for folder in sorted(byfolder):
        files = byfolder[folder]
        fh.write(f"## {folder} ({len(files)} arquivos, {sum(files.values())} métodos)\n")
        fh.write(", ".join(f"{k}({v})" for k, v in sorted(files.items())) + "\n")
with open(out_csv, "w", encoding="utf-8", newline="") as fh:
    w = csv.writer(fh)
    w.writerow(["arquivo", "linha", "classe", "metodo", "token", "rva", "locais", "arquivo_inferido"])
    for r in rows:
        w.writerow([r["file"], r["first"], r["class"], r["name"], r["token"], r["rva"],
                    " ".join(r["locals"] or []), "sim" if r.get("file_inferred") else ""])
no_file = sum(1 for r in rows if r["file"] == "(sem arquivo)")
print("methods", len(rows), "without any file", no_file)
