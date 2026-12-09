# 7. Building a character (3D rig)

In the **3D sprite builder** tab, the character builder walks through eight steps (checked in the studio): 1 draw the skeleton, 2 limb movement, 3 build the body block by block, 4 face and body wrap, 5 how far each joint can move, 6 paint the body block by block, 7 your own animations, 8 will it fit, and export. Joint limits stop a pose from bending a limb the wrong way. The result is a `.rig` file (`docs/RIG_FORMAT.md`) that the N64 and DS 3D engines can load.

Tests: `ds/tests/test_voxrig.js`, `ds/tests/rig_editor_e2e.py`.
Not finished: the shared character and animation editor used across all engines (WP-5.1) is still open.
