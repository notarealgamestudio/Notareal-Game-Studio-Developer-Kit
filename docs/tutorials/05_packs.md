# 5. Asset packs: export and import

1. Open **Story**, find **Packs**.
2. Name the pack, put your name as author, pick a licence id (for example CC-BY-4.0), tick whether commercial use is allowed, tick the parts to include (sprites, tileset, assets, songs, recipes).
3. **Export pack** saves a `.nrpack` file.
4. In another project, use **Import** on the same panel and pick the file.

Nothing is overwritten: a name that already exists becomes `name_2`. A pack with no licence is refused. Every import is recorded in the project so the credits list stays correct (`NRPackFile.notices`). Test: `ds/tests/test_packfile.js`.
