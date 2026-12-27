"""Drive a test copy of the game through its test channel (offline/native/qa_channel.h).

Needs a package `com.habby.kinjarun.offline.qa.*` built with `build-native.ps1 -QaChannel`, open and in front.
Never talks to the player's own package. Manual: docs/development/QA_CHANNEL.md.

    python tools/qa/kinja_qa.py state
    python tools/qa/kinja_qa.py buttons UIMainPanel
    python tools/qa/kinja_qa.py click UIMainPanel tabHero/togHero
    python tools/qa/kinja_qa.py run install build/x.apk , boot , state , shot out.png
"""
import atexit, json, pathlib, socket, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parents[2]
ADB = ROOT / 'tools/android/toolchain/platform-tools/adb.exe'
PACKAGE = 'com.habby.kinjarun.offline.qa.heroes'
SOCKET = 'localabstract:kinja-qa-channel'


class QaError(Exception):
    pass


class Game:
    def __init__(self, package=PACKAGE, serial=None):
        if '.offline.qa.' not in package:
            raise QaError('only test packages (com.habby.kinjarun.offline.qa.*)')
        self.package, self.link, self.file = package, None, None
        self.serial = serial or self._serial()
        atexit.register(self.close)  # also after an error: an adb forward outlives this process

    def _serial(self):
        out = subprocess.run([str(ADB), 'devices'], capture_output=True, text=True, timeout=30).stdout
        found = [l.split()[0] for l in out.splitlines()[1:] if l.strip().endswith('device')]
        # BlueStacks may show up twice: by address (port N) and as emulator-(N-1).
        found = [f for f in found if not (f.startswith('emulator-') and '127.0.0.1:%d' % (int(f[9:]) + 1) in found)]
        if len(found) != 1:
            raise QaError('expected one device, found %s: pass --serial' % found)
        return found[0]

    def adb(self, *args, check=True, binary=False, timeout=120):
        r = subprocess.run([str(ADB), '-s', self.serial, *args], capture_output=True, timeout=timeout)
        if check and r.returncode:
            raise QaError('adb %s: %s' % (' '.join(args), r.stderr.decode(errors='replace').strip()))
        return r.stdout if binary else r.stdout.decode(errors='replace')

    # ---- app --------------------------------------------------------------------------------------
    def front(self):
        for line in self.adb('shell', 'dumpsys activity activities').splitlines():
            if 'topResumedActivity' in line and '/' in line:
                return line.split(' u0 ')[-1].split('/')[0]
        return ''

    def pid(self):
        return self.adb('shell', 'pidof', self.package, check=False).strip()

    def crashes(self):
        """Lines of the Android crash log about this package since the last boot()."""
        return [l for l in self.adb('logcat', '-b', 'crash', '-d', check=False).splitlines() if self.package in l]

    def install(self, apk):
        self.close()
        if 'Success' not in self.adb('install', '-r', str(pathlib.Path(apk).resolve()), timeout=300):
            raise QaError('install failed')

    def boot(self, timeout=60):
        """Restart the game and return, in seconds, how long it took to reach the Home screen."""
        self.close()
        self.adb('shell', 'am', 'force-stop', self.package)
        self.adb('logcat', '-b', 'crash', '-c', check=False)
        self.adb('logcat', '-c')
        self.adb('shell', 'am', 'start', '-n', self.package + '/local.kinja.OfflineActivity')
        start = time.time()
        while time.time() - start < timeout:
            try:
                if self.ask('wait', 2000, 'open', 'UIMainPanel').get('ok'):
                    return round(time.time() - start, 1)
            except (OSError, QaError):
                self.close()
                time.sleep(0.5)
            # A copy with no save waits for the choice of the first hero: take the one on screen.
            log = self.adb('logcat', '-d', '-s', 'KinjaOffline:I')
            if 'the login waits' in log and 'First hero:' not in log and self.front() == self.package:
                time.sleep(2)
                self.adb('shell', 'input tap 360 1160; sleep 0.6; input tap 480 1206')  # 720x1280 screen
            # On a fresh install the Play Games sign-in opens on top and Unity stops: cancel it.
            if self.front() == 'com.google.android.gms':
                self.adb('shell', 'input', 'keyevent', 'BACK')
                time.sleep(3)  # it closes slowly, and a second Back would close the game
        raise QaError('no Home screen in %d s (in front: %s)' % (timeout, self.front()))

    # ---- channel ----------------------------------------------------------------------------------
    def connect(self):
        port = int(self.adb('forward', 'tcp:0', SOCKET).strip())
        self.link = socket.create_connection(('127.0.0.1', port), timeout=10)
        self.file, self.port = self.link.makefile('rb'), port

    def close(self):
        if self.link:
            self.file.close()
            self.link.close()
            self.adb('forward', '--remove', 'tcp:%d' % self.port, check=False)
        self.link = self.file = None

    def ask(self, *fields):
        """One request, one answer, as it came: {'ok': false, 'error': ...} is returned, not raised."""
        if not self.link:
            self.connect()
        text = '\t'.join(str(f) for f in fields)
        own = int(fields[1]) / 1000 if fields[0] in ('click', 'wait') else 0
        self.link.settimeout(own + 8)
        self.link.sendall((text.replace('\n', ' ') + '\n').encode('utf-8'))
        line = self.file.readline()
        if not line:
            self.close()
            raise QaError('the game closed the connection during: ' + text[:80])
        return json.loads(line.decode('utf-8'))

    def must(self, *fields):
        r = self.ask(*fields)
        if not r.get('ok'):
            raise QaError('%s: %s' % (' '.join(str(f) for f in fields)[:100], r.get('error')))
        return r

    def state(self):
        return self.must('state')

    def click(self, screen, target, timeout=5):
        return self.must('click', int(timeout * 1000), screen, target)

    def wait(self, condition, *args, timeout=8):
        return self.must('wait', int(timeout * 1000), condition, *args)

    def buttons(self, screen):
        return self.must('buttons', screen)['buttons']

    def sprites(self, screen):
        return self.must('sprites', screen)['sprites']

    def labels(self, screen):
        return self.must('labels', screen)['labels']

    def save(self, name):
        return self.must('save', name)['save']

    def put(self, saves, boot=True):
        """Replace save files ({name: object}) and restart: the way to start a test from a chosen state."""
        for name, data in saves.items():
            self.must('put', name, json.dumps(data, ensure_ascii=False, separators=(',', ':')))
        try:
            self.ask('exit')
        except (OSError, QaError):
            pass
        self.close()
        return self.boot() if boot else None

    def play(self, timeout=25):
        """Press Play until the run starts: the Home ignores the tap while the track is loading."""
        end = time.time() + timeout
        while time.time() < end:
            if self.state()['fight']:
                return
            # The name depends on the chapter (cleared or not).
            for b in self.buttons('UIMainPanel'):
                if b['free'] and '/LevelHandle/' in b['path']:
                    self.ask('click', 1000, 'UIMainPanel', b['path'])
                    break
            if self.ask('wait', 3000, 'open', 'UIFightPanel').get('ok'):
                return
        raise QaError('the run did not start')

    def shot(self, path):
        data = self.adb('exec-out', 'screencap', '-p', binary=True)
        pathlib.Path(path).write_bytes(data)



def main(argv):
    serial = argv[argv.index('--serial') + 1] if '--serial' in argv else None
    if serial:
        at = argv.index('--serial')
        argv = argv[:at] + argv[at + 2:]
    if not argv:
        print(__doc__)
        return 2
    steps, game = [[]], Game(serial=serial)
    for word in (argv[1:] if argv[0] == 'run' else argv):  # run a b , c d
        if word == ',':
            steps.append([])
        else:
            steps[-1].append(word)
    for step in steps:
        name, args = step[0], step[1:]
        call = getattr(game, name, None)
        if name.startswith('_') or not callable(call):
            raise QaError('unknown command ' + name)
        result = call(*args)
        if result is not None:
            print(json.dumps(result, ensure_ascii=False, indent=None if name == 'state' else 1))
    game.close()
    return 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    try:
        sys.exit(main(sys.argv[1:]))
    except QaError as e:
        print('ERRO:', e)
        sys.exit(1)
