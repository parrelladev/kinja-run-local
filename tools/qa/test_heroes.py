"""Test every hero of a test copy from end to end, without blind taps (see kinja_qa.py).

    python tools/qa/test_heroes.py [--apk build/x.apk] [--out build/qa-heroes] [--no-run] [--serial X]

Starts from a fixed save, so the result does not depend on the previous test. Then:
1. icons: visits card, training and stars of every hero, in every order of pairs, and compares each screen
   with the one seen when that hero is alone on a fresh screen. An icon that has a name and no drawing, or that changed, is a failure.
2. progress: takes the last hero from locked to 8 stars with the buttons, checking save and memory.
3. restart: the same progress must be there afterwards.
4. run: starts chapter 1 with that hero.
Prints one line per check, saves one picture sheet and ends with code 1 if anything failed.
"""
import argparse, itertools, pathlib, sys, time

import kinja_qa

SCREEN = 'UIHeroInfomation'
# Frame ornament that the original atlas lacks: it is missing for every hero, 1001 included.
ORIGINAL_HOLES = {'quality_lv_4'}
# Pages of the screen that stay behind the one in front, still showing the previous hero.
BEHIND = {'cartao': '/unitPanel/', 'treino': '/StarInfo/', 'estrelas': '/Levellnfo/'}
CARDS = [1001, 4002, 4003, 4004, 4005]  # heroes in the order of the cards; a copy may have fewer
STAR_COST_ITEM = 1800  # shards that take a hero from locked to 8 stars


class Report:
    def __init__(self):
        self.failed, self.start = [], time.time()

    def check(self, ok, name, detail=''):
        print('%s  %5.1fs  %s%s' % ('ok   ' if ok else 'FALHA', time.time() - self.start, name, ': ' + detail if detail and not ok else ''), flush=True)
        if not ok:
            self.failed.append(name)
        return ok


def fixed_save(heroes):
    """Every hero but the last one owned; shards, coins and level material for the last one."""
    owned = [{'HeroId': h, 'Level': 1, 'Star': 1, 'HeroTalent': []} for h in heroes[:-1]]
    regions = [{'RegionId': r, 'IsPass': r < 14, 'MaxScore': 0, 'ConsecutiveLostCount': 0, 'DifficultPass': [False, False]} for r in range(1, 15)]
    return {
        'seed_heroes.json': {'EquipHeroId': heroes[0], 'HerosInfo': owned},
        'seed_items.json': {'ItemsInfo': [{'ItemId': 6001, 'Count': 200000}, {'ItemId': 700000 + heroes[-1], 'Count': STAR_COST_ITEM}]},
        'seed_regions.json': {'SelectRegion': 2, 'MaxRegion': 14, 'MaxRegionProgress': 100, 'RegionsInfo': regions, 'SupportGifts': []},
    }


def until(game, test, timeout=6):
    """Poll the state until test(state) is true. Returns the last state and whether it passed."""
    end = time.time() + timeout
    while True:
        state = game.state()
        if test(state) or time.time() > end:
            return state, bool(test(state))
        time.sleep(0.05)


def open_heroes(game):
    game.click('UIMainPanel', 'tabHero/togHero')
    game.click('UIMainPanel', 'btnSelectHero')
    game.wait('open', SCREEN)


def drag_row(game, to_the_end):
    """A finger dragging the row of cards, then time for it to stop."""
    x = (600, 120) if to_the_end else (120, 600)
    k = int(game.adb('shell', 'wm', 'size').split()[-1].split('x')[0]) / 720  # the numbers are of a 720x1280 screen
    game.adb('shell', 'input', 'swipe', *(str(round(v * k)) for v in (x[0], 1190, x[1], 1190)), '300')
    time.sleep(1.0)


def can_touch(game, card):
    return any(b['free'] for b in game.buttons(SCREEN) if b['path'].endswith('heroItem%d/imgIconTex' % card))


def tap_card(game, card):
    if not can_touch(game, card):
        time.sleep(0.8)  # the cards slide in when the screen opens, and the game ignores drags until then
        if not can_touch(game, card):
            drag_row(game, card > 3)
    game.click(SCREEN, 'heroItem%d/imgIconTex' % card)
    time.sleep(0.4)  # the game slides a cut card into view


def cards_left(game):
    """Bright pixels where the training page has only its dark blue bar: a card the row left behind."""
    import io
    from PIL import Image
    picture = Image.open(io.BytesIO(game.adb('exec-out', 'screencap', '-p', binary=True))).convert('RGB')
    bar = picture.resize((720, 1280)).crop((180, 1165, 720, 1280))  # right of the Back button
    return sum(count for count, pixel in bar.getcolors(bar.width * bar.height) if max(pixel) > 150) > 20


def heroes_on_screen(game):
    """Cards that are not a "???" plate. Restarts first: the game may be on any screen."""
    game.boot()
    open_heroes(game)
    cards = [b for b in game.buttons(SCREEN) if '/heroItem' in b['path'] and '???' not in b['text']]
    if len(cards) > len(CARDS):
        raise kinja_qa.QaError('%d hero cards, %d known: add the new id to CARDS' % (len(cards), len(CARDS)))
    return CARDS[:len(cards)]


def icons(game, step):
    """Icons in sight, without the red dots, which come and go with the account."""
    seen = {}
    for s in game.sprites(SCREEN):
        if s['sprite'].startswith('red_point') or BEHIND[step] in s['path']:
            continue
        key = s['path']
        n = 0
        while (key, n) in seen:
            n += 1
        seen[(key, n)] = (s['sprite'], s['drawn'])
    return seen


def settled_icons(game, step, timeout=3):
    last, end = icons(game, step), time.time() + timeout
    while time.time() < end:
        time.sleep(0.1)
        now = icons(game, step)
        if now == last:
            return now
        last = now
    return last


def visit(game, card, pictures=None, tag=''):
    """Card, training and stars of one hero: icons of each step."""
    tap_card(game, card)
    steps = {'cartao': settled_icons(game, 'cartao')}
    game.click(SCREEN, 'btnTrainHero')
    steps['treino'] = settled_icons(game, 'treino')
    game.click(SCREEN, 'btnStarUpPage')
    steps['estrelas'] = settled_icons(game, 'estrelas')
    if pictures is not None:
        time.sleep(0.5)  # the page slides in; only the picture needs it
        pictures.append((game.adb('exec-out', 'screencap', '-p', binary=True), tag))
    game.click(SCREEN, 'btnBack')
    return steps


def holes(steps):
    return ['%s %s' % (step, sprite) for step, seen in steps.items() for sprite, drawn in seen.values() if not drawn and sprite not in ORIGINAL_HOLES]


def changes(first, now):
    out = []
    for step in first:
        for key in sorted(set(first[step]) | set(now[step])):
            if first[step].get(key) != now[step].get(key):
                out.append('%s %s %s -> %s' % (step, key[0].rsplit('/', 2)[-1], first[step].get(key), now[step].get(key)))
    return out


def tour(count):
    """Every ordered pair of cards, one after the other: A then B may break B, and B then A may break A."""
    left, path = set(itertools.permutations(range(1, count + 1), 2)), [1]
    while left:
        nexts = [b for a, b in sorted(left) if a == path[-1]]
        if nexts:
            left.discard((path[-1], nexts[0]))
            path.append(nexts[0])
        else:
            path.append(min(left)[0])
    return path


def sheet(pictures, path):
    import io
    from PIL import Image
    images = [Image.open(io.BytesIO(raw)).convert('RGB') for raw, _ in pictures]
    if not images:
        return
    w, h, columns = 240, 427, 6
    out = Image.new('RGB', (w * min(columns, len(images)), h * ((len(images) + columns - 1) // columns)))
    for i, image in enumerate(images):
        out.paste(image.resize((w, h)), (i % columns * w, i // columns * h))
    out.save(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--apk')
    ap.add_argument('--out', default=str(kinja_qa.ROOT / 'build/qa-heroes'))
    ap.add_argument('--heroes', help='ids in the order of the cards, default: the ones on the screen; the last one is taken to 8 stars')
    ap.add_argument('--no-run', action='store_true', help='skip the run')
    ap.add_argument('--serial')
    a = ap.parse_args()
    out = pathlib.Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    game, r, pictures = kinja_qa.Game(serial=a.serial), Report(), []
    if a.apk:
        game.install(a.apk)
        game.boot()
    elif game.front() != game.package:
        game.boot()
    game.must('state')
    heroes = [int(h) for h in a.heroes.split(',')] if a.heroes else heroes_on_screen(game)
    print('Heróis: %s' % heroes)
    game.put(fixed_save(heroes))
    pid = game.pid()
    state = game.state()
    r.check([h['id'] for h in state['heroes']] == heroes[:-1], 'save de teste carregado', str(state['heroes']))
    try:
        open_heroes(game)
        last = len(heroes)
        time.sleep(1)
        if not can_touch(game, last):
            drag_row(game, True)
            seen = can_touch(game, last) and not can_touch(game, 1)
            drag_row(game, False)
            r.check(seen and can_touch(game, 1), 'arrastar a fila de heróis, ida e volta')
        tap_card(game, last)
        r.check(not holes({'bloqueado': settled_icons(game, 'cartao')}), 'ícones do herói bloqueado')
        game.click(SCREEN, 'btnGain')
        state, ok = until(game, lambda s: any(h['id'] == heroes[-1] for h in s['heroes']))
        r.check(ok, 'obter herói %d' % heroes[-1])

        # A first visit starts from a fresh screen, so that what an earlier hero left behind cannot be the reference.
        first = {}
        for card in range(1, last + 1):
            game.boot()
            open_heroes(game)
            visit(game, card)  # the first visit after opening the screen leaves other pages behind it
            first[card] = visit(game, card, pictures, 'primeira %d' % heroes[card - 1])
            r.check(not holes(first[card]), 'ícones do herói %d' % heroes[card - 1], ', '.join(holes(first[card])[:4]))
        pid = game.pid()
        path = tour(last)
        for before, card in zip([None] + path, path):
            now = visit(game, card, pictures if before == last else None, '%s depois' % card)
            diff = changes(first[card], now)
            r.check(not diff, 'herói %d depois do %s' % (heroes[card - 1], heroes[before - 1] if before else 'início'), '; '.join(diff[:3]))

        tap_card(game, last)
        game.click(SCREEN, 'btnTrainHero')
        time.sleep(1.5)
        r.check(not cards_left(game), 'nenhum cartão sobra no canto do treino')
        mine = lambda s: next(h for h in s['heroes'] if h['id'] == heroes[-1])
        for level in range(2, 6):
            game.click(SCREEN, 'btnUpgrade')
            state, ok = until(game, lambda s: mine(s)['level'] == level and mine(s)['live_level'] == level)
            if not r.check(ok, 'nível %d' % level, str(mine(state))):
                break
        game.click(SCREEN, 'btnStarUpPage')
        for star in range(2, 9):
            game.click(SCREEN, 'btnStarUp')
            state, ok = until(game, lambda s: mine(s)['star'] == star and mine(s)['live_star'] == star)
            if not r.check(ok, 'estrela %d' % star, str(mine(state))):
                break
            close_star_tips(game)
        r.check(not holes({'estrelas': settled_icons(game, 'estrelas')}), 'ícones com %d estrelas' % mine(state)['star'])
        pictures.append((game.adb('exec-out', 'screencap', '-p', binary=True), '8 estrelas'))
        game.click(SCREEN, 'btnBack')
        game.click(SCREEN, 'Bottom/btnSelect')
        state, ok = until(game, lambda s: s['hero'] == heroes[-1])
        r.check(ok, 'selecionar herói')
        r.check(game.pid() == pid, 'o jogo não fechou sozinho')
        before = mine(state)
        game.boot()
        state = game.state()
        r.check(mine(state) == before and state['hero'] == heroes[-1], 'progresso mantido ao reiniciar', str(mine(state)))
        if not a.no_run:
            game.play()
            time.sleep(4)
            state = game.state()
            r.check(state['fight'] and state['hp'] > 0, 'partida começou', str({k: state.get(k) for k in ('hp', 'stage', 'kills')}))
            pictures.append((game.adb('exec-out', 'screencap', '-p', binary=True), 'partida'))
    except kinja_qa.QaError as e:
        r.check(False, 'roteiro interrompido', str(e))
        pictures.append((game.adb('exec-out', 'screencap', '-p', binary=True), 'erro'))
    crash = game.crashes()
    r.check(not crash, 'nenhum crash no Android', ' | '.join(crash[:2]))
    sheet(pictures, out / 'heroes.png')
    game.close()
    print('\n%s em %.0f s. Imagens: %s' % ('TUDO CERTO' if not r.failed else '%d FALHA(S)' % len(r.failed), time.time() - r.start, out / 'heroes.png'))
    return 1 if r.failed else 0


def close_star_tips(game):
    game.wait('open', 'UIHeroStarUpTips')
    game.click('UIHeroStarUpTips', 'btnReturn')
    game.wait('closed', 'UIHeroStarUpTips')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    try:
        sys.exit(main())
    except kinja_qa.QaError as e:
        print('ERRO:', e)
        sys.exit(1)
