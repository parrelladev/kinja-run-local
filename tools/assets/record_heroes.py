"""Record every hero running, without the background, in a test copy of the game (offline/native/test_camera.h).

Writes hero_<id>/hero_000.png ... under --out. The next step is make_hero_runs.py.
Usage: python tools/assets/record_heroes.py --out <folder> [--apk build/x.apk] [--heroes 1001,4005]
"""
import argparse, pathlib, sys, time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'qa'))
import kinja_qa
import test_heroes

HEROES = [1001, 4002, 4003, 4004, 4005]
FRAMES, RATE, SLOW = 60, 30, 0.2  # two seconds of the run; slowed down so that no frame is lost


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--out', required=True, type=pathlib.Path)
    p.add_argument('--apk')
    p.add_argument('--heroes', default=','.join(map(str, HEROES)))
    a = p.parse_args()
    game = kinja_qa.Game()
    if a.apk:
        game.install(a.apk)
        game.boot()
    save = test_heroes.fixed_save(HEROES)
    save['seed_heroes.json'] = {'EquipHeroId': 1001, 'HerosInfo': [{'HeroId': h, 'Level': 1, 'Star': 1, 'HeroTalent': []} for h in HEROES]}
    save['seed_equipment.json'] = {'EquipsInfo': []}
    game.put(save)
    remote = '/sdcard/Android/data/%s/files' % game.package
    game.adb('shell', 'mkdir', '-p', remote, check=False)
    test_heroes.open_heroes(game)
    time.sleep(1.5)
    for hero in map(int, a.heroes.split(',')):
        test_heroes.tap_card(game, HEROES.index(hero) + 1)
        time.sleep(1.5)  # the entrance of the hero ends
        game.must('arena', 'speed', SLOW)
        game.must('record', FRAMES, RATE, remote)
        end = time.time() + 60
        while not game.must('recorded')['done']:
            if time.time() > end:
                raise kinja_qa.QaError('recording stopped')
            time.sleep(0.3)
        game.must('arena', 'speed', 1)
        folder = a.out / ('hero_%d' % hero)
        folder.mkdir(parents=True, exist_ok=True)
        for old in folder.glob('hero_*.png'):
            old.unlink()
        game.adb('shell', 'cd %s && tar cf heroes.tar hero_*.png' % remote)
        game.adb('pull', remote + '/heroes.tar', str(folder / 'heroes.tar'))
        import tarfile
        with tarfile.open(folder / 'heroes.tar') as t:
            t.extractall(folder, filter='data')
        (folder / 'heroes.tar').unlink()
        game.adb('shell', 'rm -f %s/hero_*.png %s/heroes.tar' % (remote, remote))
        print(hero, len(list(folder.glob('hero_*.png'))), 'frames', flush=True)
    game.close()


if __name__ == '__main__':
    main()
