"""Build the message catalogue from dump.cs (names only):
every ET.OuterOpcode constant, its message class fields, interface (IRequest/IResponse/IMessage),
request->response pairing by name (C2G_X <-> G2C_X), push handlers (G2C_*Handler : AMHandler<T>),
and the ET helper methods whose name matches the message. Also the legacy C2S_/S2C_ classes.
Usage: python msg_table.py <dump.cs> <out.md> <out.json>"""
import json
import re
import sys

dump, out_md, out_json = sys.argv[1:4]
lines = open(dump, encoding="utf-8", errors="replace").read().splitlines()
decl_re = re.compile(r"^(?:public|internal)[\w ]* (class|struct|enum) (\S+?)(?: : (.*?))? // TypeDefIndex: (\d+)")
field_re = re.compile(r"^\t(?:public|private|protected|internal)[\w ]*? ([\w<>\[\], .]+?) ([\w<>]+?); // 0x")
const_re = re.compile(r"^\tpublic const ushort (\w+) = (\d+);")
classes = {}
ns = ""
i = 0
while i < len(lines):
    ln = lines[i]
    if ln.startswith("// Namespace: "):
        ns = ln[14:].strip()
    m = decl_re.match(ln)
    if m:
        name, bases = m.group(2), m.group(3) or ""
        body = []
        j = i + 1
        while j < len(lines) and lines[j] != "}":
            body.append(lines[j])
            j += 1
        classes.setdefault((ns, name), {"bases": bases, "body": body, "ti": int(m.group(4))})
        i = j
    i += 1

opc = {}
for ln in classes[("ET", "OuterOpcode")]["body"]:
    m = const_re.match(ln)
    if m:
        opc[m.group(1)] = int(m.group(2))


def fields(c):
    res = []
    for ln in c["body"]:
        m = field_re.match(ln)
        if m and "k__BackingField" in m.group(2):
            res.append((m.group(1), m.group(2).split("<")[1].split(">")[0]))
        elif m and "static" not in ln:
            res.append((m.group(1), m.group(2)))
    return [(t, n) for t, n in res if n not in ("RpcId", "Error", "Message")]


handlers = {}
for (n_s, n), c in classes.items():
    m = re.match(r"AMHandler<(\w+)>", c["bases"])
    if n_s == "ET" and m:
        handlers[m.group(1)] = n
helpers = []
for (n_s, n), c in classes.items():
    if n_s == "ET" and n.endswith("Helper") and "." not in n:
        for ln in c["body"]:
            mm = re.match(r"^\tpublic static \S+ (\w+)\(", ln)
            if mm:
                helpers.append(f"{n}.{mm.group(1)}")

rows = []
for name, code in sorted(opc.items(), key=lambda x: x[1]):
    c = classes.get(("ET", name))
    kind = "?"
    if c:
        b = c["bases"]
        kind = "pedido" if "IRequest" in b else "resposta" if "IResponse" in b else "mensagem" if "IMessage" in b else "dado"
    flds = fields(c) if c else []
    pair = None
    if name.startswith("C2G_"):
        pair = "G2C_" + name[4:] if ("ET", "G2C_" + name[4:]) in classes else None
    elif name.startswith("G2C_"):
        pair = "C2G_" + name[4:] if ("ET", "C2G_" + name[4:]) in classes else None
    key = name[4:] if name[:4] in ("C2G_", "G2C_") else name
    hl = [h for h in helpers if h.split(".")[1].lower() in (key.lower(), "req" + key.lower(), "get" + key.lower())] if name.startswith("C2G_") else []
    rows.append({"opcode": code, "name": name, "kind": kind, "pair": pair, "handler": handlers.get(name),
                 "helpers": hl, "fields": [f"{t} {n}" for t, n in flds]})

legacy = []
for (n_s, n), c in classes.items():
    if n_s == "" and re.match(r"^(C2S|S2C)_", n):
        legacy.append({"name": n, "fields": [f"{t} {f}" for t, f in fields(c)]})
legacy.sort(key=lambda x: x["name"])
json.dump({"et": rows, "legacy": legacy, "handlers": handlers}, open(out_json, "w", encoding="utf-8"), ensure_ascii=False, indent=1)

with open(out_md, "w", encoding="utf-8") as fh:
    fh.write("# Catálogo de mensagens (gerado de dump.cs por tools/study/msg_table.py)\n\n")
    fh.write("Colunas: opcode (`ET.OuterOpcode`), nome, tipo (pela interface), par por nome (P), tratador de envio do servidor "
             "(`AMHandler<T>`, C), helpers com nome correspondente (P), campos (C, sem RpcId/Error/Message).\n\n")
    fh.write("| opcode | mensagem | tipo | par | tratador | helper | campos |\n|---|---|---|---|---|---|---|\n")
    for r in rows:
        fh.write(f"| {r['opcode']} | `{r['name']}` | {r['kind']} | {r['pair'] or ''} | {r['handler'] or ''} | {', '.join(r['helpers'])} | "
                 f"{'; '.join(r['fields'])[:600]} |\n")
    fh.write(f"\n## Camada antiga C2S_/S2C_ ({len(legacy)} classes, sem namespace)\n\n| classe | campos |\n|---|---|\n")
    for r in legacy:
        fh.write(f"| `{r['name']}` | {'; '.join(r['fields'])[:400]} |\n")
kinds = {}
for r in rows:
    kinds[r["kind"]] = kinds.get(r["kind"], 0) + 1
print("opcodes", len(rows), kinds, "handlers", len(handlers), "with helper", sum(1 for r in rows if r["helpers"]),
      "pairs", sum(1 for r in rows if r["pair"] and r["name"].startswith("C2G_")), "legacy", len(legacy))
