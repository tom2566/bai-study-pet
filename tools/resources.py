"""Emit Win32 RCDATA, compiled icon groups, and the process manifest."""
from pathlib import Path
import struct,re
def version_info():
    """Build a conventional Unicode VS_VERSION_INFO structure matching app.rc."""
    def align(b):return b+bytes(-len(b)%4)
    def wide(s):return (s+'\0').encode('utf-16le')
    def node(key,data=b'',text=1,children=()):
        value=wide(data) if isinstance(data,str) else data
        body=align(struct.pack('<3H',0,len(value)//(2 if text else 1),text)+wide(key))+value
        for child in children: body=align(body)+child
        return struct.pack('<H',len(body))+body[2:]
    rc=Path('app.rc').read_text()
    values=re.findall(r'VALUE "(\w+)", "([^"\\]+)\\0"',rc)
    assert len(values)==6
    table=node('080404B0',children=[node(k,v) for k,v in values])
    info=node('StringFileInfo',children=[table])
    translation=node('Translation',struct.pack('<HH',0x804,1200),0)
    var=node('VarFileInfo',children=[translation])
    # Read both numeric versions from the same resource script MSVC uses.
    # Prevent the fixed PE metadata from lagging the displayed version string.
    def numeric_version(key):
        match=re.search(r'^'+key+r'\s+(\d+),(\d+),(\d+),(\d+)\s*$',rc,re.M)
        assert match, key
        a,b,c,d=map(int,match.groups())
        assert all(0<=v<=65535 for v in (a,b,c,d))
        return (a<<16)|b,(c<<16)|d
    fms,fls=numeric_version('FILEVERSION')
    pms,pls=numeric_version('PRODUCTVERSION')
    fixed=struct.pack('<13I',0xfeef04bd,0x10000,fms,fls,pms,pls,0x3f,0,0x40004,1,0,0,0)
    return node('VS_VERSION_INFO',fixed,0,[info,var])
def pack():
    b=Path('assets/Bai.ico').read_bytes()
    n=struct.unpack_from('<H',b,4)[0]
    grp=b[:6]
    Path('obj/version.bin').write_bytes(version_info())
    tree={3:{},10:{},14:{},16:{1:'obj/version.bin'},24:{1:'app.manifest'}}
    for i in range(n):
        record=b[6+16*i:22+16*i]
        size,start=struct.unpack_from('<II',record,8)
        grp+=record[:12]+struct.pack('<H',i+1)
        f=f'obj/frame{i}.bin'
        Path(f).write_bytes(b[start:start+size])
        tree[3][i+1]=f
    Path('obj/group.bin').write_bytes(grp)
    tree[14][1]='obj/group.bin'
    for id,path in re.findall(r'(\d+) RCDATA "(.+?)"',Path('app.rc').read_text()):
        tree[10][int(id)]=path
    output=['.section .rsrc,"dr"']
    leaves=[]
    def folder(name,kids,depth):
        output.extend([name+':','.long 0,0,0',f'.short 0,{len(kids)}'])
        for k in sorted(kids):
            high='0x80000000+' if depth<2 else ''
            output.append(f'.long {k},{high}{name}_{k}-rsrc')
        for k,v in sorted(kids.items()):
            label=f'{name}_{k}'
            if depth==0:folder(label,v,1)
            elif depth==1:folder(label,{0:v},2)
            else:leaves.append((label,v))
    folder('rsrc',tree,0)
    for name,path in leaves:
        output.extend([name+':',f'.rva payload_{name}',f'.long {Path(path).stat().st_size},0,0'])
    for name,path in leaves:
        output.extend(['.balign 8',f'payload_{name}: .incbin "{path}"'])
    return '\n'.join(output)+'\n'
