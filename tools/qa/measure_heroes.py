"""Measure how hard each hero hits, in the test arena (offline/native/test_arena.h).

Same chapter, same first group of enemies, nobody dies, faster than real time. One line per measure and a summary.
Needs a test copy built with -QaChannel. Manual: docs/development/QA_CHANNEL.md.

    python tools/qa/measure_heroes.py                              # five heroes, three stages of progress
    python tools/qa/measure_heroes.py --heroes 1001,4005 --stages max --repeat 3
    python tools/qa/measure_heroes.py --weapon 1002 --json out.json
"""
import argparse, json, statistics, sys, time

import kinja_qa
import test_heroes

NAMES = {1001: 'Lamina', 4002: 'Cavaleiro', 4003: 'Espadalma', 4004: 'Arqueiro', 4005: 'Mago'}
STAGES = {'inicio': (1, 1), 'meio': (45, 4), 'max': (100, 8)}  # level, stars
HERO_SKILL, WEAPON = '0', '1'  # HarmSourceType: the skills of the heroes arrive as "None"


def fight(game, hero, level, star, weapon=0):
    """Restart with this hero and stop in front of the first group."""
    ids = list(NAMES)
    save = test_heroes.fixed_save(ids)
    save['seed_heroes.json'] = {'EquipHeroId': hero, 'HerosInfo': [{'HeroId': h, 'Level': level, 'Star': star, 'HeroTalent': []} for h in ids]}
    save['seed_equipment.json'] = {'EquipsInfo': [{'EquipId': weapon, 'Uid': 1, 'Level': 100, 'Quality': 10, 'Part': 1, 'IsWear': True}] if weapon else []}
    game.put(save)


def measure(game, seconds, speed, seed):
    walk = min(speed, 4)  # faster than this the hero may never reach the group
    game.must('arena', 'seed', seed)
    time.sleep(4)  # the track is built again; pressing Play before it is ready leaves the hero running on the Home track
    game.play()
    full = game.state().get('hp', 0)
    time.sleep(0.5)
    game.must('arena', 'on', walk)
    end = time.time() + 40
    steady = 0
    while steady < 2:  # running past the first obstacles: not in front of the group yet
        if time.time() > end:
            raise kinja_qa.QaError('the group of enemies was not reached')
        game.must('arena', 'reset')
        time.sleep(3.0 / walk)
        steady = steady + 1 if game.must('arena', 'read')['main']['hits'] >= 3 else 0
    hurt = full - game.state().get('hp', 0)  # not 0: the measure is not fair, some talents answer to that
    game.must('arena', 'on', speed)
    game.must('arena', 'measure')
    start = time.time()
    while True:
        r = game.must('arena', 'read')
        if r['seconds'] >= seconds:
            break
        if time.time() - start > 20 + 3 * seconds / speed:
            raise kinja_qa.QaError('the arena clock is not running')
        time.sleep(0.2)
    part = {k: v['damage'] / r['seconds'] for k, v in r['sources'].items()}
    return {'dps': r['total'] / r['seconds'], 'skill': part.get(HERO_SKILL, 0), 'weapon': part.get(WEAPON, 0),
            'other': sum(v for k, v in part.items() if k not in (HERO_SKILL, WEAPON)), 'attack': r['attack'],
            'hurt': hurt, 'targets': len(r['targets']), 'seconds': r['seconds'], 'sources': r['sources']}


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--apk')
    p.add_argument('--serial')
    p.add_argument('--heroes', default=','.join(str(h) for h in NAMES))
    p.add_argument('--stages', default=','.join(STAGES), help='inicio, meio, max, or level:stars')
    p.add_argument('--weapon', type=int, default=0, help='weapon id at its best; none by default')
    p.add_argument('--repeat', type=int, default=1)
    p.add_argument('--seconds', type=float, default=60, help='game time of each measure')
    p.add_argument('--speed', type=float, default=8)
    p.add_argument('--seed', type=int, default=6, help='which track: the same number gives the same one (6 = two enemies standing on the ground)')
    p.add_argument('--shots', help='folder for a picture of each measure')
    p.add_argument('--json')
    a = p.parse_args(argv)
    game = kinja_qa.Game(serial=a.serial)
    if a.apk:
        game.install(a.apk)
        game.boot()
    elif game.front() != game.package:
        game.boot()
    results, start = [], time.time()
    for stage in a.stages.split(','):
        level, star = STAGES[stage] if stage in STAGES else map(int, stage.split(':'))
        for hero in (int(h) for h in a.heroes.split(',')):
            for n in range(a.repeat):
                fight(game, hero, level, star, a.weapon)
                r = dict(measure(game, a.seconds, a.speed, a.seed), hero=hero, stage=stage, repeat=n, speed=a.speed, weapon_id=a.weapon)
                results.append(r)
                if a.shots:
                    game.shot('%s/%s_%d_%d.png' % (a.shots, stage, hero, n))
                print('%6.0fs  %-7s %-10s ataque %6d | total %9.0f/s = arma %9.0f + habilidade %9.0f + outros %7.0f | %d alvos' % (
                    time.time() - start, stage, NAMES.get(hero, hero), r['attack'], r['dps'], r['weapon'], r['skill'], r['other'], r['targets']) + (' | FERIDO: %d' % r['hurt'] if r['hurt'] else ''), flush=True)
    print('\nMedia por segundo, e quanto cada um faz em relacao ao melhor do mesmo estagio:')
    for stage in a.stages.split(','):
        mean = {h: statistics.mean(r['dps'] for r in results if r['hero'] == h and r['stage'] == stage) for h in dict.fromkeys(r['hero'] for r in results)}
        best = max(mean.values())
        print('%-7s ' % stage + '  '.join('%s %.0f (%.0f%%)' % (NAMES.get(h, h), v, 100 * v / best) for h, v in mean.items()))
    crashes = game.crashes()
    if crashes:
        print('CRASH:', crashes[:3])
    if a.json:
        with open(a.json, 'w', encoding='utf-8') as f:
            json.dump(results, f, indent=1)
    game.must('arena', 'off')
    game.close()
    return 1 if crashes else 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    try:
        sys.exit(main(sys.argv[1:]))
    except kinja_qa.QaError as e:
        print('ERRO:', e)
        sys.exit(1)
