"""Generate offline/native/mage_data.h: every table row and text of the fifth hero (the Shadow Mage, id 4005).

Same method as make_robin_data.py: copies of original 1.9.1 rows with only the listed fields changed.
Unlike Robin, the original game has nothing of this hero, so he also gets his own HeroShow row (Robin's
cameras) and the two ResourceCfg rows with the names of his models.
Descriptions that already exist in the game or in Robin's texts are reused: both heroes always load together.

Usage: python tools/assets/make_mage_data.py [--check]
"""
import make_robin_data as base

OUT = base.REPO / 'offline' / 'native' / 'mage_data.h'
HERO, FRAGMENT, TALENT_GROUP, SHOW, SCREEN = 4005, 704005, 400501, 1010, 2010
SKILL = 'hero_star_skill_4005_%d'  # behaviour groups: the shot of the Frost Wand, which bends towards the enemy
# (skill id, damage per star, stars, seconds between volleys)
VOLLEYS = [(400501, 1.0, 3, 5.0), (400502, 1.0, 5, 5.0), (400503, 2.0, 5, 5.0), (400504, 2.0, 7, 5.0), (400505, 2.0, 7, 3.0)]

# zh-CN, zh-TW, en, ko, ja, de, fr, es, pt, ru, it, id, th, vi, ar, tr
TEXTS = {
    'c_hero_name_4005': ['暗影法师', '暗影法師', 'Shadow Mage', '그림자 마법사', '影の魔術師', 'Schattenmagier', 'Mage des ombres', 'Mago de las Sombras',
        'Mago das Sombras', 'Маг теней', 'Mago delle Ombre', 'Penyihir Bayangan', 'จอมเวทเงา', 'Pháp Sư Bóng Tối', 'ساحر الظلال', 'Gölge Büyücüsü'],
    'c_hero_desc_4005': ['黑暗会记住每一个猎物。', '黑暗會記住每一個獵物。', 'The dark remembers every prey.', '어둠은 모든 사냥감을 기억한다.', '闇はすべての獲物を覚えている。',
        'Die Dunkelheit vergisst keine Beute.', "L'obscurité n'oublie aucune proie.", 'La oscuridad recuerda a cada presa.', 'A escuridão se lembra de cada presa.',
        'Тьма помнит каждую жертву.', "L'oscurità ricorda ogni preda.", 'Kegelapan mengingat setiap mangsa.', 'ความมืดจดจำเหยื่อทุกตัว', 'Bóng tối nhớ mọi con mồi.',
        'الظلام يتذكر كل فريسة.', 'Karanlık her avı hatırlar.'],
    'goods_704005': ['暗影法师碎片', '暗影法師碎片', 'Shadow Mage Shard', '그림자 마법사 조각', '影の魔術師のかけら', 'Schattenmagier-Splitter', 'Fragment de Mage des ombres',
        'Fragmento de Mago de las Sombras', 'Fragmento de Mago das Sombras', 'Маг теней (фраг.)', 'Frammento di Mago delle Ombre', 'Keping Penyihir Bayangan',
        'เศษจอมเวทเงา', 'Mảnh Pháp Sư Bóng Tối', 'شظية ساحر الظلال', 'Gölge Büyücüsü Parçası'],
    'hero_talent_40050101': ['暗影之星', '暗影之星', 'Shadow Stars', '그림자 별', '影の星', 'Schattensterne', "Étoiles d'ombre", 'Estrellas Sombrías', 'Estrelas Sombrias',
        'Звёзды тени', "Stelle d'Ombra", 'Bintang Bayangan', 'ดาวเงา', 'Sao Bóng Tối', 'نجوم الظل', 'Gölge Yıldızları'],
    'hero_talent_desc_40050101': ['每隔5秒射出3颗追踪敌人的星', '每隔5秒射出3顆追蹤敵人的星', 'Every 5 seconds, 3 stars chase the enemies', '5초마다 적을 추적하는 별 3개 발사',
        '5秒ごとに敵を追う星を3つ放つ', 'Alle 5 Sekunden verfolgen 3 Sterne die Gegner', 'Toutes les 5 secondes, 3 étoiles poursuivent les ennemis',
        'Cada 5 segundos, 3 estrellas persiguen a los enemigos', 'A cada 5 segundos, 3 estrelas perseguem os inimigos', 'Каждые 5 секунд 3 звезды преследуют врагов',
        'Ogni 5 secondi, 3 stelle inseguono i nemici', 'Setiap 5 detik, 3 bintang mengejar musuh', 'ทุก 5 วินาที ดาว 3 ดวงไล่ตามศัตรู', 'Mỗi 5 giây, 3 ngôi sao đuổi theo kẻ địch',
        'كل 5 ثوانٍ، 3 نجوم تطارد الأعداء', 'Her 5 saniyede bir 3 yıldız düşmanları kovalar'],
    'hero_talent_40050103': ['黑暗星群', '黑暗星群', 'Dark Constellation', '어둠의 별자리', '闇の星座', 'Dunkles Sternbild', 'Constellation noire', 'Constelación Oscura', 'Constelação Sombria',
        'Тёмное созвездие', 'Costellazione Oscura', 'Rasi Kegelapan', 'กลุ่มดาวมืด', 'Chòm Sao Tối', 'كوكبة الظلام', 'Karanlık Takımyıldız'],
    'hero_talent_desc_40050103': ['暗影之星+2', '暗影之星+2', 'Shadow Stars: +2 stars', '그림자 별: 별 +2', '影の星+2', 'Schattensterne: +2 Sterne', "Étoiles d'ombre : +2 étoiles",
        'Estrellas Sombrías: +2 estrellas', 'Estrelas Sombrias: +2 estrelas', 'Звёзды тени: +2 звезды', "Stelle d'Ombra: +2 stelle", 'Bintang Bayangan: +2 bintang',
        'ดาวเงา: ดาว +2', 'Sao Bóng Tối: +2 sao', 'نجوم الظل: +2 نجمة', 'Gölge Yıldızları: +2 yıldız'],
    'hero_talent_40050104': ['黑暗饥渴', '黑暗飢渴', 'Hunger of the Dark', '어둠의 굶주림', '闇の飢え', 'Hunger der Dunkelheit', 'Faim des ténèbres', 'Hambre de la Oscuridad', 'Fome da Escuridão',
        'Голод тьмы', "Fame dell'Oscurità", 'Lapar Kegelapan', 'ความหิวแห่งความมืด', 'Cơn Đói Bóng Tối', 'جوع الظلام', 'Karanlığın Açlığı'],
    'hero_talent_40050105': ['深渊之核', '深淵之核', 'Core of the Abyss', '심연의 핵', '深淵の核', 'Kern des Abgrunds', "Cœur de l'abîme", 'Núcleo del Abismo', 'Núcleo do Abismo', 'Ядро бездны',
        "Nucleo dell'Abisso", 'Inti Jurang', 'แก่นแห่งห้วงลึก', 'Lõi Vực Thẳm', 'نواة الهاوية', 'Uçurumun Çekirdeği'],
    'hero_talent_desc_40050105': ['暗影之星伤害+100%', '暗影之星傷害+100%', 'Shadow Stars damage +100%', '그림자 별 피해 +100%', '影の星のダメージ+100%', 'Schattensterne: Schaden +100 %',
        "Dégâts d'Étoiles d'ombre +100 %", 'Daño de Estrellas Sombrías +100%', 'Dano de Estrelas Sombrias +100%', 'Урон Звёзд тени +100%', "Danni di Stelle d'Ombra +100%",
        'DMG Bintang Bayangan +100%', 'ความเสียหายดาวเงา +100%', 'Sát thương Sao Bóng Tối +100%', 'ضرر نجوم الظل +100%', 'Gölge Yıldızları hasarı +%100'],
    'hero_talent_40050106': ['暗影契约', '暗影契約', 'Shadow Bargain', '그림자 계약', '影の契約', 'Schattenhandel', "Marché de l'ombre", 'Trato Sombrío', 'Trato Sombrio', 'Сделка с тенью',
        "Patto d'Ombra", 'Perjanjian Bayangan', 'พันธะเงา', 'Giao Kèo Bóng Tối', 'صفقة الظل', 'Gölge Anlaşması'],
    'hero_talent_40050107': ['黑暗星群 II', '黑暗星群 II', 'Dark Constellation II', '어둠의 별자리 II', '闇の星座 II', 'Dunkles Sternbild II', 'Constellation noire II', 'Constelación Oscura II',
        'Constelação Sombria II', 'Тёмное созвездие II', 'Costellazione Oscura II', 'Rasi Kegelapan II', 'กลุ่มดาวมืด II', 'Chòm Sao Tối II', 'كوكبة الظلام II', 'Karanlık Takımyıldız II'],
    'hero_talent_40050108': ['永夜之主', '永夜之主', 'Lord of the Dark', '어둠의 군주', '闇の支配者', 'Herr der Dunkelheit', 'Seigneur des ténèbres', 'Señor de la Oscuridad', 'Senhor da Escuridão',
        'Повелитель тьмы', "Signore dell'Oscurità", 'Penguasa Kegelapan', 'เจ้าแห่งความมืด', 'Chúa Tể Bóng Tối', 'سيد الظلام', 'Karanlığın Efendisi'],
    'hero_talent_desc_40050108': ['暗影之星间隔-2秒', '暗影之星間隔-2秒', 'Shadow Stars interval -2s', '그림자 별 간격 -2초', '影の星の間隔-2秒', 'Schattensterne: Intervall -2 s',
        "Étoiles d'ombre : intervalle -2 s", 'Estrellas Sombrías: intervalo -2 s', 'Estrelas Sombrias: intervalo -2 s', 'Звёзды тени: интервал -2 с', "Stelle d'Ombra: intervallo -2 s",
        'Bintang Bayangan: jeda -2 dtk', 'ดาวเงา: ช่วงเวลา -2 วิ', 'Sao Bóng Tối: giãn cách -2 giây', 'نجوم الظل: الفاصل -2 ث', 'Gölge Yıldızları: aralık -2 sn'],
}
TEXTS['goods_desc_704005'] = TEXTS['goods_704005']


def rows():
    out, table = [], base.table

    def add(cls, key, source, **changes):
        unknown = set(changes) - set(source)
        if unknown:
            raise SystemExit('%s has no field %s' % (cls, unknown))
        out.append((cls, key, {**source, **changes}))

    def one(tab, field, value):
        hit = [r for r in tab if r[field] == value]
        if len(hit) != 1:
            raise SystemExit('%s=%s is not one row' % (field, value))
        return hit[0]

    robin = base.rows()
    def free(cls, field, ids):
        taken = {r[field] for r in table(cls)} | {r[field] for c, _, r in robin if c == cls}
        if taken & set(ids):
            raise SystemExit('%s ids already used: %s' % (cls, taken & set(ids)))

    free('Item', 'id', [FRAGMENT])
    free('HeroCfg', 'id', [HERO])
    free('SkillEditorCfg', 'id', [v[0] for v in VOLLEYS])
    free('HeroShow', 'id', [SHOW])
    free('ResourceCfg', 'id', [SHOW, SCREEN])

    text = 'goods_%d' % FRAGMENT
    add('Item', FRAGMENT, one(table('Item'), 'id', 704003), id=FRAGMENT, icon='hero51', param=HERO, language=text, language_desc='goods_desc_%d' % FRAGMENT,
        name='hero shard 4005', type_desc='hero shard 4005')
    resources = table('ResourceCfg')
    add('ResourceCfg', SHOW, one(resources, 'id', 1003), id=SHOW, res_name='mage', res_path='hero_cat_mage')
    add('ResourceCfg', SCREEN, one(resources, 'id', 2003), id=SCREEN, res_name='mage screen', res_path='display_cat_mage')
    add('HeroShow', SHOW, one(table('HeroShow'), 'id', 1003), id=SHOW, name='mage', fight_model=SHOW, ui_model=SCREEN, ui_icon='anying')
    add('HeroCfg', HERO, one(table('HeroCfg'), 'id', 4003), id=HERO, name='Shadow Mage', desc='', res_id=SHOW, talent_id=TALENT_GROUP,
        fragment_id=FRAGMENT, level_buff=[31400201, 31400202, 31400503, 31400504, 31400505], buff_target=[0, 0, 0, 0, 1])
    for r in [r for r in table('HeroStarCfg') if r['id'] == 4003]:
        add('HeroStarCfg', HERO, r, id=HERO)
    add('HeroGiftsCfg', HERO, one(table('HeroGiftsCfg'), 'hero_id', 4003), hero_id=HERO, is_open=0)

    stars = {r['talent_lvl']: r for r in table('HeroTalentCfg') if r['group_id'] == 400301}
    own = lambda n: ('hero_talent_4005010%d' % n, 'hero_talent_desc_4005010%d' % n)
    kit = {1: (31400511, *own(1)), 2: (20300101, 'hero_talent_10010102', 'hero_talent_desc_10010102'),
           3: (31400512, *own(3)), 4: (31400516, own(4)[0], 'buff_16'), 5: (31400513, *own(5)), 6: (31400517, own(6)[0], 'buff_37'),
           7: (31400514, own(7)[0], own(3)[1]), 8: (31400515, *own(8))}
    for star, (buff, name, desc) in kit.items():
        add('HeroTalentCfg', TALENT_GROUP, stars[star], group_id=TALENT_GROUP, id=40050100 + star, buff_id=buff, effect_target=0,
            icon='hero_talent_%d' % (40050100 + star), language=name, language_desc=desc)
    skills = table('SkillEditorCfg')
    for sid, damage, count, wait in VOLLEYS:
        add('SkillEditorCfg', sid, one(skills, 'id', 100101), id=sid, name='Shadow stars %d' % (sid - 400500), damages=[damage], counts=[count], times=[0.12, wait])

    buffs, new = table('BuffCfg'), []

    def add_buff(i, source, text=None, **changes):
        new.append(i)
        add('BuffCfg', i, one(buffs, 'id', source), id=i, buff_name='Mage %d' % i, buff_desc='Mage %d' % i,
            buff_name_key='buff_name_%d' % i, buff_desc_key=text or 'buff_%d' % i, **changes)
    # Level bonuses: the same as Robin's, with his texts, except the critical damage at level 60.
    add_buff(31400503, 30400305, 'hero_talent_desc_40040106', buff_value=3000)
    add_buff(31400504, 31400322, 'buff_31400404', buff_value=2000)
    add_buff(31400505, 31400201, 'buff_31400405', buff_value=1000)
    add_buff(31400511, 31400301, relate_str_value=[SKILL % 1])
    for n, i in ((2, 31400512), (3, 31400513), (4, 31400514), (5, 31400515)):  # swap level n-1 for level n
        equip, drop = 31400520 + 2 * n, 31400521 + 2 * n
        add_buff(i, 31400302, relative_buff_id=[equip, drop])
        add_buff(equip, 31400309, relate_str_value=[SKILL % n])
        add_buff(drop, 31400310, relate_str_value=[SKILL % (n - 1)])
    add_buff(31400516, 16)
    add_buff(31400517, 37)
    free('BuffCfg', 'id', new)

    known = {r['languages'][1] for r in table('Language')} | {r['languages'][1] for c, _, r in robin if c == 'Language'}
    for n, (key, words) in enumerate(TEXTS.items()):
        if key in known or len(words) != len(base.LANGS) or not all(words):
            raise SystemExit('bad text ' + key)
        out.append(('Language', 0, {'languages': [str(90100 + n), key, '', ''] + words}))
    used = {v for _, _, r in out for k, v in r.items() if k in ('language', 'language_desc')} | {'buff_31400404', 'buff_31400405', 'hero_talent_desc_40040106'}
    missing = used - known - set(TEXTS)
    if missing:
        raise SystemExit('texts without translation: %s' % missing)
    return out


if __name__ == '__main__':
    base.write(OUT, 'Mage', 'make_mage_data.py', [('HeroId', HERO), ('FragmentId', FRAGMENT), ('TalentGroup', TALENT_GROUP), ('Volleys', len(VOLLEYS)),
                                                  ('FirstVolleySkill', VOLLEYS[0][0])], rows())
