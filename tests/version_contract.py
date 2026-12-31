"""Cross-platform source contract. Native build.cmd additionally verifies
linked PE VERSIONINFO and extracted manifest; this script is not a PE test."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET
root = Path(__file__).resolve().parents[1]
header = (root / 'src/version.h').read_text(encoding='utf-8')
nums = []
for suffix in ('MAJOR', 'MINOR', 'PATCH', 'PREVIEW'):
    found = re.findall(r'^#define BAI_VERSION_' + suffix + r' ([0-9]+)$', header, re.M)
    assert len(found) == 1 and 0 <= int(found[0]) <= 65535, suffix
    nums.append(int(found[0]))
product = re.findall(r'^#define BAI_PRODUCT_NAME L"([^"\n]+)"$', header, re.M)
label = re.findall(r'^#define BAI_RELEASE_LABEL L"([^"\n]+)"$', header, re.M)
assert nums[3] == 0 and ' Preview ' not in header
assert len(product) == len(label) == 1
assert any('\u4e00' <= c <= '\u9fff' for c in product[0])
rc = (root / 'app.rc').read_text(encoding='utf-8')
assert rc.count('#include "obj/version.rcinc"') == 1 and rc.count('1 24 "obj/app.manifest"') == 1
assert '#pragma code_page(65001)' in rc and 'VERSIONINFO' not in rc
ids = [int(n) for n in re.findall(r'^([0-9]+) RCDATA "[^"\n]+"$', rc, re.M)]
assert len(ids) == len(set(ids)) and set(range(101, 135)).issubset(ids)
manifest = (root / 'app.manifest').read_text(encoding='utf-8')
assert manifest.count('@BAI_FILE_VERSION@') == manifest.count('@BAI_FILE_DESCRIPTION@') == 1
xml = ET.fromstring(manifest)
ns = {'a': 'urn:schemas-microsoft-com:asm.v1'}
assert xml.find('a:assemblyIdentity', ns).attrib['version'] == '@BAI_FILE_VERSION@'
assert xml.find('a:description', ns).text == '@BAI_FILE_DESCRIPTION@'
source = (root / 'src/desktop.h').read_text(encoding='utf-8')
assert 'constexpr S TITLE=BAI_PRODUCT_NAME L" " BAI_VERSION_DISPLAY;' in source
build = (root / 'build.cmd').read_text(encoding='utf-8')
assert build.index('version.ps1" -Mode Generate') < build.index('rc /nologo') < build.index('cl /nologo') < build.index('version.ps1" -Mode Verify')
print(f'PASS source identity contract: {product[0]} {nums[0]}.{nums[1]} stable {label[0]}, fixed version ' + '.'.join(map(str, nums)))
