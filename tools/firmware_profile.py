"""Personalize the reserved slot in an Arduino ESP8266 application image.

No compiler is required on the user's computer. Both the ROM segment checksum
and Arduino eboot CRC are updated exactly as in core 3.1.2 tools/elf2bin.py.
"""
import hashlib
import json
from pathlib import Path
import re
import struct
import secrets
import time
from urllib.parse import parse_qs
import zlib

MAGIC=b'RC_TOUCH_PROVISION_V1'.ljust(24,b'\0')
SLOT_SIZE=1200
CRC_OFFSET=4112

class ProfileError(ValueError):pass

def crc8266(data):
    table=[]
    for value in range(256):
        crc=value<<24
        for _ in range(8):crc=((crc<<1)^(0x04c11db7 if crc&0x80000000 else 0))&0xffffffff
        table.append(crc)
    crc=0xffffffff
    for byte in data:crc=((crc<<8)^table[(crc>>24)^byte])&0xffffffff
    return crc

def segment_checksum(image,start):
    if image[start]!=0xe9 or not 1<=image[start+1]<=16:raise ProfileError('固件镜像格式不受支持。')
    pos=start+8;checksum=0xef
    for _ in range(image[start+1]):
        if pos+8>len(image):raise ProfileError('固件镜像不完整。')
        _,size=struct.unpack_from('<II',image,pos);pos+=8
        if size>len(image)-pos:raise ProfileError('固件分段超出文件范围。')
        for byte in image[pos:pos+size]:checksum^=byte
        pos+=size
    end=((pos-start)//16+1)*16+start-1
    if end>=len(image):raise ProfileError('固件校验位置不正确。')
    return end,checksum

def verify_image(image):
    if not 8192<len(image)<1044464:raise ProfileError('固件大小不受支持。')
    raw=bytearray(image);length,crc=struct.unpack_from('<II',raw,CRC_OFFSET)
    if length!=len(raw):raise ProfileError('固件长度校验失败。')
    struct.pack_into('<II',raw,CRC_OFFSET,0,0)
    if crc8266(raw)!=crc:raise ProfileError('固件 CRC 校验失败。')
    for start in (0,4096):
        end,checksum=segment_checksum(raw,start)
        if raw[end]!=checksum:raise ProfileError('固件分段校验失败。')
    return True

def profile_blob(ssid,password,config):
    if not isinstance(ssid,str) or not isinstance(password,str):raise ProfileError('请填写 Wi-Fi 名称和密码。')
    ssid_bytes=ssid.encode('utf-8');password_bytes=password.encode('utf-8')
    if not 1<=len(ssid_bytes)<=32 or b'\0' in ssid_bytes:raise ProfileError('Wi-Fi 名称需为 1–32 字节。')
    if b'\0' in password_bytes or not (8<=len(password_bytes)<=63 or re.fullmatch(rb'[0-9a-fA-F]{64}',password_bytes)):
        raise ProfileError('Wi-Fi 密码需为 8–63 字节，或 64 位十六进制密钥。')
    device=config.get('device_name','');product=config.get('product_id','');token=config.get('token','')
    if not re.fullmatch(r'ESP_[0-9A-F]{6}',device) or not int(device[4:],16):raise ProfileError('板子名称不正确。')
    if product or token:
        if not re.fullmatch(r'[A-Za-z0-9_.:-]{1,64}',product):raise ProfileError('本板产品配置不正确。')
        try:fields=parse_qs(token,strict_parsing=True)
        except ValueError:raise ProfileError('本板云端授权格式不正确。') from None
        if (set(fields)!=set(('version','res','et','method','sign')) or any(len(v)!=1 for v in fields.values())
            or fields['version']!=['2018-10-31'] or fields['res']!=[f'products/{product}/devices/{device}']
            or fields['method'][0] not in ('sha256','sha1','md5') or not fields['sign'][0]
            or not fields['et'][0].isdigit() or not time.time()<int(fields['et'][0])<=9999999999):
            raise ProfileError('云端授权必须有效且仅属于这块板子。')
    try:product_bytes=product.encode('ascii');device_bytes=device.encode('ascii');token_bytes=token.encode('ascii')
    except UnicodeError:raise ProfileError('本板云端配置字符不正确。') from None
    if len(token_bytes)>768 or any(b<32 or b==127 for b in token_bytes):raise ProfileError('本板授权长度或字符不正确。')
    blob=bytearray(struct.pack('<24sIIII33s65s65s65s769s163x',MAGIC,1,SLOT_SIZE,int(device[4:],16),0,
        ssid_bytes,password_bytes,product_bytes,device_bytes,token_bytes))
    # Keep the status receipt independent of deterministic Wi-Fi credentials.
    blob[-16:]=secrets.token_bytes(16)
    struct.pack_into('<I',blob,36,zlib.crc32(blob)^0xffffffff)
    return bytes(blob)

def empty_slot(image):
    positions=[m.start() for m in re.finditer(re.escape(MAGIC+struct.pack('<II',1,SLOT_SIZE)),image)]
    if len(positions)!=1:raise ProfileError('固件没有唯一的迁移配置区，请使用配套版本。')
    pos=positions[0]
    if pos<4120 or pos+SLOT_SIZE>len(image):raise ProfileError('固件配置区位置不正确。')
    schema,size,chip,crc=struct.unpack_from('<IIII',image,pos+24)
    if (schema,size,chip,crc)!=(1,SLOT_SIZE,0,0) or any(image[pos+40:pos+SLOT_SIZE]):
        raise ProfileError('请选择不含个人配置的公开固件模板。')
    return pos

def personalize(image,ssid,password,config):
    verify_image(image)
    pos=empty_slot(image)
    raw=bytearray(image);raw[pos:pos+SLOT_SIZE]=profile_blob(ssid,password,config)
    struct.pack_into('<II',raw,CRC_OFFSET,0,0)
    end,checksum=segment_checksum(raw,4096);raw[end]=checksum
    crc=crc8266(raw);struct.pack_into('<II',raw,CRC_OFFSET,len(raw),crc)
    verify_image(raw)
    return bytes(raw)

def load_template(folder):
    folder=Path(folder);manifest=json.loads((folder/'manifest.json').read_text(encoding='utf-8'))
    filename=manifest['filename']
    if Path(filename).name!=filename:raise ProfileError('固件清单文件名不正确。')
    image=(folder/filename).read_bytes()
    if hashlib.sha256(image).hexdigest()!=manifest['sha256'] or len(image)!=manifest['size_bytes']:
        raise ProfileError('固件模板与发布清单不一致，请重新下载完整客户端。')
    verify_image(image)
    empty_slot(image)
    return image,manifest
