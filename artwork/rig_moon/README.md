# Moon visible-pixel preparation, revision 2
Original-only art extraction from P19 source commit `7bfe82799029e9ab4b99a51d30b14844719e3be6`. This is **not a Live2D model, nor a complete multilayer drawing**. All RGB/alpha samples come from the same original `assets/silver_idle.png`; no third-party artwork or invented hidden region. Coordinates are source pixels, x right/y down. Actual PSD flat source is unavailable. Some original edges bake multiple semitransparent parts into one pixel and cannot be recovered from the flatten.

## Reproduce
```sh
python3 artwork/rig_moon/extract_moon.py --out /path/to/generated
```
Python 3, Pillow, NumPy, SciPy. 26 visible ownership layers/cropped PNGs, 21 bone descriptors and mesh grid with at most two bone weights per vertex (sum one); each original alpha>0 coordinate assigned exactly once. Render at rest by copying each nonzero-alpha tile into its ROI. The extractor reloads all produced PNGs to validate exact visible RGBA and exact PM BGRA (round-to-nearest byte). Original RGB in 1350 fully transparent pixels is normalized to zero for extraction; this is visually and premultiplication-irrelevant. Source remains unchanged. All source samples are copied; this tool does not redress or repaint.
- `manifest.json`: source/ROI, draw order, consistent bone IDs, bind pivot, grid source coordinates and UV. Mesh geometry is a starting rectangle, NOT hidden anatomical coverage. Distal wings/tail/ahoge have conservative parent-child weights to pin cut edges. Other layers are rigid reference plates pending underpaint/mesh work.
- `rest_reconstruction.png` / `rest.pmbgra`: exact rest image; `safe_base.png` excludes four safe candidates; adding those four tiles in place recovers rest unchanged.
- `ownership.png` / `ownership_overlay.jpg`: exact disjoint visible ownership plus diagnostic colors; source plate may contain very low alpha dust, preserved not invented.
- `unknown/<layer>.png` / `unknown_union.png`: binary warnings for overlaps/cut edges. A white pixel marks a region covered by other original components or partition boundary; it does not encode the hidden color, alpha, or true hidden silhouette. Never render these masks as art. Union warning count is conservative, not a measure of unrecovered pixels.
- `layer_contact.jpg`: isolated plates, explicitly visible-only. Far shin/boot and second hand are incomplete. Crown and face guard share head transform; never independently warp fringe over face. Foreground/behind ordering is advisory from visible intersections; animation depth changes may need new original assets.

## What can be animated immediately
Only modest distal left/right wing movement, tail tip, and ahoge with cut-edge weights pinned to parent; parent-child pose changes should remain within checked safe motion and be visually audited at 386 px and 960 px. Rest composite exactness alone does NOT make any extracted piece independently motion-ready. Face and front crown must move together as the approved head; visible head/torso ownership is available for controlled small pose work, but opening gaps under neck/hair is prohibited until original underpaint is provided. Both legs/boots, front/rear arms, sleeve/torso and skirt overlap heavily; independently exposing hidden portions cannot be justified by disjoint color masks. No mirror/solid-color placeholder is authorized as final art.

## Highest-value original material gaps
1. Far leg and far boot fully illustrated behind near leg, plus compatible near thigh/boot inner silhouette; clean coat/skirt lining behind both. This unlocks distinct legs with 25–35 px readable displacement.
2. Visible arm separated from full upper arm and forearm, consistent palms and cuff apertures, and torso/neck underpaint behind both shoulders. This unlocks anatomical arm movement beyond P17/P18.
3. Neck/face guard under fringe and separate front/rear hair plus complete braid base/ribbon roots and wing membrane at shoulder. Keep approved eyes, chin and original visible face unmodified; hidden regions need new original drawings only where needed.
4. Tail base and coat overlap under long curls; complete tail shape and skirt backs for wide rotation.

## Reference workflow (adapted, not imported)
- [Live2D Material Separation](https://docs.live2d.com/en/cubism-editor-manual/divide-the-material/): anticipate later movement and draw parts that will become visible. Original pixel masks alone insufficient.
- [Live2D illustration preparation tutorial](https://docs.live2d.com/en/cubism-editor-tutorials/psd/): separate hair by left/right, prepare hidden eye whites and skin/neck behind hair. Line and fill belong together per imported part.
- [Live2D ArtMesh concept](https://docs.live2d.com/en/cubism-editor-manual/concept-of-artmesh/), [draw order](https://docs.live2d.com/en/cubism-editor-manual/draworder/), [manual mesh edit](https://docs.live2d.com/en/cubism-editor-manual/mesh-edit-manual/): keep mesh density appropriate, arrange back-to-front order, manually refine deformable regions around eyelid/mouth/wrist. We build native original rig, no SDK or third-party material copied.
- [VPet implementation/readme](https://github.com/LorisYounger/VPet/blob/main/README_en.md): distinct action/state/variant resource strategy lowers brittleness compared with forcing every pose through one image; its default animations have separate copyright, none used here.

## Root-pinning supplement
```sh
python3 artwork/rig_moon/pin_safe_layers.py --root /path/to/generated --out /path/to/pins
```
Produces source-only cut-adjacency geometry weight maps (0..255 means motion amount, not alpha), pins zero-weight pixels in the exact fixed base and removes them from moving crop PNGs. Restore by same ROI to verify identical visible RGBA. This avoids double-alpha at fixed roots, but fractional sampled movement and actual runtime blending still need review. Cut warning adjacency uses original material alpha ≥20, avoiding most near-invisible source dust.

## New key art alignment
```sh
python3 artwork/rig_moon/calibrate_key_art.py --candidate new.png --anchors anchors.json --out /path/to/diagnostic --rig /path/to/generated/manifest.json
```
At least four named source/target anchors and at least two distinct stable fit anchors. Use eye centers, nose and jaw for identity fit; label intended moving neck/pelvis/limbs `fit:false` to report error without forcing motion out of the pose. Weighted similarity fit only (rotation + uniform scale + translation, no shear/reflection). The real original flight atlas example is in `examples/flight_head_alignment.json` and may be rerun with `--candidate assets/flight.png --crop 627 0 627 627`. Diagnostics include exact source SHA, fit RMSE and per-anchor errors, material out-of-canvas fraction, aligned PNG, guard/mask suggestions, and a **non-final** original-head-byte-preserving diagnostic composite. Do not automatically merge the diagnostic into production: generated head pixels outside guard and neck seams require visual inspection.

## Independent C++ render lab (not default app renderer)
```sh
mkdir -p obj
python3 artwork/rig_moon/extract_moon.py --out /tmp/moon-v2
python3 tools/p20_rig_manifest.py /tmp/moon-v2 obj/moon-safe.tsv
g++ -O2 -std=c++17 tests/p20_fullrig_render.cpp -o obj/p20-fullrig-render -l:libcairo.so.2
obj/p20-fullrig-render 386 obj/moon-safe.tsv film > obj/p20-fullrig-386.bgra
```
The degree of independent motion is restricted to four original visible distal parts. This is not Windows PetProc output. The general rig provides hierarchical transforms, weighted skinning, PM triangles and deterministic timeline springs; no new hidden material has been drawn. Seam artifacts are not acceptable for the default renderer.
