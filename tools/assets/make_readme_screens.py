"""Pictures of the game's own HTML pages for the README: docs/images/readme/{loja,celestiais,desafios}.webp.

The real pages of offline/assets/ui, in English, with an example of progress. Microsoft Edge without a window takes the
picture. Run it again when one of these pages changes.
Usage: python tools/assets/make_readme_screens.py [--only loja] [--edge <msedge.exe>]
"""
import argparse, http.server, json, pathlib, subprocess, tempfile, threading

from PIL import Image

REPO = pathlib.Path(__file__).resolve().parents[2]
UI, OUT = REPO / 'offline/assets/ui', REPO / 'docs/images/readme'
WIDE, TALL, GAP, SCALE = 400, 780, 14, 1.75

SHOP = {'langIdx': 2, 'gold': 184500, 'gem': 4650, 'bkey': 3, 'dkey': 2}
DRAWS = [('Iron Boomerang', 'eq_1001.webp', 'superior'), ('Frost Wand', 'eq_1003.webp', 'rare'), ('Flame Longbow', 'eq_1002.webp', 'superior'),
         ('Iron Boomerang', 'eq_1001.webp', 'rare'), ('Frost Wand', 'eq_1003.webp', 'superior'), ("Thor's Spear", 'eq_1004.webp', 'divine'),
         ('Frost Wand', 'eq_1003.webp', 'superior'), ('Iron Boomerang', 'eq_1001.webp', 'superior'), ('Flame Longbow', 'eq_1002.webp', 'rare'),
         ('Frost Wand', 'eq_1003.webp', 'superior')]
REVEAL = {'serial': 1, 'chestId': 116, 'chestType': 'weapon', 'again': {'enabled': True, 'icon': 'icon_diamond.png', 'cost': 2200},
          'rewards': [{'id': i, 'name': n, 'sprite': s, 'rarity': r, 'qty': 1} for i, (n, s, r) in enumerate(DRAWS)]}
NEEDS = [[25, 0], [100, 1], [30, 0], [80, 1], [40, 0], [50, 0], [120, 1], [150, 1]]  # kPrimordial, in primordial.h


def pay(gold, books, xp, crystal=0, key=0):
    return [{'type': t, 'amount': n} for t, n in (('gold', gold), ('book', books), ('xp', xp), ('crystal', crystal), ('key', key)) if n]


def one(slot, name, icon, progress, target, rewards, claimed=False):
    return dict(slot=slot, id=name, icon=icon, title='', desc='', progress=progress, target=target, claimed=claimed, rewards=rewards)


def achievement(index, name, category, icon, value, claimed, targets, rewards):
    return dict(index=index, id=name, category=category, icon=icon, title='', desc='', value=value, claimedTier=claimed,
                tiers=[dict(target=t, rewards=rewards) for t in targets])


# What challenges.h pays in Chapter 13.
CHALLENGES = {
    'lang': 'en', 'langIdx': 2, 'resetIn': '05h 42m', 'summary': {'completedTiers': 64, 'totalTiers': 259},
    'wallet': {'gold': 184500, 'gem': 4650, 'crystal': 9, 'key': 2},
    'dailyBonus': {'need': 4, 'claimed': False, 'rewards': pay(63750, 30, 3162, 2, 1)},
    'dailies': [one(0, 'd_elites_5', 'sword', 5, 5, pay(51000, 18, 2108)), one(1, 'd_speed_240', 'sword', 1, 1, pay(63750, 30, 3162)),
                one(2, 'd_upgrade_10', 'star', 6, 10, pay(63750, 30, 3162)), one(3, 'd_event_1', 'star', 0, 1, pay(51000, 18, 2108)),
                one(4, 'd_lowhit5_2', 'shield', 1, 2, pay(76500, 36, 4216, 1))],
    'weekDays': 3,
    'weeklies': [one(0, 'w_clears_12', 'star', 12, 12, pay(255000, 120, 12648, 2, 1)), one(1, 'w_pact_4', 'pact', 2, 4, pay(306000, 144, 16864, 3, 1)),
                 one(2, 'w_upgrade_40', 'star', 26, 40, pay(255000, 120, 12648, 2, 1))],
    'achievements': [achievement(0, 'a_kills', 'combat', 'sword', 5230, 2, [250, 1500, 5000, 15000, 50000], pay(20000, 24, 1000, 4, 1)),
                     achievement(1, 'a_bosses', 'combat', 'boss', 21, 1, [5, 20, 60, 150, 300], pay(3000, 6, 150, 2)),
                     achievement(2, 'a_events', 'career', 'star', 24, 2, [1, 10, 35, 100, 250], pay(20000, 24, 1000, 3, 1)),
                     achievement(3, 'a_secrets', 'progress', 'star', 7, 1, [1, 10, 30, 80, 200], pay(3000, 6, 150, 2))]}
PACTS = {'langIdx': 2, 'activeMask': 26, 'bonusPct': 80, 'selectedAllowed': True, 'pacts': [{'id': i, 'bonusPct': b, 'extraFragments': f, 'active': on} for i, b, f, on in
                                 (('hardcore', 30, 2, False), ('glass_cannon', 25, 0, True), ('armored', 35, 0, False), ('brutal', 30, 0, True), ('fury', 25, 0, True))]}

show = lambda state: 'KinjaUI.setState(%s); if (KinjaUI.enterInstant) KinjaUI.enterInstant();' % json.dumps(state)
SCREENS = {  # picture: [(page, script)]
    'loja': [('shop', show(SHOP)),
             ('shop', 'gsap.ticker.lagSmoothing(0);' + show(dict(SHOP, reveal=REVEAL)) + "setTimeout(() => document.querySelector('.cfx').dispatchEvent(new PointerEvent('pointerdown', {bubbles: true})), 1500); setTimeout(() => ChestFX.skip(), 2600);")],
    'celestiais': [('primordial', show({'view': 'guide', 'lang': 2, 'needs': NEEDS})),
                   ('primordial', show({'view': 'fuse', 'lang': 2, 'weapon': 1008, 'need': NEEDS[7][0], 'combo': True, 'copies': 3, 'cost': 3}))],
    'desafios': [('challenges', show(CHALLENGES)), ('challenges', show(CHALLENGES) + "App.setTab('achievements');"), ('pacts', show(PACTS))],
}


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a):
        super().__init__(*a, directory=str(UI))

    def page(self, body):
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.end_headers()
        self.wfile.write(body.encode())

    def do_GET(self):
        part = self.path.strip('/').split('.')
        if part[0] == 'photo':
            frames = ''.join('<iframe src="/screen.%s.%d"></iframe>' % (part[1], i) for i in range(len(SCREENS[part[1]])))
            return self.page('<!DOCTYPE html><style>body{margin:0;background:#15112b;display:flex;gap:%dpx;padding:%dpx}iframe{border:0;border-radius:18px;'
                             'width:%dpx;height:%dpx;flex:none;background:#16204a}</style>%s' % (GAP, GAP, WIDE, TALL, frames))
        if part[0] == 'screen':
            name, script = SCREENS[part[1]][int(part[2])]
            text = (UI / (name + '.html')).read_text(encoding='utf-8')
            text = text.replace('<head>', '<head><base href="/"><script>window.KinjaBridge = {};</script>', 1)
            return self.page(text.replace('</body>', '<script>addEventListener("load", () => { %s });</script></body>' % script))
        super().do_GET()

    def log_message(self, *a):
        pass


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--only', choices=SCREENS)
    p.add_argument('--edge', default=r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
    a = p.parse_args()
    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    for name in [a.only] if a.only else SCREENS:
        size = len(SCREENS[name]) * (WIDE + GAP) + GAP, TALL + 2 * GAP
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
            shot = pathlib.Path(folder) / 'shot.png'
            subprocess.run([a.edge, '--headless=new', '--hide-scrollbars', '--window-size=%d,%d' % size, '--force-device-scale-factor=%s' % SCALE,
                            '--virtual-time-budget=12000', '--user-data-dir=' + folder + '/profile', '--screenshot=' + str(shot),
                            'http://127.0.0.1:%d/photo.%s' % (server.server_port, name)], capture_output=True, timeout=90, check=True)
            image = Image.open(shot).convert('RGB')
        image.thumbnail((1600, 1600), Image.LANCZOS)
        image.save(OUT / (name + '.webp'), 'WEBP', quality=84, method=6)
        print('%s.webp: %s, %d KB' % (name, image.size, (OUT / (name + '.webp')).stat().st_size // 1024))


if __name__ == '__main__':
    main()
