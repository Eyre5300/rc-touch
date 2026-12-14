import sys
from pathlib import Path
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from privacy_check import validate

class PrivacyTests(unittest.TestCase):
    def test_rejects_identifiers_and_private_artifacts(self):
        samples = [
            b'ESP_'+b'A'*6,
            b'rc-touch-'+b'B'*6+b'.local',
            b':'.join([b'ff']*6),
            b'192.168.'+b'88.9',
            b'/'+b'Users/'+b'example/project',
            b'-----BEGIN '+b'PRIVATE KEY-----',
            b'{"sec_'+b'key":"'+b'a'*40+b'"}',
            b'&sign='+b'x'*32,
            b'DEFAULT_WIFI_'+b'PASSWORD[]="test-value"',
        ]
        for sample in samples:
            with self.assertRaises(ValueError):
                validate('README.md',sample)
        for path in ('docs/screen.png','release/private.bin','tools/private.json',
                     'third_party/vendor/ctrl','include/settings.local.h','tests/leak.log'):
            with self.assertRaises(ValueError):
                validate(path,b'dummy')
        validate('README.md',b'ESP_XXXXXX')

if __name__=='__main__':
    unittest.main()
