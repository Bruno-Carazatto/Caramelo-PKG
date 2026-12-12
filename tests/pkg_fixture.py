"""Own metadata-only synthetic fixture, deliberately not an installable PKG."""
import struct
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
REAL=ROOT/'dist/Caramelo-PKG-0.1.30-b31-test.pkg'
def fixture_bytes():
 if REAL.exists():return REAL.read_bytes()
 cid='IV0000-PSDM00004_00-PS4DOWNLOADMGR00'
 fields={'TITLE':'Caramelo metadata fixture','TITLE_ID':'PSDM00004','CONTENT_ID':cid,'APP_VER':'0.40','CATEGORY':'gd'}
 keys=bytearray();values=bytearray();entries=bytearray()
 for key,value in fields.items():
  encoded=value.encode()+b'\0'
  entries.extend(struct.pack('<HHIII',len(keys),0x204,len(encoded),len(encoded),len(values)))
  keys.extend(key.encode()+b'\0');values.extend(encoded)
 keyoff=20+len(entries);dataoff=keyoff+len(keys)
 sfo=struct.pack('<4sIIII',b'\0PSF',0x101,keyoff,dataoff,len(fields))+entries+keys+values
 out=bytearray(16384);out[:4]=b'\x7fCNT';out[0x40:0x40+36]=cid.encode()
 struct.pack_into('>I',out,0x10,1);struct.pack_into('>I',out,0x18,8192)
 struct.pack_into('>I',out,0x74,0x1a);struct.pack_into('>Q',out,0x430,len(out))
 struct.pack_into('>I',out,8192,0x1000);struct.pack_into('>II',out,8192+16,8256,len(sfo))
 out[8256:8256+len(sfo)]=sfo
 return bytes(out)
