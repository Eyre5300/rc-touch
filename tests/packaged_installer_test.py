"""Smoke-test the actual native executable without contacting a cloud/board."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import socket
import subprocess
import tempfile
import time
from urllib.request import Request,build_opener,ProxyHandler

root=Path(__file__).resolve().parents[1]
build=Path(tempfile.gettempdir())/('rc-touch-build-'+hashlib.sha256(str(root).encode()).hexdigest()[:8])
name='RC-Touch-Assistant'
executable=build/'dist'/name
if platform.system()=='Darwin':executable=build/'dist'/(name+'.app')/'Contents/MacOS'/name
elif platform.system()=='Windows':executable=build/'dist'/(name+'.exe')
with socket.socket() as listener:
    listener.bind(('127.0.0.1',0));port=listener.getsockname()[1]
base=f'http://127.0.0.1:{port}'
opener=build_opener(ProxyHandler({}))
report=build/'startup-report.txt'
if report.exists():report.unlink()
env=os.environ.copy();env['PYTHONIOENCODING']='cp1252'
process=subprocess.Popen([str(executable),'--no-browser','--port',str(port),'--startup-report',str(report)],cwd=tempfile.gettempdir(),env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
try:
    deadline=time.monotonic()+60
    while time.monotonic()<deadline:
        if process.poll() is not None:raise RuntimeError('Packaged app exited before serving its page: '+(report.read_text(encoding='utf-8') if report.exists() else 'no startup diagnostic'))
        try:
            with opener.open(base,timeout=1) as response:html=response.read().decode()
            break
        except OSError:time.sleep(.25)
    else:raise RuntimeError('Packaged app startup timed out')
    assert '点击器升级助手' in html and '生成我的固件' in html
    nonce=re.search("'X-RC-Session':'([^']+)'",html)[1]
    request=Request(base+'/quit',b'{}',headers={'Content-Type':'application/json','Origin':base,'X-RC-Session':nonce})
    with opener.open(request,timeout=3) as response:assert json.load(response)['ok']
    assert process.wait(timeout=10)==0
    print('PASS: native packaged client starts from a different directory, loads bundled firmware/UI, serves localhost and exits cleanly; no cloud or board requests')
finally:
    if process.poll() is None:process.terminate();process.wait(timeout=10)
