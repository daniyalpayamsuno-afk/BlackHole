from pathlib import Path
import hashlib,json,re
from PIL import Image
root=Path(__file__).resolve().parents[1]
src=(root/'Source/Editor.cpp').read_text(encoding='utf-8')
refs=set(re.findall(r'"([a-z]+)_png"',src))
assets=list((root/'Assets').glob('*.png'))
assert refs=={p.stem for p in assets},refs.symmetric_difference({p.stem for p in assets})
assert len(set(re.findall(r'^    \{"([^"]+)"',(root/'Source/Presets.h').read_text(),re.M)))==50
info=[]
for path in sorted(root.rglob('*.png')):
    with Image.open(path) as im:
        if path.name.startswith('reference-'): assert im.size==(2304,1440)
        if path.name=='housing.png':assert im.size==(3168,1980)
        size=im.size
        im.verify()
    info.append(dict(file=path.relative_to(root).as_posix(),dimensions=size,sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
(root/'design/asset-manifest.json').write_text(json.dumps(info,indent=2))
assert 'BlackHole_VST3' in (root/'.github/workflows/build.yml').read_text(encoding='utf-8-sig')
print('OK:',len(assets),'embedded assets;',len(info),'verified PNGs; 50 named presets.')

