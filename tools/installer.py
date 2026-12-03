#!/usr/bin/env python3
"""RC-Touch migration client: three fields, personalized firmware, guided OTA.

Runs entirely on this computer. The bundled vendor client is parsed, never
executed. Only the explicitly named board is queried; no device enumeration.
"""
import argparse
import hashlib
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
import ipaddress
import json
from pathlib import Path
import secrets
import socket
import struct
import sys
import threading
import time
from urllib.parse import urlencode
from urllib.request import Request,build_opener,ProxyHandler
import webbrowser
from firmware_profile import load_template,personalize,ProfileError,MAGIC
from migrate_vendor import fetch_config,MigrationError,NoRedirect,MAX_CLIENT

RFC1918=[ipaddress.ip_network(n) for n in ('10.0.0.0/8','172.16.0.0/12','192.168.0.0/16')]

def private_ip(value):
    try:address=ipaddress.ip_address(value)
    except ValueError:return False
    return address.version==4 and any(address in network for network in RFC1918)

def local_request(ip,path,body=None,headers=None,timeout=3):
    if not private_ip(ip):raise ProfileError('只允许连接局域网 IPv4 地址。')
    request=Request('http://'+ip+path,data=body,headers={'Connection':'close',**(headers or {})})
    with build_opener(ProxyHandler({}),NoRedirect()).open(request,timeout=timeout) as response:
        raw=response.read(16385)
    if len(raw)>16384:raise ProfileError('板子响应过大。')
    return json.loads(raw)

class Discovery:
    def __init__(self):
        self.zc=None
        try:
            from zeroconf import Zeroconf,IPVersion
            self.zc=Zeroconf(ip_version=IPVersion.V4Only)
        except Exception:pass
    def addresses(self,device):
        host='rc-touch-'+device[4:].lower();addresses=[]
        if self.zc:
            try:
                info=self.zc.get_service_info('_http._tcp.local.',host+'._http._tcp.local.',timeout=1200)
                if info:addresses+=info.parsed_addresses()
            except Exception:pass
        else:
            try:addresses+=[r[4][0] for r in socket.getaddrinfo(host+'.local',80,socket.AF_INET,socket.SOCK_STREAM)]
            except OSError:pass
        return [ip for ip in dict.fromkeys(addresses) if private_ip(ip)]
    def close(self):
        if self.zc:self.zc.close()

class Installer:
    def __init__(self,folder,client,discovery=None):
        self.template,self.manifest=load_template(folder)
        self.client=Path(client)
        self.discovery=discovery or Discovery()
        self.lock=threading.Lock();self.profile=None;self.last_ip='';self.attempted=False
    def generate(self,ssid,password,device,ip=''):
        if ip and not private_ip(ip):raise ProfileError('可选地址需填写局域网 IPv4，例如 192.168.1.20。')
        # Validate Wi-Fi before making any cloud request.
        from firmware_profile import profile_blob
        dummy={'product_id':'example','device_name':device.upper(),'token':
            'version=2018-10-31&res=products%2Fexample%2Fdevices%2F'+device.upper()+'&et=9999999999&method=sha256&sign=test'}
        profile_blob(ssid,password,dummy)
        if not self.client.is_file() or self.client.stat().st_size>MAX_CLIENT:raise MigrationError('客户端缺少原厂 ctrl 文件，请重新下载完整安装包。')
        config=fetch_config(self.client.read_bytes(),device)
        image=personalize(self.template,ssid,password,config)
        slot=image.index(MAGIC+struct.pack('<II',1,1200));profile_id=struct.unpack_from('<I',image,slot+36)[0]
        with self.lock:
            self.profile={'image':image,'config':config,'ssid':ssid,'id':profile_id,
                'filename':f"rc-touch-{self.manifest['version']}-{config['device_name']}.bin",
                'sha256':hashlib.sha256(image).hexdigest(),'md5':hashlib.md5(image).hexdigest()}
            self.last_ip=ip;self.attempted=False
        return {'version':self.manifest['version'],'device':config['device_name'],'filename':self.profile['filename'],
            'sha256':self.profile['sha256'],'size':len(image)}
    def check(self,ip=''):
        with self.lock:profile=self.profile;last_ip=self.last_ip
        if not profile:raise ProfileError('请先生成本板固件。')
        if ip and not private_ip(ip):raise ProfileError('请填写局域网 IPv4 地址。')
        candidates=[ip or last_ip] if ip or last_ip else []
        candidates+=self.discovery.addresses(profile['config']['device_name'])+['192.168.4.1']
        mismatch=False
        for address in dict.fromkeys(candidates):
            try:
                status=local_request(address,'/api/status')
                if status.get('device')!=profile['config']['device_name']:mismatch=True;continue
                with self.lock:self.last_ip=address
                updated=status.get('version')==self.manifest['version'] and status.get('provisioning_id')==profile['id']
                wifi=status.get('lan_ready') is True and status.get('preferred_ssid')==profile['ssid']
                cloud=status.get('cloud_connected') is True;clock=status.get('clock_synced') is True
                saved=status.get('provisioning_state')=='saved'
                return {'found':True,'ip':address,'url':'http://'+address+'/',
                    'version':status.get('version','未知'),'updated':updated,'wifi':wifi,'cloud':cloud,'clock':clock,
                    'saved':saved,'complete':updated and wifi and cloud and clock and saved,
                    'can_update':not self.attempted and not updated and status.get('version','').startswith('1.')
                        and status.get('state') in ('idle','completed','cancelled','failed') and not status.get('updating'),
                    'provisioning_state':status.get('provisioning_state','none')}
            except Exception:continue
        return {'found':False,'complete':False,'wrong_device_seen':mismatch}
    def flash(self):
        result=self.check()
        if not result.get('can_update'):raise ProfileError('未找到可自动更新的这块板子，请按页面指引刷机。')
        with self.lock:
            if self.attempted:raise ProfileError('本次已经提交更新，请等待上线检查，不要重复上传。')
            self.attempted=True;profile=self.profile
        before=local_request(result['ip'],'/api/status')
        if before.get('device')!=profile['config']['device_name']:raise ProfileError('板子身份发生变化，已停止。')
        boundary='RCTouch'+secrets.token_hex(16)
        body=(f'--{boundary}\r\nContent-Disposition: form-data; name="firmware"; filename="firmware.bin"\r\nContent-Type: application/octet-stream\r\n\r\n').encode()+profile['image']+f'\r\n--{boundary}--\r\n'.encode()
        query=urlencode({'boot_id':before['boot_id'],'size':len(profile['image']),'md5':profile['md5']})
        try:reply=local_request(result['ip'],'/update?'+query,body,{'Content-Type':'multipart/form-data; boundary='+boundary},90)
        except Exception:return {'submitted':True,'message':'更新请求已发送，正在检查板子重启后的状态。请勿重复上传。'}
        if not reply.get('ok'):raise ProfileError('板子未确认更新成功，请查看更新页面；不会自动重试上传。')
        return {'submitted':True,'message':'固件已上传，正在等待自动联网和校时。'}

def serve(installer,no_browser=False,port=0):
    session=secrets.token_hex(24);busy=threading.Lock()
    page=(Path(__file__).resolve().parent/'installer.html').read_text(encoding='utf-8')
    class Handler(BaseHTTPRequestHandler):
        def log_message(self,*args):pass
        def reply(self,code,body,kind='application/json; charset=utf-8',filename=None):
            if not isinstance(body,bytes):body=json.dumps(body,ensure_ascii=False).encode()
            self.send_response(code);self.send_header('Content-Type',kind);self.send_header('Content-Length',str(len(body)))
            self.send_header('Cache-Control','no-store');self.send_header('X-Content-Type-Options','nosniff')
            self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'")
            if filename:self.send_header('Content-Disposition','attachment; filename="'+filename+'"')
            self.end_headers();self.wfile.write(body)
        def do_GET(self):
            if self.headers.get('Host')!=f'127.0.0.1:{self.server.server_port}':self.reply(403,{'error':'请使用本机客户端地址。'});return
            if self.path!='/':self.reply(404,{'error':'页面不存在。'});return
            self.reply(200,page.replace('SESSION_TOKEN',session).encode(),'text/html; charset=utf-8')
        def do_POST(self):
            origin=f'http://127.0.0.1:{self.server.server_port}'
            if self.headers.get('X-RC-Session')!=session or self.headers.get('Origin')!=origin or self.headers.get('Host')!=origin[7:]:
                self.reply(403,{'error':'请从本机客户端页面操作。'});return
            mutation=self.path in ('/generate','/flash')
            if mutation and not busy.acquire(blocking=False):self.reply(409,{'error':'正在处理上一步，请稍候。'});return
            try:
                length=int(self.headers.get('Content-Length','0'))
                if not 0<length<=4096:raise ProfileError('请求大小不正确。')
                data=json.loads(self.rfile.read(length))
                if self.path=='/generate':self.reply(200,installer.generate(data['ssid'],data['password'],data['device'].strip(),data.get('ip','').strip()))
                elif self.path=='/check':self.reply(200,installer.check(data.get('ip','').strip()))
                elif self.path=='/flash':self.reply(200,installer.flash())
                elif self.path=='/download':
                    if not installer.profile:raise ProfileError('请先生成固件。')
                    self.reply(200,installer.profile['image'],'application/octet-stream',installer.profile['filename'])
                elif self.path=='/backup':
                    if not installer.profile:raise ProfileError('请先生成固件。')
                    self.reply(200,json.dumps(installer.profile['config'],ensure_ascii=False,indent=2).encode(),'application/json','cloud-config.json')
                elif self.path=='/quit':
                    self.reply(200,{'ok':True});threading.Thread(target=server.shutdown,daemon=True).start()
                else:self.reply(404,{'error':'操作不存在。'})
            except (MigrationError,ProfileError) as error:self.reply(400,{'error':str(error)})
            except Exception:self.reply(400,{'error':'操作未完成，请检查网络、填写内容和安装包完整性。'})
            finally:
                if mutation:busy.release()
    server=ThreadingHTTPServer(('127.0.0.1',port),Handler);url=f'http://127.0.0.1:{server.server_port}/'
    # Windows redirected consoles may use cp1252 even for a GUI executable.
    # Keep this diagnostic line ASCII; the actual user interface is Chinese.
    print('RC-Touch Assistant: '+url,flush=True)
    if not no_browser:webbrowser.open(url)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:server.server_close();installer.discovery.close()

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--no-browser',action='store_true')
    parser.add_argument('--resources',type=Path);parser.add_argument('--client',type=Path);parser.add_argument('--port',type=int,default=0)
    parser.add_argument('--startup-report',type=Path,help=argparse.SUPPRESS)
    args=parser.parse_args()
    resources=args.resources or Path(getattr(sys,'_MEIPASS',Path(__file__).resolve().parents[1]))/'release'
    client=args.client or (resources/'vendor'/'ctrl' if getattr(sys,'frozen',False) else Path(__file__).resolve().parents[1]/'third_party/vendor/ctrl')
    try:serve(Installer(resources,client),args.no_browser,args.port)
    except Exception:
        if args.startup_report:
            import traceback
            args.startup_report.write_text(traceback.format_exc(),encoding='utf-8')
        raise
if __name__=='__main__':
    try:main()
    except Exception:raise SystemExit('升级助手无法启动，请重新下载完整安装包；源码运行请先编译固件模板。') from None
