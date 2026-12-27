#!/usr/bin/env python3
"""Optional patch of proven half-body Canvas renderer; work only on provided output copy."""
from pathlib import Path
import sys
src=Path(sys.argv[1]); dest=Path(sys.argv[2]); s=src.read_text()
def repl(old,new):
 global s
 if s.count(old)!=1: raise RuntimeError(f"Expected unique renderer marker: {old!r}")
 s=s.replace(old,new)
repl('hairX:0,hairY:0};','hairX:0,hairY:0,armLift:0,elbowCurl:0,wristWave:0};')
repl("['生命感','hairY','发丝惯性Y',-1,1,.01]\n];","['生命感','hairY','发丝惯性Y',-1,1,.01],\n ['手部','armLift','抬手',0,1,.01],['手部','elbowCurl','肘部',-1,1,.01],['手部','wristWave','手腕',-1,1,.01]\n];")
# Include armLift in minimum 0. Keep smooth spring behavior (original validated path).
s=s.replace("['smile','mouthOpen','breath'].includes(", "['smile','mouthOpen','breath','armLift'].includes(")
# Integrate pure timeline directly so renderer is browser-compatible without script dependency.
repl(' return p;\n}\nfunction performanceX', ''' const lift=ease(.8,2,t)-ease(7.3,9.2,t);
 p.armLift=clamp(lift+.12*(ease(.2,.55,t)-ease(.66,.95,t)),0,1);
 p.elbowCurl=.75*(ease(1.1,2.25,t)-ease(7.15,9.05,t))-.15*(ease(.25,.6,t)-ease(.7,1,t));
 p.wristWave=(ease(2.1,2.54,t)-ease(6.35,7.2,t))*.82*Math.sin(2*Math.PI*(t-2.1)/1.5);
 return p;
}
function performanceX''')
dest.write_text(s)
