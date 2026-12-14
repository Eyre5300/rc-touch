#!/usr/bin/env python3
"""Create a single-device OneNET config locally; no network requests or key logs."""
import argparse
import base64
import getpass
import hashlib
import hmac
import json
import os
import re
import time
from urllib.parse import urlencode, quote

def make_token(product, device, device_key, expires):
    if not all(re.fullmatch(r'[A-Za-z0-9_.:-]{1,64}', value) for value in [product,device]):
        raise ValueError('产品 ID 或设备名称格式不正确')
    if not isinstance(expires,int) or not int(time.time())<expires<=9999999999:
        raise ValueError('授权到期时间必须在未来')
    key=base64.b64decode(device_key.strip(),validate=True)
    if not key:raise ValueError('设备密钥不能为空')
    resource=f'products/{product}/devices/{device}'
    version,method='2018-10-31','sha256'
    payload=f'{expires}\n{method}\n{resource}\n{version}'.encode()
    signature=base64.b64encode(hmac.new(key,payload,hashlib.sha256).digest()).decode()
    return urlencode(dict(version=version,res=resource,et=expires,method=method,sign=signature),quote_via=quote,safe='')

def main():
    p=argparse.ArgumentParser(description='离线生成本板云端配置；只使用本设备的密钥，不使用产品管理密钥。')
    p.add_argument('--product-id',required=True);p.add_argument('--device',required=True)
    p.add_argument('--expires',type=int,default=int(time.time())+365*24*3600,help='UTC Unix 秒，默认一年后')
    p.add_argument('--output',default='cloud-config.json')
    a=p.parse_args();key=getpass.getpass('本设备的 Base64 密钥（输入不回显）：')
    token=make_token(a.product_id,a.device,key,a.expires)
    config={'product_id':a.product_id,'device_name':a.device,'enabled':True,'token':token}
    fd=os.open(a.output,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
    with os.fdopen(fd,'w',encoding='utf-8') as f:json.dump(config,f,ensure_ascii=False,indent=2);f.write('\n')
    print('已保存配置文件。请在本板的「设备设置 → 原厂云控」导入；不要公开此文件。')
if __name__=='__main__':main()
