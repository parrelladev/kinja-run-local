"""Look for graphics crashes: new player, the 3D page, the choice, Home, the Challenges page; again and again.

ERASES the data of the test copy at every round. About 22 s per round. Stops when the emulator freezes.
Usage: python tools/qa/stress_first_hero.py --out <folder> [--rounds 25] [--apk build/x.apk]
"""
import argparse, pathlib, sys, time

import kinja_qa
import test_first_hero as page


def play(game):
    page.open_page(game)
    for x in page.CARD_X[1:] + page.CARD_X[:2]:
        game.adb('shell', 'input', 'tap', str(x), str(page.CARD_Y))
        time.sleep(0.35)
    page.tap(game, page.START)
    page.tap(game, page.CONFIRM)
    page.home(game)
    time.sleep(1)
    game.click('UIMainPanel', 'tabActivity/togActivity')
    game.wait('page', 'challenges', timeout=8)
    time.sleep(0.8)
    game.state()


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--out', required=True, type=pathlib.Path)
    p.add_argument('--rounds', type=int, default=25)
    p.add_argument('--apk')
    a = p.parse_args(argv)
    a.out.mkdir(parents=True, exist_ok=True)
    game, failed = kinja_qa.Game(), 0
    if a.apk:
        game.install(a.apk)
    for n in range(1, a.rounds + 1):
        try:
            play(game)
            print(n, 'ok', flush=True)
        except Exception as e:
            failed += 1
            log = game.adb('logcat', '-d')
            (a.out / ('round%d.log' % n)).write_text(log, encoding='utf-8')
            closed = not game.pid()
            print(n, 'FALHA:', 'o jogo fechou' if closed else 'o jogo travou', repr(e)[:200], [l[-120:] for l in log.splitlines() if 'FATAL' in l], flush=True)
            game.close()
            if not closed:
                break
    print('%d voltas, %d falhas' % (n, failed))
    game.close()
    return failed != 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
