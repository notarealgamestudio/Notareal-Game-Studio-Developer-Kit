.include "hdr.asm"
.section ".d1_set0_tiles" superfree
set0_tiles: .incbin "build/set0_tiles.bin"
set0_tiles_end:
.ends
.section ".d2_set0_pal" superfree
set0_pal: .incbin "build/set0_pal.bin"
set0_pal_end:
.ends
.section ".d3_set0_mt" superfree
set0_mt: .incbin "build/set0_mt.bin"
set0_mt_end:
.ends
.section ".d4_set0_prop" superfree
set0_prop: .incbin "build/set0_prop.bin"
set0_prop_end:
.ends
.section ".d5_set1_tiles" superfree
set1_tiles: .incbin "build/set1_tiles.bin"
set1_tiles_end:
.ends
.section ".d6_set1_pal" superfree
set1_pal: .incbin "build/set1_pal.bin"
set1_pal_end:
.ends
.section ".d7_set1_mt" superfree
set1_mt: .incbin "build/set1_mt.bin"
set1_mt_end:
.ends
.section ".d8_set1_prop" superfree
set1_prop: .incbin "build/set1_prop.bin"
set1_prop_end:
.ends
.section ".d9_set2_tiles" superfree
set2_tiles: .incbin "build/set2_tiles.bin"
set2_tiles_end:
.ends
.section ".d10_set2_pal" superfree
set2_pal: .incbin "build/set2_pal.bin"
set2_pal_end:
.ends
.section ".d11_set2_mt" superfree
set2_mt: .incbin "build/set2_mt.bin"
set2_mt_end:
.ends
.section ".d12_set2_prop" superfree
set2_prop: .incbin "build/set2_prop.bin"
set2_prop_end:
.ends
.section ".d13_set3_tiles" superfree
set3_tiles: .incbin "build/set3_tiles.bin"
set3_tiles_end:
.ends
.section ".d14_set3_pal" superfree
set3_pal: .incbin "build/set3_pal.bin"
set3_pal_end:
.ends
.section ".d15_set3_mt" superfree
set3_mt: .incbin "build/set3_mt.bin"
set3_mt_end:
.ends
.section ".d16_set3_prop" superfree
set3_prop: .incbin "build/set3_prop.bin"
set3_prop_end:
.ends
.section ".d17_set4_tiles" superfree
set4_tiles: .incbin "build/set4_tiles.bin"
set4_tiles_end:
.ends
.section ".d18_set4_pal" superfree
set4_pal: .incbin "build/set4_pal.bin"
set4_pal_end:
.ends
.section ".d19_set4_mt" superfree
set4_mt: .incbin "build/set4_mt.bin"
set4_mt_end:
.ends
.section ".d20_set4_prop" superfree
set4_prop: .incbin "build/set4_prop.bin"
set4_prop_end:
.ends
.section ".t21_set_tiles" superfree
set_tiles:
.dw set0_tiles & $FFFF, :set0_tiles, set1_tiles & $FFFF, :set1_tiles, set2_tiles & $FFFF, :set2_tiles, set3_tiles & $FFFF, :set3_tiles
.dw set4_tiles & $FFFF, :set4_tiles
.ends
.section ".t22_set_tiles_len" superfree
set_tiles_len:
.dw 18688, 15488, 9120, 1440, 15040
.ends
.section ".t23_set_pal" superfree
set_pal:
.dw set0_pal & $FFFF, :set0_pal, set1_pal & $FFFF, :set1_pal, set2_pal & $FFFF, :set2_pal, set3_pal & $FFFF, :set3_pal
.dw set4_pal & $FFFF, :set4_pal
.ends
.section ".t24_set_mt" superfree
set_mt:
.dw set0_mt & $FFFF, :set0_mt, set1_mt & $FFFF, :set1_mt, set2_mt & $FFFF, :set2_mt, set3_mt & $FFFF, :set3_mt
.dw set4_mt & $FFFF, :set4_mt
.ends
.section ".t25_set_prop" superfree
set_prop:
.dw set0_prop & $FFFF, :set0_prop, set1_prop & $FFFF, :set1_prop, set2_prop & $FFFF, :set2_prop, set3_prop & $FFFF, :set3_prop
.dw set4_prop & $FFFF, :set4_prop
.ends
.section ".t26_crop_mt" superfree
crop_mt:
.db 253, 153, 154, 155, 156, 253, 157, 158, 159, 160, 253, 161, 162, 163, 164, 253
.db 165, 166, 167, 168, 253, 169, 170, 171, 172, 253, 173, 174, 175, 176, 253, 177
.db 178, 179, 180, 253, 181, 182, 183, 184, 253, 185, 186, 187, 188, 253, 189, 190
.db 191, 192, 253, 193, 194, 195, 196, 253, 197, 198, 199, 200, 253, 201, 202, 203
.db 204, 253, 205, 206, 207, 208, 253, 209, 210, 211, 212, 253, 213, 214, 215, 216
.db 253, 217, 218, 219, 220, 253, 221, 222, 223, 224, 253, 225, 226, 227, 228, 253
.db 229, 230, 231, 232, 253, 233, 234, 235, 236, 253, 241, 242, 243, 244, 253, 245
.db 246, 247, 248, 253, 249, 250, 251, 252, 253, 237, 238, 239, 240
.ends
.section ".d27_area0" superfree
area0: .incbin "build/area0.bin"
area0_end:
.ends
.section ".d28_area1" superfree
area1: .incbin "build/area1.bin"
area1_end:
.ends
.section ".d29_area2" superfree
area2: .incbin "build/area2.bin"
area2_end:
.ends
.section ".d30_area3" superfree
area3: .incbin "build/area3.bin"
area3_end:
.ends
.section ".d31_area4" superfree
area4: .incbin "build/area4.bin"
area4_end:
.ends
.section ".d32_area5" superfree
area5: .incbin "build/area5.bin"
area5_end:
.ends
.section ".d33_area6" superfree
area6: .incbin "build/area6.bin"
area6_end:
.ends
.section ".d34_area7" superfree
area7: .incbin "build/area7.bin"
area7_end:
.ends
.section ".d35_area8" superfree
area8: .incbin "build/area8.bin"
area8_end:
.ends
.section ".d36_area9" superfree
area9: .incbin "build/area9.bin"
area9_end:
.ends
.section ".d37_area10" superfree
area10: .incbin "build/area10.bin"
area10_end:
.ends
.section ".d38_area11" superfree
area11: .incbin "build/area11.bin"
area11_end:
.ends
.section ".d39_area12" superfree
area12: .incbin "build/area12.bin"
area12_end:
.ends
.section ".d40_area13" superfree
area13: .incbin "build/area13.bin"
area13_end:
.ends
.section ".d41_area14" superfree
area14: .incbin "build/area14.bin"
area14_end:
.ends
.section ".d42_area15" superfree
area15: .incbin "build/area15.bin"
area15_end:
.ends
.section ".d43_area16" superfree
area16: .incbin "build/area16.bin"
area16_end:
.ends
.section ".d44_area17" superfree
area17: .incbin "build/area17.bin"
area17_end:
.ends
.section ".d45_area18" superfree
area18: .incbin "build/area18.bin"
area18_end:
.ends
.section ".d46_area19" superfree
area19: .incbin "build/area19.bin"
area19_end:
.ends
.section ".d47_area20" superfree
area20: .incbin "build/area20.bin"
area20_end:
.ends
.section ".d48_area21" superfree
area21: .incbin "build/area21.bin"
area21_end:
.ends
.section ".d49_area22" superfree
area22: .incbin "build/area22.bin"
area22_end:
.ends
.section ".d50_area23" superfree
area23: .incbin "build/area23.bin"
area23_end:
.ends
.section ".d51_area24" superfree
area24: .incbin "build/area24.bin"
area24_end:
.ends
.section ".d52_area25" superfree
area25: .incbin "build/area25.bin"
area25_end:
.ends
.section ".d53_area26" superfree
area26: .incbin "build/area26.bin"
area26_end:
.ends
.section ".d54_area27" superfree
area27: .incbin "build/area27.bin"
area27_end:
.ends
.section ".d55_area28" superfree
area28: .incbin "build/area28.bin"
area28_end:
.ends
.section ".t56_area_tab" superfree
area_tab:
.dw area0 & $FFFF, :area0, area1 & $FFFF, :area1, area2 & $FFFF, :area2, area3 & $FFFF, :area3
.dw area4 & $FFFF, :area4, area5 & $FFFF, :area5, area6 & $FFFF, :area6, area7 & $FFFF, :area7
.dw area8 & $FFFF, :area8, area9 & $FFFF, :area9, area10 & $FFFF, :area10, area11 & $FFFF, :area11
.dw area12 & $FFFF, :area12, area13 & $FFFF, :area13, area14 & $FFFF, :area14, area15 & $FFFF, :area15
.dw area16 & $FFFF, :area16, area17 & $FFFF, :area17, area18 & $FFFF, :area18, area19 & $FFFF, :area19
.dw area20 & $FFFF, :area20, area21 & $FFFF, :area21, area22 & $FFFF, :area22, area23 & $FFFF, :area23
.dw area24 & $FFFF, :area24, area25 & $FFFF, :area25, area26 & $FFFF, :area26, area27 & $FFFF, :area27
.dw area28 & $FFFF, :area28
.ends
.section ".t57_item_name" superfree
item_name:
.dw 0, 1, 2, 3, 4, 5, 6, 7
.dw 8, 9, 10, 11, 12, 13, 14, 15
.dw 16, 17, 18, 19, 20, 21, 22, 23
.dw 24, 25, 26, 27, 28, 29, 30, 31
.dw 32, 33, 34, 35, 36, 37, 38, 39
.dw 40, 41, 42, 43, 44, 45, 46, 47
.dw 48, 49, 50, 51, 52, 53, 54, 55
.dw 56, 57, 58, 59, 60, 61, 62, 63
.dw 64, 65, 66, 67, 68, 69, 70, 71
.dw 72, 73, 74, 75, 76, 77, 78, 79
.dw 80, 81, 82, 83, 84, 85, 86, 87
.dw 88, 89, 90, 91, 92, 93, 94, 95
.dw 96, 97, 98, 99, 100, 101, 102, 103
.dw 104, 105, 106, 107, 108, 109, 110, 111
.dw 112, 113, 114, 115, 116, 117, 118, 119
.dw 120, 121, 122, 123, 124, 125, 126, 127
.dw 128, 129, 130, 131, 132, 133, 134, 135
.dw 136, 137, 138, 139, 140, 141, 142, 143
.dw 144, 145, 146, 147, 148, 149, 150, 151
.dw 152, 153, 154, 155, 156, 157, 158, 159
.dw 160, 161, 162, 163, 164, 165, 166, 167
.dw 168, 169, 170, 171, 172, 173, 174, 175
.dw 176, 177, 178, 179, 180, 181, 182, 183
.dw 184, 185, 186, 187, 188, 189, 190, 191
.dw 192, 193, 194, 195, 196, 197, 198, 199
.dw 200, 201, 202, 203, 204, 205, 206, 207
.dw 208, 209, 210, 211, 212, 213, 214, 215
.dw 216, 217, 218
.ends
.section ".t58_item_kind" superfree
item_kind:
.db 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1
.db 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
.db 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2
.db 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4
.db 4, 4, 4, 4, 2, 2, 2, 2, 2, 2, 9, 9, 9, 9, 9, 9
.db 3, 10, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3
.db 3, 3, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5
.db 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6
.db 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 8, 8
.db 8, 10, 9, 10, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9
.db 9, 9, 9, 9, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 9
.db 9, 9, 9, 9, 9, 10, 10, 10, 3, 9, 10
.ends
.section ".t59_item_sell" superfree
item_sell:
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 10, 25, 40, 35, 20, 50, 30, 10
.dw 25, 75, 40, 40, 20, 20, 5, 100
.dw 50, 30, 10, 120, 30, 50, 200, 10
.dw 0, 35, 80, 175, 110, 60, 120, 40
.dw 30, 60, 50, 50, 250, 40, 90, 25
.dw 80, 320, 160, 60, 75, 80, 220, 750
.dw 100, 900, 2, 2, 1, 2, 20, 15
.dw 5, 10, 25, 60, 120, 250, 25, 100
.dw 250, 400, 5, 15, 50, 200, 80, 250
.dw 180, 750, 60, 150, 60, 30, 40, 25
.dw 150, 80, 50, 40, 90, 20, 160, 80
.dw 80, 100, 70, 150, 80, 140, 100, 150
.dw 130, 45, 250, 250, 250, 266, 266, 200
.dw 5, 50, 50, 50, 30, 80, 160, 300
.dw 75, 100, 40, 80, 60, 25, 120, 200
.dw 300, 150, 30, 40, 100, 200, 65, 30
.dw 55, 100, 105, 85, 75, 1500, 40, 30
.dw 50, 100, 100, 200, 80, 80, 75, 10
.dw 30, 8, 20, 15, 25, 6, 20, 110
.dw 35, 125, 80, 385, 175, 90, 600, 420
.dw 260, 50, 95, 125, 625, 80, 15, 30
.dw 10, 500, 0, 5000, 0, 0, 0, 250
.dw 100, 50, 60, 10, 100, 200, 150, 50
.dw 120, 150, 300, 200, 160, 210, 280, 260
.dw 240, 70, 90, 700, 150, 120, 80, 37
.dw 112, 75, 150, 30, 600, 500, 666, 833
.dw 0, 0, 0
.ends
.section ".t60_item_buy" superfree
item_buy:
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 20, 50, 80, 70, 40, 100, 60, 20
.dw 50, 150, 80, 80, 40, 40, 10, 200
.dw 100, 60, 20, 240, 60, 100, 400, 20
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 1500, 1500, 1500, 1600, 1600, 1200
.dw 0, 200, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 40
.dw 120, 30, 60, 50, 80, 25, 60, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 30, 60
.dw 20, 3000, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 0, 0
.dw 0, 0, 0, 0, 0, 0, 90, 150
.dw 450, 300, 600, 120, 2500, 1500, 2000, 2500
.dw 0, 0, 0
.ends
.section ".t61_item_energy" superfree
item_energy:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 5, 10, 21, 13, 7, 15, 5, 5, 7, 6, 6, 31, 5, 11, 5
.db 10, 40, 20, 7, 9, 10, 27, 93, 12, 112, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 10, 5, 6, 5, 25, 13, 8, 6, 15, 5, 26, 13
.db 13, 16, 11, 25, 13, 23, 16, 25, 21, 7, 0, 0, 0, 0, 0, 0
.db 0, 0, 8, 8, 5, 13, 26, 50, 12, 16, 0, 0, 0, 0, 0, 0
.db 0, 0, 10, 10, 20, 40, 13, 10, 11, 20, 21, 17, 15, 255, 10, 10
.db 10, 20, 20, 40, 16, 16, 15, 20, 60, 15, 35, 30, 50, 12, 30, 45
.db 40, 60, 70, 110, 90, 60, 200, 120, 90, 25, 25, 25, 25, 25, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 95, 110, 125, 145, 135, 35, 55, 160, 85, 50, 40, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t62_item_hp" superfree
item_hp:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15, 0, 20, 0, 0, 20
.db 15, 30, 25, 50, 40, 30, 80, 40, 30, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 35, 30, 45, 55, 60, 10, 15, 30, 80, 20, 10, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t63_item_buff" superfree
item_buff:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 7, 1, 0, 0, 0, 0
.db 0, 3, 0, 2, 4, 0, 2, 5, 6, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 3, 2, 0, 4, 7, 2, 6, 1, 0, 2, 1, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t64_item_bmin" superfree
item_bmin:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 60, 0, 30, 45, 0, 0, 0, 0
.db 0, 60, 0, 90, 60, 0, 120, 90, 60, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 90, 60, 0, 90, 90, 60, 60, 60, 0, 60, 30, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".d65_icons_a" superfree
icons_a: .incbin "build/icons_a.bin"
icons_a_end:
.ends
.section ".d66_icons_b" superfree
icons_b: .incbin "build/icons_b.bin"
icons_b_end:
.ends
.section ".d67_icon_pal" superfree
icon_pal: .incbin "build/icon_pal.bin"
icon_pal_end:
.ends
.section ".d68_ovl_gfx" superfree
ovl_gfx: .incbin "build/ovl_gfx.bin"
ovl_gfx_end:
.ends
.section ".t69_ovl_ptr" superfree
ovl_ptr:
.dw ovl_gfx & $FFFF, :ovl_gfx
.ends
.section ".t70_icons_ptr" superfree
icons_ptr:
.dw icons_a & $FFFF, :icons_a, icons_b & $FFFF, :icons_b, icon_pal & $FFFF, :icon_pal
.ends
.section ".t71_crop_seasons" superfree
crop_seasons:
.db 1, 1, 1, 1, 1, 1, 1, 1, 2, 6, 2, 2, 2, 2, 6, 6
.db 4, 4, 4, 4, 4, 1, 2, 4, 15
.ends
.section ".t72_crop_days" superfree
crop_days:
.db 4, 6, 12, 6, 4, 8, 10, 6, 11, 14, 13, 12, 5, 6, 4, 8
.db 13, 10, 5, 7, 10, 13, 13, 6, 16
.ends
.section ".t73_crop_regrow" superfree
crop_regrow:
.db 0, 0, 0, 0, 0, 4, 3, 0, 4, 4, 4, 0, 3, 0, 0, 0
.db 0, 0, 5, 5, 3, 0, 0, 0, 0
.ends
.section ".t74_crop_item" superfree
crop_item:
.db 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48
.db 49, 50, 51, 52, 53, 54, 55, 56, 57
.ends
.section ".t75_crop_seed" superfree
crop_seed:
.db 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
.db 24, 25, 26, 27, 28, 29, 30, 31, 32
.ends
.section ".t76_forage_spring" superfree
forage_spring:
.db 84, 85, 86, 87, 88, 0
.ends
.section ".t77_forage_summer" superfree
forage_summer:
.db 87, 89, 90, 91, 0
.ends
.section ".t78_forage_fall" superfree
forage_fall:
.db 92, 93, 94, 95, 0
.ends
.section ".t79_forage_winter" superfree
forage_winter:
.db 96, 97, 98, 99, 0
.ends
.section ".t80_fish_item" superfree
fish_item:
.db 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145
.db 146, 147, 148, 149, 150
.ends
.section ".t81_fish_season" superfree
fish_season:
.db 3, 7, 7, 5, 2, 7, 8, 10, 12, 5, 15, 15, 13, 5, 6, 10
.db 3, 2, 8, 11, 15
.ends
.section ".t82_fish_where" superfree
fish_where:
.db 5, 7, 1, 2, 2, 5, 3, 1, 3, 1, 8, 1, 16, 16, 16, 16
.db 16, 16, 16, 16, 32
.ends
.section ".t83_fish_time" superfree
fish_time:
.db 1, 1, 3, 3, 1, 3, 1, 3, 2, 2, 3, 2, 1, 3, 3, 1
.db 1, 1, 2, 3, 1
.ends
.section ".t84_fish_diff" superfree
fish_diff:
.db 2, 2, 5, 7, 4, 3, 3, 6, 6, 6, 4, 9, 3, 3, 4, 7
.db 5, 8, 6, 5, 6
.ends
.section ".t85_shop0" superfree
shop0:
.db 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
.db 24, 25, 26, 27, 28, 174, 175, 176, 187, 177, 113, 106, 107, 108, 109, 110
.db 111, 207, 0
.ends
.section ".t86_shop1" superfree
shop1:
.db 151, 152, 153, 154, 155, 156, 157, 158, 206, 0
.ends
.section ".t87_shop2" superfree
shop2:
.db 155, 156, 159, 162, 164, 165, 0
.ends
.section ".t88_shop3" superfree
shop3:
.db 152, 155, 0
.ends
.section ".t89_shop4" superfree
shop4:
.db 67, 68, 63, 208, 0
.ends
.section ".t90_shop5" superfree
shop5:
.db 6, 0
.ends
.section ".t91_shop6" superfree
shop6:
.db 29, 30, 31, 120, 121, 152, 210, 0
.ends
.section ".t92_shop7" superfree
shop7:
.db 211, 212, 213, 214, 215, 155, 152, 206, 151, 153, 157, 191, 174, 176, 187, 113
.db 209, 154, 158, 156, 0
.ends
.section ".t93_shop_tab" superfree
shop_tab:
.dw shop0 & $FFFF, :shop0, shop1 & $FFFF, :shop1, shop2 & $FFFF, :shop2, shop3 & $FFFF, :shop3
.dw shop4 & $FFFF, :shop4, shop5 & $FFFF, :shop5, shop6 & $FFFF, :shop6, shop7 & $FFFF, :shop7
.ends
.section ".t94_craft_rec" superfree
craft_rec:
.db 184, 67, 1, 68, 1, 0, 0, 183, 68, 1, 69, 1, 70, 1, 188, 58
.db 50, 59, 40, 63, 8, 189, 58, 30, 67, 1, 68, 1, 190, 64, 20, 59
.db 25, 0, 0
.ends
.section ".t95_cook_rec" superfree
cook_rec:
.db 160, 169, 1, 0, 0, 0, 0, 161, 169, 2, 0, 0, 0, 0, 162, 191
.db 1, 169, 1, 0, 0, 159, 84, 1, 86, 1, 0, 0, 165, 42, 1, 191
.db 1, 0, 0, 164, 255, 1, 41, 1, 0, 0, 155, 105, 2, 0, 0, 0
.db 0, 167, 104, 2, 191, 1, 169, 1, 168, 103, 1, 191, 1, 0, 0, 163
.db 49, 1, 191, 1, 169, 1, 166, 57, 1, 191, 1, 169, 1, 196, 169, 1
.db 34, 1, 0, 0, 197, 93, 1, 191, 1, 169, 1, 198, 103, 1, 171, 1
.db 169, 1, 199, 133, 1, 171, 1, 34, 1, 200, 255, 1, 34, 1, 88, 1
.db 201, 90, 1, 84, 1, 0, 0, 202, 92, 1, 93, 1, 0, 0, 203, 57
.db 1, 171, 1, 0, 0, 204, 88, 1, 169, 1, 84, 1, 206, 205, 1, 171
.db 1, 0, 0, 205, 171, 1, 61, 3, 0, 0
.ends
.section ".t96_bundle_items" superfree
bundle_items:
.db 33, 34, 35, 36, 184, 3, 41, 42, 43, 44, 183, 1, 49, 50, 51, 52
.db 189, 1, 84, 89, 94, 96, 188, 2, 130, 131, 132, 133, 152, 10, 169, 170
.db 173, 176, 175, 10, 67, 68, 69, 70, 190, 1, 193, 192, 194, 195, 32, 3
.db 103, 104, 105, 92, 178, 1, 114, 117, 142, 119, 183, 2
.ends
.section ".t97_fruit_season" superfree
fruit_season:
.db 0, 1, 2, 1, 2, 2
.ends
.section ".t98_npc_marry" superfree
npc_marry:
.db 0, 0, 1, 1, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1
.db 0, 0, 0, 1
.ends
.section ".t99_npc_six" superfree
npc_six:
.dw 0, 0, 219, 220, 221, 222, 223, 0
.dw 224, 0, 225, 0, 226, 227, 0, 228
.dw 0, 0, 0, 229
.ends
.section ".t100_npc_ten" superfree
npc_ten:
.dw 0, 0, 230, 231, 232, 233, 234, 0
.dw 235, 0, 236, 0, 237, 238, 0, 239
.dw 0, 0, 0, 240
.ends
.section ".t101_npc_pairs" superfree
npc_pairs:
.db 12, 13, 6, 3, 10, 15, 4, 2
.ends
.section ".t102_quest_items" superfree
quest_items:
.db 33, 34, 36, 84, 85, 130, 58, 59, 64, 63, 169, 60, 41, 43, 45, 42
.db 89, 142, 58, 59, 64, 63, 169, 60, 49, 50, 52, 102, 94, 138, 58, 59
.db 64, 63, 169, 60, 96, 97, 136, 65, 70, 148, 58, 59, 64, 63, 169, 60
.ends
.section ".d103_m7w_map" superfree
m7w_map: .incbin "build/m7w_map.bin"
m7w_map_end:
.ends
.section ".d104_m7w_chr" superfree
m7w_chr: .incbin "build/m7w_chr.bin"
m7w_chr_end:
.ends
.section ".d105_m7w_pal" superfree
m7w_pal: .incbin "build/m7w_pal.bin"
m7w_pal_end:
.ends
.section ".d106_m7l_map" superfree
m7l_map: .incbin "build/m7l_map.bin"
m7l_map_end:
.ends
.section ".d107_m7l_chr" superfree
m7l_chr: .incbin "build/m7l_chr.bin"
m7l_chr_end:
.ends
.section ".d108_m7l_pal" superfree
m7l_pal: .incbin "build/m7l_pal.bin"
m7l_pal_end:
.ends
.section ".d109_logo_chr0" superfree
logo_chr0: .incbin "build/logo_chr0.bin"
logo_chr0_end:
.ends
.section ".d110_logo_chr1" superfree
logo_chr1: .incbin "build/logo_chr1.bin"
logo_chr1_end:
.ends
.section ".d111_logo_map" superfree
logo_map: .incbin "build/logo_map.bin"
logo_map_end:
.ends
.section ".d112_logo_pal" superfree
logo_pal: .incbin "build/logo_pal.bin"
logo_pal_end:
.ends
.section ".d113_m7_hdma_ad" superfree
m7_hdma_ad: .incbin "build/m7_hdma_ad.bin"
m7_hdma_ad_end:
.ends
.section ".d114_m7_hdma_tm" superfree
m7_hdma_tm: .incbin "build/m7_hdma_tm.bin"
m7_hdma_tm_end:
.ends
.section ".d115_studio_chr0" superfree
studio_chr0: .incbin "build/studio_chr0.bin"
studio_chr0_end:
.ends
.section ".d116_studio_chr1" superfree
studio_chr1: .incbin "build/studio_chr1.bin"
studio_chr1_end:
.ends
.section ".d117_studio_map" superfree
studio_map: .incbin "build/studio_map.bin"
studio_map_end:
.ends
.section ".d118_studio_pal" superfree
studio_pal: .incbin "build/studio_pal.bin"
studio_pal_end:
.ends
.section ".t119_intro_tab" superfree
intro_tab:
.dw m7w_map & $FFFF, :m7w_map, m7w_chr & $FFFF, :m7w_chr, m7w_pal & $FFFF, :m7w_pal, m7l_map & $FFFF, :m7l_map
.dw m7l_chr & $FFFF, :m7l_chr, m7l_pal & $FFFF, :m7l_pal, logo_chr0 & $FFFF, :logo_chr0, logo_chr1 & $FFFF, :logo_chr1
.dw logo_map & $FFFF, :logo_map, logo_pal & $FFFF, :logo_pal, m7_hdma_ad & $FFFF, :m7_hdma_ad, m7_hdma_tm & $FFFF, :m7_hdma_tm
.dw studio_chr0 & $FFFF, :studio_chr0, studio_chr1 & $FFFF, :studio_chr1, studio_map & $FFFF, :studio_map, studio_pal & $FFFF, :studio_pal
.ends
.section ".t120_museum_items" superfree
museum_items:
.db 122, 123, 124, 125, 126, 127, 128, 129, 70, 77, 78, 71, 80, 79, 72, 73
.db 81
.ends
.section ".t121_artifact_items" superfree
artifact_items:
.db 122, 123, 124, 125, 126, 127, 128, 129
.ends
.section ".t122_geode_out" superfree
geode_out:
.db 70, 70, 70, 70, 70, 70, 70, 77, 77, 77, 77, 78, 78, 78, 78, 78
.db 71, 71, 71, 71, 80, 80, 80, 79, 79, 79, 72, 72, 73, 73, 81, 59
.ends
.section ".t123_forage_beach" superfree
forage_beach:
.db 114, 115, 116, 117, 118, 119, 0
.ends
.section ".t124_forage_desert" superfree
forage_desert:
.db 120, 121, 0
.ends
.section ".t125_statue_items" superfree
statue_items:
.db 73, 72, 119, 172, 71, 179, 141, 57
.ends
.section ".t126_cart_dest" superfree
cart_dest:
.db 18, 8, 15, 5, 22, 20, 19, 16, 16, 20, 8, 5
.ends
.section ".t127_bus_dest" superfree
bus_dest:
.db 18, 18, 8, 21, 8, 8
.ends
.section ".t128_crop_fruit" superfree
crop_fruit:
.db 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0
.db 0, 0, 0, 1, 1, 0, 0, 0, 0
.ends
.section ".t129_item_fruit" superfree
item_fruit:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0
.db 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1
.db 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".d130_chr0" superfree
chr0: .incbin "build/chr0.bin"
chr0_end:
.ends
.section ".d131_chr0_pal" superfree
chr0_pal: .incbin "build/chr0_pal.bin"
chr0_pal_end:
.ends
.section ".d132_chr1" superfree
chr1: .incbin "build/chr1.bin"
chr1_end:
.ends
.section ".d133_chr1_pal" superfree
chr1_pal: .incbin "build/chr1_pal.bin"
chr1_pal_end:
.ends
.section ".d134_chr2" superfree
chr2: .incbin "build/chr2.bin"
chr2_end:
.ends
.section ".d135_chr2_pal" superfree
chr2_pal: .incbin "build/chr2_pal.bin"
chr2_pal_end:
.ends
.section ".d136_chr3" superfree
chr3: .incbin "build/chr3.bin"
chr3_end:
.ends
.section ".d137_chr3_pal" superfree
chr3_pal: .incbin "build/chr3_pal.bin"
chr3_pal_end:
.ends
.section ".d138_chr4" superfree
chr4: .incbin "build/chr4.bin"
chr4_end:
.ends
.section ".d139_chr4_pal" superfree
chr4_pal: .incbin "build/chr4_pal.bin"
chr4_pal_end:
.ends
.section ".d140_chr5" superfree
chr5: .incbin "build/chr5.bin"
chr5_end:
.ends
.section ".d141_chr5_pal" superfree
chr5_pal: .incbin "build/chr5_pal.bin"
chr5_pal_end:
.ends
.section ".d142_chr6" superfree
chr6: .incbin "build/chr6.bin"
chr6_end:
.ends
.section ".d143_chr6_pal" superfree
chr6_pal: .incbin "build/chr6_pal.bin"
chr6_pal_end:
.ends
.section ".d144_chr7" superfree
chr7: .incbin "build/chr7.bin"
chr7_end:
.ends
.section ".d145_chr7_pal" superfree
chr7_pal: .incbin "build/chr7_pal.bin"
chr7_pal_end:
.ends
.section ".d146_chr8" superfree
chr8: .incbin "build/chr8.bin"
chr8_end:
.ends
.section ".d147_chr8_pal" superfree
chr8_pal: .incbin "build/chr8_pal.bin"
chr8_pal_end:
.ends
.section ".d148_chr9" superfree
chr9: .incbin "build/chr9.bin"
chr9_end:
.ends
.section ".d149_chr9_pal" superfree
chr9_pal: .incbin "build/chr9_pal.bin"
chr9_pal_end:
.ends
.section ".d150_chr10" superfree
chr10: .incbin "build/chr10.bin"
chr10_end:
.ends
.section ".d151_chr10_pal" superfree
chr10_pal: .incbin "build/chr10_pal.bin"
chr10_pal_end:
.ends
.section ".d152_chr11" superfree
chr11: .incbin "build/chr11.bin"
chr11_end:
.ends
.section ".d153_chr11_pal" superfree
chr11_pal: .incbin "build/chr11_pal.bin"
chr11_pal_end:
.ends
.section ".d154_chr12" superfree
chr12: .incbin "build/chr12.bin"
chr12_end:
.ends
.section ".d155_chr12_pal" superfree
chr12_pal: .incbin "build/chr12_pal.bin"
chr12_pal_end:
.ends
.section ".d156_chr13" superfree
chr13: .incbin "build/chr13.bin"
chr13_end:
.ends
.section ".d157_chr13_pal" superfree
chr13_pal: .incbin "build/chr13_pal.bin"
chr13_pal_end:
.ends
.section ".d158_chr14" superfree
chr14: .incbin "build/chr14.bin"
chr14_end:
.ends
.section ".d159_chr14_pal" superfree
chr14_pal: .incbin "build/chr14_pal.bin"
chr14_pal_end:
.ends
.section ".d160_chr15" superfree
chr15: .incbin "build/chr15.bin"
chr15_end:
.ends
.section ".d161_chr15_pal" superfree
chr15_pal: .incbin "build/chr15_pal.bin"
chr15_pal_end:
.ends
.section ".d162_chr16" superfree
chr16: .incbin "build/chr16.bin"
chr16_end:
.ends
.section ".d163_chr16_pal" superfree
chr16_pal: .incbin "build/chr16_pal.bin"
chr16_pal_end:
.ends
.section ".d164_chr17" superfree
chr17: .incbin "build/chr17.bin"
chr17_end:
.ends
.section ".d165_chr17_pal" superfree
chr17_pal: .incbin "build/chr17_pal.bin"
chr17_pal_end:
.ends
.section ".d166_chr18" superfree
chr18: .incbin "build/chr18.bin"
chr18_end:
.ends
.section ".d167_chr18_pal" superfree
chr18_pal: .incbin "build/chr18_pal.bin"
chr18_pal_end:
.ends
.section ".d168_chr19" superfree
chr19: .incbin "build/chr19.bin"
chr19_end:
.ends
.section ".d169_chr19_pal" superfree
chr19_pal: .incbin "build/chr19_pal.bin"
chr19_pal_end:
.ends
.section ".d170_chr20" superfree
chr20: .incbin "build/chr20.bin"
chr20_end:
.ends
.section ".d171_chr20_pal" superfree
chr20_pal: .incbin "build/chr20_pal.bin"
chr20_pal_end:
.ends
.section ".t172_chr_tab" superfree
chr_tab:
.dw chr0 & $FFFF, :chr0, chr1 & $FFFF, :chr1, chr2 & $FFFF, :chr2, chr3 & $FFFF, :chr3
.dw chr4 & $FFFF, :chr4, chr5 & $FFFF, :chr5, chr6 & $FFFF, :chr6, chr7 & $FFFF, :chr7
.dw chr8 & $FFFF, :chr8, chr9 & $FFFF, :chr9, chr10 & $FFFF, :chr10, chr11 & $FFFF, :chr11
.dw chr12 & $FFFF, :chr12, chr13 & $FFFF, :chr13, chr14 & $FFFF, :chr14, chr15 & $FFFF, :chr15
.dw chr16 & $FFFF, :chr16, chr17 & $FFFF, :chr17, chr18 & $FFFF, :chr18, chr19 & $FFFF, :chr19
.dw chr20 & $FFFF, :chr20
.ends
.section ".t173_chr_pal_tab" superfree
chr_pal_tab:
.dw chr0_pal & $FFFF, :chr0_pal, chr1_pal & $FFFF, :chr1_pal, chr2_pal & $FFFF, :chr2_pal, chr3_pal & $FFFF, :chr3_pal
.dw chr4_pal & $FFFF, :chr4_pal, chr5_pal & $FFFF, :chr5_pal, chr6_pal & $FFFF, :chr6_pal, chr7_pal & $FFFF, :chr7_pal
.dw chr8_pal & $FFFF, :chr8_pal, chr9_pal & $FFFF, :chr9_pal, chr10_pal & $FFFF, :chr10_pal, chr11_pal & $FFFF, :chr11_pal
.dw chr12_pal & $FFFF, :chr12_pal, chr13_pal & $FFFF, :chr13_pal, chr14_pal & $FFFF, :chr14_pal, chr15_pal & $FFFF, :chr15_pal
.dw chr16_pal & $FFFF, :chr16_pal, chr17_pal & $FFFF, :chr17_pal, chr18_pal & $FFFF, :chr18_pal, chr19_pal & $FFFF, :chr19_pal
.dw chr20_pal & $FFFF, :chr20_pal
.ends
.section ".d174_farmer0" superfree
farmer0: .incbin "build/farmer0.bin"
farmer0_end:
.ends
.section ".d175_farmer1" superfree
farmer1: .incbin "build/farmer1.bin"
farmer1_end:
.ends
.section ".d176_farmer2" superfree
farmer2: .incbin "build/farmer2.bin"
farmer2_end:
.ends
.section ".d177_farmer3" superfree
farmer3: .incbin "build/farmer3.bin"
farmer3_end:
.ends
.section ".d178_farmer4" superfree
farmer4: .incbin "build/farmer4.bin"
farmer4_end:
.ends
.section ".d179_farmer5" superfree
farmer5: .incbin "build/farmer5.bin"
farmer5_end:
.ends
.section ".d180_farmer6" superfree
farmer6: .incbin "build/farmer6.bin"
farmer6_end:
.ends
.section ".d181_farmer7" superfree
farmer7: .incbin "build/farmer7.bin"
farmer7_end:
.ends
.section ".d182_farmer8" superfree
farmer8: .incbin "build/farmer8.bin"
farmer8_end:
.ends
.section ".d183_farmer9" superfree
farmer9: .incbin "build/farmer9.bin"
farmer9_end:
.ends
.section ".d184_farmer10" superfree
farmer10: .incbin "build/farmer10.bin"
farmer10_end:
.ends
.section ".d185_farmer11" superfree
farmer11: .incbin "build/farmer11.bin"
farmer11_end:
.ends
.section ".d186_kid0" superfree
kid0: .incbin "build/kid0.bin"
kid0_end:
.ends
.section ".d187_kid1" superfree
kid1: .incbin "build/kid1.bin"
kid1_end:
.ends
.section ".d188_kid2" superfree
kid2: .incbin "build/kid2.bin"
kid2_end:
.ends
.section ".d189_kid3" superfree
kid3: .incbin "build/kid3.bin"
kid3_end:
.ends
.section ".d190_kid4" superfree
kid4: .incbin "build/kid4.bin"
kid4_end:
.ends
.section ".d191_kid5" superfree
kid5: .incbin "build/kid5.bin"
kid5_end:
.ends
.section ".d192_kid6" superfree
kid6: .incbin "build/kid6.bin"
kid6_end:
.ends
.section ".d193_kid7" superfree
kid7: .incbin "build/kid7.bin"
kid7_end:
.ends
.section ".d194_kid8" superfree
kid8: .incbin "build/kid8.bin"
kid8_end:
.ends
.section ".d195_kid9" superfree
kid9: .incbin "build/kid9.bin"
kid9_end:
.ends
.section ".d196_kid10" superfree
kid10: .incbin "build/kid10.bin"
kid10_end:
.ends
.section ".d197_kid11" superfree
kid11: .incbin "build/kid11.bin"
kid11_end:
.ends
.section ".t198_kid_tab" superfree
kid_tab:
.dw kid0 & $FFFF, :kid0, kid1 & $FFFF, :kid1, kid2 & $FFFF, :kid2, kid3 & $FFFF, :kid3
.dw kid4 & $FFFF, :kid4, kid5 & $FFFF, :kid5, kid6 & $FFFF, :kid6, kid7 & $FFFF, :kid7
.dw kid8 & $FFFF, :kid8, kid9 & $FFFF, :kid9, kid10 & $FFFF, :kid10, kid11 & $FFFF, :kid11
.ends
.section ".d199_babies" superfree
babies: .incbin "build/babies.bin"
babies_end:
.ends
.section ".t200_babies_ptr" superfree
babies_ptr:
.dw babies & $FFFF, :babies
.ends
.section ".t201_farmer_tab" superfree
farmer_tab:
.dw farmer0 & $FFFF, :farmer0, farmer1 & $FFFF, :farmer1, farmer2 & $FFFF, :farmer2, farmer3 & $FFFF, :farmer3
.dw farmer4 & $FFFF, :farmer4, farmer5 & $FFFF, :farmer5, farmer6 & $FFFF, :farmer6, farmer7 & $FFFF, :farmer7
.dw farmer8 & $FFFF, :farmer8, farmer9 & $FFFF, :farmer9, farmer10 & $FFFF, :farmer10, farmer11 & $FFFF, :farmer11
.ends
.section ".d202_ffarm0" superfree
ffarm0: .incbin "build/ffarm0.bin"
ffarm0_end:
.ends
.section ".d203_ffarm1" superfree
ffarm1: .incbin "build/ffarm1.bin"
ffarm1_end:
.ends
.section ".d204_ffarm2" superfree
ffarm2: .incbin "build/ffarm2.bin"
ffarm2_end:
.ends
.section ".d205_ffarm3" superfree
ffarm3: .incbin "build/ffarm3.bin"
ffarm3_end:
.ends
.section ".d206_ffarm4" superfree
ffarm4: .incbin "build/ffarm4.bin"
ffarm4_end:
.ends
.section ".d207_ffarm5" superfree
ffarm5: .incbin "build/ffarm5.bin"
ffarm5_end:
.ends
.section ".d208_ffarm6" superfree
ffarm6: .incbin "build/ffarm6.bin"
ffarm6_end:
.ends
.section ".d209_ffarm7" superfree
ffarm7: .incbin "build/ffarm7.bin"
ffarm7_end:
.ends
.section ".d210_ffarm8" superfree
ffarm8: .incbin "build/ffarm8.bin"
ffarm8_end:
.ends
.section ".d211_ffarm9" superfree
ffarm9: .incbin "build/ffarm9.bin"
ffarm9_end:
.ends
.section ".d212_ffarm10" superfree
ffarm10: .incbin "build/ffarm10.bin"
ffarm10_end:
.ends
.section ".d213_ffarm11" superfree
ffarm11: .incbin "build/ffarm11.bin"
ffarm11_end:
.ends
.section ".t214_fight_farm" superfree
fight_farm:
.dw ffarm0 & $FFFF, :ffarm0, ffarm1 & $FFFF, :ffarm1, ffarm2 & $FFFF, :ffarm2, ffarm3 & $FFFF, :ffarm3
.dw ffarm4 & $FFFF, :ffarm4, ffarm5 & $FFFF, :ffarm5, ffarm6 & $FFFF, :ffarm6, ffarm7 & $FFFF, :ffarm7
.dw ffarm8 & $FFFF, :ffarm8, ffarm9 & $FFFF, :ffarm9, ffarm10 & $FFFF, :ffarm10, ffarm11 & $FFFF, :ffarm11
.ends
.section ".d215_fnpc0" superfree
fnpc0: .incbin "build/fnpc0.bin"
fnpc0_end:
.ends
.section ".d216_fnpc1" superfree
fnpc1: .incbin "build/fnpc1.bin"
fnpc1_end:
.ends
.section ".d217_fnpc2" superfree
fnpc2: .incbin "build/fnpc2.bin"
fnpc2_end:
.ends
.section ".d218_fnpc3" superfree
fnpc3: .incbin "build/fnpc3.bin"
fnpc3_end:
.ends
.section ".d219_fnpc4" superfree
fnpc4: .incbin "build/fnpc4.bin"
fnpc4_end:
.ends
.section ".t220_fight_npc" superfree
fight_npc:
.dw fnpc0 & $FFFF, :fnpc0, fnpc1 & $FFFF, :fnpc1, fnpc2 & $FFFF, :fnpc2, fnpc3 & $FFFF, :fnpc3
.dw fnpc4 & $FFFF, :fnpc4
.ends
.section ".t221_fight_chr" superfree
fight_chr:
.db 5, 13, 15, 11, 17
.ends
.section ".t222_fight_who" superfree
fight_who:
.db 2, 10, 12, 8, 15
.ends
.section ".t223_look_skin" superfree
look_skin:
.dw 26527, 22302, 20254, 16027, 12856, 10676, 9617, 7470
.ends
.section ".t224_look_hair" superfree
look_hair:
.dw 5425, 4300, 5253, 3139, 13118, 8858, 5465, 4340
.dw 7570, 5422, 30620, 25335, 23102, 18873, 28204, 23976
.ends
.section ".t225_look_shirt" superfree
look_shirt:
.dw 10587, 7414, 12940, 9704, 28202, 22951, 13118, 8858
.dw 28119, 21841, 26303, 22043, 30686, 26425, 10504, 7366
.ends
.section ".t226_look_fixed" superfree
look_fixed:
.dw 9418, 18792, 14598, 7469, 31743, 16189, 11929, 22175
.dw 10473
.ends
.section ".d227_animals" superfree
animals: .incbin "build/animals.bin"
animals_end:
.ends
.section ".d228_animal_pal" superfree
animal_pal: .incbin "build/animal_pal.bin"
animal_pal_end:
.ends
.section ".t229_animals_ptr" superfree
animals_ptr:
.dw animals & $FFFF, :animals, animal_pal & $FFFF, :animal_pal
.ends
.section ".t230_npc_chr" superfree
npc_chr:
.db 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 3, 17
.db 0, 18, 19, 20
.ends
.section ".t231_npc_name" superfree
npc_name:
.dw 241, 261, 281, 301, 321, 341, 361, 381
.dw 401, 421, 441, 461, 481, 501, 521, 541
.dw 561, 581, 601, 621
.ends
.section ".t232_npc_bday" superfree
npc_bday:
.db 0, 12, 2, 3, 1, 20, 3, 7, 1, 9, 0, 25, 2, 18, 3, 21
.db 1, 2, 0, 4, 2, 26, 3, 14, 0, 18, 1, 14, 3, 2, 2, 28
.db 1, 6, 3, 9, 0, 28, 2, 11
.ends
.section ".t233_npc_sched" superfree
npc_sched:
.db 15, 6, 7, 15, 9, 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15
.db 6, 7, 15, 9, 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15, 6
.db 7, 15, 9, 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15, 6, 7
.db 15, 9, 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15, 6, 7, 15
.db 9, 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15, 6, 7, 15, 9
.db 7, 5, 37, 18, 15, 6, 7, 15, 6, 7, 15, 6, 7, 23, 3, 7
.db 5, 37, 18, 15, 6, 7, 15, 6, 7, 7, 7, 4, 7, 7, 4, 7
.db 7, 4, 9, 5, 7, 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7
.db 4, 9, 5, 7, 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7, 4
.db 9, 5, 7, 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7, 4, 9
.db 5, 7, 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7, 4, 9, 5
.db 7, 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7, 4, 9, 5, 7
.db 7, 7, 4, 7, 7, 4, 7, 7, 4, 7, 7, 4, 9, 5, 7, 7
.db 7, 4, 8, 9, 5, 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9
.db 5, 8, 9, 5, 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5
.db 8, 9, 5, 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5, 8
.db 9, 5, 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5, 8, 9
.db 5, 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5, 8, 9, 5
.db 8, 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5, 8, 9, 5, 8
.db 9, 5, 8, 9, 5, 5, 28, 19, 8, 9, 5, 14, 9, 7, 14, 9
.db 7, 14, 9, 7, 5, 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7
.db 14, 9, 7, 5, 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7, 14
.db 9, 7, 5, 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7, 14, 9
.db 7, 5, 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7, 14, 9, 7
.db 5, 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7, 19, 20, 17, 5
.db 52, 39, 14, 9, 7, 14, 9, 7, 14, 9, 7, 14, 9, 7, 5, 52
.db 39, 14, 9, 7, 13, 5, 8, 13, 9, 8, 5, 30, 18, 13, 5, 8
.db 13, 5, 8, 13, 5, 8, 13, 9, 8, 5, 30, 18, 13, 5, 8, 13
.db 5, 8, 13, 5, 8, 13, 9, 8, 5, 30, 18, 13, 5, 8, 13, 5
.db 8, 13, 5, 8, 13, 9, 8, 5, 30, 18, 13, 5, 8, 13, 5, 8
.db 13, 5, 8, 13, 9, 8, 5, 30, 18, 13, 5, 8, 13, 5, 8, 13
.db 5, 8, 13, 9, 8, 20, 16, 10, 13, 5, 8, 13, 5, 8, 13, 5
.db 8, 23, 4, 9, 5, 30, 18, 13, 5, 8, 13, 5, 8, 13, 9, 5
.db 13, 9, 5, 5, 34, 25, 13, 9, 5, 13, 9, 5, 13, 9, 5, 13
.db 9, 5, 5, 34, 25, 13, 9, 5, 13, 9, 5, 13, 9, 5, 13, 9
.db 5, 5, 34, 25, 13, 9, 5, 13, 9, 5, 13, 9, 5, 13, 9, 5
.db 5, 34, 25, 13, 9, 5, 13, 9, 5, 13, 9, 5, 13, 9, 5, 5
.db 34, 25, 13, 9, 5, 13, 9, 5, 13, 9, 5, 13, 9, 5, 20, 18
.db 10, 13, 9, 5, 13, 9, 5, 13, 9, 5, 23, 11, 7, 5, 34, 25
.db 13, 9, 5, 13, 9, 5, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9
.db 10, 7, 9, 10, 7, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10
.db 7, 9, 10, 7, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10, 7
.db 9, 10, 7, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10, 7, 9
.db 10, 7, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10, 7, 9, 10
.db 7, 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10, 7, 9, 10, 7
.db 9, 10, 7, 5, 46, 24, 5, 46, 24, 9, 10, 7, 9, 10, 7, 16
.db 8, 8, 6, 21, 20, 6, 21, 20, 16, 8, 8, 16, 8, 8, 16, 8
.db 8, 6, 21, 20, 6, 21, 20, 16, 8, 8, 16, 8, 8, 16, 8, 8
.db 6, 21, 20, 6, 21, 20, 16, 8, 8, 16, 8, 8, 16, 8, 8, 6
.db 21, 20, 6, 21, 20, 16, 8, 8, 16, 8, 8, 16, 8, 8, 6, 21
.db 20, 6, 21, 20, 16, 8, 8, 16, 8, 8, 16, 8, 8, 6, 21, 20
.db 20, 34, 14, 16, 8, 8, 16, 8, 8, 16, 8, 8, 6, 21, 20, 6
.db 21, 20, 16, 8, 8, 16, 8, 8, 9, 5, 3, 9, 5, 3, 5, 44
.db 21, 9, 5, 3, 9, 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21
.db 9, 5, 3, 9, 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21, 9
.db 5, 3, 9, 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21, 9, 5
.db 3, 9, 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21, 9, 5, 3
.db 9, 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21, 9, 5, 3, 9
.db 5, 3, 9, 5, 3, 9, 5, 3, 5, 44, 21, 9, 5, 3, 9, 5
.db 3, 10, 6, 5, 10, 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5
.db 10, 6, 5, 10, 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5, 10
.db 6, 5, 10, 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5, 10, 6
.db 5, 10, 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5, 10, 6, 5
.db 10, 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5, 10, 6, 5, 10
.db 6, 5, 10, 6, 5, 5, 30, 26, 10, 6, 5, 10, 6, 5, 23, 12
.db 9, 10, 6, 5, 5, 30, 26, 10, 6, 5, 11, 7, 8, 11, 9, 6
.db 11, 9, 6, 11, 7, 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11
.db 9, 6, 11, 7, 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11, 9
.db 6, 11, 7, 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11, 9, 6
.db 11, 7, 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11, 9, 6, 11
.db 7, 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11, 9, 6, 11, 7
.db 8, 11, 7, 8, 11, 7, 8, 11, 9, 6, 11, 9, 6, 11, 7, 8
.db 11, 7, 8, 12, 9, 7, 5, 22, 24, 12, 5, 7, 12, 9, 7, 12
.db 9, 7, 12, 9, 7, 5, 22, 24, 12, 5, 7, 12, 9, 7, 12, 9
.db 7, 12, 9, 7, 5, 22, 24, 12, 5, 7, 12, 9, 7, 12, 9, 7
.db 12, 9, 7, 5, 22, 24, 19, 44, 17, 12, 9, 7, 12, 9, 7, 12
.db 9, 7, 5, 22, 24, 12, 5, 7, 12, 9, 7, 12, 9, 7, 12, 9
.db 7, 5, 22, 24, 12, 5, 7, 12, 9, 7, 12, 9, 7, 12, 9, 7
.db 5, 22, 24, 12, 5, 7, 12, 9, 7, 12, 9, 7, 9, 12, 7, 5
.db 27, 20, 20, 22, 10, 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27
.db 20, 20, 22, 10, 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27, 20
.db 20, 22, 10, 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27, 20, 20
.db 22, 10, 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27, 20, 20, 22
.db 10, 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27, 20, 20, 22, 10
.db 9, 12, 7, 9, 12, 7, 9, 12, 7, 5, 27, 20, 20, 22, 10, 9
.db 12, 7, 9, 12, 7, 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37
.db 16, 15, 9, 7, 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16
.db 15, 9, 7, 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16, 15
.db 9, 7, 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16, 15, 9
.db 7, 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16, 15, 9, 7
.db 15, 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16, 15, 9, 7, 15
.db 9, 7, 19, 22, 19, 5, 36, 20, 5, 37, 16, 15, 9, 7, 23, 7
.db 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3
.db 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23
.db 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7
.db 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3
.db 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23
.db 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7, 3, 23, 7
.db 3, 23, 7, 3, 23, 7, 3, 6, 38, 14, 6, 38, 14, 6, 38, 14
.db 9, 7, 7, 6, 38, 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9
.db 7, 7, 6, 38, 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9, 7
.db 7, 6, 38, 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9, 7, 7
.db 6, 38, 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9, 7, 7, 6
.db 38, 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9, 7, 7, 6, 38
.db 14, 6, 38, 14, 6, 38, 14, 6, 38, 14, 9, 7, 7, 6, 38, 14
.db 26, 32, 10, 25, 19, 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26
.db 32, 10, 25, 19, 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 32
.db 10, 25, 19, 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 32, 10
.db 25, 19, 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 32, 10, 25
.db 19, 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 32, 10, 25, 19
.db 10, 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 32, 10, 25, 19, 10
.db 5, 29, 17, 26, 24, 5, 26, 32, 10, 26, 26, 10, 25, 16, 10, 9
.db 9, 8, 26, 34, 10, 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9
.db 8, 26, 34, 10, 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9, 8
.db 26, 34, 10, 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9, 8, 26
.db 34, 10, 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9, 8, 26, 34
.db 10, 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9, 8, 26, 34, 10
.db 26, 26, 10, 26, 26, 10, 25, 16, 10, 9, 9, 8, 26, 34, 10, 26
.db 26, 10, 26, 44, 5, 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44
.db 5, 26, 44, 5, 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5
.db 26, 44, 5, 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5, 26
.db 44, 5, 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5, 26, 44
.db 5, 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5, 26, 44, 5
.db 25, 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5, 26, 44, 5, 25
.db 10, 10, 25, 20, 10, 26, 45, 11, 26, 44, 5, 27, 4, 9, 27, 12
.db 6, 27, 12, 6, 25, 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6
.db 27, 12, 6, 25, 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6, 27
.db 12, 6, 25, 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6, 27, 12
.db 6, 25, 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6, 27, 12, 6
.db 25, 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6, 27, 12, 6, 25
.db 40, 13, 27, 4, 9, 27, 4, 9, 27, 12, 6, 27, 12, 6, 25, 40
.db 13, 27, 4, 9
.ends
.section ".t234_npc_almanac" superfree
npc_almanac:
.dw 242, 262, 282, 302, 322, 342, 362, 382
.dw 402, 422, 442, 462, 482, 502, 522, 542
.dw 562, 582, 602, 622
.ends
.section ".t235_npc_love" superfree
npc_love:
.db 163, 85, 173, 69, 165, 92, 152, 156, 44, 73, 71, 40, 158, 38, 70, 164
.db 35, 37, 170, 42, 176, 133, 141, 155, 194, 45, 72, 155, 161, 99, 69, 68
.db 89, 58, 162, 44, 93, 163, 71, 48, 90, 72, 155, 165, 40, 166, 42, 194
.db 163, 48, 170, 152, 45, 72, 158, 157, 169, 205, 155, 71
.ends
.section ".t236_npc_like" superfree
npc_like:
.db 169, 171, 40, 58, 34, 155, 157, 153, 38, 155, 43, 53, 157, 48, 87, 41
.db 169, 42, 47, 169, 49, 130, 135, 154, 53, 41, 193, 159, 169, 43, 67, 63
.db 154, 61, 59, 165, 155, 53, 153, 40, 44, 193, 169, 102, 193, 154, 156, 49
.db 169, 155, 41, 155, 154, 156, 38, 44, 102, 43, 44, 157
.ends
.section ".t237_npc_hate" superfree
npc_hate:
.db 151, 59, 0, 96, 62, 0, 36, 60, 0, 154, 59, 0, 155, 36, 0, 151
.db 152, 0, 157, 158, 0, 40, 48, 0, 84, 62, 0, 152, 151, 0, 40, 85
.db 0, 60, 158, 0, 62, 37, 0, 63, 59, 0, 152, 63, 0, 85, 40, 0
.db 63, 151, 0, 36, 40, 0, 36, 63, 0, 151, 62, 0
.ends
.section ".t238_ln_intro" superfree
ln_intro:
.dw 243, 263, 283, 303, 323, 343, 363, 383
.dw 403, 423, 443, 463, 483, 503, 523, 543
.dw 563, 583, 603, 623
.ends
.section ".t239_ln_chat" superfree
ln_chat:
.dw 244, 245, 246, 247, 248, 264, 265, 266
.dw 267, 268, 284, 285, 286, 287, 288, 304
.dw 305, 306, 307, 308, 324, 325, 326, 327
.dw 328, 344, 345, 346, 347, 348, 364, 365
.dw 366, 367, 368, 384, 385, 386, 387, 388
.dw 404, 405, 406, 407, 408, 424, 425, 426
.dw 427, 428, 444, 445, 446, 447, 448, 464
.dw 465, 466, 467, 468, 484, 485, 486, 487
.dw 488, 504, 505, 506, 507, 508, 524, 525
.dw 526, 527, 528, 544, 545, 546, 547, 548
.dw 564, 565, 566, 567, 568, 584, 585, 586
.dw 587, 588, 604, 605, 606, 607, 608, 624
.dw 625, 626, 627, 628
.ends
.section ".t240_ln_season" superfree
ln_season:
.dw 249, 250, 251, 252, 269, 270, 271, 272
.dw 289, 290, 291, 292, 309, 310, 311, 312
.dw 329, 330, 331, 332, 349, 350, 351, 352
.dw 369, 370, 371, 372, 389, 390, 391, 392
.dw 409, 410, 411, 412, 429, 430, 431, 432
.dw 449, 450, 451, 452, 469, 470, 471, 472
.dw 489, 490, 491, 492, 509, 510, 511, 512
.dw 529, 530, 531, 532, 549, 550, 551, 552
.dw 569, 570, 571, 572, 589, 590, 591, 592
.dw 609, 610, 611, 612, 629, 630, 631, 632
.ends
.section ".t241_ln_hearts" superfree
ln_hearts:
.dw 253, 254, 255, 256, 273, 274, 275, 276
.dw 293, 294, 295, 296, 313, 314, 315, 316
.dw 333, 334, 335, 336, 353, 354, 355, 356
.dw 373, 374, 375, 376, 393, 394, 395, 396
.dw 413, 414, 415, 416, 433, 434, 435, 436
.dw 453, 454, 455, 456, 473, 474, 475, 476
.dw 493, 494, 495, 496, 513, 514, 515, 516
.dw 533, 534, 535, 536, 553, 554, 555, 556
.dw 573, 574, 575, 576, 593, 594, 595, 596
.dw 613, 614, 615, 616, 633, 634, 635, 636
.ends
.section ".t242_ln_love" superfree
ln_love:
.dw 257, 277, 297, 317, 337, 357, 377, 397
.dw 417, 437, 457, 477, 497, 517, 537, 557
.dw 577, 597, 617, 637
.ends
.section ".t243_ln_like" superfree
ln_like:
.dw 258, 278, 298, 318, 338, 358, 378, 398
.dw 418, 438, 458, 478, 498, 518, 538, 558
.dw 578, 598, 618, 638
.ends
.section ".t244_ln_meh" superfree
ln_meh:
.dw 259, 279, 299, 319, 339, 359, 379, 399
.dw 419, 439, 459, 479, 499, 519, 539, 559
.dw 579, 599, 619, 639
.ends
.section ".t245_ln_hate" superfree
ln_hate:
.dw 260, 280, 300, 320, 340, 360, 380, 400
.dw 420, 440, 460, 480, 500, 520, 540, 560
.dw 580, 600, 620, 640
.ends
.section ".t246_sign_text" superfree
sign_text:
.dw 641, 642, 643, 644, 645, 646, 647, 648
.dw 649, 650, 651, 652, 653, 654, 655, 656
.dw 657, 658
.ends
.section ".t247_pig_names" superfree
pig_names:
.dw 982, 983, 984, 985, 986, 987, 988, 989
.dw 990, 991, 992, 993, 994, 995, 996, 997
.ends
.section ".t248_weather_text" superfree
weather_text:
.dw 998, 999, 1000, 1001
.ends
.section ".t249_season_text" superfree
season_text:
.dw 1002, 1003, 1004, 1005
.ends
.section ".t250_day_text" superfree
day_text:
.dw 1006, 1007, 1008, 1009, 1010, 1011, 1012
.ends
.section ".t251_bundle_name" superfree
bundle_name:
.dw 1087, 1088, 1089, 1090, 1091, 1092, 1093, 1094
.dw 1131, 1101
.ends
.section ".d252_text_blob" superfree
text_blob: .incbin "build/text_blob.bin"
text_blob_end:
.ends
.section ".d253_text_blob1" superfree
text_blob1: .incbin "build/text_blob1.bin"
text_blob1_end:
.ends
.section ".t254_text_off" superfree
text_off:
.dw 0, 1, 5, 18, 22, 30, 37, 49
.dw 55, 68, 81, 99, 110, 123, 140, 157
.dw 169, 182, 193, 209, 221, 238, 251, 263
.dw 279, 293, 303, 318, 334, 346, 360, 376
.dw 387, 404, 411, 418, 430, 435, 442, 453
.dw 464, 470, 477, 482, 492, 498, 509, 516
.dw 522, 532, 540, 544, 553, 563, 569, 577
.dw 587, 592, 603, 608, 614, 620, 624, 629
.dw 634, 645, 654, 663, 674, 683, 692, 699
.dw 708, 713, 723, 729, 738, 744, 749, 755
.dw 763, 774, 782, 797, 810, 820, 829, 839
.dw 852, 858, 870, 880, 891, 900, 911, 923
.dw 933, 939, 948, 960, 974, 981, 987, 993
.dw 1000, 1010, 1025, 1040, 1054, 1068, 1083, 1101
.dw 1130, 1140, 1148, 1153, 1160, 1167, 1173, 1184
.dw 1198, 1211, 1219, 1229, 1238, 1248, 1260, 1271
.dw 1289, 1301, 1313, 1321, 1330, 1346, 1354, 1368
.dw 1373, 1379, 1384, 1392, 1396, 1406, 1418, 1426
.dw 1434, 1446, 1451, 1460, 1471, 1477, 1485, 1494
.dw 1499, 1511, 1517, 1523, 1530, 1538, 1548, 1558
.dw 1564, 1574, 1581, 1590, 1602, 1612, 1623, 1632
.dw 1650, 1663, 1667, 1677, 1682, 1690, 1700, 1712
.dw 1725, 1729, 1742, 1767, 1778, 1786, 1795, 1807
.dw 1825, 1835, 1845, 1851, 1862, 1866, 1870, 1878
.dw 1884, 1892, 1896, 1901, 1907, 1922, 1941, 1956
.dw 1975, 1992, 2010, 2026, 2044, 2062, 2072, 2082
.dw 2093, 2104, 2117, 2131, 2143, 2151, 2165, 2180
.dw 2193, 2204, 2220, 2234, 2342, 2444, 2525, 2615
.dw 2716, 2817, 2918, 3005, 3106, 3213, 3342, 3456
.dw 3574, 3678, 3781, 3890, 3996, 4083, 4182, 4288
.dw 4385, 4503, 4515, 4664, 4794, 4868, 4945, 5020
.dw 5090, 5165, 5228, 5280, 5333, 5406, 5470, 5548
.dw 5616, 5695, 5754, 5798, 5824, 5866, 5872, 6009
.dw 6092, 6161, 6225, 6289, 6365, 6439, 6489, 6539
.dw 6585, 6634, 6712, 6786, 6858, 6930, 6973, 6993
.dw 7019, 7061, 7068, 7188, 7343, 7415, 7483, 7564
.dw 7634, 7701, 7764, 7820, 7877, 7931, 8009, 8085
.dw 8135, 8204, 8271, 8295, 8338, 8390, 8394, 8539
.dw 8657, 8734, 8781, 8851, 8918, 8997, 9054, 9101
.dw 9147, 9193, 9272, 9341, 9404, 9466, 9497, 9518
.dw 9538, 9584, 9590, 9764, 9844, 9914, 9977, 10046
.dw 10118, 10186, 10233, 10287, 10341, 10385, 10449, 10498
.dw 10571, 10637, 10681, 10697, 10715, 10735, 10740, 10913
.dw 11054, 11098, 11143, 11216, 11288, 11359, 11394, 11441
.dw 11475, 11520, 11555, 11621, 11681, 11731, 11775, 11794
.dw 11811, 11836, 11844, 11950, 12027, 12079, 12138, 12210
.dw 12283, 12352, 12392, 12438, 12463, 12501, 12559, 12611
.dw 12673, 12717, 12759, 12773, 12785, 12816, 12824, 12967
.dw 13100, 13171, 13212, 13280, 13338, 13402, 13451, 13480
.dw 13512, 13556, 13601, 13663, 13729, 13796, 13836, 13854
.dw 13867, 13893, 13898, 14007, 14088, 14161, 14223, 14282
.dw 14344, 14390, 14417, 14447, 14475, 14506, 14564, 14632
.dw 14705, 14769, 14796, 14816, 14826, 14843, 14854, 14999
.dw 15075, 15111, 15178, 15228, 15269, 15338, 15371, 15390
.dw 15410, 15448, 15495, 15543, 15597, 15644, 15665, 15678
.dw 15693, 15714, 15721, 15838, 15908, 15986, 16037, 16082
.dw 16132, 16182, 16207, 16232, 16265, 16312, 16360, 16409
.dw 16467, 16497, 16517, 16534, 16539, 16554, 16559, 16702
.dw 16783, 16835, 16884, 16929, 16975, 17016, 17033, 17062
.dw 17092, 17125, 17187, 17235, 17278, 17304, 17325, 17340
.dw 17346, 17352, 17358, 17467, 17536, 17587, 17638, 17682
.dw 17731, 17783, 17825, 17849, 17875, 17901, 17938, 17991
.dw 18037, 18062, 18079, 18093, 18104, 18118, 18123, 18229
.dw 18299, 18354, 18404, 18452, 18504, 18558, 18582, 18606
.dw 18633, 18664, 18735, 18783, 18834, 18883, 18914, 18926
.dw 18938, 18947, 18960, 19083, 19204, 19344, 19473, 19579
.dw 19708, 19840, 19937, 20022, 20126, 20208, 20318, 20431
.dw 20536, 20644, 20691, 20717, 20753, 20792, 20800, 20912
.dw 20985, 21030, 21075, 21114, 21156, 21207, 21233, 21279
.dw 21296, 21309, 21339, 21384, 21431, 21483, 21507, 21516
.dw 21520, 21541, 21547, 21668, 21781, 21879, 21992, 22078
.dw 22181, 22234, 22305, 22367, 22458, 22551, 22651, 22744
.dw 22847, 22908, 22943, 22963, 22977, 23009, 23017, 23146
.dw 23249, 23324, 23389, 23505, 23569, 23645, 23682, 23746
.dw 23785, 23843, 23919, 24024, 24115, 24204, 24227, 24243
.dw 24253, 24268, 24279, 24412, 24510, 24567, 24600, 24671
.dw 24706, 24762, 24800, 24833, 24876, 24898, 24950, 24999
.dw 25049, 25118, 25136, 25150, 25160, 25166, 25171, 25296
.dw 25395, 25502, 25591, 25637, 25713, 25774, 25833, 25880
.dw 25935, 25986, 26065, 26170, 26281, 26393, 26420, 26447
.dw 26459, 26477, 26478, 26551, 26619, 26690, 26751, 26800
.dw 26856, 26919, 26977, 27031, 27089, 27154, 27218, 27288
.dw 27359, 27418, 27494, 27566, 27583, 27640, 27662, 27681
.dw 27705, 27727, 27784, 27826, 27866, 27884, 27904, 27927
.dw 27996, 28034, 28070, 28112, 28165, 28200, 28263, 28322
.dw 28395, 28441, 28482, 28501, 28524, 28544, 28575, 28588
.dw 28608, 28624, 28639, 28790, 28824, 28862, 28942, 28963
.dw 28987, 29010, 29063, 29119, 29189, 29252, 29285, 29321
.dw 29338, 29426, 29487, 29534, 29592, 29791, 29825, 29840
.dw 29901, 29967, 30021, 30041, 30079, 30125, 30164, 30202
.dw 30261, 30329, 30351, 30394, 30440, 30498, 30558, 30621
.dw 30666, 30769, 30799, 30839, 30895, 30940, 30947, 30971
.dw 30986, 31074, 31118, 31189, 31226, 31271, 31344, 31370
.dw 31410, 31460, 31541, 31621, 31663, 31703, 31736, 31779
.dw 31838, 31870, 31924, 32768, 31958, 32846, 32887, 32935
.dw 32949, 32981, 33018, 33044, 33088, 33108, 33132, 33187
.dw 33241, 33294, 33351, 33380, 33431, 33522, 33592, 33680
.dw 33746, 33868, 33878, 34003, 34083, 34127, 34160, 34196
.dw 34276, 34359, 34444, 34490, 34564, 34658, 34740, 34826
.dw 34898, 34991, 35016, 35087, 35149, 35182, 35278, 35333
.dw 35386, 35451, 35483, 35527, 35578, 35614, 35669, 35736
.dw 35809, 35868, 35885, 35985, 36077, 36153, 36233, 36322
.dw 36392, 36448, 36493, 36535, 36598, 36628, 36673, 36736
.dw 36797, 36840, 36926, 36974, 37013, 37182, 37222, 37271
.dw 37323, 37379, 37463, 37505, 37538, 37731, 37798, 37869
.dw 37959, 38019, 38081, 38144, 38204, 38267, 38357, 38398
.dw 38443, 38490, 38547, 38606, 38662, 38757, 38797, 38858
.dw 38888, 38921, 38999, 39063, 39144, 39240, 39256, 39281
.dw 39306, 39325, 39345, 39383, 39414, 39509, 39544, 39579
.dw 39660, 39743, 39834, 39912, 40000, 40105, 40210, 40308
.dw 40404, 40501, 40609, 40702, 40796, 40814, 40838, 40965
.dw 41043, 41087, 41155, 41242, 41330, 41390, 41435, 41471
.dw 41526, 41548, 41564, 41616, 41702, 41724, 41814, 41853
.dw 41868, 41897, 41909, 41920, 41986, 42034, 42085, 42143
.dw 42166, 42206, 42250, 42265, 42271, 42318, 42334, 42382
.dw 42424, 42464, 42510, 42550, 42611, 42639, 42697, 42722
.dw 42752, 42788, 42845, 42960, 43057, 43171, 43278, 43541
.dw 43806, 44074, 44358, 44573, 44783, 44991, 45126, 45160
.dw 45246, 45281, 45433, 45549, 45651, 45754, 45787, 45874
.dw 45892, 45941, 45953, 45972, 46001, 46077, 46155, 46210
.dw 46399, 46454, 46509, 46589, 46657, 46700, 46761, 46817
.dw 46882, 46961, 47018, 47101, 47151, 47184, 47249, 47404
.dw 47547, 47692, 47843, 47920, 47998, 48079, 48158, 48166
.dw 48173, 48180, 48188, 48194, 48201, 48209, 48216, 48222
.dw 48227, 48232, 48239, 48248, 48257, 48262, 48269, 48282
.dw 48296, 48311, 48317, 48324, 48331, 48336, 48343, 48347
.dw 48351, 48355, 48359, 48363, 48367, 48371, 48394, 48411
.dw 48440, 48469, 48490, 48510, 48534, 48557, 48580, 48584
.dw 48587, 48591, 48596, 48602, 48607, 48612, 48618, 48623
.dw 48628, 48632, 48637, 48646, 48655, 48660, 48667, 48671
.dw 48676, 48680, 48688, 48697, 48706, 48715, 48724, 48733
.dw 48742, 48747, 48752, 48756, 48761, 48772, 48777, 48783
.dw 48790, 48796, 48802, 48807, 48813, 48818, 48827, 48833
.dw 48844, 48848, 48865, 48880, 48892, 48901, 48911, 48916
.dw 48924, 48945, 48960, 48966, 48971, 48979, 48985, 48992
.dw 48997, 49002, 49010, 49018, 49022, 49035, 49039, 49047
.dw 49060, 49073, 49084, 49093, 49101, 49110, 49117, 49126
.dw 49131, 49136, 49145, 49150, 49163, 49169, 49182, 49190
.dw 49199, 49206, 49214, 49221, 49228, 49231, 49239, 49246
.dw 49257, 49264, 49273, 49282, 49291, 49300, 49310, 49317
.dw 49324, 49330, 49333, 49337, 49342, 49347, 49355, 49363
.dw 49368, 49380, 49389, 49397, 49406, 49417, 49422, 49427
.dw 49432, 49439, 49445, 49450, 49459, 49464, 49470, 49475
.dw 49485, 49497, 49503, 49515, 49521, 49526
.ends
.section ".d255_font" superfree
font: .incbin "build/font.bin"
font_end:
.ends
.section ".t256_font_ptr" superfree
font_ptr:
.dw font & $FFFF, :font
.ends
.section ".d257_text_pal" superfree
text_pal: .incbin "build/text_pal.bin"
text_pal_end:
.ends
.section ".t258_text_pal_ptr" superfree
text_pal_ptr:
.dw text_pal & $FFFF, :text_pal
.ends
.section ".t259_text_blob_ptr" superfree
text_blob_ptr:
.dw text_blob & $FFFF, :text_blob, text_blob1 & $FFFF, :text_blob1
.ends
.section ".d260_snd_driver" superfree
snd_driver: .incbin "build/snd_driver.bin"
snd_driver_end:
.ends
.section ".d261_snd_data0" superfree
snd_data0: .incbin "build/snd_data0.bin"
snd_data0_end:
.ends
.section ".t262_snd_blocks" superfree
snd_blocks:
.dw 512, snd_driver & $FFFF, :snd_driver, 1450, 2048, snd_data0 & $FFFF, :snd_data0, 28498
.dw 0, 0, 0, 0
.ends
