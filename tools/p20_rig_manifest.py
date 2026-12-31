#!/usr/bin/env python3
"""Adapt verified visible-layer ownership to the C++ P20 preview.

Pin PNG values are geometric weights, never opacity. A rectangular
mesh has vertices outside visible alpha; extend the known geometric
field to these transparent texels without modifying any artwork or
weights on actual visible pixels. Otherwise exterior zeros would
create a spurious sharply pinned polygon around a rotating membrane.
"""
import argparse
import json
from pathlib import Path
from PIL import Image
import numpy as np
from scipy.ndimage import distance_transform_edt

def main():
    p=argparse.ArgumentParser()
    p.add_argument("generated",type=Path,help="verified generated_v2 directory")
    p.add_argument("out",type=Path,help="preview TSV path")
    p.add_argument("--pins",type=Path,help="v2_pin directory")
    args=p.parse_args()
    root=args.generated.resolve()
    d=json.loads((root/"manifest.json").read_text())
    layers={l["id"]:l for l in d["layers"]}
    ids=("tail_distal","wing_left_distal","wing_right_distal","ahoge")
    args.out.parent.mkdir(parents=True,exist_ok=True)
    lines=[]
    if args.pins:
        pin=args.pins.resolve()
        meta=json.loads((pin/"pin_manifest.json").read_text())
        lines.append(f'base {pin/meta["base"]} 0 0 40 -')
        for l in meta["layers"]:
            name=l["id"];r=l["roi"]
            original=np.asarray(Image.open(root/layers[name]["png"]).convert("RGBA"))
            weights=np.asarray(Image.open(pin/l["weightPng"]).convert("L")).copy()
            visible=original[:,:,3]>0
            nearest=distance_transform_edt(~visible,return_distances=False,return_indices=True)
            # The source has the correct fixed cut strip. Fill only
            # transparent texels to make a continuous rectangular mesh.
            extended=weights[tuple(nearest)]
            assert np.array_equal(extended[visible],weights[visible])
            out=args.out.parent/(name+".extended-pin.png")
            Image.fromarray(extended).save(out)
            lines.append(f'{name} {pin/l["movablePng"]} {r["x"]} {r["y"]} {layers[name]["drawOrder"]} {out.resolve()}')
    else:
        lines.append(f'base {root/"safe_base.png"} 0 0 40 -')
        for name in ids:
            l=layers[name];r=l["roi"]
            lines.append(f'{name} {root/l["png"]} {r["x"]} {r["y"]} {l["drawOrder"]} -')
    args.out.write_text("\n".join(lines)+"\n")
if __name__=="__main__":
    main()
