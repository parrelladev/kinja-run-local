"""Open the test copy many times and count the times it closes before the bridge is ready.

    python tools/qa/stress_start.py [--mode normal|rush|crash] [--times 10] [--apk file]

normal: as the player gets it. rush: without the fixed pauses, so only the wait for the engine
protects the start. crash: without that wait either, which must close the game (it proves that the
test sees the defect). Needs a -QaChannel build. --apk reinstalls it before each opening, because
the first opening after an install is the slowest one. Rounds stop after --seconds (default 60).
Keep them short: after some 60 openings in a row BlueStacks ran out of video memory and froze.
"""
import argparse, sys, time
import kinja_qa


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--mode', choices=('normal', 'rush', 'crash'), default='normal')
    a.add_argument('--times', type=int, default=10)
    a.add_argument('--seconds', type=float, default=60)
    a.add_argument('--apk')
    a.add_argument('--serial')
    o = a.parse_args()
    game = kinja_qa.Game(serial=o.serial)
    adb = lambda *c: game.adb(*c, check=False)
    end, opened, bad, waits = time.time() + o.seconds, 0, 0, []
    try:
        adb('shell', 'setprop', 'debug.kinja.start', o.mode)
        while opened < o.times and time.time() < end:
            if o.apk:
                game.install(o.apk)
            adb('shell', 'am', 'force-stop', game.package)
            adb('logcat', '-b', 'crash', '-c')
            adb('logcat', '-c')
            adb('shell', 'am', 'start', '-n', game.package + '/local.kinja.OfflineActivity')
            start, ready, waited, result = time.time(), 0, None, 'no answer in 25 s'
            while time.time() - start < 25:
                time.sleep(0.4)
                if game.crashes():
                    result = 'closed'
                    break
                log = adb('logcat', '-d', '-s', 'KinjaOffline')
                if 'stage=failed' in log or 'No sign that the engine' in log:
                    result = 'refused: ' + [l for l in log.splitlines() if 'failed' in l or 'No sign' in l][-1][-120:]
                    break
                # Kept as soon as seen: the game logs so much that the line is soon pushed out.
                for line in log.splitlines():
                    if 'Engine ready' in line:
                        waited = int(line.split('waited ')[1].split()[0])
                if 'stage=hooked' in log:
                    ready = ready or time.time()
                    if time.time() - ready > 1.5:  # it could still close right after
                        result = 'ok' if waited is not None or o.mode == 'crash' else 'ready, but the wait was not logged'
                        waits += [] if waited is None else [waited]
                        break
            opened += 1
            if result != 'ok':
                bad += 1
                print('opening %d: %s' % (opened, result), flush=True)
    finally:
        adb('shell', 'setprop', 'debug.kinja.start', '""')
        adb('shell', 'am', 'force-stop', game.package)
    print('%s: %d openings, %d bad; extra wait for the engine, in ms: %s' % (o.mode, opened, bad, sorted(waits)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
