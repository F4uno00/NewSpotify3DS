"""Convert your own artwork to a 112x112 RGB sidecar for NewSpotify3DS."""
import argparse
from pathlib import Path
from PIL import Image, ImageOps

parser = argparse.ArgumentParser()
parser.add_argument("image", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
if args.output.suffix != ".rgb":
    parser.error("Choose an .rgb output")
with Image.open(args.image) as image:
    square = ImageOps.fit(ImageOps.exif_transpose(image).convert("RGB"), (112, 112))
    with args.output.open("xb") as out:
        out.write(square.tobytes())
