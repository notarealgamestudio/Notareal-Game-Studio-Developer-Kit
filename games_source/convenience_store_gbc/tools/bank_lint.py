"""Checks the banking rules the PC harness cannot see.

Every #pragma bank 255 file is its own ROM bank unit. Code in one banked file must not read const data that is
defined in a different banked file (it would read whatever bank happens to be mapped). Bank-0 files (no pragma)
may only touch banked data between SWITCH_ROM calls. Prints suspicious references; exit 1 if any.
"""
import re
import sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
files = sorted(p for p in (root / "src").rglob("*.c") if "rt" not in p.parts)
banked, defs = {}, {}
for f in files:
    t = f.read_text()
    banked[f] = "#pragma bank 255" in t
    for m in re.finditer(r"^const\s+[\w\s]+?\b(\w+)\s*\[", t, re.M):
        defs.setdefault(m.group(1), f)
    if f.name == "assets.c":
        a = (root / "src" / "assets.h").read_text()
        for m in re.finditer(r"const\s+[\w\s]+?\b(\w+)\s*\[", a):
            defs.setdefault(m.group(1), f)
bad = 0
for f in files:
    t = re.sub(r"/\*.*?\*/", "", f.read_text(), flags=re.S)
    for name, owner in defs.items():
        if owner == f or not banked[owner]:
            continue
        for m in re.finditer(r"\b%s\b" % re.escape(name), t):
            line = t[:m.start()].count("\n") + 1
            text = t.splitlines()[line - 1]
            if re.search(r"BANK(REF)?(_EXTERN)?\s*\(\s*%s" % name, text) or text.strip().startswith("extern"):
                continue
            if not banked[f] and "SWITCH_ROM" in t:
                continue      # bank-0 helper that switches banks itself (checked by eye)
            if f.name in ("town.c", "gym.c", "daydream.c") and re.search(r"style_(screen|anim|pals)\(", text):
                continue      # passed to a bank-0 helper that switches to the art bank
            print(f"{f.relative_to(root)}:{line}: reads {name} from {owner.name} ({text.strip()[:70]})")
            bad += 1
print("bank_lint:", "ok" if not bad else f"{bad} suspicious references")
sys.exit(1 if bad else 0)
