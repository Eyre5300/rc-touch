#!/usr/bin/env python3
"""RC-Touch LAN v1 client. Python standard library only; never retries an action."""
import argparse
import ipaddress
import json
import sys
import time
import uuid
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import ProxyHandler, Request, build_opener


class LANError(Exception):
    pass


class LANClient:
    def __init__(self, host, timeout=5):
        try:
            ip = ipaddress.IPv4Address(host)
            if not (ip.is_private or ip.is_link_local) or ip.is_unspecified or ip.is_multicast:
                raise ValueError()
        except ValueError:
            if not host.endswith('.local') or any(c not in 'abcdefghijklmnopqrstuvwxyz0123456789-.' for c in host):
                raise LANError('Use a private IPv4 address or a .local hostname') from None
        self.base = 'http://' + host
        self.timeout = timeout
        self.opener = build_opener(ProxyHandler({}))

    def request(self, path, payload=None):
        data = None if payload is None else json.dumps(payload).encode()
        request = Request(self.base + path, data=data,
                          headers={'Content-Type': 'application/json', 'Accept': 'application/json'})
        try:
            with self.opener.open(request, timeout=self.timeout) as response:
                return json.load(response)
        except HTTPError as exc:
            try:
                detail = json.load(exc).get('error', str(exc.code))
            except (ValueError, AttributeError):
                detail = str(exc.code)
            raise LANError(f'HTTP {exc.code}: {detail}') from None

    def query(self, request_id, boot_id):
        result = self.request('/api/request?' + urlencode({'id': request_id, 'boot_id': boot_id}))
        if result.get('boot_id') != boot_id or result.get('request_id') != request_id:
            raise LANError('Response identity mismatch; completion is unknown')
        return result

    def execute(self, command, wait_seconds=30, request_id=None):
        status = self.request('/api/status')
        boot_id = status['boot_id']
        request_id = request_id or uuid.uuid4().hex
        # Print the identity BEFORE the POST, so a lost response can be queried.
        print(json.dumps({'request_id': request_id, 'boot_id': boot_id, 'cmd': command}), file=sys.stderr)
        try:
            result = self.request('/api/command', {'cmd': command, 'request_id': request_id, 'boot_id': boot_id})
        except (URLError, TimeoutError, OSError, ValueError):
            print('Submission uncertain. Querying the original ID; the action will NOT be resent.', file=sys.stderr)
            result = self.query(request_id, boot_id)
        deadline = time.monotonic() + wait_seconds
        while True:
            if result.get('boot_id') != boot_id or result.get('request_id') != request_id:
                raise LANError('Response identity mismatch; completion is unknown')
            state = result.get('state')
            if state == 'completed' and result.get('execution_completed') is True:
                return result
            if state == 'cancelled':
                raise LANError('Action cancelled: ' + str(result.get('reason', 'unknown')))
            if state != 'running':
                raise LANError('Unexpected state; completion is unknown')
            if time.monotonic() >= deadline:
                raise LANError(f'Still running or unconfirmed. Query ID {request_id}, boot {boot_id}; do not resend.')
            time.sleep(0.2)
            result = self.query(request_id, boot_id)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ip', default='rc-touch-123456.local', help='Device IP or .local hostname (default: rc-touch-123456.local)')
    parser.add_argument('--timeout', type=float, default=5)
    sub = parser.add_subparsers(dest='operation', required=True)
    sub.add_parser('status')
    sub.add_parser('stop')
    query = sub.add_parser('query')
    query.add_argument('request_id')
    query.add_argument('boot_id')
    click = sub.add_parser('click')
    click.add_argument('--channel', type=int, choices=range(16), default=0)
    click.add_argument('--action', choices=['single', 'double', 'long'], default='single')
    click.add_argument('--delay-ms', type=int, default=1)
    click.add_argument('--repeat', type=int, default=1)
    click.add_argument('--wait', type=float, default=30)
    raw = sub.add_parser('command')
    raw.add_argument('cmd')
    raw.add_argument('--wait', type=float, default=30)
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error('--timeout must be positive')
    client = LANClient(args.ip, args.timeout)
    if args.operation == 'status':
        result = client.request('/api/status')
    elif args.operation == 'stop':
        result = client.request('/api/stop', {})
    elif args.operation == 'query':
        result = client.query(args.request_id, args.boot_id)
    else:
        if args.operation == 'click':
            if not 1 <= args.delay_ms <= 65535000 or not 1 <= args.repeat <= 65535:
                parser.error('delay-ms: 1..65535000; repeat: 1..65535')
            action = {'single': 'S', 'double': 'D', 'long': 'L'}[args.action]
            command = f'NOW_{args.channel:x}{action}{args.delay_ms:02x}_{args.repeat}'
        else:
            command = args.cmd
        result = client.execute(command, args.wait)
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    try:
        main()
    except (LANError, URLError, TimeoutError, OSError, ValueError, KeyError) as exc:
        print(f'{exc}\nNo action was automatically resent. If submission occurred, check its ID or the device.', file=sys.stderr)
        sys.exit(1)
