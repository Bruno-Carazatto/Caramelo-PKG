#!/usr/bin/env python3
"""Read real own PKG, mutate untrusted metadata; never execute/install package code."""
from pathlib import Path
import json,os,struct,subprocess,tempfile
ROOT=Path(__file__).resolve().parent.parent
BIN=Path(os.environ.get('PS4DM_PKG_TEST_BINARY',ROOT/'build/host/test_pkg_info'))
from pkg_fixture import REAL,fixture_bytes
fixture_temp=tempfile.TemporaryDirectory(prefix='caramelo-pkg-fixture-')
source=REAL if REAL.exists() else Path(fixture_temp.name)/'synthetic-metadata.pkg'
raw=fixture_bytes()
if not source.exists():source.write_bytes(raw)
def inspect(path,fragment=False):
 r=subprocess.run([str(BIN),str(path)]+(['fragment'] if fragment else []),capture_output=True,text=True,timeout=10)
 assert r.returncode==0,r.stderr
 return json.loads(r.stdout)
valid=inspect(source);assert valid['ok'],valid
assert valid['result']['title_id']=='PSDM00004' and valid['result']['app_version']=='0.40' and valid['result']['is_self']
assert valid['result']['signature_checked'] is False and valid['result']['install_available'] is False
assert inspect(source,True)==valid
count,table=struct.unpack_from('>I',raw,0x10)[0],struct.unpack_from('>I',raw,0x18)[0]
sfoentry=next(table+i*32 for i in range(count) if struct.unpack_from('>I',raw,table+i*32)[0]==0x1000)
sfooff,sfolen=struct.unpack_from('>II',raw,sfoentry+16)
keys,data,n=struct.unpack_from('<III',raw,sfooff+8)
entries={}
for i in range(n):
 off=sfooff+20+i*16;ko=struct.unpack_from('<H',raw,off)[0];end=raw.index(0,sfooff+keys+ko)
 entries[raw[sfooff+keys+ko:end].decode()]=off
cases=[]
def changed(name,offset,data):
 b=bytearray(raw);b[offset:offset+len(data)]=data;cases.append((name,b))
changed('magic',0,b'BAD!');changed('size',0x430,struct.pack('>Q',len(raw)+1))
changed('content id',0x40,b'!');changed('entry count',0x10,struct.pack('>I',4097))
changed('table out of bounds',0x18,struct.pack('>I',len(raw)-1))
changed('SFO range',sfoentry+16,struct.pack('>II',len(raw)-1,2048))
changed('SFO too large',sfoentry+20,struct.pack('>I',1024*1024))
changed('SFO magic',sfooff,b'BAD!');changed('key bounds',sfooff+8,struct.pack('<I',0xffffffff))
changed('entry capacity',entries['TITLE']+8,struct.pack('<I',0xffffffff))
changed('data offset',entries['TITLE']+12,struct.pack('<I',0xffffffff))
changed('key offset',entries['TITLE'],struct.pack('<H',0xffff))
titleval=sfooff+data+struct.unpack_from('<I',raw,entries['TITLE']+12)[0]
changed('invalid UTF8',titleval,b'\xff');changed('control title',titleval,b'\n')
idval=sfooff+data+struct.unpack_from('<I',raw,entries['TITLE_ID']+12)[0]
changed('identity mismatch',idval,b'X')
changed('duplicate key',entries['APP_VER'],raw[entries['TITLE']:entries['TITLE']+2])
with tempfile.TemporaryDirectory(prefix='caramelo-pkg-meta-') as temp:
 path=Path(temp)/'mutated.pkg'
 for name,blob in cases:
  path.write_bytes(blob);r=inspect(path);assert not r['ok'],(name,r)
 # Conflicting SFO content ID when present.
 for cut in (0,4,8191,sfooff+10):
  path.write_bytes(raw[:cut]);assert not inspect(path)['ok'],cut
print(json.dumps({'result':'passed','fixture_file':source.name,'invalid_cases':len(cases)+4,'fragmented_reads':True,'no_installs':True}))
