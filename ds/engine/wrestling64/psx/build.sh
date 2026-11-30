#!/bin/sh
# Rebuild the PlayStation wrestling PS-EXE with PSn00bSDK.
#   PSN00BSDK=/opt/PSn00bSDK-0.24-Linux ./build.sh
# wr64_data.c is the 64 KiB default WR64 block; the studio patches the roster
# and settings into the finished EXE at export time.
set -eu
: "${PSN00BSDK:?Set PSN00BSDK to a PSn00bSDK install directory}"
CC="$PSN00BSDK/bin/mipsel-none-elf-gcc"
ELF2X="$PSN00BSDK/bin/elf2x"
[ -x "$CC" ] || { echo "No mipsel-none-elf-gcc in $PSN00BSDK/bin" >&2; exit 1; }
[ -x "$ELF2X" ] || { echo "No elf2x in $PSN00BSDK/bin" >&2; exit 1; }
"$CC" -O2 -msoft-float -march=r3000 -mtune=r3000 -mabi=32 -mno-mt -mno-llsc \
  -ffreestanding -fno-builtin -nostdlib -G8 -fno-pic -mno-abicalls -mgpopt -mno-extern-sdata \
  -I. -I"$PSN00BSDK/include/libpsn00b" \
  -T "$PSN00BSDK/lib/libpsn00b/ldscripts/exe.ld" \
  -o wr64.elf psx_main.c match.c psx_math.c wr64_data.c \
  -L"$PSN00BSDK/lib/libpsn00b/release" \
  -Wl,--start-group -lpsxapi_exe_gprel -lpsxgpu_exe_gprel -lpsxetc_exe_gprel \
  -lpsxspu_exe_gprel -lc_exe_gprel -lgcc -Wl,--end-group -Wl,-gc-sections -static
"$ELF2X" wr64.elf notareal_wrestling_psx.exe
ls -l notareal_wrestling_psx.exe
