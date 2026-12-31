"""Validate the compiled PE headers, imports, resource tree and linked artwork."""
from pathlib import Path
import struct, re, os, xml.etree.ElementTree as ET
import argparse
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--packed',action='store_true',help='Validate the build-only obj/packed.rc PNGs')
args=parser.parse_args()
os.chdir(Path(__file__).resolve().parent.parent)
binary=Path('Bai.exe').read_bytes()
def field(p,fmt='I'):
    return struct.unpack_from('<'+fmt,binary,p)[0]
def get(p,n):
    assert p>=0 and p+n<=len(binary)
    return binary[p:p+n]
pe=field(60)
assert get(0,2)==b'MZ' and get(pe,4)==b'PE\0\0'
assert field(pe+4,'H')==0x8664
opt=pe+24
assert field(opt,'H')==0x20b and field(opt+68,'H')==2
assert (field(opt+70,'H') & 0x140)==0x140
assert field(opt+108)==16
sections=[]
for i in range(field(pe+6,'H')):
    pos=opt+field(pe+20,'H')+i*40
    name=get(pos,8).split(b'\0')[0].decode()
    mem,start,raw,offset=struct.unpack_from('<IIII',binary,pos+8)
    perm=field(pos+36)
    assert perm&0xa0000000 != 0xa0000000
    assert offset+raw<=len(binary) and start%field(opt+32)==0
    sections.append((name,start,mem,offset,raw,perm))
def offset(rva):
    for name,start,length,pos,size,perm in sections:
        if start<=rva<start+length:
            assert rva-start<size
            return pos+rva-start
    raise ValueError(rva)
def string(rva):
    p=offset(rva)
    return binary[p:binary.index(0,p)].decode()
def directory(index):
    return offset(field(opt+112+index*8))
entry=field(opt+16)
assert any(section=='.text' and start<=entry<start+length and perm&0x20000000 for section,start,length,pos,size,perm in sections)
p=directory(1)
deps={}
while field(p+12):
    dll=string(field(p+12)).lower()
    assert '/' not in dll and '\\' not in dll
    lookup=offset(field(p))
    iat=offset(field(p+16))
    syms=[]
    while field(lookup,'Q'):
        assert field(lookup,'Q')==field(iat,'Q')
        ref=field(lookup,'Q')
        syms.append('#'+str(ref&65535) if ref>>63 else string(ref+2))
        lookup+=8
        iat+=8
    assert not field(iat,'Q')
    deps[dll]=syms
    p+=20
required={s+'.dll' for s in 'kernel32 user32 shell32 gdi32 gdiplus shlwapi ole32 advapi32 crypt32 winhttp comctl32'.split()}
optional={'d3d11.dll','d3dcompiler_47.dll','ucrtbase.dll','msvcrt.dll'}
assert required.issubset(deps),required-set(deps)
unknown={dll for dll in set(deps)-required-optional if not re.fullmatch(r'api-ms-win-crt-[a-z0-9-]+\.dll',dll)}
assert not unknown,unknown
for dll,api in [('user32','UpdateLayeredWindow'),('crypt32','CryptProtectData'),('shell32','Shell_NotifyIconW'),('winhttp','WinHttpSendRequest')]:
    assert api in deps[dll+'.dll']
resources={}
base=directory(2)
def walk(root,path):
    assert not field(root+12,'H')
    for i in range(field(root+14,'H')):
        k,v=struct.unpack_from('<II',binary,root+16+i*8)
        if v&0x80000000:
            assert len(path)<2
            walk(base+(v&0x7fffffff),path+[k])
        else:
            assert len(path)==2
            index=tuple(path)
            assert index not in resources
            resources[index]=get(offset(field(base+v)),field(base+v+4))
walk(base,[])
for k in [(24,1),(14,1),(3,1)]:assert k in resources
manifest=resources[24,1]
header=Path('src/version.h').read_text(encoding='utf-8')
v=[int(re.search(r'^#define BAI_VERSION_'+key+r' ([0-9]+)$',header,re.M)[1])
   for key in ('MAJOR','MINOR','PATCH','PREVIEW')]
version='.'.join(map(str,v))
semver='.'.join(map(str,v[:3]))
assert v[3]==0
assert ET.fromstring(manifest).find('{urn:schemas-microsoft-com:asm.v1}assemblyIdentity').attrib['version']==version
ver=resources[16,1]
assert struct.unpack_from('<HHH',ver)==(len(ver),52,0)
assert struct.unpack_from('<IIII',ver,40)==(0xfeef04bd,0x10000,v[0]*65536+v[1],v[2]*65536+v[3])
assert not struct.unpack_from('<I',ver,68)[0]&2  # VS_FF_PRERELEASE
assert (semver+'\0').encode('utf-16le') in ver and 'Bai.exe'.encode('utf-16le') in ver
assert b'asInvoker' in manifest and b'dpiAware' in manifest
assert struct.unpack_from('<H',resources[14,1],4)[0]==6
def artwork(rc):
    pairs=re.findall(r'^(\d+) RCDATA "(.+?)"$',Path(rc).read_text(encoding='utf-8'),re.M)
    assert len(pairs)==len(dict(pairs))
    return {int(k):Path(path) for k,path in pairs}
original=artwork('app.rc')
assets=artwork('obj/packed.rc') if args.packed else original
assert {b for a,b in resources if a==10}==assets.keys()==original.keys()
if args.packed:
    from PIL import Image
for key,asset in assets.items():
    png=resources[10,key]
    assert png==asset.read_bytes() and png[:8]==b'\x89PNG\r\n\x1a\n',asset
    if args.packed and png!=original[key].read_bytes():
        # Only RGB under fully transparent pixels may change.
        with Image.open(original[key]) as source, Image.open(asset) as deriv:
            assert source.mode==deriv.mode=='RGBA' and source.size==deriv.size,asset
            zero=source.getchannel('A').point([255]+[0]*255)
            source.paste((0,0,0,0),mask=zero)
            assert source.tobytes()==deriv.tobytes(),asset
    k=int(key)-136
    tile=((k%4+1)*1523//4-(k%4)*1523//4,(k//4+1)*1849//4-(k//4)*1849//4)
    dim=tile if 136<=int(key)<=151 else (295,202) if int(key)==135 else (354,586) if int(key)==134 else (576,1344) if int(key)>=131 else (1055,1491) if int(key)<120 else (1774,887) if 124<=int(key)<=127 else (1254,1254)
    if int(key)<=151:
        assert struct.unpack_from('>IIBB',png,16)==(*dim,8,6)
    else:
        w,h,depth,channels=struct.unpack_from('>IIBB',png,16)
        assert 0<w<=8192 and 0<h<=8192 and (depth,channels)==(8,6)
for label in ['小白的房间','喝水提醒','保存时间设置','启用在线对话','隐藏到托盘','星轨夜航','七天学习手帐','悬浮倒计时','按早晚自动换装','鼠标穿透','飞一圈','探头近景','趴着读星图','减少动态']:
    assert label.encode('utf-16le') in binary
print(f'PASS Windows x64 GUI, ASLR/NX, {len(deps)} system DLLs, {sum(map(len,deps.values()))} imports, stable {semver}, manifest, six icon sizes and {len(assets)} RGBA resources.')
