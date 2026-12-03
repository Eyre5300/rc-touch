import base64
import io
import json
import marshal
from pathlib import Path
import struct
import sys
import unittest
from urllib.parse import parse_qs,urlparse
import zlib
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from migrate_vendor import read_client,fetch_config,MigrationError

@unittest.skipUnless(sys.version_info[:2]==(3,12),'Vendor bytecode reader requires Python 3.12')
class MigrationTests(unittest.TestCase):
    def image(self):
        # An artificial executable container. Executing its code would fail.
        source='''product_id="example"
authorization="version=2018-10-31&res=products%2Fexample&et=9999999999&method=sha256&sign=dGVzdA%3D%3D"
def O0000O000O0O(v):return v.replace("!one!","!two!").replace("!three!","!four!")
def OOO0O0O0OOOO(v):return v.replace("!five!","!six!").replace("!seven!","!eight!")
raise RuntimeError("Vendor code must never execute")
'''
        raw=marshal.dumps(compile(source,'synthetic_client','exec'));data=zlib.compress(raw);name=b'ctrl\0'
        table=struct.pack('!IIIIBc',18+len(name),0,len(data),len(raw),1,b's')+name
        cookie=struct.pack('!8sIIII64s',b'MEI\x0c\x0b\x0a\x0b\x0e',len(data)+len(table)+88,len(data),len(table),312,b'python312')
        return b'MZ'+data+table+cookie
    def test_static_read_only(self):
        product,auth=read_client(self.image());self.assertEqual(product,'example');self.assertEqual(parse_qs(auth)['res'],['products/example'])
    def test_single_device_export(self):
        calls=[]
        class Opener:
            def open(self,request,timeout):
                calls.append(request);return io.BytesIO(json.dumps({'code':0,'data':{'pid':'example','name':'ESP_123456','sec_key':base64.b64encode(b'test-device-key').decode()}}).encode())
        cfg=fetch_config(self.image(),'ESP_123456',Opener());self.assertEqual(len(calls),1)
        self.assertEqual(calls[0].method,'GET');u=urlparse(calls[0].full_url);self.assertEqual(u.netloc,'iot-api.heclouds.com');self.assertEqual(u.path,'/device/detail');self.assertEqual(parse_qs(u.query)['device_name'],['ESP_123456'])
        self.assertEqual(parse_qs(cfg['token'])['res'],['products/example/devices/ESP_123456']);self.assertNotIn('authorization',cfg);self.assertNotIn('sec_key',cfg)
    def test_unrecognized_and_malformed(self):
        for image in [b'not executable',self.image()[:-10],b'MEI\x0c\x0b\x0a\x0b\x0e']:
            with self.assertRaises(MigrationError):read_client(image)
        with self.assertRaises(MigrationError):fetch_config(self.image(),'ESP_123456&list=all')
    def test_identity_mismatch(self):
        class Opener:
            def open(self,request,timeout):return io.BytesIO(b'{"code":0,"data":{"pid":"example","name":"ESP_654321","sec_key":"dGVzdA=="}}')
        with self.assertRaises(MigrationError):fetch_config(self.image(),'ESP_123456',Opener())
if __name__=='__main__':unittest.main()
