cmake_minimum_required(VERSION 3.21)
project(mr_domino_2 LANGUAGES C ASM VERSION 0.1.0)
# Owner-only fan project: needs build_assets_local/ made by tools/export_assets.py from the owner's own disc.
set(A ${PROJECT_SOURCE_DIR}/build_assets_local)
# Small assets live in the EXE.  The stage assets (floor tiles, props, texture pages, palettes) are files on the
# disc instead and are read at stage load, so the EXE stays well inside the console's 2 MB of RAM.
set(EXE_ASSETS chars anim_1 anim_2 anim_3 anim_4 anim_5 anim_6 aidom aidom_tex heights char_tex tiles font splash titlebg titlespr noticespr se_bank)
set(CD_ASSETS floor props s1_0 s1_1 s1_2 s1_y256 pal floor2 props2 s2_0 s2_1 s2_2 s2_3 s2_y256 pal2 floor3 props3 s3_0 s3_1 s3_2 s3_3 s3_y256 pal3
               floor4 props4 s4_0 s4_1 s4_2 s4_3 s4_y256 pal4 floor5 props5 s5_0 s5_1 s5_2 s5_3 s5_y256 pal5
               floor6 props6 s6_0 s6_1 s6_2 s6_3 s6_y256 pal6
               floor7 props7 s7_0 s7_1 s7_2 s7_3 s7_y256 pal7
               floor8 props8 s8_0 s8_1 s8_2 s8_3 s8_y256 pal8)
foreach(f ${EXE_ASSETS} ${CD_ASSETS})
  if(NOT EXISTS ${A}/${f}.bin)
    message(FATAL_ERROR "missing ${A}/${f}.bin - run tools/export_assets.py <disc dir> first")
  endif()
endforeach()
# the owner's music: MOV/MUSIC.VAG is a raw PlayStation SPU ADPCM stream (seven songs, 4-sector chunks) made by
# tools/make_music.py and streamed with CdRead into the SPU, so it needs neither CD Audio nor CD-XA decoding;
# the seven 44.1 kHz WAVs (t2_stage1 .. t8_c4) are the separate CD-DA audio tracks kept after the data track
set(MUSIC_DEPS ${A}/music/MUSIC.VAG)
if(NOT EXISTS ${A}/music/MUSIC.VAG)
  message(FATAL_ERROR "missing ${A}/music/MUSIC.VAG - run tools/make_music.py first (needs ffmpeg and a C compiler)")
endif()
foreach(f t2_stage1 t3_stage2 t4_stage3 t5_stage4 t6_stage5 t7_stage6 t8_c4)
  if(NOT EXISTS ${A}/music/${f}.wav)
    message(FATAL_ERROR "missing ${A}/music/${f}.wav - run tools/make_music.py first (needs ffmpeg)")
  endif()
  list(APPEND MUSIC_DEPS ${A}/music/${f}.wav)
endforeach()
set(NR_PSX ${PROJECT_SOURCE_DIR}/../../psx)
# pre-rendered movies: PSX .STR files made by tools/make_movies.py (MDEC video + CD-XA audio) in build_assets_local/mov
set(MOV_NAMES OPENING ENDING0 ENDING1 ENDING2 ENDING3 ENDING4 ENDING5 STAFF)
set(MOV_DEPS)
foreach(f ${MOV_NAMES})
  if(NOT EXISTS ${A}/mov/${f}.STR)
    message(FATAL_ERROR "missing ${A}/mov/${f}.STR - run tools/make_movies.py first (needs psxavenc and the owner's MP3s)")
  endif()
  list(APPEND MOV_DEPS ${A}/mov/${f}.STR)
endforeach()
psn00bsdk_add_executable(mrdom2 GPREL src/main.c src/movie.c ${NR_PSX}/notareal_psx.c)
target_include_directories(mrdom2 PRIVATE ${NR_PSX})
target_compile_options(mrdom2 PRIVATE -Wno-unused-parameter)
foreach(f ${EXE_ASSETS})
  psn00bsdk_target_incbin(mrdom2 PRIVATE ${f}_bin ${A}/${f}.bin)
endforeach()
# the CD asset files are dependencies too: a regenerated floor / prop / texture file must rebuild the image
set(CD_DEPS)
foreach(f ${CD_ASSETS})
  list(APPEND CD_DEPS ${A}/${f}.bin)
endforeach()
# after mkpsxiso: drop the 2 s silent pregap before every CD-DA song from the cue (tools/fix_cue.py)
psn00bsdk_add_cd_image(iso mr_domino_2 iso.xml DEPENDS mrdom2 system.cnf ${CD_DEPS} ${MUSIC_DEPS} ${MOV_DEPS}
  COMMAND ${CMAKE_COMMAND} -E echo "fixing the cue (no silent pregap before the CD-DA audio tracks)"
  COMMAND python3 ${PROJECT_SOURCE_DIR}/tools/fix_cue.py ${CMAKE_CURRENT_BINARY_DIR}/mr_domino_2.cue)
