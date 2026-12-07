# ICW wrestling on DS — the current build

`engine/wrestling/nr_wrestling.nds` is the ICW match engine: a real 3D ring, referee, pins, ropes, finishers,
five match types and body-part damage. The Fight tab (Wrestling) edits the roster and match, then patches the
edited block into this ROM, so the same build is what the studio exports.

The screenshots in `screens/` were taken from the ROM as committed (Nov 2026 build), running headless in
DeSmuME through `tools/dsrun.py`'s harness (py-desmume + Pillow), scripted input: SINGLES match, wrestler
STEVE, opponent AUSTIN.

| Shot | What it shows |
| --- | --- |
| `01_match_type.png` | Title into the match-type list (Singles, No DQ, 2 out of 3 falls, Steel cage, Last man standing) |
| `02_choose_wrestler.png` | The 6 x 2 select screen: twelve roster slots, generated faces, Rookie left blank until the art pack fills it |
| `03_choose_opponent.png` | The same grid for the rival |
| `04_in_ring.png` | Ring, crowd, apron, referee and both wrestlers; HEALTH and SPIRIT bars plus the four body-part bars |
| `05_move_hints.png` | Contextual move hints (R+DIR+A clothesline, R+DIR+B dropkick) |

Playing it: copy the `.nds` to `roms/NDS` on the RG DS Plus and open it in DraStic. Tap or D-pad + A to
confirm, B to go back; in the match A strikes, B grapples, Y pins, X taunts.

No ARM toolchain is installed in this workspace, so the engine binary here is the prebuilt one: data-only
changes (roster, looks, faces, match type, rules byte) ship by re-exporting the ROM from the studio's Fight tab.
