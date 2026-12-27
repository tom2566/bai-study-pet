# Bai Nocturne independent part art prototype

This is an opt-in offline **visual model experiment**, not a new Windows Bai release or a standard Inochi2D runtime. It renders actual independent PNG art textures on a common padded model canvas. No full illustration blend, no prerecorded clip in interactive playback.

- Open `Bai-Rig-live.html` locally in a modern browser. It embeds original RGBA assets and all JS; no server, internet, account or external art is required.
- Move the pointer to alter gaze and slight head position, click to blink. Toggle idle breathing/occasional blinks. Sliders control head X/Y/roll, eye X/Y, each eye opening independently, mouth opening, smile, brows, breathing and spring-delayed hair rotation in arbitrary combinations. Manual head/gaze disables pointer tracking; manual blink/breath disables idle automation.
- Select normal 386/580/960 displayed heights and dark/light/checker backdrops. The responsive viewport may fit a smaller screen rather than crop.
- The 12s presentation is a continuous trajectory of the same parameters used by the sliders. The actual evidence movie is rendered by this renderer in Node Canvas, not a generated video model or interpolation of full art images.
- True artwork: complete generated and registered body/face/hair/wings sources; original visible source details retained as appropriate. Iris/eye-white/lids/closed expression/mouth cavity extracted from original registered genuine generated images. A full iris variant combines actual visible original iris pixels with the independent generated full iris for hidden portions. The local mouth cavity contains visible teeth and tongue native to the source; it is not a separately authored tongue-underpaint model. Open/closed eyes/lips use a localized transition near physical closure, not any whole-face dissolve.
- Head turn approximate local 2-D translation/roll and parallax, not a full 3D head. Hair locks rotate separately about roots; front-lock mesh experiment was rejected because triangle seams showed. Hands and full legs are not in this torso prototype. This is not a claim of 25/30, complete Live2D, complete full-body animation or Windows native integration.

## Reproducing

Required for source regeneration: Python Pillow + NumPy + SciPy; optionally Node with `@napi-rs/canvas`, `sharp` and FFmpeg for offscreen proof. The local viewer itself needs only a browser.

1. Copy the original generated source plates and the root-owned registered `parts/model.json`/PNG assets into an art folder. Run `BAI_RIG_ART=/path/to/art python extract_face_parts.py` (master source coordinates; independent facial PNGs written to `parts/face/`, metadata to `eye-mouth.json`).
2. `BAI_RIG_PARTS=/path/to/art/parts python build_manifest.py` combines the exact registered model order with the semantic eye and mouth parts; no new art authored here.
3. `python make_standalone.py /path/to/art/parts/viewer-manifest.json Bai-Rig-live.html`.
4. Offscreen engine evidence: `node render_node.js /path/to/art/parts/viewer-manifest.json actual386 386 386 24`; repeat 580 and 960 (omit last argument to export just the 24 arbitrary parameter states). A 2x internal resolution is downsampled to the exact requested normal display dimensions.
5. `audit_actual.py` local proof checks coordinate-scoped gaze/blink/mouth pixel deltas, no viewport boundary clipping, no triangle flips, and generates contact sheets. Path constants refer to archive layout or can be adjusted.
6. Source JS parses and was actually executed in Node Canvas. The packaged browser HTML embeds exact asset bytes; local system Chromium binary was absent, so a real browser launch/UI has not been independently verified in this environment. Browser and Node share the same rendering and parameter code. Windows native and Creator/INP integration not yet performed.
