#!/usr/bin/env python3
"""Local, single-device migration. Never executes or redistributes the vendor app.

Requires Python 3.12 for the supported PyInstaller bytecode format. The vendor
product authorization stays in memory and is used only for one explicit device
detail request to the official HTTPS endpoint. No enumeration or control calls.
"""
import argparse
import base64
import dis
import hashlib
import json
import marshal
import os
from pathlib import Path
import re
import secrets
import ssl
import struct
import sys
import time
import types
from urllib.parse import parse_qs, urlencode
from urllib.request import Request, build_opener, HTTPRedirectHandler, HTTPSHandler
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import webbrowser
import zlib
from prepare_cloud_config import make_token

MAX_CLIENT=100*1024*1024
class MigrationError(Exception):pass

def read_client(image):
    if sys.version_info[:2]!=(3,12):raise MigrationError('读取该原厂客户端需要 Python 3.12。')
    if len(image)>MAX_CLIENT:raise MigrationError('客户端文件过大。')
    marker=image.rfind(b'MEI\x0c\x0b\x0a\x0b\x0e')
    if marker<0 or marker+88>len(image):raise MigrationError('未找到受支持的 PyInstaller 客户端格式；不会运行这个文件。')
    _,length,offset,size,version,_=struct.unpack_from('!8sIIII64s',image,marker)
    if version!=312:raise MigrationError('目前仅支持 Python 3.12 打包的原厂客户端。')
    base=marker+88-length;position=base+offset;limit=position+size
    if base<0 or position<base or limit>marker:raise MigrationError('客户端目录格式不正确。')
    candidates=[]
    while position<limit:
        if position+18>limit:raise MigrationError('客户端目录不完整。')
        length,start,compressed,plain,flag,kind=struct.unpack_from('!IIIIBc',image,position)
        if length<18 or position+length>limit or base+start+compressed>marker or plain>32*1024*1024:raise MigrationError('客户端数据范围不正确。')
        position+=length
        if kind!=b's':continue
        payload=image[base+start:base+start+compressed]
        if flag:
            inflater=zlib.decompressobj();payload=inflater.decompress(payload,32*1024*1024+1)
            if not inflater.eof or len(payload)>32*1024*1024:raise MigrationError('客户端解压结果异常。')
        try:code=marshal.loads(payload)
        except Exception:continue
        if not isinstance(code,types.CodeType):continue
        constants={};instructions=list(dis.get_instructions(code))
        for previous,current in zip(instructions,instructions[1:]):
            if current.opname=='STORE_NAME' and previous.opname=='LOAD_CONST':constants[current.argval]=previous.argval
        if not all(isinstance(constants.get(k),str) for k in ['product_id','authorization']):continue
        functions={c.co_name:c for c in code.co_consts if isinstance(c,types.CodeType)}
        def decode(value):
            for name in ['O0000O000O0O','OOO0O0O0OOOO']:
                if name not in functions:raise MigrationError('此版本的客户端配置结构尚未支持。')
                table=[c for c in functions[name].co_consts if isinstance(c,str)]
                if len(table)!=4:raise MigrationError('此版本的客户端编码结构尚未支持。')
                value=value.replace(table[0],table[1]).replace(table[2],table[3])
            return value
        product,authorization=decode(constants['product_id']),decode(constants['authorization'])
        try:token=parse_qs(authorization,strict_parsing=True)
        except ValueError:raise MigrationError('客户端授权格式不受支持。') from None
        if not re.fullmatch(r'[A-Za-z0-9_.:-]{1,64}',product) or token.get('res')!=['products/'+product]:raise MigrationError('客户端授权与产品信息不一致。')
        if len(token.get('et',[]))!=1 or not token['et'][0].isdigit() or int(token['et'][0])<=time.time():raise MigrationError('原厂客户端授权已过期，请使用原厂提供的有效客户端。')
        candidates.append((product,authorization))
    if len(candidates)!=1:raise MigrationError('未找到唯一、受支持的原厂连接配置。')
    return candidates[0]

class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self,*args,**kwargs):return None

def fetch_config(image,device,opener=None):
    if not re.fullmatch(r'ESP_[A-Fa-f0-9]{6}',device):raise MigrationError('板子名称应为 ESP_ 加六位字母或数字，例如 ESP_123456。')
    device=device.upper();product,authorization=read_client(image)
    url='https://iot-api.heclouds.com/device/detail?'+urlencode({'product_id':product,'device_name':device})
    request=Request(url,headers={'Authorization':authorization,'Accept':'application/json'},method='GET')
    try:
        import certifi
        context=ssl.create_default_context(cafile=certifi.where())
    except ImportError:context=ssl.create_default_context()
    opener=opener or build_opener(NoRedirect(),HTTPSHandler(context=context))
    try:
        with opener.open(request,timeout=20) as response:
            raw=response.read(65537)
        if len(raw)>65536:raise MigrationError('云端响应超出预期大小。')
        result=json.loads(raw)
    except MigrationError:raise
    except Exception:raise MigrationError('无法读取本板云端资料。请检查网络、原厂客户端授权是否仍有效；没有发送任何控制命令。') from None
    data=result.get('data')
    if result.get('code')!=0 or not isinstance(data,dict):raise MigrationError('云端未返回该板子的资料；请核对板子名称及客户端版本。')
    if data.get('name')!=device or str(data.get('pid'))!=product:raise MigrationError('返回的设备身份不一致，已停止。')
    key=data.get('sec_key')
    if not isinstance(key,str) or not key or len(key)>512:raise MigrationError('云端未提供设备级密钥，需要向原厂取得本板配置。')
    try:token=make_token(product,device,key,int(time.time())+10*365*24*3600)
    except Exception:raise MigrationError('设备密钥格式不受支持。') from None
    return {'product_id':product,'device_name':device,'enabled':True,'token':token}

PAGE='''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>点击器云端配置迁移</title><style>[hidden]{display:none!important}body{font:16px system-ui;background:#f2f5f3;color:#1f302d;max-width:680px;margin:48px auto;padding:0 20px}main{background:white;border:1px solid #d9e3de;border-radius:16px;padding:28px}h1{font-size:25px}p{line-height:1.75;color:#61766f}label{display:block;margin:22px 0}input{display:block;margin-top:9px;max-width:100%;font:inherit}input[type=text]{box-sizing:border-box;width:100%;padding:12px;border:1px solid #bccdc4;border-radius:7px}button,a.download{display:inline-block;background:#008d65;color:white;border:0;border-radius:8px;padding:12px 20px;font:inherit;text-decoration:none}button:disabled{opacity:.5}#result{white-space:pre-wrap}small{line-height:1.7;color:#61766f}</style><main><h1>获取本板的云端配置</h1><p>选择你从原厂取得的客户端，填写自己的板子名称。工具只读取客户端内容，不会运行它；原厂产品授权不会写入下载文件。</p><form id="form"><label>原厂客户端文件<input type="file" id="client" required></label><small>已验证原厂 Linux 版 ctrl 文件。Windows 安装包仅在打包格式匹配时可读取；未知版本会停止。</small><label>你的板子名称<input id="device" type="text" placeholder="ESP_123456" pattern="ESP_[A-Fa-f0-9]{6}" required></label><button id="submit">获取本板配置</button></form><p id="result" role="status"></p><a id="download" class="download" hidden>保存配置文件</a><p>先保存配置，再刷通用固件。在板子网页的「设备设置 → 原厂云控」导入并保存，显示已连接后再使用原厂应用。此文件含本板授权，请自己保管。</p></main><script>const $=id=>document.getElementById(id);let blobUrl='';$('form').onsubmit=async e=>{e.preventDefault();$('submit').disabled=true;$('download').hidden=true;$('result').textContent='正在读取并查询本板资料…';try{const f=$('client').files[0];if(f.size>100*1024*1024)throw Error('文件过大。');const bytes=new Uint8Array(await f.arrayBuffer());let binary='';for(let i=0;i<bytes.length;i+=32768)binary+=String.fromCharCode(...bytes.subarray(i,i+32768));const r=await fetch('/generate',{method:'POST',headers:{'Content-Type':'application/json','X-RC-Session':'SESSION'},body:JSON.stringify({device:$('device').value.trim(),client:btoa(binary)})});const d=await r.json();if(!r.ok)throw Error(d.error);if(blobUrl)URL.revokeObjectURL(blobUrl);blobUrl=URL.createObjectURL(new Blob([JSON.stringify(d,null,2)],{type:'application/json'}));$('download').href=blobUrl;$('download').download='cloud-config.json';$('download').hidden=false;$('result').textContent='已取得 '+d.device_name+' 的设备级配置。没有发送点击或修改云端设置。';}catch(e){$('result').textContent=/[\u3400-\u9fff]/.test(e.message)?e.message:'获取失败，请检查网络和客户端格式。';}finally{$('submit').disabled=false;}};</script></html>'''

def serve(no_browser=False):
    session=secrets.token_hex(24)
    class Handler(BaseHTTPRequestHandler):
        def log_message(self,*args):pass
        def reply(self,status,body,kind='application/json; charset=utf-8'):
            if not isinstance(body,bytes):body=json.dumps(body,ensure_ascii=False).encode()
            self.send_response(status);self.send_header('Content-Type',kind);self.send_header('Content-Length',str(len(body)));self.send_header('Cache-Control','no-store');self.send_header('X-Content-Type-Options','nosniff');self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'");self.end_headers();self.wfile.write(body)
        def do_GET(self):
            if self.path!='/':self.reply(404,{'error':'页面不存在'});return
            self.reply(200,PAGE.replace('SESSION',session).encode(),'text/html; charset=utf-8')
        def do_POST(self):
            origin=f'http://127.0.0.1:{self.server.server_port}'
            if self.path!='/generate' or self.headers.get('X-RC-Session')!=session or self.headers.get('Origin')!=origin:self.reply(403,{'error':'请从本机迁移页面操作。'});return
            try:
                length=int(self.headers.get('Content-Length','0'))
                if not 0<length<MAX_CLIENT*4//3+4096:raise MigrationError('请求大小不正确。')
                payload=json.loads(self.rfile.read(length));image=base64.b64decode(payload['client'],validate=True)
                config=fetch_config(image,payload['device']);self.reply(200,config)
            except MigrationError as e:self.reply(400,{'error':str(e)})
            except Exception:self.reply(400,{'error':'无法读取此文件，请核对客户端版本。'})
    server=ThreadingHTTPServer(('127.0.0.1',0),Handler);url=f'http://127.0.0.1:{server.server_port}/'
    print('迁移页面：'+url,flush=True)
    if not no_browser:webbrowser.open(url)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:server.server_close()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client',type=Path);parser.add_argument('--device');parser.add_argument('--output',type=Path,default=Path('cloud-config.json'));parser.add_argument('--no-browser',action='store_true')
    args=parser.parse_args()
    if not args.client and not args.device:serve(args.no_browser);return
    if not args.client or not args.device:parser.error('--client 和 --device 需要一起填写')
    if args.output.exists():raise MigrationError('输出文件已存在，请保留它或使用其他文件名。')
    if args.client.stat().st_size>MAX_CLIENT:raise MigrationError('客户端文件过大。')
    config=fetch_config(args.client.read_bytes(),args.device)
    with os.fdopen(os.open(args.output,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),'w',encoding='utf-8') as f:json.dump(config,f,ensure_ascii=False,indent=2);f.write('\n')
    print('已保存本板设备级配置。未发送控制命令，未保存原厂产品授权。')
if __name__=='__main__':
    try:main()
    except MigrationError as e:raise SystemExit(str(e))
    except Exception:raise SystemExit('未能完成迁移，请检查客户端格式、网络和输出路径。') from None
