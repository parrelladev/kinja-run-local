"""Generate offline/native/robin_data.h: every table row and text of the fourth hero (Robin, id 4004).

Rows are copies of rows of the 1.9.1 tables (analysis/bundles/tables) with only the listed fields
changed, so types and unused fields stay as the game expects. The bridge turns each one into the
original class with JsonConvert and adds it to the game's own tables in memory (extra_heroes_runtime.h).

Usage: python tools/assets/make_robin_data.py [--check]
"""
import glob, json, pathlib, sys

REPO = pathlib.Path(__file__).resolve().parents[2]
TABLES = REPO / 'analysis' / 'bundles' / 'tables' / 'clientdata.ht'
OUT = REPO / 'offline' / 'native' / 'robin_data.h'

HERO, FRAGMENT, TALENT_GROUP = 4004, 704004, 400401
SHOW = 1003  # HeroShow row the game still has for him: models 1003/2003 and his own cameras

# Order of the game's Language.languages, from column 4 on.
LANGS = ['zh-CN', 'zh-TW', 'en', 'ko', 'ja', 'de', 'fr', 'es', 'pt', 'ru', 'it', 'id', 'th', 'vi', 'ar', 'tr']
TEXTS = {
    'c_hero_name_4004': ['绿林射手', '綠林射手', 'Greenwood Archer', '그린우드 궁수', '緑林の射手', 'Grünwald-Schütze', 'Archer de Vertbois',
        'Arquero del Bosque', 'Arqueiro do Bosque', 'Лесной лучник', 'Arciere di Boscoverde', 'Pemanah Rimba', 'นักธนูพงไพร',
        'Cung Thủ Rừng Xanh', 'رامي الغابة', 'Yeşilorman Okçusu'],
    'c_hero_desc_4004': ['箭无虚发，劫富济贫。', '箭無虛發，劫富濟貧。', 'I take from monsters and give to the village.', '괴물에게서 빼앗아 마을에 나눠 주지.',
        '魔物から奪い、村に配る。', 'Ich nehme von den Monstern und gebe dem Dorf.', 'Je prends aux monstres pour donner au village.',
        'Quito a los monstruos para dar a la aldea.', 'Tiro dos monstros para dar à vila.', 'Беру у монстров, отдаю деревне.',
        'Prendo ai mostri per dare al villaggio.', 'Kuambil dari monster, kuberi ke desa.', 'ข้าเอาจากมอนสเตอร์มาให้หมู่บ้าน',
        'Ta lấy của quái vật chia cho dân làng.', 'آخذ من الوحوش وأعطي القرية.', 'Canavarlardan alır, köye veririm.'],
    'goods_704004': ['绿林射手碎片', '綠林射手碎片', 'Greenwood Archer Shard', '그린우드 궁수 조각', '緑林の射手のかけら', 'Grünwald-Schütze-Splitter',
        "Fragment d'Archer de Vertbois", 'Fragmento de Arquero del Bosque', 'Fragmento de Arqueiro do Bosque', 'Лесной лучник (фраг.)',
        'Frammento di Arciere di Boscoverde', 'Keping Pemanah Rimba', 'เศษนักธนูพงไพร', 'Mảnh Cung Thủ Rừng Xanh', 'شظية رامي الغابة',
        'Yeşilorman Okçusu Parçası'],
    'hero_talent_40040101': ['箭雨齐射', '箭雨齊射', 'Arrow Volley', '화살 일제사격', '一斉射撃', 'Pfeilsalve', 'Volée de flèches', 'Ráfaga de flechas',
        'Rajada de Flechas', 'Залп стрел', 'Raffica di frecce', 'Hujan Panah', 'ระดมยิงธนู', 'Loạt Tên', 'وابل السهام', 'Ok Yağmuru'],
    'hero_talent_desc_40040101': ['每隔5秒射出3支箭', '每隔5秒射出3支箭', 'Fires 3 arrows every 5 seconds', '5초마다 화살 3발 발사', '5秒ごとに矢を3本放つ',
        'Feuert alle 5 Sekunden 3 Pfeile ab', 'Tire 3 flèches toutes les 5 secondes', 'Dispara 3 flechas cada 5 segundos',
        'Dispara 3 flechas a cada 5 segundos', 'Выпускает 3 стрелы каждые 5 секунд', 'Scocca 3 frecce ogni 5 secondi',
        'Menembakkan 3 panah setiap 5 detik', 'ยิงธนู 3 ดอกทุก 5 วินาที', 'Bắn 3 mũi tên mỗi 5 giây', 'يطلق 3 سهام كل 5 ثوانٍ',
        'Her 5 saniyede bir 3 ok atar'],
    'hero_talent_40040103': ['满弦', '滿弦', 'Full Quiver', '가득 찬 화살통', '満ちた矢筒', 'Voller Köcher', 'Carquois plein', 'Carcaj lleno', 'Aljava Cheia',
        'Полный колчан', 'Faretra piena', 'Tabung Penuh', 'กระบอกธนูเต็ม', 'Bao Tên Đầy', 'جعبة ممتلئة', 'Dolu Sadak'],
    'hero_talent_desc_40040103': ['箭雨齐射箭矢+2', '箭雨齊射箭矢+2', 'Arrow Volley: +2 arrows', '화살 일제사격: 화살 +2', '一斉射撃の矢+2', 'Pfeilsalve: +2 Pfeile',
        'Volée de flèches : +2 flèches', 'Ráfaga de flechas: +2 flechas', 'Rajada de Flechas: +2 flechas', 'Залп стрел: +2 стрелы',
        'Raffica di frecce: +2 frecce', 'Hujan Panah: +2 panah', 'ระดมยิงธนู: ธนู +2 ดอก', 'Loạt Tên: +2 mũi tên', 'وابل السهام: +2 سهم',
        'Ok Yağmuru: +2 ok'],
    'hero_talent_40040104': ['鹰眼', '鷹眼', 'Hawkeye', '매의 눈', '鷹の目', 'Falkenauge', 'Œil de faucon', 'Ojo de halcón', 'Olho de Gavião', 'Ястребиный глаз',
        'Occhio di falco', 'Mata Elang', 'ตาเหยี่ยว', 'Mắt Diều Hâu', 'عين الصقر', 'Şahin Gözü'],
    'hero_talent_40040105': ['钢制箭头', '鋼製箭頭', 'Steel Arrowheads', '강철 화살촉', '鋼の矢じり', 'Stahlspitzen', "Pointes d'acier", 'Puntas de acero', 'Pontas de Aço',
        'Стальные наконечники', "Punte d'acciaio", 'Mata Panah Baja', 'หัวธนูเหล็กกล้า', 'Đầu Tên Thép', 'رؤوس فولاذية', 'Çelik Uçlar'],
    'hero_talent_desc_40040105': ['箭雨齐射伤害+100%', '箭雨齊射傷害+100%', 'Arrow Volley damage +100%', '화살 일제사격 피해 +100%', '一斉射撃のダメージ+100%',
        'Pfeilsalve: Schaden +100 %', 'Dégâts de Volée de flèches +100 %', 'Daño de Ráfaga de flechas +100%', 'Dano da Rajada de Flechas +100%',
        'Урон залпа стрел +100%', 'Danno di Raffica di frecce +100%', 'Damage Hujan Panah +100%', 'ดาเมจระดมยิงธนู +100%', 'Sát thương Loạt Tên +100%',
        'ضرر وابل السهام +100%', 'Ok Yağmuru hasarı +%100'],
    'hero_talent_40040106': ['致命一箭', '致命一箭', 'Bullseye', '명중의 일격', '的中', 'Volltreffer', 'Dans le mille', 'En el blanco', 'Na Mosca', 'Точно в цель',
        'Centro perfetto', 'Tepat Sasaran', 'เข้าเป้า', 'Trúng Hồng Tâm', 'إصابة محكمة', 'Tam İsabet'],
    'hero_talent_desc_40040106': ['暴击伤害+30%', '暴擊傷害+30%', 'CRIT DMG +30%', '치명타 피해 +30%', 'クリティカルダメージ+30%', 'KRIT-SCH +30 %', 'DÉG DE CRIT +30 %',
        'DÑO CRÍT +30%', 'DANO CRÍT +30%', 'Крит. урон +30%', 'DAN CRIT +30%', 'CRIT DMG +30%', 'ดาเมจคริ +30%', 'ST CHÍ MẠNG +30%', 'الضرر الحاسم +30%',
        'KRİTİK HSR +%30'],
    'hero_talent_40040107': ['满弦 II', '滿弦 II', 'Full Quiver II', '가득 찬 화살통 II', '満ちた矢筒 II', 'Voller Köcher II', 'Carquois plein II', 'Carcaj lleno II',
        'Aljava Cheia II', 'Полный колчан II', 'Faretra piena II', 'Tabung Penuh II', 'กระบอกธนูเต็ม II', 'Bao Tên Đầy II', 'جعبة ممتلئة II', 'Dolu Sadak II'],
    'hero_talent_40040108': ['神射手', '神射手', 'Master Archer', '명궁', '弓の達人', 'Meisterschütze', 'Maître archer', 'Maestro arquero', 'Mestre Arqueiro', 'Мастер-лучник',
        'Maestro arciere', 'Pemanah Ulung', 'ปรมาจารย์ธนู', 'Bậc Thầy Cung Thuật', 'سيد الرماة', 'Usta Okçu'],
    'hero_talent_desc_40040108': ['箭雨齐射间隔-2秒', '箭雨齊射間隔-2秒', 'Arrow Volley interval -2s', '화살 일제사격 간격 -2초', '一斉射撃の間隔-2秒', 'Pfeilsalve: Intervall -2 s',
        'Intervalle de Volée de flèches -2 s', 'Intervalo de Ráfaga de flechas -2 s', 'Intervalo da Rajada de Flechas -2s', 'Интервал залпа стрел -2 с',
        'Intervallo di Raffica di frecce -2 s', 'Interval Hujan Panah -2 dtk', 'ระยะเวลาระดมยิงธนู -2 วินาที', 'Giãn cách Loạt Tên -2 giây',
        'فاصل وابل السهام -2 ث', 'Ok Yağmuru aralığı -2 sn'],
    'buff_31400403': ['暴击率+10%', '暴擊率+10%', 'CRIT Rate +10%', '치명타 확률 +10%', 'クリティカル率+10%', 'KRIT-Rate +10 %', 'Taux de CRIT +10 %', 'Prob. CRÍT +10%',
        'Taxa CRÍT +10%', 'Шанс крит. удара +10%', 'Tasso CRIT +10%', 'CRIT Rate +10%', 'อัตราคริ +10%', 'Tỷ lệ CHÍ MẠNG +10%', 'معدل الضربة الحاسمة +10%',
        'KRİTİK Oranı +%10'],
    'buff_31400404': ['英雄生命+20%', '英雄生命+20%', 'Hero HP +20%', '영웅 HP +20%', 'ヒーローHP+20%', 'Helden-LP +20 %', 'PV du héros +20 %', 'PV del héroe +20%',
        'HP do Herói +20%', 'HP героя +20%', "PS dell'eroe +20%", 'HP Hero +20%', 'HP ฮีโร่ +20%', 'HP anh hùng +20%', 'صحة البطل +20%', 'Kahraman HP +%20'],
    'buff_31400405': ['所有英雄攻击速度+10%', '所有英雄攻擊速度+10%', 'All heroes: Attack Speed +10%', '모든 히어로 공격속도 +10%', 'すべてのヒーローの攻撃速度+10%',
        'Alle Helden: Angriffsgeschwindigkeit +10 %', "Tous les héros : vitesse d'attaque +10 %", 'Todos los héroes: velocidad de ataque +10%',
        'Todos os heróis: Veloc. de Ataque +10%', 'Все герои: скорость атаки +10%', 'Tutti gli Eroi: vel. attacco +10%', 'Semua hero: Kecepatan Serang +10%',
        'ฮีโร่ทั้งหมด: ความเร็วโจมตี +10%', 'Tất cả anh hùng: Tốc độ tấn công +10%', 'كل الأبطال: سرعة الهجوم +10%', 'Tüm kahramanlar: Saldırı Hızı +%10'],
}
TEXTS['goods_desc_704004'] = TEXTS['goods_704004']

SKILL = 'hero_star_skill_4004_%d'  # weapon-behaviour groups: the game's bow shot with the skill rows below
# (skill id, damage per arrow, arrows, seconds between volleys); levels 1..5 of the volley
VOLLEYS = [(400401, 1.2, 3, 5.0), (400402, 1.2, 5, 5.0), (400403, 2.4, 5, 5.0), (400404, 2.4, 7, 5.0), (400405, 2.4, 7, 3.0)]


def table(name):
    path = glob.glob(str(TABLES / ('*_%sCfgData.json' % name)))
    if len(path) != 1:
        raise SystemExit('table %s not found once' % name)
    rows = json.load(open(path[0], encoding='utf-8'))
    return [{k: v for k, v in r.items() if not k.startswith('$')} for r in rows]


def rows():
    # Pictures: names in offline/native/robin_icons.h (make_robin_art.py).
    out = []  # class, key of its static dictionary, row
    def add(cls, key, base, **changes):
        unknown = set(changes) - set(base)
        if unknown:
            raise SystemExit('%s has no field %s' % (cls, unknown))
        out.append((cls, key, {**base, **changes}))

    def one(tab, field, value):
        hit = [r for r in tab if r[field] == value]
        if len(hit) != 1:
            raise SystemExit('%s=%s is not one row' % (field, value))
        return hit[0]

    def free(tab, field, ids, name):
        taken = {r[field] for r in tab} & set(ids)
        if taken:
            raise SystemExit('%s ids already used: %s' % (name, taken))

    items, heroes, stars, talents = table('Item'), table('HeroCfg'), table('HeroStarCfg'), table('HeroTalentCfg')
    skills, buffs, gifts = table('SkillEditorCfg'), table('BuffCfg'), table('HeroGiftsCfg')
    free(items, 'id', [FRAGMENT], 'Item')
    free(heroes, 'id', [HERO], 'HeroCfg')
    free(skills, 'id', [v[0] for v in VOLLEYS], 'SkillEditorCfg')

    text = 'goods_%d' % FRAGMENT
    add('Item', FRAGMENT, one(items, 'id', 704003), id=FRAGMENT, icon='hero41', param=HERO, language=text, language_desc='goods_desc_%d' % FRAGMENT,
        name='hero shard 4004', type_desc='hero shard 4004')
    add('HeroCfg', HERO, one(heroes, 'id', 4003), id=HERO, name='Greenwood Archer', desc='', res_id=SHOW, talent_id=TALENT_GROUP,
        fragment_id=FRAGMENT, level_buff=[31400201, 31400202, 31400403, 31400404, 31400405], buff_target=[0, 0, 0, 0, 1])
    for r in [r for r in stars if r['id'] == 4003]:
        add('HeroStarCfg', HERO, r, id=HERO)
    # Gift page data: closed, only so that a lookup by hero id never comes back empty.
    add('HeroGiftsCfg', HERO, one(gifts, 'hero_id', 4003), hero_id=HERO, is_open=0)

    base = {r['talent_lvl']: r for r in talents if r['group_id'] == 400301}
    # star -> (buff, text key, description key)
    own = lambda n: ('hero_talent_4004010%d' % n, 'hero_talent_desc_4004010%d' % n)
    kit = {1: (31400411, *own(1)), 2: (20300101, 'hero_talent_10010102', 'hero_talent_desc_10010102'),
           3: (31400412, *own(3)), 4: (31400416, own(4)[0], 'buff_44'), 5: (31400413, *own(5)), 6: (31400417, *own(6)),
           7: (31400414, own(7)[0], own(3)[1]), 8: (31400415, *own(8))}
    for star, (buff, name, desc) in kit.items():
        # effect_target 0: only while Robin runs. The other two later heroes use 1 (every hero) at stars 5 and 8.
        add('HeroTalentCfg', TALENT_GROUP, base[star], group_id=TALENT_GROUP, id=40040100 + star, buff_id=buff, effect_target=0,
            icon='hero_talent_%d' % (40040100 + star), language=name, language_desc=desc)

    for sid, damage, arrows, wait in VOLLEYS:
        add('SkillEditorCfg', sid, one(skills, 'id', 100101), id=sid, name='Robin volley %d' % (sid - 400400), damages=[damage],
            counts=[arrows], times=[0.06, wait])

    buff = lambda i: one(buffs, 'id', i)
    new = {}
    def add_buff(i, source, **changes):
        new[i] = 1
        add('BuffCfg', i, buff(source), id=i, buff_name='Robin %d' % i, buff_desc='Robin %d' % i,
            buff_name_key='buff_name_%d' % i, buff_desc_key='buff_%d' % i, **changes)
    add_buff(31400403, 13001001, buff_value=1000, issue=1, level=0, type_id=0)
    add_buff(31400404, 31400322, buff_value=2000)
    add_buff(31400405, 31400201, buff_value=1000)
    add_buff(31400411, 31400301, relate_str_value=[SKILL % 1])
    for n, i in ((2, 31400412), (3, 31400413), (4, 31400414), (5, 31400415)):  # swap level n-1 for level n
        equip, drop = 31400420 + 2 * n, 31400421 + 2 * n
        add_buff(i, 31400302, relative_buff_id=[equip, drop])
        add_buff(equip, 31400309, relate_str_value=[SKILL % n])
        add_buff(drop, 31400310, relate_str_value=[SKILL % (n - 1)])
    add_buff(31400416, 44)
    add_buff(31400417, 30400305, buff_value=3000)
    free(buffs, 'id', new, 'BuffCfg')

    known = {r['languages'][1] for r in table('Language')}
    for n, (key, words) in enumerate(TEXTS.items()):
        if key in known or len(words) != len(LANGS) or not all(words):
            raise SystemExit('bad text ' + key)
        out.append(('Language', 0, {'languages': [str(90000 + n), key, '', ''] + words}))
    used = {v for _, _, r in out for k, v in r.items() if k in ('language', 'language_desc')}
    missing = used - known - set(TEXTS)
    if missing:
        raise SystemExit('texts without translation: %s' % missing)
    return out


def write(out, prefix, script, constants, generated):
    """Header with the rows of one hero (struct HeroRow is in extra_hero_types.h)."""
    lines = ['#pragma once', '// Generated by tools/assets/%s; do not edit.' % script, '#include "extra_hero_types.h"', '', 'namespace kinja {', '',
             'constexpr int32_t %s;' % ', '.join('k%s%s = %d' % (prefix, name, value) for name, value in constants), '',
             'constexpr HeroRow k%sRows[] = {' % prefix]
    for cls, key, row in generated:
        text = json.dumps(row, ensure_ascii=False, separators=(',', ':'))
        lines.append('    {"%s", %d, R"~(%s)~"},' % (cls, key, text))
    lines += ['};', '', '}  // namespace kinja', '']
    text = '\n'.join(lines)
    if '--check' in sys.argv:
        if not out.exists() or out.read_text(encoding='utf-8') != text:
            raise SystemExit('%s is out of date: run tools/assets/%s' % (out.name, script))
        print(out.name, 'up to date')
        return
    out.write_text(text, encoding='utf-8', newline='\n')
    print(out.relative_to(REPO), len(text), 'bytes,', len(generated), 'rows')


def main():
    write(OUT, 'Robin', 'make_robin_data.py', [('HeroId', HERO), ('FragmentId', FRAGMENT), ('TalentGroup', TALENT_GROUP), ('Volleys', len(VOLLEYS)),
                                               ('FirstVolleySkill', VOLLEYS[0][0])], rows())


if __name__ == '__main__':
    main()
