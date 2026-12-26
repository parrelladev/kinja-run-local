"""Build the "Save God Mod" test backup (.kinjabak, format 2) for Kinja Run offline 1.9.1.

Everything at the 1.9.1 maximum, still in Chapter 1, to test Punishment Pacts easily:
- account level 200 (AccountLevelCfg max), level-up rewards 1..199 marked paid in the
  reward ledger so the import does not pay them retroactively;
- all 38 equipment ids at Quality 15 / Level 300 (EquipQualityCfg max), wearing the
  legendary set 5 (1004, 2005, 3004, 4004, 5005, 6005: highest attribute growth);
- talents 210 + 26 extra (BackupCatalog.TALENT_MAX / EXTRA_MAX);
- heroes 1001, 4002, 4003 at 8 stars / level 100 (HeroStarCfg max); HeroTalent stays []
  like every offline-created hero;
- Chapter 1 only (SelectRegion = MaxRegion = 2, chapter = region - 1), no guide running.

Device report 2026-12-17 (v2.4.5, all Pacts on): after the Chapter 1 boss died the hero kept
falling, and ending the run froze on the Chapter 1 reward screen. Cause not traced yet (no
logcat). Traced on 2026-12-25: GuideIds lists the guides that are RUNNING, not the finished ones,
so "--guides all" (the old default) started all of them: "Equip it now!" on every start, and a
server sync at the victory that threw and left the reward screen empty. The bridge now skips that
sync (v3.0.0) and the default is no running guide, like a normal player.

Save Primordial (--weapon-copies 6 --chapter 80 --max-chapter 150 --name "Save Primordial"): the same
account plus unequipped red (quality 11) copies of the eight weapons, to test the Primordial fusion,
and later chapters, where bosses survive more than one hit.

Save Robin (--robin-shards 1800 --max-chapter 150 --weapon 1003 --name "Save Robin"): the same account with
hero 4004 still locked and the shards to unlock him and reach 8 stars. Needs v3.1.0-lab-hero1 or later;
without --robin-shards nothing of his goes in, so older versions accept the file.

Limits come from offline/java/local/kinja/BackupCatalog.java (generated from the APK tables).
The file layout mirrors BackupStore.encode: magic KINJABKP, version 2, CLIENT, files in
BackupStore.FILES order, SHA-256 of the body appended. Validate with BackupStore.decode
(tools/saves/validate.ps1) before using it.
"""
import argparse, hashlib, json, re, struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CATALOG = (ROOT / 'offline/java/local/kinja/BackupCatalog.java').read_text(encoding='utf-8')
STORE = (ROOT / 'offline/java/local/kinja/BackupStore.java').read_text(encoding='utf-8')


def int_list(name):
    return [int(x) for x in re.search(r'static final int\[\] ' + name + r' = \{([^}]*)\}', CATALOG).group(1).split(',')]


def pairs(name):
    body = re.search(r'static final int\[\]\[\] ' + name + r' = \{(.*?)\};', CATALOG).group(1)
    return [tuple(int(v) for v in m.split(',')) for m in re.findall(r'\{([0-9,]+)\}', body)]


FILES = re.findall(r'"([a-z_]+\.json)"', re.search(r'FILES = \{(.*?)\};', STORE, re.S).group(1))
CLIENT = re.search(r'CLIENT = "([^"]+)"', STORE).group(1)
TALENT_MAX, EXTRA_MAX = (int(v) for v in re.search(r'TALENT_MAX = (\d+), EXTRA_MAX = (\d+)', CATALOG).groups())
QUALITY_MAX, LEVEL_MAX = max(pairs('QUALITY'))
EQUIPS = pairs('EQUIPS')
HERO_STARS = pairs('HERO_STARS')
GUIDES = int_list('GUIDES')
REGION_IDS = int_list('REGIONS')
WORN = {1004, 2005, 3004, 4004, 5005, 6005}
ACCOUNT_LEVEL_MAX = 200
ROBIN, ROBIN_SHARD = 4004, 704004
MAGE, MAGE_SHARD = 4005, 704005
HERO_EXP_ITEM = 6001  # spent with coins on hero levels
COPY_QUALITY = 11  # red: material of the Primordial fusion


def compact(value):
    return json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')


def float_bits(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def files(language, account_level, guides, copies=0, chapter=1, max_chapter=1, name='Save God Mod',
          weapon=1004, awaken=False, robin_shards=0, mage_shards=0):
    worn = {e for e in WORN if e // 1000 != 1} | {weapon}
    assert sorted(e for e, _ in EQUIPS) and {p for _, p in EQUIPS} == {1, 2, 3, 4, 5, 6}
    worn_parts = [p for e, p in EQUIPS if e in worn]
    assert sorted(worn_parts) == [1, 2, 3, 4, 5, 6], 'one worn item per part'
    equips = [{'EquipId': e, 'Uid': i + 1, 'Level': LEVEL_MAX, 'Quality': QUALITY_MAX, 'Part': p, 'IsWear': e in worn}
              for i, (e, p) in enumerate(EQUIPS)]
    for e, p in EQUIPS:
        for k in range(copies if p == 1 else 0):
            equips.append({'EquipId': e, 'Uid': len(equips) + 1, 'Level': 1 + 10 * k, 'Quality': COPY_QUALITY, 'Part': p, 'IsWear': False})
    heroes = []
    for hero in sorted({h for h, _, _ in HERO_STARS} - {ROBIN, MAGE}):
        star, level = max((s, lv) for h, s, lv in HERO_STARS if h == hero)
        talents = [hero * 10000 + 100 + s for s in range(1, star + 1)]
        heroes.append({'HeroId': hero, 'Level': level, 'Star': star, 'HeroTalent': talents})
    prefs = [{'Key': k, 'Present': False, 'Value': 0} for k in ('1fight_fail_count', '1drop_die_hint', 'boxguide_close_1', '_manga_state')]
    prefs.append({'Key': 'game_language', 'Present': True, 'Value': language})
    for key, fallback in (('sound_volume', 1.0), ('music_volume', 1.0), ('operation_sensitivity', 0.33)):
        prefs.append({'Key': key, 'Present': False, 'Type': 'float', 'Value': float_bits(fallback)})
    prefs += [{'Key': 'fail_region_%d' % r, 'Present': False, 'Value': 0} for r in REGION_IDS]
    out = {
        'seed_player.json': {'PlayerName': name, 'RegTime': 1, 'LastTime': 1, 'Lang': 'pt', 'Level': account_level,
                             'Coin': 99999999, 'Diamond': 999999, 'Power': 30, 'Exp': 0, 'IsNewDay': False,
                             'CumulativeLoginDays': 1, 'PlayerStatus': ['8', '9', '10'],
                             'PlayerStatusTime': [4102444800, 4102444800, 4102444800], 'RenameCount': 0, 'Icon': 0,
                             'IconFrame': 0, 'Union': 0, 'UnionHelpLastTime': 0},
        'seed_regions.json': {'SelectRegion': chapter + 1, 'MaxRegion': max_chapter + 1, 'MaxRegionProgress': 0,
                              'RegionsInfo': [{'RegionId': r, 'IsPass': 1 < r <= max_chapter, 'MaxScore': 0, 'ConsecutiveLostCount': 0,
                                               'DifficultPass': [False, False]} for r in range(1, max_chapter + 2)],
                              'SupportGifts': []},
        'seed_items.json': {'ItemsInfo': [{'ItemId': HERO_EXP_ITEM, 'Count': 999999},
                                          *([{'ItemId': ROBIN_SHARD, 'Count': robin_shards}] if robin_shards else []),
                                          *([{'ItemId': MAGE_SHARD, 'Count': mage_shards}] if mage_shards else [])] if robin_shards or mage_shards else []},
        'seed_equipment.json': {'EquipsInfo': equips},
        'seed_talents.json': {'TalentLevel': TALENT_MAX, 'ExtraTalentLevel': EXTRA_MAX},
        'seed_heroes.json': {'EquipHeroId': 1001, 'HerosInfo': heroes},
        'seed_guide.json': {'GuideIds': GUIDES if guides == 'all' else []},
        'seed_shop_chests.json': json.loads((ROOT / 'offline/assets/seed_shop_chests.json').read_text(encoding='utf-8')),
        'local_preferences.json': {'Values': prefs},
        'reward_ledger.json': {'Version': 1, 'Paid': ['level_up:%d' % n for n in range(1, account_level)],
                               'VictoryCrystalCounter': 0, 'DefeatPaidCount': 0, 'DefeatPaidDay': 0},
    }
    if awaken:
        out['primordial_state.json'] = {'Version': 1, 'WeaponMask': 255}
    return {name: compact(out[name]) for name in FILES if name in out}


def encode(data):
    body = struct.pack('>q', 0x4b494e4a41424b50) + struct.pack('>i', 2)
    client = CLIENT.encode('utf-8')
    body += struct.pack('>H', len(client)) + client + struct.pack('>i', len(data))
    for name, blob in data.items():  # already in FILES order
        n = name.encode('utf-8')
        body += struct.pack('>H', len(n)) + n + struct.pack('>i', len(blob)) + blob
    return body + hashlib.sha256(body).digest()


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--output', type=Path, required=True)
    ap.add_argument('--language', type=int, default=8, help='ConfigTool language index (8 = Portuguese)')
    ap.add_argument('--account-level', type=int, default=ACCOUNT_LEVEL_MAX, help='1..200')
    ap.add_argument('--guides', choices=('all', 'fresh'), default='fresh',
                    help='fresh: no guide running; all: every guide running (reproduces the 2026-12-17 report)')
    ap.add_argument('--weapon-copies', type=int, default=0, help='extra red copies of each weapon')
    ap.add_argument('--chapter', type=int, default=1, help='selected chapter')
    ap.add_argument('--max-chapter', type=int, default=1, help='last open chapter, 1..150')
    ap.add_argument('--weapon', type=int, default=1004, help='worn weapon, 1001..1008')
    ap.add_argument('--awaken', action='store_true', help='all eight weapons already Primordial')
    ap.add_argument('--robin-shards', type=int, default=0, help='shards of hero 4004, left locked')
    ap.add_argument('--mage-shards', type=int, default=0, help='shards of hero 4005, left locked')
    ap.add_argument('--name', default='Save God Mod')
    a = ap.parse_args()
    assert 1 <= a.chapter <= a.max_chapter <= 150 and a.weapon_copies >= 0 and a.robin_shards >= 0 and a.mage_shards >= 0
    assert 1001 <= a.weapon <= 1008
    assert 1 <= a.account_level <= ACCOUNT_LEVEL_MAX
    blob = encode(files(a.language, a.account_level, a.guides, a.weapon_copies, a.chapter, a.max_chapter, a.name, a.weapon, a.awaken, a.robin_shards, a.mage_shards))
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_bytes(blob)
    print('%s %d bytes sha256 %s' % (a.output, len(blob), hashlib.sha256(blob).hexdigest().upper()))
