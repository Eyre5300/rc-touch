#!/usr/bin/env python3
"""Build a credential-free application image. Never uploads to a board."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess

root=Path(__file__).resolve().parent
env=os.environ.copy();pio=shutil.which('pio')
for parent in root.parents:
    candidate=parent/'.tools/venv/bin/pio'
    if candidate.exists():
        pio=str(candidate);env['PLATFORMIO_CORE_DIR']=str(parent/'.tools/platformio');break
if not pio:raise SystemExit('Install PlatformIO: python3 -m pip install platformio')
target='esp12e_macos_arm64' if platform.system()=='Darwin' and platform.machine()=='arm64' else 'esp12e'
release=root/'release';release.mkdir(exist_ok=True)
result=subprocess.run([pio,'run','-d',str(root),'-e',target],env=env,capture_output=True,text=True)
log=result.stdout+result.stderr
(release/'build.log').write_text(log.replace(str(root),'<project>'),encoding='utf-8')
print(log[-4000:])
if result.returncode:raise SystemExit(result.returncode)
version=re.search(r'VERSION\[\]="([^"]+)"',(root/'src/main.cpp').read_text(encoding='utf-8')).group(1)
image=root/f'.pio/build/{target}/firmware.bin';data=image.read_bytes()
filename=f'rc-touch-{version}-esp8266-4m.bin'
shutil.copyfile(image,release/filename)
sources=[root/'platformio.ini',*sorted((root/'src').glob('*')), *sorted((root/'include').glob('*'))]
assert not any(p.name.endswith('.local.h') for p in sources)
manifest={'version':version,'filename':filename,'size_bytes':len(data),
    'sha256':hashlib.sha256(data).hexdigest(),'md5':hashlib.md5(data).hexdigest(),
    'target':'ESP8266 ESP-12E/F 4 MiB, RC-Touch compatible wiring',
    'flash_mode':'dout','flash_frequency_mhz':40,'filesystem':'LittleFS 1 MiB',
    'arduino_core':'3.1.2','wifi_manager':'2.0.17','arduino_json':'6.21.5','pubsubclient':'2.8.0',
    'wifi_credentials_embedded':False,'cloud_credentials_embedded':False,
    'cloud_config_storage':'per-device LittleFS, chip-bound, CRC dual snapshots',
    'first_vendor_migration_requires_own_cloud_credentials':True,
    'personalization_slot_schema':1,'personalization_slot_bytes':1200,
    'source_sha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sources}}
(release/'manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
(release/'SHA256SUMS.txt').write_text(f"{manifest['sha256']}  {filename}\n",encoding='utf-8')
print(f'Built {filename}: {len(data)} bytes; credentials not embedded; not uploaded.')
