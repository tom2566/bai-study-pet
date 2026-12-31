"""Create a build-only PNG resource set from app.rc. Requires Pillow.

Run at the project root: python tools/pack_assets.py --output obj/packed.rc
Compile that RC from the same directory. No changes to the source artwork.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
from io import BytesIO
import json
from pathlib import Path
import re
from struct import unpack_from

from PIL import Image


def sha(data):
    return hashlib.sha256(data).hexdigest()


def chunks(data):
    offset = 8
    while offset < len(data):
        stop = offset + unpack_from(">I", data, offset)[0] + 12
        if stop > len(data):
            raise ValueError("Truncated PNG")
        yield data[offset + 4:offset + 8], data[offset:stop]
        offset = stop


def recompress(source):
    with Image.open(BytesIO(source)) as image:
        if image.format != "PNG" or image.mode != "RGBA" or image.is_animated:
            return source
        # Alpha is unchanged. In particular, leave antialiased edges alone.
        target = image.copy()
        clear = image.getchannel("A").point([255] + [0] * 255)
        target.paste((0, 0, 0, 0), mask=clear)
        stream = BytesIO()
        target.save(stream, format="PNG", optimize=True)
        encoded = stream.getvalue()
        if encoded[8:33] != source[8:33]:
            return source
        # Keep color profiles, physical dimensions, and textual metadata.
        # C2PA statements in the original bind the original bytes, never
        # transplant them onto an unsigned build derivative. Keep source
        # hashes in the sidecar and every signed original in assets/.
        pieces = [source[:8]]
        wrote_data = False
        for kind, raw in chunks(source):
            if kind == b"IDAT":
                if not wrote_data:
                    pieces.extend(c for k, c in chunks(encoded) if k == b"IDAT")
                    wrote_data = True
            elif kind != b"caBX":
                pieces.append(raw)
        candidate = b"".join(pieces)
        if len(candidate) >= len(source):
            return source
        with Image.open(BytesIO(candidate)) as check:
            if (check.mode != target.mode or check.size != target.size or
                    check.tobytes() != target.tobytes()):
                raise ValueError("Packed PNG pixel mismatch")
        return candidate


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path("obj/packed.rc"))
    args = parser.parse_args()
    root = Path.cwd().resolve()
    output = args.output.resolve()
    if (output.suffix.lower() != ".rc" or
            not output.is_relative_to(root / "obj")):
        parser.error("Write a resource file under obj/")
    packed = output.with_suffix("")
    packed.mkdir(parents=True, exist_ok=True)
    rc = (root / "app.rc").read_text(encoding="utf-8")
    pattern = re.compile(r'^(\d+)\s+RCDATA\s+"(assets/[A-Za-z0-9_.-]+\.png)"', re.M)
    entries = pattern.findall(rc)
    if not entries or len(set(i for i, _ in entries)) != len(entries):
        raise ValueError("No PNG entries or duplicate resource IDs")

    def build(entry):
        number, name = entry
        source = (root / name).read_bytes()
        result = recompress(source)
        dest = packed / Path(name).name
        dest.write_bytes(result)
        return dict(id=int(number), source=name, packed=dest.relative_to(root).as_posix(),
                    original_bytes=len(source), packed_bytes=len(result),
                    source_sha256=sha(source), packed_sha256=sha(result))

    with ThreadPoolExecutor(max_workers=4) as pool:
        records = list(pool.map(build, entries))
    dests = {e["source"]: e["packed"] for e in records}
    result = pattern.sub(lambda m: f'{m[1]} RCDATA "{dests[m[2]]}"', rc)
    output.with_suffix(".json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
    output.write_text(result, encoding="utf-8")
    total = sum(e["original_bytes"] for e in records)
    size = sum(e["packed_bytes"] for e in records)
    print(f"{len(entries)} PNG resources: {total:,} -> {size:,} bytes, saved {(total-size)/1048576:.2f} MiB")


if __name__ == "__main__":
    main()
