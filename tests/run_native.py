#!/usr/bin/env python3
from pathlib import Path
import os
import subprocess
root=Path(__file__).resolve().parents[1]
build=root/'.test-build';build.mkdir(exist_ok=True)
for name in ['control','network','automation','storage','cloud_audit','cloud_config','provisioning']:
    out=build/name
    subprocess.run([os.environ.get('CXX','clang++'),'-std=c++17','-g','-fsanitize=address,undefined',
                    '-I'+str(root/'tests/fakes'),'-I'+str(root/'include'),
                    str(root/f'tests/{name}_test.cpp'),'-o',str(out)],check=True)
    subprocess.run([str(out)],check=True)
