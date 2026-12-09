import sys, glob
from PIL import Image
pre = sys.argv[1]; out = sys.argv[2]; scale = int(sys.argv[3]) if len(sys.argv) > 3 else 2
fs = sorted(glob.glob(pre + '_*.ppm'))
ims = [Image.open(f) for f in fs]
cols = min(4, len(ims)); rows = (len(ims) + cols - 1) // cols
w = Image.new('RGB', (264 * cols - 8, 232 * rows - 8), (255, 0, 255))
for i, im in enumerate(ims): w.paste(im, ((i % cols) * 264, (i // cols) * 232))
w.resize((w.width * scale // 2 * 2 // 2 if scale == 1 else w.width * scale // 2, w.height * scale // 2), Image.NEAREST).save(out)
print(len(fs), 'frames')
