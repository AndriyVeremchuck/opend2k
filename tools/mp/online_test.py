#!/usr/bin/env python3
"""Local room server, relay, direct invite, rejection and mesh integration tests."""
import re
import secrets
import time
from pathlib import Path

from localhost_test import parser, player, processes, require, result, synced


def room(host):
    child, log = host
    deadline = time.monotonic() + 20
    while child.poll() is None and time.monotonic() < deadline:
        match = re.search(r'MP-ROOM role=host code=(\S+) region=(\S+)', log.read_text(errors='replace'))
        if match:
            require(match[2] == 'QA' and match[1].startswith('QA-'), 'wrong region')
            return match[1]
        time.sleep(0.05)
    raise RuntimeError('no room code from host')


def match(args, kind):
    address = f'127.0.0.1:{args.port}'
    common = ['--server', 'QA=' + address, '--region', 'QA']
    private, mesh = kind == 'relay', kind == 'mesh'
    key = ['--room-password', secrets.token_hex(4)] if private else []
    with processes() as launch:
        server, _ = launch(lambda _: [args.server_exe.resolve(), '--port', str(args.port),
                                      '--set', 'bind=127.0.0.1', '--set', 'region=QA'])
        extra = ['--players', '3', '--mp-leave', str(args.ticks // 2)] if mesh else []
        host = player(launch, args, 'Host', *common, '--room', 'private' if private else 'public',
                      '--map', '4PLAY1.MAP', '--seed', '53', *extra, *key)
        code = room(host)
        require(server.poll() is None, 'room server exited')
        if private:
            denied = player(launch, args, 'NoKey', *common, '--join-room', code)
            require('password' in result(denied, 'error')['error'].lower(), 'unexpected refusal')
        invite = code if private else 'opend2k://join/' + code
        guest = player(launch, args, 'Guest', *common, '--join-room', invite, *key,
                       *(['--mp-no-punch'] if private else []))
        if mesh:
            third = player(launch, args, 'Third', *common, '--join-room', code, '--mp-no-punch')
            left = result(host, 'left')
            require(args.ticks // 2 <= int(left['ticks']) < args.ticks, 'host did not leave mid-game')
            rows = [result(guest), result(third)]
            require(all(int(r['takeovers']) >= 1 for r in rows), 'missing host takeover')
        else:
            rows = [result(host), result(guest)]
        synced(rows, args.ticks)
        path = 'relayed' if private or mesh else 'direct'
        require(all(int(r[path]) > 0 for r in rows), f'no {path} traffic')
        print(kind, path, [r[path] for r in rows], flush=True)


if __name__ == '__main__':
    ap = parser()
    ap.add_argument('--server-exe', type=Path, required=True)
    args = ap.parse_args()
    for kind in ('relay', 'direct', 'mesh'):
        match(args, kind)
