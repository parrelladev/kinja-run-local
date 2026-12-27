"""Generate offline/native/blade_data.h: hero 1001 (Vengeance Blade) as an SR hero.

In the 1.9.1 tables the rarity is a label: the base attributes and the price are those of the SR heroes. Only her
level bonuses were smaller, and the one of level 100 did not reach the other heroes. Both become like theirs.
Usage: python tools/assets/make_blade_data.py [--check]
"""
import make_robin_data as base

OUT = base.REPO / 'offline' / 'native' / 'blade_data.h'
HERO, SHARD, LAST_BONUS = 1001, 701001, 31100115
# Her last bonus, now for every hero. Shorter than the original text, which did not fit with "All heroes:" before it.
TEXT = ['所有英雄：每局免疫1次致死伤害', '所有英雄：每局免疫1次致死傷害', 'All heroes: survive 1 lethal hit per run', '모든 히어로: 매 판 치명타 1회 생존', 'すべてのヒーロー：1プレイに1回致死ダメージ無効',
        'Alle Helden: überleben 1 tödlichen Treffer pro Lauf', 'Tous les héros : survivent à 1 coup mortel par partie', 'Todos los héroes: sobreviven a 1 golpe letal por partida',
        'Todos os heróis: resistem a 1 golpe fatal por partida', 'Все герои: переживают 1 смертельный удар за забег', 'Tutti gli Eroi: sopravvivono a 1 colpo letale a partita',
        'Semua hero: bertahan dari 1 serangan fatal per lari', 'ฮีโร่ทั้งหมด: รอดจากการโจมตีถึงตาย 1 ครั้งต่อรอบ', 'Tất cả anh hùng: sống sót qua 1 đòn chí mạng mỗi lượt',
        'كل الأبطال: النجاة من ضربة قاتلة واحدة في كل جولة', 'Tüm kahramanlar: koşu başına 1 ölümcül darbeden kurtulur']

def one(name, value):
    hit = [r for r in base.table(name) if r['id'] == value]
    if len(hit) != 1:
        raise SystemExit('%s %d is not one row' % (name, value))
    return hit[0]


def rows():
    if len(TEXT) != len(base.LANGS):
        raise SystemExit('a language is missing')
    if any(r['id'] == LAST_BONUS for r in base.table('BuffCfg')):
        raise SystemExit('buff %d is taken' % LAST_BONUS)
    new = [('BuffCfg', LAST_BONUS, dict(one('BuffCfg', 31100105), id=LAST_BONUS, buff_desc_key='buff_%d' % LAST_BONUS)),
           ('Language', 0, {'languages': ['90200', 'buff_%d' % LAST_BONUS, '', ''] + TEXT})]
    hero = dict(one('HeroCfg', HERO), quality=2, level_buff=[31400201, 31400202, 31100103, 31100104, LAST_BONUS], buff_target=[0, 0, 0, 0, 1])
    # A key above 0 in the last two rows is a row the game already has: only the fields listed in the runtime change.
    return new + [('HeroCfg', HERO, hero), ('Item', SHARD, dict(one('Item', SHARD), quality=3))]


if __name__ == '__main__':
    base.write(OUT, 'Blade', 'make_blade_data.py', [('HeroId', HERO), ('NewRows', 2)], rows())
