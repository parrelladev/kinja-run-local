"""Evidence from data (read-only):
1) which UI/test class names have a prefab in the asset database;
2) every BossBOD with Disable=true across clientleveldata*.ht/*_bd.json;
3) FunctionCfg rows that are hidden/disabled.
Usage: python unused_evidence.py <asset_database.json> <tables_dir> <out.json> Name1 [Name2 ...]"""
import glob
import json
import os
import sys

sys.stdout.reconfigure(encoding="utf-8")
db = json.load(open(sys.argv[1], encoding="utf-8"))
tdir, out = sys.argv[2], sys.argv[3]
names = sys.argv[4:]
res = {"prefabs": {}, "disabled_boss_scripts": [], "functions_hidden": []}
for n in names:
    res["prefabs"][n] = [x["FilePath"] for x in db if os.path.splitext(os.path.basename(x["FilePath"]))[0] == n]
for p in glob.glob(os.path.join(tdir, "clientleveldata*.ht", "*_bd.json")):
    d = json.load(open(p, encoding="utf-8"))
    for b in d.get("Data") or []:
        if b.get("Disable"):
            res["disabled_boss_scripts"].append({"file": os.path.basename(p).split("_", 1)[1], "token": b.get("Token"), "unique": b.get("Unique")})
fc = glob.glob(os.path.join(tdir, "clientdata.ht", "*_FunctionCfgCfgData.json"))
if fc:
    for r in json.load(open(fc[0], encoding="utf-8")):
        r = {k: v for k, v in r.items() if not k.startswith("$")}
        if r.get("show") == 0 or r.get("enable") == 0:
            res["functions_hidden"].append({k: r.get(k) for k in ("id", "name", "enable", "show", "desc") if k in r})
json.dump(res, open(out, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
for n, v in res["prefabs"].items():
    print("prefab", n, v)
print("disabled boss scripts", len(res["disabled_boss_scripts"]), res["disabled_boss_scripts"][:12])
print("functions hidden/disabled", len(res["functions_hidden"]), res["functions_hidden"][:25])
