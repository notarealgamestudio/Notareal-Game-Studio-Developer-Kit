# Convenience Store 64

**N64.** A night-shift story in an open 3D town.

## Plan

[ds/docs/plans/06_CONVENIENCE_STORE_64.md](../../ds/docs/plans/06_CONVENIENCE_STORE_64.md)

## People

Every unnamed pedestrian has one of six personalities: nerve-racked, hothead, strange, smartass, kind or loudmouth. Their
personality picks their talk lines, and decides whether they cower or fight back when you hit them. Test:
`python3 tests/store64_npc_host.py`.

## Crashes

Cars now crash: they knock people down and throw them, they bounce off other cars instead of driving through them, and
every hit throws sparks, glass, smoke, dust and bodywork pieces. The player on foot is hurt, thrown and knocked down by a
moving car. Test: `python3 tests/store64_crash_host.py`; the effect sprites are in `engine/store64/source/st_fx.h`.
