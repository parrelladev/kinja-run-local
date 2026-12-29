"""Summarise a boss behaviour file (*_bd.json, BossBODRoot) with BossBehaviourType names."""
import json
import sys

sys.stdout.reconfigure(encoding="utf-8")
NAMES = ["None", "Idle", "PlayAnim", "MoveToTarget", "RandomMoveZ", "RandomMoveX", "ShootBullet", "SectorShootBullet",
         "LoadPrefab", "LoadEarlyWarning", "Surround", "ShakeCamera", "AttackArea", "LoadRectangleEarlyWarning",
         "IgnoreDamage", "PlayAudio", "LockPlayerPos", "Kill", "AddDefense", "Split", "CopySplit", "AddBuff", "Patrol",
         "ThrowBullet", "BounceBullet"]
d = json.load(open(sys.argv[1], encoding="utf-8"))
for b in d["Data"]:
    steps = []
    for s in b["BD"] or []:
        n = NAMES[s["TypeIndex"]] if 0 <= s["TypeIndex"] < len(NAMES) else s["TypeIndex"]
        extra = [x for x in (s.get("Strs") or []) if x]
        steps.append(f"{n}{'(async)' if s.get('IsAsync') else ''}{extra if extra else ''}")
    print(f"Unique {b['Unique']} '{b['Token']}' HP {b['HpLimitMin']}-{b['HpLimitMax']}% rep {b['RepetitionMin']}-{b['RepetitionMax']} gen {b['Generation']} disable {b['Disable']}: " + " -> ".join(steps))
