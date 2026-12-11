# Source

ICW source is in this repo: `ds/icw_source` is the whole build tree, and the DS engine is `ds/engine/wrestling`.

Build the ROM with BlocksDS:

```bash
cd ds/icw_source
export WONDERFUL_TOOLCHAIN=/tmp/bd/wonderful
export BLOCKSDS=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/core
export BLOCKSDSEXT=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/external
export PATH=$WONDERFUL_TOOLCHAIN/toolchain/gcc-arm-none-eabi/bin:$PATH
make
```

That writes `ds/icw_source/icw.nds`. It builds the shared ARM7 (`ds/engine/arm7`) first, turns each `data/*.bin`
into a `_bin.h` header, and links the sources in `source/`. The installed toolchain steps are in
`docs/EMULATORS.md` ("Toolchains for rebuilding console ROMs").

`story.c` is the story engine; the chapter scripts it runs are generated into `story_gen.h` by
`tools/gen_story.py` in the release pack, and both files are committed here. The cast faces are `fc_*.bin`;
`tools/gen_faces_photo.py` rebuilds them from the photos in `refs/photos`.

Where the game is: the main menu's fifth bar, JABRONI HAWK, goes straight into the skater (Joe's floor). In story
mode, walk into JOE'S HOUSE in Lakewood and press A at the console on the floor.

Test it headless in DeSmuME with `ds/tools/jabronibot.py <rom> <out-prefix>`.
