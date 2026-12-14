import hashlib
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch
import zlib
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from firmware_profile import profile_blob,personalize,verify_image,crc8266,ProfileError,MAGIC,load_template
from installer import Installer,private_ip

ROOT=Path(__file__).resolve().parents[1]
# Generate dummy identities without embedding board names in the repository.
DEVICE='ESP_'+format(0x123456,'06X')
OTHER='ESP_'+format(0x654321,'06X')
CONFIG={'product_id':'example','device_name':DEVICE,'enabled':True,
    'token':'version=2018-10-31&res=products%2Fexample%2Fdevices%2F'+DEVICE+'&et=9999999999&method=sha256&sign=dGVzdA%3D%3D'}

class ProfileTests(unittest.TestCase):
    def test_profile_integrity_and_identity(self):
        blob=bytearray(profile_blob('测试网络','example-password',CONFIG));self.assertEqual(len(blob),1200)
        self.assertEqual(struct.unpack_from('<I',blob,32)[0],0x123456)
        crc=struct.unpack_from('<I',blob,36)[0];struct.pack_into('<I',blob,36,0)
        self.assertEqual(crc,zlib.crc32(blob)^0xffffffff)
        for ssid,password,config in [('', 'example-password',CONFIG),('x'*33,'example-password',CONFIG),('test','short',CONFIG),('test','example-password',{**CONFIG,'device_name':OTHER}),('test','example-password',{**CONFIG,'token':CONFIG['token'].replace('%2Fdevices%2F'+DEVICE,'')})]:
            with self.assertRaises(ProfileError):profile_blob(ssid,password,config)
    @unittest.skipUnless((ROOT/'release/manifest.json').exists(),'Build firmware first')
    def test_real_template_checksums_and_private_slot(self):
        image,_=load_template(ROOT/'release');new=personalize(image,'ExampleWiFi','example-password',CONFIG)
        self.assertEqual(len(image),len(new));self.assertTrue(verify_image(new));self.assertNotEqual(hashlib.sha256(image).digest(),hashlib.sha256(new).digest())
        self.assertNotIn(b'example-password',image);self.assertIn(b'example-password',new)
        for offset in (100,5000,len(new)-1):
            damaged=bytearray(new);damaged[offset]^=1
            with self.assertRaises(ProfileError):verify_image(damaged)
        with self.assertRaises(ProfileError):personalize(new,'ExampleWiFi','example-password',CONFIG)
    @unittest.skipUnless((ROOT/'release/manifest.json').exists(),'Build firmware first')
    def test_local_generation_and_cloud_opt_in(self):
        obj=Installer(ROOT/'release',discovery=object())
        with patch('installer.local_request') as req:
            result=obj.generate('ExampleWiFi','example-password',DEVICE)
            self.assertNotIn(DEVICE,repr(result))
            self.assertNotIn('example-password',repr(result))
            self.assertFalse(result['cloud_imported'])
            self.assertNotIn(CONFIG['token'].encode(),obj.profile['image'])
            with self.assertRaises(ProfileError):
                obj.generate('ExampleWiFi','example-password',OTHER,cloud=CONFIG)
            result=obj.generate('ExampleWiFi','example-password',DEVICE,cloud=CONFIG)
            self.assertTrue(result['cloud_imported'])
            self.assertIn(CONFIG['token'].encode(),obj.profile['image'])
            req.assert_not_called()

    def test_eboot_crc_known_vector(self):self.assertEqual(crc8266(b'123456789'),0x0376e6e7)
    def test_network_scope(self):
        for ip in ('192.168.1.20','10.0.0.2','172.16.0.9'):self.assertTrue(private_ip(ip))
        for ip in ('127.0.0.1','169.254.169.254','8.8.8.8','example.com','192.168.1.1:8080','::1'):self.assertFalse(private_ip(ip))

class CheckTests(unittest.TestCase):
    def instance(self):
        obj=Installer.__new__(Installer);import threading
        obj.lock=threading.Lock();obj.profile={'config':CONFIG,'ssid':'ExampleWiFi','id':456};obj.last_ip='192.168.1.20';obj.attempted=False;obj.manifest={'version':'1.3.4'}
        class Discovery:
            def addresses(self,device):return []
        obj.discovery=Discovery();return obj
    def test_wrong_device_never_accepted(self):
        with patch('installer.local_request',return_value={'device':OTHER}):
            result=self.instance().check();self.assertFalse(result['found']);self.assertTrue(result['wrong_device_seen'])
    def test_version_alone_is_not_installation_success(self):
        status={'device':DEVICE,'version':'1.3.4','lan_ready':True,'preferred_ssid':'ExampleWiFi','cloud_connected':True,'clock_synced':True,'provisioning_state':'saved','provisioning_id':123,'state':'completed'}
        with patch('installer.local_request',return_value=status):self.assertFalse(self.instance().check()['complete'])
        status['provisioning_id']=456
        with patch('installer.local_request',return_value=status):self.assertTrue(self.instance().check()['complete'])
        status['clock_synced']=False
        with patch('installer.local_request',return_value=status):self.assertFalse(self.instance().check()['complete'])
    def test_local_success_never_claims_cloud(self):
        obj=self.instance()
        obj.profile['config']={'device_name':DEVICE}
        status={'device':DEVICE,'version':'1.3.4','lan_ready':True,'preferred_ssid':'ExampleWiFi','clock_synced':True,'provisioning_state':'saved','provisioning_id':456}
        with patch('installer.local_request',return_value=status):
            result=obj.check()
            self.assertTrue(result['complete'])
            self.assertFalse(result['cloud'])
            status['cloud_enabled']=True
            self.assertFalse(obj.check()['complete'])
    def test_no_blind_ota_retry(self):
        obj=self.instance();obj.attempted=True
        with patch.object(obj,'check',return_value={'can_update':False}),patch('installer.local_request') as request:
            with self.assertRaises(ProfileError):obj.flash()
            request.assert_not_called()

if __name__=='__main__':unittest.main()
