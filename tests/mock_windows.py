"""Generate failing stubs for APIs that flow_test.cpp does not simulate.
The test harness is for Linux only. No stub code can enter the Windows build.
"""
import re,sys
from pathlib import Path
source=Path("tests/flow_test.cpp").read_text()
capture="--capture" in sys.argv
if capture: source+=Path("tests/capture.cpp").read_text()
declarations=Path("src/win.h").read_text().splitlines()
with open("obj/capture-apis.inc" if capture else "obj/unexpected.inc","w") as out:
    for line in declarations:
        m=re.match(r"API\(\w+,([^,]+),(\w+)(?:,(.*))?\)$",line)
        if not m: continue
        result,name,types=m.groups()
        if re.search(r'extern "C"\s+\w+\*?\s+' + name + r'\(', source):continue
        print('extern "C" %s %s(%s){std::fprintf(stderr,"Unexpected call to %s\\n");std::abort();}'%
              (result,name,types or "",name),file=out)
