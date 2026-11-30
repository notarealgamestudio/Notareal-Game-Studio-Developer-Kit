#!/bin/sh
# Game Boy Advance build: arm-none-eabi-gcc, no SDK (own crt0 + linker script), 240x160 Mode 3.
# Needs arm-none-eabi-gcc on PATH. The studio only patches data into the finished .gba.
set -e
cd "$(dirname "$0")"
CC=${CC:-arm-none-eabi-gcc}
OBJCOPY=${OBJCOPY:-arm-none-eabi-objcopy}
F="-mthumb -mcpu=arm7tdmi -mthumb-interwork -O2 -ffreestanding -fno-builtin -fno-strict-aliasing -std=gnu99 -Wall -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -DHAL_SCR_W=240 -DHAL_SCR_H=160"
$CC -mcpu=arm7tdmi -marm -c crt0.s -o crt0.o
$CC $F -c ../source/mon.c -o mon.o
$CC $F -c ../source/mon_data.c -o mon_data.o
$CC $F -c hal_gba.c -o hal_gba.o
$CC -nostartfiles -nostdlib -T gba.ld crt0.o mon.o mon_data.o hal_gba.o -lgcc -o nr_mon_gba.elf
$OBJCOPY -O binary nr_mon_gba.elf nr_mon_gba.gba
python3 - <<'PY'
d=bytearray(open('nr_mon_gba.gba','rb').read())
if len(d)>0xBD:
    c=0
    for b in d[0xA0:0xBD]: c=(c-b)&0xFF
    d[0xBD]=(c-0x19)&0xFF
    open('nr_mon_gba.gba','wb').write(d)
print('gba', len(d), 'bytes; header', d[4:8].decode('ascii','replace'))
PY
ls -la nr_mon_gba.gba
