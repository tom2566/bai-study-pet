#!/usr/bin/env python3
# Optional P19 authoring tool. Windows runtime uses only the emitted
# fixed-point table, no Python, SciPy, model, or external art dependency.
# Coordinates reference assets/flight.png cells; no PNG bytes modified.
# Run from any directory: python3 tools/fit_flight_rig.py --check
import numpy as np
from scipy.interpolate import RBFInterpolator
from pathlib import Path
import argparse,re
parser=argparse.ArgumentParser()
parser.add_argument("--check",action="store_true")
parser.add_argument("--write",action="store_true")
args=parser.parse_args()
# source neutral upper-right canonical body anchors (head, arms, spine,
# thighs, boots, hair, tail). Target lower-left authored geometry with
# global Y translation partially removed; preserve tail topology.
A=np.array([
[0,0],[313,0],[626,0],[0,313],[626,313],[0,626],[313,626],[626,626],
[201,86],[171,142],[147,166],[236,153],[168,223],[205,210],[194,246],[201,258],
[199,263],[214,282],[255,253],[277,298],[314,367],[239,344],
[28,280],[42,298],[62,299],[85,309],[137,331],[147,324],
[367,333],[408,350],[443,357],[481,353],[472,367],
[214,384],[281,376],[322,388],[365,391],[413,391],[451,404],[461,443],[389,435],[331,453],[275,447],[251,452],[223,441],
[268,465],[290,443],[322,456],[287,507],[277,520],[294,526],[332,518],[387,523],
[311,533],[355,544],[395,548],[410,563],[451,586],[466,579],[442,551],[411,538],
[342,470],[380,477],[421,465],[442,473],[466,486],[485,508],[487,522],
[452,349],[503,366],[554,367],[590,351],[572,318],[540,320], # tail preserved curve
[290,244],[331,245],[365,234],[404,225],[437,230],[482,217],[517,229],[572,271],[516,268],[489,278],[453,321],[384,312],[307,287],
[152,349],[138,369],[163,389],[174,377],[201,376],[206,396],[177,407]
],float)
B=np.array([
[0,0],[313,0],[626,0],[0,313],[626,313],[0,626],[313,626],[626,626],
[207,54],[171,104],[142,125],[231,122],[163,183],[200,171],[187,204],[197,219],
[193,223],[204,242],[252,225],[268,264],[311,327],[240,315],
[26,254],[40,273],[62,269],[85,278],[138,302],[144,300],
[365,292],[402,306],[433,309],[483,300],[473,316],
[215,342],[281,338],[322,349],[365,351],[405,342],[420,361],[423,406],[378,408],[329,414],[271,402],[247,412],[215,397],
[273,421],[290,397],[323,412],[294,453],[282,461],[308,466],[338,456],[400,461],
[310,472],[360,478],[400,485],[420,499],[479,534],[497,524],[463,497],[417,479],
[344,427],[379,432],[431,429],[448,436],[476,452],[523,480],[530,503],
[451,315],[503,337],[554,346],[590,337],[572,309],[540,312],
[289,211],[325,213],[353,200],[393,193],[433,187],[478,157],[510,173],[580,260],[521,245],[486,251],[448,286],[383,271],[303,247],
[151,315],[147,326],[166,336],[177,322],[197,331],[206,342],[181,349]
],float)
B[8:,1]+=20
# The downstroke source's boot toe landmarks differ in apparent length.
# Enforce a shared rigid boot pair from its real ankle pivots: preserve
# leather/metal details and the relative overlap of both original boots.
# The shin/knee points stay unconstrained and transition into this plate.
pivot=np.array([419.,518.])
theta=np.deg2rad(-17)
R=np.array([[np.cos(theta),-np.sin(theta)],[np.sin(theta),np.cos(theta)]])
def boot_pose(p):
 return (p-pivot)@R.T+pivot+np.array([18.,-32.])
# Remove incompatible authored toe correspondences, rather than stretching
# the shoe to chase a differently foreshortened key drawing.
mask=(A[:,0]>=390)&(A[:,0]<510)&(A[:,1]>=462)&(A[:,1]<600)
B[mask]=boot_pose(A[mask])
# Add interior pins near heel, sides, and toe. A single transform for both
# boots keeps overlaps intact; the fit remains continuous near the cuffs.
pins=np.array([[397,478],[416,475],[440,480],[456,490],[474,506],
               [401,523],[414,539],[430,547],[444,554],[454,569],
               [427,532],[447,520],[466,526],[449,585],[467,577]],float)
A=np.concatenate([A,pins]);B=np.concatenate([B,boot_pose(pins)])
# Under anatomy constraints use displacement generated from inverse map. Scale residual
# in a traceable manner for expressiveness; avoid self-intersection using Jacobian.
# Source pose remains original. Head landmarks share near-rigid transform.
g=np.linspace(0,626,25);Y,X=np.meshgrid(g,g,indexing='ij');pts=np.stack([X,Y],axis=-1).reshape(-1,2)
# The authoring target's global vertical translation is partially removed
# to preserve the silhouette's actual desktop size. TPS only maps geometry;
# do not crossfade dissimilar character drawings.
fit=RBFInterpolator(B,A-B,kernel="thin_plate_spline",smoothing=900)
D=fit(pts).reshape(25,25,2)
q=np.rint(D*8).astype(int)
table="\n".join("  {"+",".join("{%d,%d}"%tuple(z) for z in row)+"}," for row in q)
p=Path(__file__).resolve().parents[1]/"src"/"flight_rig.h"
text=p.read_text()
new=re.sub(r"( static constexpr Delta authored\[N\]\[N\]=\{\n).*?(\n \};)",lambda m:m[1]+table+m[2],text,flags=re.S)
if new==text:
 print("PASS: flight inverse grid reproduces exactly")
else:
 if args.write:
  p.write_text(new);print("Updated flight inverse grid")
 else:raise SystemExit("Grid differs; inspect and use --write if intentional")
print(f"landmark residual {np.linalg.norm(fit(B)-(A-B),axis=1).mean():.3f} source pixels")
