"""Verify exact embedded source bytes and inline source hashes."""
import pathlib,re,json,base64,hashlib,sys
manifest=pathlib.Path(sys.argv[1]);html=pathlib.Path(sys.argv[2]);s=html.read_text();source=json.loads(manifest.read_text())
m=re.search(r'window\.BAI_INLINE_MANIFEST=(.*?);</script><script>',s,re.S);assert m
inline=json.loads(m.group(1))
hashes={}
def walk(a,b):
 if isinstance(a,dict):
  assert set(a)==set(b)
  for k,v in a.items():
   if k=='file' and isinstance(v,str):
    assert b[k].startswith('data:image/png;base64,')
    raw=base64.b64decode(b[k].split(',',1)[1],validate=True)
    assert raw==(manifest.parent/v).read_bytes(),v
    hashes[v]=hashlib.sha256(raw).hexdigest()
   else:walk(v,b[k])
 elif isinstance(a,list):
  assert len(a)==len(b)
  for x,y in zip(a,b):walk(x,y)
 else:assert a==b
walk(source,inline)
print('PASS',len(hashes),'embedded original PNG byte-for-byte matches')
(pathlib.Path(sys.argv[2]).parent/'embedded-sha256.json').write_text(json.dumps(hashes,indent=2))
