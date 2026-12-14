#!/usr/bin/env python3
"""Build a self-contained client on its target OS using Python 3.12."""
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

def main():
    if sys.version_info[:2]!=(3,12):raise SystemExit('Use Python 3.12 for packaging.')
    root=Path(__file__).resolve().parents[1]
    from firmware_profile import load_template
    load_template(root/'release')
    manifest=json.loads((root/'release/manifest.json').read_text(encoding='utf-8'));image=root/'release'/manifest['filename']
    if hashlib.sha256(image.read_bytes()).hexdigest()!=manifest['sha256']:raise SystemExit('Firmware template hash mismatch.')
    # Build outside synced project folders: file-provider Finder metadata can
    # reappear during signing and invalidate an otherwise valid macOS bundle.
    build=Path(tempfile.gettempdir())/('rc-touch-build-'+hashlib.sha256(str(root).encode()).hexdigest()[:8])
    build.mkdir(parents=True,exist_ok=True)
    resources=Path(tempfile.mkdtemp(prefix='resources-',dir=build))/'release'
    resources.mkdir()
    shutil.copyfile(image,resources/image.name)
    shutil.copyfile(root/'release/manifest.json',resources/'manifest.json')
    shutil.copytree(root/'docs/licenses',resources/'licenses',dirs_exist_ok=True);shutil.copy2(root/'LICENSE',resources/'LICENSE')
    env=os.environ.copy();env['PYINSTALLER_CONFIG_DIR']=str(build/'cache')
    mac=platform.system()=='Darwin';name='RC-Touch-Assistant'
    command=[sys.executable,'-m','PyInstaller','--noconfirm','--windowed','--onedir' if mac else '--onefile',
        '--name',name,'--distpath',str(build/'dist'),'--workpath',str(build/'work'),'--specpath',str(build),
        '--add-data',str(resources)+':release','--add-data',str(root/'tools/installer.html')+':.',
        '--collect-all','zeroconf',str(root/'tools/installer.py')]
    subprocess.run(command,cwd=root,env=env,check=True)
    suffix=f"{platform.system().lower()}-{platform.machine().lower()}";output=root/'release'/f"rc-touch-assistant-{manifest['version']}-{suffix}"
    if mac:
        app=build/'dist'/f'{name}.app'
        # Finder metadata can be injected by synced Desktop folders and prevents
        # code signing. Remove only resource-fork/Finder decoration metadata.
        for attribute in ('com.apple.FinderInfo','com.apple.ResourceFork'):
            subprocess.run(['xattr','-dr',attribute,str(app)],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        subprocess.run(['codesign','--force','--deep','--sign','-',str(app)],check=True)
        subprocess.run(['codesign','--verify','--deep','--strict',str(app)],check=True)
        subprocess.run(['ditto','-c','-k','--norsrc','--keepParent',str(build/'dist'/f'{name}.app'),str(output)+'.zip'],check=True)
    else:
        extension='.exe' if platform.system()=='Windows' else ''
        shutil.copy2(build/'dist'/(name+extension),str(output)+extension)
    print('Built client for '+suffix+'. Generic firmware only.')
if __name__=='__main__':main()
