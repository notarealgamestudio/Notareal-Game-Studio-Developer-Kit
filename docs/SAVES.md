# In-game saves: the wrestling game, the skateboarding game and Legend Of Stevie

Owner asked for this after the story slice: how do these three DS games keep a save on the Anbernic RG DS Plus?

## 1. Where each game is today

| Game | Engine | Save today | State |
| --- | --- | --- | --- |
| Somari Maker | `ds/engine/maker2d` | cart chip first (packed record), SD file second | Added this session; built and booted, chip unproven here |
| Legend Of Stevie | `ds/engine/stevie3d` | cart EEPROM: 224-byte shared settings + three 96-byte slots (`STS5`/`SLT5`), RAM mirror when no chip; old `STV4` migrates to slot 1 | Built and slot menu tested in DeSmuME with RAM mirror; chip path written, unproven (emulator returns type -1) |
| Wrestling (ICW) | `ds/icw_source` | cart EEPROM/FLASH first (`[ICWS][length][crc][SaveData]`, 512-byte record, write verified after three VBlanks), old SD `/icw_save.bin` (`ICWJ`) fallback | Fixed 16 December 2026 (WP-7.123); ROM built and booted in DeSmuDE, chip path passed a host fake-EEPROM simulation; chip unproven in DeSmuME (returns type -1) and on the handheld |
| Skateboarding (Glorified Crew) | `ds/engine/skate3d` | cart EEPROM with read-back, then a DLDI file as fallback | The most complete of the three; unchanged |

## 2. What a DS save can be

| Option | What it is | Works on | Limits |
| --- | --- | --- | --- |
| Cart EEPROM / FLASH | The chip inside the DS game card: 4 Kbit (512 B), 64 Kbit (8 KB), 512 Kbit (64 KB) EEPROM, or 2 Mbit FLASH | Every real card, and every emulator that emulates a card (DraStic, melonDS, DeSmuME) | Needs the chip to answer; FLASH must be erased first |
| DLDI + libfat file | Read and write `.sav` on the flashcart's SD card through a driver the loader patches in | Flashcarts (R4 and friends), and emulators that emulate DLDI | DraStic does **not** patch a DLDI driver, so this cannot save on the owner's handheld; it also needs `dldiSetMode(DLDI_MODE_ARM9)` because this kit's ARM7 has no driver |
| NitroFS | Read the ROM's own files | Homebrew | Read only, so not a save |
| No save | Run only | — | Everything is lost at power-off |

The three games all use the same two functions in libnds: `cardEepromGetType()`, `cardReadEeprom()`, `cardWriteEeprom()`
(and `cardEepromSectorErase()` for FLASH). That is the road that works on the owner's device, because DraStic emulates the
cart chip and writes its own save file next to the ROM.

## 3. Why "no chip" appears when a chip is there

1. **The ID command is not answered.** `cardEepromGetType()` sends the EEPROM RDID command and returns -1 when nothing
   answers. libnds's own header says the ID read "doesn't work well, most chips give ff,ff". DeSmuME printed
   `BackupDevice: size = 64 Kbit` and still returned -1 to the ROM.
2. **The write was read too early.** A DS EEPROM takes a few milliseconds to commit a page. A write-then-read probe with
   no wait reads the old bytes and looks like a dead chip. Both the probe and the save now wait three frames
   (`swiWaitForVBlank`) before the read-back.
3. **The write is not verified.** A save that is never read back can be a save that never happened. Every game should
   compare the record it reads with the record it wrote and say so on screen.

Measured in this workspace, after both fixes: Legend Of Stevie still prints `NO SAVE CHIP (TYPE -1) - THIS RUN ONLY` in
DeSmuME, so DeSmuME is not providing a writable chip to this homebrew ROM at all. That is an emulator-side limit here, not
a code path that can be finished in this workspace.

## 4. What each game should do (the plan)

1. **Ask the chip first.** `cardEepromGetType()`; accept 1, 2 or 3 and check `cardEepromGetSize()` against the record.
2. **Probe with a wait** when the answer is -1: write a small pattern at the far end of the chip (never at byte 0), wait
   three frames, read it back. Type 2 first (64 Kbit, the common one), then type 1.
3. **Write the record with a header** `[magic][length][crc][data]` from byte 0, in whole chip units (8, 128 or 256 bytes).
4. **Read it back** and compare. Only then say "SAVED". Say the chip type on screen: `SAVE CHIP TYPE 2 - WRITES AND READS BACK`.
5. **Fall back to a DLDI file** only when no chip answers, and never as the first choice (see the DraStic note above).
6. **Retry the probe** a second into the game: some cards are not ready at frame 0. Legend Of Stevie already retries at
   frames 60, 180 and 400.

## 5. What to test on the handheld

1. Copy the `.nds` to `roms/NDS` and open it in DraStic.
2. In DraStic, set **Save type** for the game to **EEPROM 64K** if the game says "no chip" (some builds only guess).
3. Change something that saves (Legend Of Stevie: move a marker on the level page and close the page; Wrestling: leave the
   create-a-wrestler screen; Skate: finish a goal), then check the bottom screen says the save went in.
4. Close the game, open it again, and look that the change is still there.
5. RetroArch with the melonDS core writes `.srm` next to the ROM; the same test applies.

## 6. Verified / not verified

- Built: all three ROMs. `nr_stevie3d.nds` 136,068 B md5 `6d20b574b0f999a6bceadade47b3a8a5`; `nr_wrestling.nds`
  md5 `3aa85d87e225ece94e67a2849125bead`.
- Seen: the save path refusing with a readable message in DeSmuME (type -1), and the tune page's honest line.
- Not seen in DeSmuME: any record surviving a restart, because no chip answers in this workspace. ICW's shipped save
  is now the chip-first record with SD fallback (WP-7.123); a host test with a fake EEPROM covered types 1/2/3, the
  far-end probe and fallback, but the handheld still has to prove a real chip save across power-off.

## 7. Somari Maker (added 14 December 2026)

The maker used to save only to `<rom>.sav` through FAT, so on a handheld that does not patch a DLDI driver (DraStic) it
had no save at all. It now keeps the save in two places, in this order:

1. **The cart save chip.** The record is `["SMR2"][length][crc][packed image]`, written from byte 0. The type comes from
   `cardEepromGetType()` or, when that answers -1, from a pattern written at the far end of the chip, read back three
   frames later, type 2 (64 Kbit) first.
2. **The SD file**, exactly the old format, so old saves still load and nothing on a flashcart breaks.

The whole save — progress, the eight level slots and their eight sub areas — is **92,532 bytes raw**, far too big for a
chip. It is run-length packed before it goes to the chip: `[count][byte]` for a run of equal bytes, `[0x80|len][bytes]`
for a literal block. A level is mostly air, so the save the maker writes is small: a model run of the same packer over
eight typical levels and eight empty sub areas gave **5,396 bytes, 5.8% of raw**, which fits a 64 Kbit (8 KB) chip. If a
save ever packs bigger than the chip, the chip write is skipped, the SD file is still written, and the game says so.

The medium is on the menu screen in the top-right corner: `CART`, `SD`, `CART+SD`, or `NO SAVE` in red. The load tries the
chip first, then the file.

Measured here: the ROM builds (`nr_maker2d.nds`, 528,772 bytes, md5 `d8b3bd512120b9510f495ba7339e1ecb`), boots to its
title and then to the menu with `NO SAVE` in red, because this emulator gives the ROM no chip and no SD card. Nothing has
been saved or loaded from a chip in this workspace.


## 8. Legend Of Stevie: settings + three slots (15 December 2026)

The save is now a shared **224-byte settings record** (magic `STS5`, version, active slot, spawn, posts/props/chest,
13 player numbers, 36 foe numbers, 8 music values, horse unlock % and speed, fire/tower/shrine positions, checksum) and
**three 96-byte slot records** (magic `SLT5`, checksum, play time, story flags, shrine bits, sword durability, max/current
HP, meals, ghost/token/horse positions, 32-byte explored-sector bitmap, stamina max). That is 224 + 3 x 96 = **512
bytes**, which fits a 4 Kbit (type 1) chip at 0 / 224 / 320 / 416. Type 2/3 chips use 128/256-byte aligned pages with
settings at 0 and slots at 1024 / 1152 / 1280. An old `STV4` record at address 0 is detected when the new settings
checksum is absent, unpacked into slot 1 and rewritten in the new format. If the chip does not answer, the same record
bytes are kept in RAM (`ramSet`, `ramSlot`) for the current run so the slot menu can still save, load and erase; the tune
page and slot menu say `NO CHIP - SLOTS WORK THIS RUN ONLY`.

**Seen in DeSmuME (2026-12-15):** three slots save, reload and erase in RAM; slot summaries show hero, %, shrines, slate
and horse; settings pack/unpack wrote `horsePct=20` at offset 186 and `horseSpd=13.00` at 188 with magic `0x35535453`.
`nr_stevie3d.nds` 252,804 B md5 `68b6e2a3e2146b6ad5c97148fad43ded`. **Not seen:** chip types 1/2/3 surviving a
power-off or reset in this workspace, and the `STV4` migration against real chip bytes.

## 9. Legend Of Stevie: guardian, memories and runes (15 December 2026)

No record grew. The same 224-byte settings record now stores the two guardian tunables at offsets **214**
(`GUARDIAN HP`, x10 fixed point) and **216** (`GUARDIAN DAMAGE`, x10 fixed point; before this those bytes were zero).
An older settings record with a valid checksum loads those as zero and falls back to the defaults 240 HP and 16 damage,
and the next save writes them. Each 96-byte slot record now uses **byte 17** for the 8-bit memory mask, **byte 80**
for the four guardian-restored bits (bit 0 = Forest Guardian) and **byte 81** for the three Greenwild Grove rune bits;
an older `SLT5` slot reads those as zero. The slot summary and progress % include the guardian (10) and each memory (1).

**Seen in DeSmuME (2026-12-15):** `ramSet` bytes 214..217 read `C4 09 AA 00` (2500 = 250.0 HP, 170 = 17.0 damage) after
tuning; slot 1 saved with the Forest Guardian restored, memory mask `0x21`, runes 1/1/1 and max HP 125, then reloaded
with all of them intact. `nr_stevie3d.nds` 265,092 B md5 `b2ca93c69f0cad084b75a22ff0d27599`. **Not seen:** the same
records on a real cartridge chip or across a power-off.

## 10. Legend of Stevie: Sunken Desert, Desert Guardian and shared dungeons (15 December 2026)

No record grew again. The 224-byte settings record now also stores the Desert Guardian tunables at offsets **218**
(`DESERT GUARDIAN HP`, x10 fixed point) and **220** (`DESERT GUARDIAN DAMAGE`, x10 fixed point); the Forest values
stay at **214** and **216**. An older record with a valid checksum reads zero there and falls back to the defaults
320 HP and 20 damage, and the next save writes them. Each 96-byte slot record now also uses **byte 84** for the
three Sunken Desert rune bits; **byte 80** already carries both guardian-restored bits (bit 0 = Forest, bit 1 =
Desert), and byte 81 stays for the Greenwild Grove runes. Older `SLT5` slots read zero for the new fields and still
load. The slot summary and progress % give 5 points per restored guardian (10 for the pair, the same total as the
single guardian before), and each memory still gives 1.

**Seen in DeSmuME (2026-12-15):** with the Forest defaults untouched, the desert tune rows set 330.0 HP and 21.0
damage and `ramSet` bytes 214..221 read `60 09 A0 00 E4 0C D2 00` (2400 = 240.0, 160 = 16.0, 3300 = 330.0,
210 = 21.0); slot 1 saved with the Desert Guardian restored, the Forest Guardian corrupted, desert runes 1/1/1,
grove runes 0/0/0, memory mask `0x01` and max HP 125, then reloaded with all of them intact (summary 11%, 1 memory,
1 guardian). `nr_stevie3d.nds` 268,164 B md5 `35562a2af17a88d8d05a9e00dbdf8d30`. **Not seen:** the same records on
a real cartridge chip or across a power-off.

## 11. ICW, Tony Soprano Pro Skater and Moonlight Holler: three slots (16 December 2026)

The three other DS games now match Legend of Stevie: a three-slot picker on the title screen (load/new, X twice to
erase) and a pause menu with SAVE GAME.

- **ICW (`ds/icw_source`).** Type 2/3 cart chips store raw 512-byte records at 1024 / 1536 / 2048; type 3 erases
  sector 0 and rewrites all three. Type 1 (4 Kbit) packs each 456-byte `SaveData` into 156 bytes at 0 / 168 / 336;
  the old raw record at 0 moves to slot 1 when it fits. FAT files `/icw_save.bin`, `/icw_save_2.bin`,
  `/icw_save_3.bin`; RAM mirror cache of all three records when no chip/FAT answers. Pause: RESUME / SAVE GAME /
  HANDHELD / RETURN TO MENU. Slot rows show wrestler, day, money and story progress.
- **Tony Soprano Pro Skater DS (`ds/engine/skate3d`).** `TSS1` settings block at 0; slots at 64 / 128 / 192 (type 1),
  1024 + 128*i (type 2), 1024 + 256*i with sector-0 rewrite (type 3); RAM mirror. Picker after PRESS START;
  pause: RESUME / SAVE GAME / END RUN / RETURN TO MENU. N64 ROM unchanged.
- **Moonlight Holler DS (`ds/engine/moonlight3d`).** Files `/moonlight.sav` (old save, slot 1),
  `/moonlight_2.sav`, `/moonlight_3.sav`, plus RAM mirror. Title screen is the picker with EXPLORE FULL MAP;
  pause: RESUME / SAVE GAME / RETURN TO MENU.

**Seen in DeSmuME (RAM mirror only):** ICW saved SLOT 1 and returned to the picker with its summary; Tony saved
SLOT 1 and returned to the picker; Moonlight saved SLOT 1, returned to the title and reloaded it. **Not seen:**
chip/FAT persistence across power-off, slots 2/3 each walked, X-twice erase, old-save migration against real chip
or card data, DraStic / RG DS Plus / real hardware. ROMs: ICW 2,273,668 B `eabeb2df`, Tony 592,260 B `166114b2`,
Moonlight 387,460 B `4bb7cb1e`.

## 12. Memphis Sigil vocal takes (`VOC4` cart flash directory, 22 December 2026)

The standalone studio ROM (`ds/engine/sigil/nr_sigil.nds`, standalone build `memphis_sigil.nds`) stores its two
recorded vocal takes in the cartridge backup chip only when it is type 3 (0x04100000 flash) and at least
0x40000 bytes: `cardEepromGetType() == 3` and `cardEepromGetSize() >= 0x40000` are checked at boot.

- Offset 0: 256-byte directory page holding `VOC4` and 16-byte slot records at +16 and +32 (used, rate mode,
  pitch, flags, block count, sample count, CRC).
- Slot 0 data at 0x10000; slot 1 at 0x40000 (requires chip size >= 0x80000).
- Save erases 3 x 64 KB sectors per slot, writes 256-byte chunks with 3-VBlank waits, then reads back to verify.
- RAM mirror `voc_ram[2][189888]` is used on any other chip or when no chip answers; the VOC header then shows
  `RAM 2` instead of `FLASH`.

**Seen in headless DeSmuME (RAM mirror only):** record take 1 -> stop (`TAKE 6.9 S 20K`) -> SAVE (`SAVED TO
RAM`); take 2 record/save separately (`1.5 S 5K`); take 1 LOAD (`TAKE LOADED`); REV/PIT-/trim changed and shown.
**Not seen:** a real type-3 flash erase/write/verify, persistence across power-off, or SD.

## 13. Convenience Store DS: pause SAVE GAME / EXIT TO TITLE (26 December 2026)

The DS game (`ds/engine/storeds`) keeps one 40-byte `SaveRec` (`CSDS` magic) in the cart EEPROM type 1/2/3 (probed, same
code as maker2d/ICW), else `/convenience_store_ds.sav` on SD through DLDI, else a RAM mirror (`DSSV` pack: magic, length,
CRC, data inside the 256-byte chip block; `SV_DATA` 64). The pause menu is **RESUME / SAVE GAME / EXIT TO TITLE**; SAVE
GAME writes at any time and shows `SAVED TO CART CHIP`, `SAVED TO SD CARD` or `SAVED - NO SAVE CHIP` (RAM only). The
record holds chapter beat, day, clock, cash, health, rep, Moonlight Holler day, the three arcade high scores, player
position and, inside a room, the room, door and interior spot. CONTINUE on the title restores all of it. Old 24-byte
records load with the stats kept and the player at the Quick Mart start.

**Seen in headless DeSmuME (RAM mirror only):** probe 51/51 PASS: pause SAVE GAME and EXIT TO TITLE write; CONTINUE
restores room 11 at (ix 70, iz 85) and a street spot (243, 183) from the saved record bytes after a ROM reset. **Not seen:**
chip or SD persistence across a power-off, DraStic, RG DS Plus or real hardware.
