# 7. Building a character (3D rig)

In the **Sprite3D** tab, the character builder walks through eight steps: skeleton, joint limits, painting the body one block at a time, then animation clips. Joint limits stop a pose from bending a limb the wrong way. The result is a `.rig` file (`docs/RIG_FORMAT.md`) that the N64 and DS 3D engines can load.

Tests: `ds/tests/test_voxrig.js`, `ds/tests/rig_editor_e2e.py`.
Not finished: the shared character and animation editor used across all engines (WP-5.1) is still open.
