#!/usr/bin/env python
"""Embed the exact source manifest and RGBA PNGs in offline HTML; packaging, not an art generator."""
import sys,json,base64,pathlib,mimetypes
base=pathlib.Path(__file__).resolve().parent
manifest=pathlib.Path(sys.argv[1]).resolve()
out=pathlib.Path(sys.argv[2]).resolve()
data=json.loads(manifest.read_text())
cache={}
def embed(obj):
    if isinstance(obj,dict):
        for k,v in list(obj.items()):
            if k=='file' and isinstance(v,str) and not v.startswith('data:'):
                if v not in cache:
                    p=(manifest.parent/v).resolve()
                    cache[v]='data:'+str(mimetypes.guess_type(p)[0] or 'image/png')+';base64,'+base64.b64encode(p.read_bytes()).decode()
                obj[k]=cache[v]
            else: embed(v)
    elif isinstance(obj,list):
        for v in obj:embed(v)
embed(data)
html=(base/'index.html').read_text()
js=(base/'renderer.js').read_text()
injection='<script>window.BAI_INLINE_MANIFEST='+json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('</','<\\/')+';</script><script>'+js.replace('</script','<\\/script')+'</script>'
html=html.replace('<script src="renderer.js"></script>',injection)
out.write_text(html)
print('offline artifact',out,out.stat().st_size,'bytes,',len(cache),'embedded original image assets')
