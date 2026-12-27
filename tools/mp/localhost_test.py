#!/usr/bin/env python3
"""Two independent OpenD2K processes over UDP, including a negative sync check."""
import argparse
from contextlib import contextmanager
from pathlib import Path
import re
import subprocess
import tempfile


def parser():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('exe', type=Path)
    ap.add_argument('--data', type=Path, required=True)
    ap.add_argument('--port', type=int, required=True)
    ap.add_argument('--ticks', type=int, required=True)
    return ap


def require(ok, why):
    if not ok:
        raise RuntimeError(why)


@contextmanager
def processes():
    with tempfile.TemporaryDirectory(prefix='opend2k-mp-') as folder:
        children = []

        def launch(argv):
            root = Path(folder) / str(len(children))
            root.mkdir()
            log = root / 'output.txt'
            with log.open('wb') as out:
                child = subprocess.Popen(argv(root), stdout=out, stderr=subprocess.STDOUT, cwd=root)
            children.append((child, log))
            return child, log

        try:
            yield launch
        except Exception:
            for child, log in children:
                print(log.read_text(errors='replace')[-2400:])
            raise
        finally:
            for child, _ in children:
                if child.poll() is None:
                    child.terminate()
                    try:
                        child.wait(timeout=4)
                    except subprocess.TimeoutExpired:
                        child.kill()
                        child.wait()


def player(launch, args, name, *options):
    return launch(lambda root: [args.exe.resolve(), '--data', args.data.resolve(), '--user-dir', root,
                                '--mp-headless', '--mp-timeout', '35', '--ticks', str(args.ticks),
                                '--name', name, *options])


def result(peer, status='ok'):
    child, log = peer
    rc = child.wait(timeout=90)
    output = log.read_text(errors='replace')
    lines = [line for line in output.splitlines() if line.startswith('MP-RESULT ')]
    require(len(lines) == 1, 'missing or duplicate MP-RESULT')
    row = dict(re.findall(r'(\w+)=("[^"]*"|\S+)', lines[0]))
    require(row['status'] == status and rc == {'ok': 0, 'left': 0, 'error': 1, 'desync': 2}[status],
            f'unexpected status {row["status"]}, exit {rc}')
    return row


def synced(rows, ticks):
    require(len({r['player'] for r in rows}) == len(rows), 'duplicate players')
    require(all(int(r['ticks']) == ticks and int(r['checks']) > 0 for r in rows), 'missing ticks or comparisons')
    for key in ['hash', 'sync_hash', 'last_sync', 'mode']:
        require(len({r[key] for r in rows}) == 1, f'different {key}')
    require(int(rows[0]['last_sync']) == ticks - ticks % 100, 'missing final sync')
    print(rows[0]['mode'], ticks, rows[0]['hash'], 'checks', [r['checks'] for r in rows], flush=True)


def match(args, mode, sabotage=False):
    campaign = mode in ('shared', 'ally', 'own')
    opts = ['--mp-mission', 'A4V1.MAP', '--mp-coop', mode] if campaign else ['--mp-mode', mode]
    if mode == "coop":
        opts += ["--skirmish-ai", "1"]
    with processes() as launch:
        host = player(launch, args, 'Host', '--host', '--port', str(args.port), '--seed', '53',
                      '--map', '4PLAY1.MAP', *opts)
        join = player(launch, args, 'Guest', '--join', f'127.0.0.1:{args.port}',
                      *(['--mp-sabotage', '201'] if sabotage else []))
        if sabotage:
            rows = [result(p, 'desync') for p in (host, join)]
            require(all(int(r['tick']) == 300 for r in rows), 'missed deliberate divergence')
            print('deliberate desync detected at tick 300')
            return
        rows = [result(p) for p in (host, join)]
        synced(rows, args.ticks)
        expected = {'shared': 'campaign', 'ally': 'campaign', 'own': 'campaign-own'}.get(mode, mode)
        require(rows[0]['mode'] == expected, 'unexpected mode fallback')
        if campaign:
            require((rows[0]['side'] == rows[1]['side']) == (mode == 'shared'), 'wrong partner side')
        if mode == 'own':
            require(int(rows[0]['partner_buildings']) > 0, 'partner MCV did not deploy')


if __name__ == '__main__':
    ap = parser()
    ap.add_argument('--mp-mode', choices=['versus', 'coop', 'campaign', 'all'], default='all')
    args = ap.parse_args()
    if args.mp_mode in ('versus', 'all'):
        match(args, 'versus')
        match(args, 'versus', sabotage=True)
    if args.mp_mode in ('coop', 'all'):
        match(args, 'coop')
    if args.mp_mode in ('campaign', 'all'):
        for mode in ('shared', 'ally', 'own'):
            match(args, mode)
