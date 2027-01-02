"""Player profile of a test copy, end to end: name, portraits, frames, restart and a save with unknown choices.

    python tools/qa/test_profile.py [--apk build/x.apk] [--shots folder] [--serial 127.0.0.1:5555] [--adb path]

Changes the save of the test copy only. Manual: docs/development/QA_CHANNEL.md. Report: docs/testing/PLAYER_PROFILE.md.
"""
import argparse, pathlib, time

import kinja_qa

BAR, PROFILE, NAME, HEADS = 'UIResourceBar', 'UIPersonalPanel', 'UIRoleName', 'UIRoleHeadPortraitPanel'
HEAD = 'Centent/UpRight/Level/tween/imgPlayerHeadFrame'
PORTRAITS = ['touxiang_%d' % n for n in range(1, 6)] + ['perfil_%d' % n for n in range(401, 411)]
FRAMES = {200: 0, 201: 1, 202: 2, 203: 3, 311: 4, 312: 5, 251: 6}  # place on the screen
failures = []


def check(what, ok, detail=''):
    print(('ok    ' if ok else 'FAILED ') + what + ('' if ok else '  ' + str(detail)))
    if not ok:
        failures.append(what)


def sprites(game, screen, ending):
    return [s for s in game.sprites(screen) if s['path'].endswith(ending)]


def bar(game):
    """Portrait and frame at the top of the Home."""
    face, frame = sprites(game, BAR, 'imgPlayerHeadFrame/imgPlayerHead'), sprites(game, BAR, 'tween/imgPlayerHeadFrame')
    return (face[0]['sprite'] if face and face[0]['drawn'] else None), (frame[0]['sprite'] if frame and frame[0]['drawn'] else None)


def saved(game, *keys):
    save = game.save('seed_player.json')
    return [save[k] for k in keys]


def open_profile(game):
    game.click(BAR, HEAD)
    game.wait('open', PROFILE)
    time.sleep(.5)


def rename(game, text):
    """Types with the keyboard of Android and confirms with a finger, the keyboard still up."""
    game.click(PROFILE, 'btnChangePlayerName')
    game.wait('open', NAME)
    time.sleep(.5)
    width, height = map(int, game.adb('shell', 'wm', 'size').split()[-1].split('x'))
    game.adb('shell', 'input', 'tap', str(width // 2), str(round(height * .444)))
    time.sleep(1)
    game.adb('shell', 'input', 'text', text)
    time.sleep(.6)
    for _ in range(2):  # the first touch may only put the keyboard away
        game.adb('shell', 'input', 'tap', str(width // 2), str(round(height * .556)))
        time.sleep(.8)
        if NAME not in str(game.state()['screens']):
            return True
    return False


def use(game, item):
    game.click(HEADS, item)
    time.sleep(.25)
    game.click(HEADS, 'Bottom/btnUse')
    time.sleep(.35)


def main():
    args = argparse.ArgumentParser()
    for name in ('--apk', '--shots', '--serial', '--adb'):
        args.add_argument(name)
    args = args.parse_args()
    if args.adb:
        kinja_qa.ADB = pathlib.Path(args.adb)
    shots = pathlib.Path(args.shots) if args.shots else None
    game = kinja_qa.Game(serial=args.serial)
    shot = lambda name: shots and game.shot(shots / (name + '.png'))
    if args.apk:
        game.install(args.apk)
    game.boot()
    start = game.save('seed_player.json')

    # A save with choices this version does not know starts with the picture of who never chose.
    game.put({'seed_player.json': dict(start, PlayerName='Offline', RenameCount=0, Icon=999, IconFrame=301)})
    check('unknown choices become the default', bar(game) == ('touxiang_1', 'kuang_6'), bar(game))

    open_profile(game)
    check('the name screen does not open by itself', NAME not in str(game.state()['screens']))
    check('the profile shows the saved name', 'Offline' in game.labels(PROFILE), game.labels(PROFILE))
    check('renamed with the keyboard', rename(game, 'Gato\\"Ninja'))
    name = 'Gato"Ninja'
    check('name saved', saved(game, 'PlayerName', 'RenameCount') == [name, 1], saved(game, 'PlayerName', 'RenameCount'))
    check('name on the profile', name in game.labels(PROFILE), game.labels(PROFILE))
    shot('profile')

    game.click(PROFILE, 'btnChangeHead')
    game.wait('open', HEADS)
    time.sleep(.6)
    frames = [b['path'] for b in game.buttons(HEADS) if 'headFrameItem' in b['path']]
    check('seven frames, none locked', len(frames) == 7 and not sprites(game, HEADS, 'imgLock'), frames)
    for frame, place in FRAMES.items():
        if saved(game, 'IconFrame') != [frame]:
            use(game, 'headFrameItem%d' % place)
        check('frame %d' % frame, saved(game, 'IconFrame') == [frame], saved(game, 'IconFrame'))
    use(game, 'headFrameItem%d' % FRAMES[203])
    game.click(HEADS, 'btnHead')
    time.sleep(.5)
    faces = sprites(game, HEADS, 'imgHead')
    check('every portrait has its picture', [f['sprite'] for f in faces if 'headItem' in f['path']] == PORTRAITS and all(f['drawn'] for f in faces), faces)
    shot('portraits')
    ids = [100, 101, 102, 103, 151] + list(range(401, 411))
    left = list(range(1, 15)) + [0]  # the first one is in use: it has no button until another is chosen
    for _ in range(3):
        free = [n for n, b in enumerate(b for b in game.buttons(HEADS) if 'headGrid/headItem' in b['path']) if b['free']]
        for n in [n for n in left if n in free]:
            use(game, 'headItem%d' % n)
            check('portrait %d' % ids[n], saved(game, 'Icon') == [ids[n]], saved(game, 'Icon'))
            left.remove(n)
        width, height = map(int, game.adb('shell', 'wm', 'size').split()[-1].split('x'))
        game.adb('shell', 'input', 'swipe', *map(str, (width // 2, round(height * .69), width // 2, round(height * .5), 500)))
        time.sleep(1)
    check('the list scrolls to the last portrait', not left, left)
    shot('scrolled')
    use(game, 'headItem9')  # the Shadow Mage
    shot('chosen')
    game.click(HEADS, 'btnClose')
    game.wait('closed', HEADS)
    game.click(PROFILE, 'btnClose')
    game.wait('closed', PROFILE)
    time.sleep(.4)
    check('the Home changed at once', bar(game) == ('perfil_405', 'kuang_5'), bar(game))
    shot('home')

    game.boot()
    check('the Home after a restart', bar(game) == ('perfil_405', 'kuang_5'), bar(game))
    open_profile(game)
    check('the name after a restart', name in game.labels(PROFILE), game.labels(PROFILE))
    check('no crash', not game.crashes(), game.crashes()[:3])
    print('%d failure(s)' % len(failures))
    return 1 if failures else 0


if __name__ == '__main__':
    raise SystemExit(main())
