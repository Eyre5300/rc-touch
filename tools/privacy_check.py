"""Reject unsafe public history, index entries and non-empty firmware templates.

This is a backstop. Never store a list of real identifiers in this repository.
"""
import argparse
from pathlib import Path
import re
import subprocess
from firmware_profile import load_template

ROOT = Path(__file__).resolve().parents[1]
PUBLIC = re.compile(
    r'(?:\.github/workflows/ci\.yml|\.githooks/pre-(?:commit|push)|\.gitignore|'
    r'LICENSE|THIRD_PARTY\.txt|README\.md|build_release\.py|package(?:-lock)?\.json|platformio\.ini|'
    r'docs/(?:[a-z_]+\.md|licenses/[A-Za-z0-9-]+\.txt)|src/main\.cpp|include/[a-z_]+\.h|'
    r'tests/(?:fakes/[A-Za-z_]+\.h|[a-z_]+\.(?:cpp|py|cjs))|'
    r'tools/(?:installer\.html|installer-requirements\.txt|'
    r'(?:build_installer|firmware_profile|installer|lan_click|prepare_cloud_config|privacy_check)\.py))')
BLOCK = [
    r'(?:ESP_|rc-touch-)[0-9a-f]{6}(?![0-9a-f])',
    r'(?<![0-9a-f])(?:[0-9a-f]{2}[:-]){5}[0-9a-f]{2}(?![0-9a-f])',
    r'(?:/[U]sers/|/[h]ome/|[A-Z]:\\Users\\)[^/\\\s]+[/\\]',
    r'(?:gh[pousr]_|github_pat_)[a-z0-9_]{24,}',
    r'-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----',
    r'(?:DEFAULT_WIFI_(?:SSID|PASSWORD)|CLOUD_(?:TOKEN|DEVICE|PRODUCT))\s*(?:\[\])?\s*=\s*"[^"]+',
    r'["\x27](?:authorization|sec_key|access_token|api_key)["\x27]\s*:\s*["\x27][^\s"\x27]{8,}',
    r'(?:[?&]|%26)sign(?:=|%3d)(?!dGVzdA%%?3D%%?3D|test\b)[a-z0-9%+/]{12,}',
]
RULES = [re.compile(pattern, re.I) for pattern in BLOCK]
LOCAL_IP = re.compile(r'(?<![\d.])(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}(?![\d.])')
NETWORK_CONSTANTS = {'192.168.4.1','192.168.0.0','10.0.0.0','172.16.0.0','192.168.1.20'}
TEST_ADDRESSES = {'10.77.0.1','10.77.0.25','10.0.0.2','172.16.0.9','192.168.1.1'}

def validate(name, data):
    if not PUBLIC.fullmatch(name) or len(data)>512000 or b'\x00' in data:
        raise ValueError('unexpected file type, path or size')
    text = name+'\n'+data.decode('utf-8')
    if any(rule.search(text) for rule in RULES):
        raise ValueError('possible identifier, personal path or credential')
    allowed = NETWORK_CONSTANTS.copy()
    if name.startswith('tests/') or name=='tools/privacy_check.py':
        allowed |= TEST_ADDRESSES
    if set(LOCAL_IP.findall(text))-allowed:
        raise ValueError('unreviewed network address')

def git(*args):
    return subprocess.check_output(['git',*args],cwd=ROOT)

def check_source(refs, index):
    blobs=set()
    def inspect(mode, oid, path):
        if (path,oid) in blobs:
            return
        if mode not in (b'100644',b'100755'):
            raise ValueError('links or submodules are not publishable')
        validate(path.decode('utf-8'),git('cat-file','blob',oid.decode()))
        blobs.add((path,oid))
    if index:
        for line in git('ls-files','--stage','-z').split(b'\0'):
            if line:
                info,path=line.split(b'\t',1)
                mode,oid,stage=info.split()
                if stage!=b'0':
                    raise ValueError('unmerged index')
                inspect(mode,oid,path)
    if refs:
        for commit in git('rev-list',*refs).decode().splitlines():
            validate('README.md',git('show','-s','--format=%B',commit))
            for entry in git('ls-tree','-rz',commit).split(b'\0'):
                if entry:
                    info,path=entry.split(b'\t',1)
                    mode,_,oid=info.split()
                    inspect(mode,oid,path)
    if not blobs:
        raise ValueError('empty source tree')
    print(f'Privacy check passed for {len(blobs)} source versions.')

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--index',action='store_true')
    parser.add_argument('--firmware',action='store_true')
    parser.add_argument('revisions',nargs='*')
    args=parser.parse_args()
    try:
        check_source(args.revisions or ([] if args.index else ['HEAD']),args.index)
        if args.firmware:
            _,manifest=load_template(ROOT/'release')
            if any(manifest[key] is not False for key in ('wifi_credentials_embedded','cloud_credentials_embedded')):
                raise ValueError('personal firmware')
            if not re.fullmatch(r'rc-touch-\d+\.\d+\.\d+-esp8266-4m\.bin',manifest['filename']):
                raise ValueError('unexpected file name')
            print('Firmware integrity and empty provisioning slot verified.')
    except (ValueError,KeyError,OSError,subprocess.CalledProcessError):
        raise SystemExit('Privacy check failed. Review paths, identifiers, secrets and firmware locally. Values suppressed.') from None

if __name__=='__main__':
    main()
