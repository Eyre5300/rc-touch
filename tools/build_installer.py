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
    if sys.version_info[:2]!=(3,12):raise SystemExit('Use Python 3.12 to bundle the supported vendor client reader.')
    root=Path(__file__).resolve().parents[1];vendor=root/'third_party/vendor/ctrl'
    if hashlib.sha256(vendor.read_bytes()).hexdigest()!='ec58fee2749a62275e3cfa035723c9bb8c056b267d254f64e412ef4643db4857':raise SystemExit('Vendor attachment hash does not match the tested original.')
    manifest=json.loads((root/'release/manifest.json').read_text(encoding='utf-8'));image=root/'release'/manifest['filename']
    if hashlib.sha256(image.read_bytes()).hexdigest()!=manifest['sha256']:raise SystemExit('Firmware template hash mismatch.')
    # Build outside synced project folders: file-provider Finder metadata can
    # reappear during signing and invalidate an otherwise valid macOS bundle.
    build=Path(tempfile.gettempdir())/('rc-touch-build-'+hashlib.sha256(str(root).encode()).hexdigest()[:8])
    resources=build/'resources'/'release';resources.mkdir(parents=True,exist_ok=True)
    for p in resources.glob('*.bin'):p.unlink()
    shutil.copy2(image,resources/image.name);shutil.copy2(root/'release/manifest.json',resources/'manifest.json')
    (resources/'vendor').mkdir(exist_ok=True);shutil.copy2(vendor,resources/'vendor/ctrl')
    shutil.copy2(root/'third_party/vendor/README.md',resources/'vendor/README.md')
    shutil.copytree(root/'docs/licenses',resources/'licenses',dirs_exist_ok=True);shutil.copy2(root/'LICENSE',resources/'LICENSE')
    env=os.environ.copy();env['PYINSTALLER_CONFIG_DIR']=str(build/'cache')
    mac=platform.system()=='Darwin';name='RC-Touch-Assistant'
    command=[sys.executable,'-m','PyInstaller','--noconfirm','--windowed','--onedir' if mac else '--onefile',
        '--name',name,'--distpath',str(build/'dist'),'--workpath',str(build/'work'),'--specpath',str(build),
        '--add-data',str(resources)+':release','--add-data',str(root/'tools/installer.html')+':.',
        '--collect-all','zeroconf','--collect-data','certifi',str(root/'tools/installer.py')]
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
        subprocess.run(['ditto','-c','-k','--sequesterRsrc','--keepParent',str(build/'dist'/f'{name}.app'),str(output)+'.zip'],check=True)
    else:
        extension='.exe' if platform.system()=='Windows' else ''
        shutil.copy2(build/'dist'/(name+extension),str(output)+extension)
    print('Built client for '+suffix+'. Bundled original vendor file; no personal configuration included.')
if __name__=='__main__':main()
