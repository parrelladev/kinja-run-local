"""A new player picks the first hero: the page, the choice, the save and the next start, for every hero.

ERASES the data of the test copy (never of the player's game) before each hero. 9:16 screen.
Usage: python tools/qa/test_first_hero.py [--apk build/x.apk] [--heroes 1001,4005] [--shots folder]
"""
import argparse, pathlib, sys, time

import kinja_qa

HEROES = [1001, 4002, 4003, 4004, 4005]
CARD_X, CARD_Y = [130, 250, 368, 480, 594], 1054
START, CONFIRM, BACK = (360, 1160), (480, 1206), (190, 1206)


def tap(game, at):
    k = int(game.adb('shell', 'wm', 'size').split()[-1].split('x')[0]) / 720  # the numbers are of a 720x1280 screen
    game.adb('shell', 'input', 'tap', str(round(at[0] * k)), str(round(at[1] * k)))
    time.sleep(0.5)


def open_page(game, clear=True):
    game.close()
    game.adb('shell', 'pm', 'clear', game.package) if clear else game.adb('shell', 'am', 'force-stop', game.package)
    game.adb('logcat', '-c')
    game.adb('logcat', '-b', 'crash', '-c', check=False)
    game.adb('shell', 'am', 'start', '-n', game.package + '/local.kinja.OfflineActivity')
    end = time.time() + 60
    while 'the login waits' not in game.adb('logcat', '-d', '-s', 'KinjaOffline:I'):
        if time.time() > end:
            raise kinja_qa.QaError('the page did not open')
        if game.front() == 'com.google.android.gms':  # Play Games sign-in of a first run
            game.adb('shell', 'input', 'keyevent', 'BACK')
            time.sleep(3)  # it closes slowly, and a second Back would reach the game
        time.sleep(0.5)
    time.sleep(2.5)
    if game.front() == 'com.google.android.gms':
        game.adb('shell', 'input', 'keyevent', 'BACK')
        time.sleep(3)


def home(game, timeout=40):
    end = time.time() + timeout
    while time.time() < end:
        try:
            if game.ask('wait', 2000, 'open', 'UIMainPanel').get('ok'):
                return
        except (OSError, kinja_qa.QaError):
            game.close()
            time.sleep(0.5)
    raise kinja_qa.QaError('no Home screen after the choice')


def waiting(game):
    """The page is still there and nothing was saved."""
    return 'First hero:' not in game.adb('logcat', '-d', '-s', 'KinjaOffline:I') and bool(game.pid())


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--apk')
    p.add_argument('--heroes', default=','.join(map(str, HEROES)))
    p.add_argument('--shots', type=pathlib.Path)
    a = p.parse_args(argv)
    game, failed, start = kinja_qa.Game(), 0, time.time()
    if a.apk:
        game.install(a.apk)

    def check(ok, what, detail=''):
        nonlocal failed
        failed += not ok
        print('%-6s %5.0fs  %s %s' % ('ok' if ok else 'FALHA', time.time() - start, what, '' if ok else detail), flush=True)

    for n, hero in enumerate(int(h) for h in a.heroes.split(',')):
        open_page(game)
        if n == 0:
            game.adb('shell', 'input', 'keyevent', 'BACK')
            time.sleep(1)
            check(waiting(game), 'Voltar nao fecha a pagina')
            open_page(game, clear=False)
            check(waiting(game), 'fechar o jogo sem escolher: a pagina volta')
            time.sleep(25)  # a slow player: the login must still be waiting
        tap(game, (CARD_X[HEROES.index(hero)], CARD_Y))
        tap(game, START)
        if n == 0:
            tap(game, BACK)
            tap(game, START)
        if a.shots:
            game.shot(a.shots / ('page_%d.png' % hero))
        tap(game, CONFIRM)
        tap(game, CONFIRM)  # an anxious second tap
        home(game)
        time.sleep(1)
        s = game.state()
        check(s['hero'] == hero and [h['id'] for h in s['heroes']] == [hero] and s['heroes'][0]['live_level'] == 1, 'comecou com o heroi %d' % hero, str(s['heroes']))
        check(len(game.save('seed_heroes.json')['HerosInfo'][0]['HeroTalent']) == 1, 'primeiro talento gravado', str(game.save('seed_heroes.json')))
        if a.shots:
            game.shot(a.shots / ('home_%d.png' % hero))
        game.boot()
        s = game.state()
        check(s['overlay'] == '' and s['hero'] == hero and len(s['heroes']) == 1, 'na segunda abertura a pagina nao volta', str(s))
        game.play()
        check(game.state()['fight'], 'partida comecou')
        check(not game.crashes(), 'nenhum crash', str(game.crashes()[:2]))
    print('\n%s em %.0f s' % ('TUDO CERTO' if not failed else '%d FALHA(S)' % failed, time.time() - start))
    game.close()
    return 1 if failed else 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    try:
        sys.exit(main(sys.argv[1:]))
    except kinja_qa.QaError as e:
        print('ERRO:', e)
        sys.exit(1)
