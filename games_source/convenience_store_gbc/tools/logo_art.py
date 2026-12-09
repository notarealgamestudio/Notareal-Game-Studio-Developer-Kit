"""NOTAREAL Game Studio logo -> CGB full-screen picture (src/lw/gen_logo.c/.h) via lw_assets.quantize.
Run from the work dir: python3 tools/logo_art.py"""
import sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
import lw_assets as A

root = Path(__file__).resolve().parent.parent
src = Image.open(root / "art" / "notareal_logo.png").convert("RGB")
# crop the dark margins, fit into 160x144 on black
bbox = Image.eval(src.convert("L"), lambda v: 255 if v > 28 else 0).getbbox()
src = src.crop(bbox)
w, h = src.size
s = min(152 / w, 136 / h)
small = src.resize((max(1, int(w * s)), max(1, int(h * s))), Image.LANCZOS)
canvas = Image.new("RGB", (160, 144), (0, 0, 0))
canvas.paste(small, ((160 - small.width) // 2, (144 - small.height) // 2))
# reduce to a shared set of 28 colours (5-bit), then let quantize() pack them into 8 CGB palettes
q = canvas.quantize(colors=28, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
pal = q.getpalette()[:28 * 3]
colors = {i: (pal[3 * i] >> 3, pal[3 * i + 1] >> 3, pal[3 * i + 2] >> 3) for i in range(28)}
flat = list(q.tobytes())
ids = [flat[y * 160:(y + 1) * 160] for y in range(144)]
(root / "build").mkdir(exist_ok=True)
bank, tmap, tattr, pals = A.quantize(ids, colors, 8, root / "build" / "logo_preview.png")
A.write_picture(root / "src" / "lw", root, "logo", bank, tmap, tattr, pals)
print("logo tiles:", len(bank.tiles))
