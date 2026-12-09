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
.section ".t17_set_tiles" superfree
set_tiles:
.dw set0_tiles & $FFFF, :set0_tiles, set1_tiles & $FFFF, :set1_tiles, set2_tiles & $FFFF, :set2_tiles, set3_tiles & $FFFF, :set3_tiles
.ends
.section ".t18_set_tiles_len" superfree
set_tiles_len:
.dw 18208, 15488, 7104, 1440
.ends
.section ".t19_set_pal" superfree
set_pal:
.dw set0_pal & $FFFF, :set0_pal, set1_pal & $FFFF, :set1_pal, set2_pal & $FFFF, :set2_pal, set3_pal & $FFFF, :set3_pal
.ends
.section ".t20_set_mt" superfree
set_mt:
.dw set0_mt & $FFFF, :set0_mt, set1_mt & $FFFF, :set1_mt, set2_mt & $FFFF, :set2_mt, set3_mt & $FFFF, :set3_mt
.ends
.section ".t21_set_prop" superfree
set_prop:
.dw set0_prop & $FFFF, :set0_prop, set1_prop & $FFFF, :set1_prop, set2_prop & $FFFF, :set2_prop, set3_prop & $FFFF, :set3_prop
.ends
.section ".t22_crop_mt" superfree
crop_mt:
.db 246, 146, 147, 148, 149, 246, 150, 151, 152, 153, 246, 154, 155, 156, 157, 246
.db 158, 159, 160, 161, 246, 162, 163, 164, 165, 246, 166, 167, 168, 169, 246, 170
.db 171, 172, 173, 246, 174, 175, 176, 177, 246, 178, 179, 180, 181, 246, 182, 183
.db 184, 185, 246, 186, 187, 188, 189, 246, 190, 191, 192, 193, 246, 194, 195, 196
.db 197, 246, 198, 199, 200, 201, 246, 202, 203, 204, 205, 246, 206, 207, 208, 209
.db 246, 210, 211, 212, 213, 246, 214, 215, 216, 217, 246, 218, 219, 220, 221, 246
.db 222, 223, 224, 225, 246, 226, 227, 228, 229, 246, 234, 235, 236, 237, 246, 238
.db 239, 240, 241, 246, 242, 243, 244, 245, 246, 230, 231, 232, 233
.ends
.section ".d23_area0" superfree
area0: .incbin "build/area0.bin"
area0_end:
.ends
.section ".d24_area1" superfree
area1: .incbin "build/area1.bin"
area1_end:
.ends
.section ".d25_area2" superfree
area2: .incbin "build/area2.bin"
area2_end:
.ends
.section ".d26_area3" superfree
area3: .incbin "build/area3.bin"
area3_end:
.ends
.section ".d27_area4" superfree
area4: .incbin "build/area4.bin"
area4_end:
.ends
.section ".d28_area5" superfree
area5: .incbin "build/area5.bin"
area5_end:
.ends
.section ".d29_area6" superfree
area6: .incbin "build/area6.bin"
area6_end:
.ends
.section ".d30_area7" superfree
area7: .incbin "build/area7.bin"
area7_end:
.ends
.section ".d31_area8" superfree
area8: .incbin "build/area8.bin"
area8_end:
.ends
.section ".d32_area9" superfree
area9: .incbin "build/area9.bin"
area9_end:
.ends
.section ".d33_area10" superfree
area10: .incbin "build/area10.bin"
area10_end:
.ends
.section ".d34_area11" superfree
area11: .incbin "build/area11.bin"
area11_end:
.ends
.section ".d35_area12" superfree
area12: .incbin "build/area12.bin"
area12_end:
.ends
.section ".d36_area13" superfree
area13: .incbin "build/area13.bin"
area13_end:
.ends
.section ".d37_area14" superfree
area14: .incbin "build/area14.bin"
area14_end:
.ends
.section ".d38_area15" superfree
area15: .incbin "build/area15.bin"
area15_end:
.ends
.section ".d39_area16" superfree
area16: .incbin "build/area16.bin"
area16_end:
.ends
.section ".d40_area17" superfree
area17: .incbin "build/area17.bin"
area17_end:
.ends
.section ".d41_area18" superfree
area18: .incbin "build/area18.bin"
area18_end:
.ends
.section ".d42_area19" superfree
area19: .incbin "build/area19.bin"
area19_end:
.ends
.section ".d43_area20" superfree
area20: .incbin "build/area20.bin"
area20_end:
.ends
.section ".d44_area21" superfree
area21: .incbin "build/area21.bin"
area21_end:
.ends
.section ".d45_area22" superfree
area22: .incbin "build/area22.bin"
area22_end:
.ends
.section ".d46_area23" superfree
area23: .incbin "build/area23.bin"
area23_end:
.ends
.section ".d47_area24" superfree
area24: .incbin "build/area24.bin"
area24_end:
.ends
.section ".t48_area_tab" superfree
area_tab:
.dw area0 & $FFFF, :area0, area1 & $FFFF, :area1, area2 & $FFFF, :area2, area3 & $FFFF, :area3
.dw area4 & $FFFF, :area4, area5 & $FFFF, :area5, area6 & $FFFF, :area6, area7 & $FFFF, :area7
.dw area8 & $FFFF, :area8, area9 & $FFFF, :area9, area10 & $FFFF, :area10, area11 & $FFFF, :area11
.dw area12 & $FFFF, :area12, area13 & $FFFF, :area13, area14 & $FFFF, :area14, area15 & $FFFF, :area15
.dw area16 & $FFFF, :area16, area17 & $FFFF, :area17, area18 & $FFFF, :area18, area19 & $FFFF, :area19
.dw area20 & $FFFF, :area20, area21 & $FFFF, :area21, area22 & $FFFF, :area22, area23 & $FFFF, :area23
.dw area24 & $FFFF, :area24
.ends
.section ".t49_item_name" superfree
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
.dw 192, 193, 194, 195
.ends
.section ".t50_item_kind" superfree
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
.db 9, 9, 9, 9
.ends
.section ".t51_item_sell" superfree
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
.dw 120, 150, 300, 200
.ends
.section ".t52_item_buy" superfree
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
.dw 0, 0, 0, 0
.ends
.section ".t53_item_energy" superfree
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
.db 0, 0, 0, 0
.ends
.section ".d54_icons_a" superfree
icons_a: .incbin "build/icons_a.bin"
icons_a_end:
.ends
.section ".d55_icons_b" superfree
icons_b: .incbin "build/icons_b.bin"
icons_b_end:
.ends
.section ".d56_icon_pal" superfree
icon_pal: .incbin "build/icon_pal.bin"
icon_pal_end:
.ends
.section ".t57_icons_ptr" superfree
icons_ptr:
.dw icons_a & $FFFF, :icons_a, icons_b & $FFFF, :icons_b, icon_pal & $FFFF, :icon_pal
.ends
.section ".t58_crop_seasons" superfree
crop_seasons:
.db 1, 1, 1, 1, 1, 1, 1, 1, 2, 6, 2, 2, 2, 2, 6, 6
.db 4, 4, 4, 4, 4, 1, 2, 4, 15
.ends
.section ".t59_crop_days" superfree
crop_days:
.db 4, 6, 12, 6, 4, 8, 10, 6, 11, 14, 13, 12, 5, 6, 4, 8
.db 13, 10, 5, 7, 10, 13, 13, 6, 16
.ends
.section ".t60_crop_regrow" superfree
crop_regrow:
.db 0, 0, 0, 0, 0, 4, 3, 0, 4, 4, 4, 0, 3, 0, 0, 0
.db 0, 0, 5, 5, 3, 0, 0, 0, 0
.ends
.section ".t61_crop_item" superfree
crop_item:
.db 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48
.db 49, 50, 51, 52, 53, 54, 55, 56, 57
.ends
.section ".t62_crop_seed" superfree
crop_seed:
.db 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
.db 24, 25, 26, 27, 28, 29, 30, 31, 32
.ends
.section ".t63_forage_spring" superfree
forage_spring:
.db 84, 85, 86, 87, 88, 0
.ends
.section ".t64_forage_summer" superfree
forage_summer:
.db 87, 89, 90, 91, 0
.ends
.section ".t65_forage_fall" superfree
forage_fall:
.db 92, 93, 94, 95, 0
.ends
.section ".t66_forage_winter" superfree
forage_winter:
.db 96, 97, 98, 99, 0
.ends
.section ".t67_fish_item" superfree
fish_item:
.db 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145
.db 146, 147, 148, 149, 150
.ends
.section ".t68_fish_season" superfree
fish_season:
.db 3, 7, 7, 5, 2, 7, 8, 10, 12, 5, 15, 15, 13, 5, 6, 10
.db 3, 2, 8, 11, 15
.ends
.section ".t69_fish_where" superfree
fish_where:
.db 5, 7, 1, 2, 2, 5, 3, 1, 3, 1, 8, 1, 16, 16, 16, 16
.db 16, 16, 16, 16, 32
.ends
.section ".t70_fish_time" superfree
fish_time:
.db 1, 1, 3, 3, 1, 3, 1, 3, 2, 2, 3, 2, 1, 3, 3, 1
.db 1, 1, 2, 3, 1
.ends
.section ".t71_fish_diff" superfree
fish_diff:
.db 2, 2, 5, 7, 4, 3, 3, 6, 6, 6, 4, 9, 3, 3, 4, 7
.db 5, 8, 6, 5, 6
.ends
.section ".t72_shop0" superfree
shop0:
.db 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
.db 24, 25, 26, 27, 28, 174, 175, 176, 187, 177, 113, 106, 107, 108, 109, 110
.db 111, 0
.ends
.section ".t73_shop1" superfree
shop1:
.db 151, 152, 153, 154, 155, 156, 157, 158, 0
.ends
.section ".t74_shop2" superfree
shop2:
.db 155, 156, 159, 162, 164, 165, 0
.ends
.section ".t75_shop3" superfree
shop3:
.db 152, 155, 0
.ends
.section ".t76_shop4" superfree
shop4:
.db 67, 68, 63, 0
.ends
.section ".t77_shop5" superfree
shop5:
.db 6, 0
.ends
.section ".t78_shop6" superfree
shop6:
.db 29, 30, 31, 120, 121, 152, 0
.ends
.section ".t79_shop_tab" superfree
shop_tab:
.dw shop0 & $FFFF, :shop0, shop1 & $FFFF, :shop1, shop2 & $FFFF, :shop2, shop3 & $FFFF, :shop3
.dw shop4 & $FFFF, :shop4, shop5 & $FFFF, :shop5, shop6 & $FFFF, :shop6
.ends
.section ".t80_craft_rec" superfree
craft_rec:
.db 184, 67, 1, 68, 1, 0, 0, 183, 68, 1, 69, 1, 70, 1, 188, 58
.db 50, 59, 40, 63, 8, 189, 58, 30, 67, 1, 68, 1, 190, 64, 20, 59
.db 25, 0, 0
.ends
.section ".t81_cook_rec" superfree
cook_rec:
.db 160, 169, 1, 0, 0, 0, 0, 161, 169, 2, 0, 0, 0, 0, 162, 191
.db 1, 169, 1, 0, 0, 159, 84, 1, 86, 1, 0, 0, 165, 42, 1, 191
.db 1, 0, 0, 164, 255, 1, 41, 1, 0, 0, 155, 105, 2, 0, 0, 0
.db 0, 167, 104, 2, 191, 1, 169, 1, 168, 103, 1, 191, 1, 0, 0, 163
.db 49, 1, 191, 1, 169, 1, 166, 57, 1, 191, 1, 169, 1
.ends
.section ".t82_bundle_items" superfree
bundle_items:
.db 33, 34, 35, 36, 184, 3, 41, 42, 43, 44, 183, 1, 49, 50, 51, 52
.db 189, 1, 84, 89, 94, 96, 188, 2, 130, 131, 132, 133, 152, 10, 169, 170
.db 173, 176, 175, 10, 67, 68, 69, 70, 190, 1, 193, 192, 194, 195, 32, 3
.db 103, 104, 105, 92, 178, 1, 114, 117, 142, 119, 183, 2
.ends
.section ".t83_fruit_season" superfree
fruit_season:
.db 0, 1, 2, 1, 2, 2
.ends
.section ".t84_npc_marry" superfree
npc_marry:
.db 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0
.ends
.section ".t85_quest_items" superfree
quest_items:
.db 33, 34, 36, 84, 85, 130, 58, 59, 64, 63, 169, 60, 41, 43, 45, 42
.db 89, 142, 58, 59, 64, 63, 169, 60, 49, 50, 52, 102, 94, 138, 58, 59
.db 64, 63, 169, 60, 96, 97, 136, 65, 70, 148, 58, 59, 64, 63, 169, 60
.ends
.section ".d86_m7w_map" superfree
m7w_map: .incbin "build/m7w_map.bin"
m7w_map_end:
.ends
.section ".d87_m7w_chr" superfree
m7w_chr: .incbin "build/m7w_chr.bin"
m7w_chr_end:
.ends
.section ".d88_m7w_pal" superfree
m7w_pal: .incbin "build/m7w_pal.bin"
m7w_pal_end:
.ends
.section ".d89_m7l_map" superfree
m7l_map: .incbin "build/m7l_map.bin"
m7l_map_end:
.ends
.section ".d90_m7l_chr" superfree
m7l_chr: .incbin "build/m7l_chr.bin"
m7l_chr_end:
.ends
.section ".d91_m7l_pal" superfree
m7l_pal: .incbin "build/m7l_pal.bin"
m7l_pal_end:
.ends
.section ".d92_logo_chr0" superfree
logo_chr0: .incbin "build/logo_chr0.bin"
logo_chr0_end:
.ends
.section ".d93_logo_chr1" superfree
logo_chr1: .incbin "build/logo_chr1.bin"
logo_chr1_end:
.ends
.section ".d94_logo_map" superfree
logo_map: .incbin "build/logo_map.bin"
logo_map_end:
.ends
.section ".d95_logo_pal" superfree
logo_pal: .incbin "build/logo_pal.bin"
logo_pal_end:
.ends
.section ".d96_m7_hdma_ad" superfree
m7_hdma_ad: .incbin "build/m7_hdma_ad.bin"
m7_hdma_ad_end:
.ends
.section ".d97_m7_hdma_tm" superfree
m7_hdma_tm: .incbin "build/m7_hdma_tm.bin"
m7_hdma_tm_end:
.ends
.section ".t98_intro_tab" superfree
intro_tab:
.dw m7w_map & $FFFF, :m7w_map, m7w_chr & $FFFF, :m7w_chr, m7w_pal & $FFFF, :m7w_pal, m7l_map & $FFFF, :m7l_map
.dw m7l_chr & $FFFF, :m7l_chr, m7l_pal & $FFFF, :m7l_pal, logo_chr0 & $FFFF, :logo_chr0, logo_chr1 & $FFFF, :logo_chr1
.dw logo_map & $FFFF, :logo_map, logo_pal & $FFFF, :logo_pal, m7_hdma_ad & $FFFF, :m7_hdma_ad, m7_hdma_tm & $FFFF, :m7_hdma_tm
.ends
.section ".t99_museum_items" superfree
museum_items:
.db 122, 123, 124, 125, 126, 127, 128, 129, 70, 77, 78, 71, 80, 79, 72, 73
.db 81
.ends
.section ".t100_artifact_items" superfree
artifact_items:
.db 122, 123, 124, 125, 126, 127, 128, 129
.ends
.section ".t101_geode_out" superfree
geode_out:
.db 70, 70, 70, 70, 70, 70, 70, 77, 77, 77, 77, 78, 78, 78, 78, 78
.db 71, 71, 71, 71, 80, 80, 80, 79, 79, 79, 72, 72, 73, 73, 81, 59
.ends
.section ".t102_forage_beach" superfree
forage_beach:
.db 114, 115, 116, 117, 118, 119, 0
.ends
.section ".t103_forage_desert" superfree
forage_desert:
.db 120, 121, 0
.ends
.section ".t104_statue_items" superfree
statue_items:
.db 73, 72, 119, 172, 71, 179, 141, 57
.ends
.section ".t105_cart_dest" superfree
cart_dest:
.db 18, 8, 15, 5, 22, 20, 19, 16, 16, 20, 8, 5
.ends
.section ".t106_bus_dest" superfree
bus_dest:
.db 18, 18, 8, 21, 8, 8
.ends
.section ".t107_crop_fruit" superfree
crop_fruit:
.db 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0
.db 0, 0, 0, 1, 1, 0, 0, 0, 0
.ends
.section ".t108_item_fruit" superfree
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
.db 0, 0, 0, 0
.ends
.section ".d109_chr0" superfree
chr0: .incbin "build/chr0.bin"
chr0_end:
.ends
.section ".d110_chr0_pal" superfree
chr0_pal: .incbin "build/chr0_pal.bin"
chr0_pal_end:
.ends
.section ".d111_chr1" superfree
chr1: .incbin "build/chr1.bin"
chr1_end:
.ends
.section ".d112_chr1_pal" superfree
chr1_pal: .incbin "build/chr1_pal.bin"
chr1_pal_end:
.ends
.section ".d113_chr2" superfree
chr2: .incbin "build/chr2.bin"
chr2_end:
.ends
.section ".d114_chr2_pal" superfree
chr2_pal: .incbin "build/chr2_pal.bin"
chr2_pal_end:
.ends
.section ".d115_chr3" superfree
chr3: .incbin "build/chr3.bin"
chr3_end:
.ends
.section ".d116_chr3_pal" superfree
chr3_pal: .incbin "build/chr3_pal.bin"
chr3_pal_end:
.ends
.section ".d117_chr4" superfree
chr4: .incbin "build/chr4.bin"
chr4_end:
.ends
.section ".d118_chr4_pal" superfree
chr4_pal: .incbin "build/chr4_pal.bin"
chr4_pal_end:
.ends
.section ".d119_chr5" superfree
chr5: .incbin "build/chr5.bin"
chr5_end:
.ends
.section ".d120_chr5_pal" superfree
chr5_pal: .incbin "build/chr5_pal.bin"
chr5_pal_end:
.ends
.section ".d121_chr6" superfree
chr6: .incbin "build/chr6.bin"
chr6_end:
.ends
.section ".d122_chr6_pal" superfree
chr6_pal: .incbin "build/chr6_pal.bin"
chr6_pal_end:
.ends
.section ".d123_chr7" superfree
chr7: .incbin "build/chr7.bin"
chr7_end:
.ends
.section ".d124_chr7_pal" superfree
chr7_pal: .incbin "build/chr7_pal.bin"
chr7_pal_end:
.ends
.section ".d125_chr8" superfree
chr8: .incbin "build/chr8.bin"
chr8_end:
.ends
.section ".d126_chr8_pal" superfree
chr8_pal: .incbin "build/chr8_pal.bin"
chr8_pal_end:
.ends
.section ".d127_chr9" superfree
chr9: .incbin "build/chr9.bin"
chr9_end:
.ends
.section ".d128_chr9_pal" superfree
chr9_pal: .incbin "build/chr9_pal.bin"
chr9_pal_end:
.ends
.section ".d129_chr10" superfree
chr10: .incbin "build/chr10.bin"
chr10_end:
.ends
.section ".d130_chr10_pal" superfree
chr10_pal: .incbin "build/chr10_pal.bin"
chr10_pal_end:
.ends
.section ".d131_chr11" superfree
chr11: .incbin "build/chr11.bin"
chr11_end:
.ends
.section ".d132_chr11_pal" superfree
chr11_pal: .incbin "build/chr11_pal.bin"
chr11_pal_end:
.ends
.section ".d133_chr12" superfree
chr12: .incbin "build/chr12.bin"
chr12_end:
.ends
.section ".d134_chr12_pal" superfree
chr12_pal: .incbin "build/chr12_pal.bin"
chr12_pal_end:
.ends
.section ".d135_chr13" superfree
chr13: .incbin "build/chr13.bin"
chr13_end:
.ends
.section ".d136_chr13_pal" superfree
chr13_pal: .incbin "build/chr13_pal.bin"
chr13_pal_end:
.ends
.section ".d137_chr14" superfree
chr14: .incbin "build/chr14.bin"
chr14_end:
.ends
.section ".d138_chr14_pal" superfree
chr14_pal: .incbin "build/chr14_pal.bin"
chr14_pal_end:
.ends
.section ".d139_chr15" superfree
chr15: .incbin "build/chr15.bin"
chr15_end:
.ends
.section ".d140_chr15_pal" superfree
chr15_pal: .incbin "build/chr15_pal.bin"
chr15_pal_end:
.ends
.section ".d141_chr16" superfree
chr16: .incbin "build/chr16.bin"
chr16_end:
.ends
.section ".d142_chr16_pal" superfree
chr16_pal: .incbin "build/chr16_pal.bin"
chr16_pal_end:
.ends
.section ".d143_chr17" superfree
chr17: .incbin "build/chr17.bin"
chr17_end:
.ends
.section ".d144_chr17_pal" superfree
chr17_pal: .incbin "build/chr17_pal.bin"
chr17_pal_end:
.ends
.section ".t145_chr_tab" superfree
chr_tab:
.dw chr0 & $FFFF, :chr0, chr1 & $FFFF, :chr1, chr2 & $FFFF, :chr2, chr3 & $FFFF, :chr3
.dw chr4 & $FFFF, :chr4, chr5 & $FFFF, :chr5, chr6 & $FFFF, :chr6, chr7 & $FFFF, :chr7
.dw chr8 & $FFFF, :chr8, chr9 & $FFFF, :chr9, chr10 & $FFFF, :chr10, chr11 & $FFFF, :chr11
.dw chr12 & $FFFF, :chr12, chr13 & $FFFF, :chr13, chr14 & $FFFF, :chr14, chr15 & $FFFF, :chr15
.dw chr16 & $FFFF, :chr16, chr17 & $FFFF, :chr17
.ends
.section ".t146_chr_pal_tab" superfree
chr_pal_tab:
.dw chr0_pal & $FFFF, :chr0_pal, chr1_pal & $FFFF, :chr1_pal, chr2_pal & $FFFF, :chr2_pal, chr3_pal & $FFFF, :chr3_pal
.dw chr4_pal & $FFFF, :chr4_pal, chr5_pal & $FFFF, :chr5_pal, chr6_pal & $FFFF, :chr6_pal, chr7_pal & $FFFF, :chr7_pal
.dw chr8_pal & $FFFF, :chr8_pal, chr9_pal & $FFFF, :chr9_pal, chr10_pal & $FFFF, :chr10_pal, chr11_pal & $FFFF, :chr11_pal
.dw chr12_pal & $FFFF, :chr12_pal, chr13_pal & $FFFF, :chr13_pal, chr14_pal & $FFFF, :chr14_pal, chr15_pal & $FFFF, :chr15_pal
.dw chr16_pal & $FFFF, :chr16_pal, chr17_pal & $FFFF, :chr17_pal
.ends
.section ".d147_farmer0" superfree
farmer0: .incbin "build/farmer0.bin"
farmer0_end:
.ends
.section ".d148_farmer1" superfree
farmer1: .incbin "build/farmer1.bin"
farmer1_end:
.ends
.section ".d149_farmer2" superfree
farmer2: .incbin "build/farmer2.bin"
farmer2_end:
.ends
.section ".d150_farmer3" superfree
farmer3: .incbin "build/farmer3.bin"
farmer3_end:
.ends
.section ".d151_farmer4" superfree
farmer4: .incbin "build/farmer4.bin"
farmer4_end:
.ends
.section ".d152_farmer5" superfree
farmer5: .incbin "build/farmer5.bin"
farmer5_end:
.ends
.section ".d153_farmer6" superfree
farmer6: .incbin "build/farmer6.bin"
farmer6_end:
.ends
.section ".d154_farmer7" superfree
farmer7: .incbin "build/farmer7.bin"
farmer7_end:
.ends
.section ".d155_farmer8" superfree
farmer8: .incbin "build/farmer8.bin"
farmer8_end:
.ends
.section ".d156_farmer9" superfree
farmer9: .incbin "build/farmer9.bin"
farmer9_end:
.ends
.section ".d157_farmer10" superfree
farmer10: .incbin "build/farmer10.bin"
farmer10_end:
.ends
.section ".d158_farmer11" superfree
farmer11: .incbin "build/farmer11.bin"
farmer11_end:
.ends
.section ".d159_kid0" superfree
kid0: .incbin "build/kid0.bin"
kid0_end:
.ends
.section ".d160_kid1" superfree
kid1: .incbin "build/kid1.bin"
kid1_end:
.ends
.section ".d161_kid2" superfree
kid2: .incbin "build/kid2.bin"
kid2_end:
.ends
.section ".d162_kid3" superfree
kid3: .incbin "build/kid3.bin"
kid3_end:
.ends
.section ".d163_kid4" superfree
kid4: .incbin "build/kid4.bin"
kid4_end:
.ends
.section ".d164_kid5" superfree
kid5: .incbin "build/kid5.bin"
kid5_end:
.ends
.section ".d165_kid6" superfree
kid6: .incbin "build/kid6.bin"
kid6_end:
.ends
.section ".d166_kid7" superfree
kid7: .incbin "build/kid7.bin"
kid7_end:
.ends
.section ".d167_kid8" superfree
kid8: .incbin "build/kid8.bin"
kid8_end:
.ends
.section ".d168_kid9" superfree
kid9: .incbin "build/kid9.bin"
kid9_end:
.ends
.section ".d169_kid10" superfree
kid10: .incbin "build/kid10.bin"
kid10_end:
.ends
.section ".d170_kid11" superfree
kid11: .incbin "build/kid11.bin"
kid11_end:
.ends
.section ".t171_kid_tab" superfree
kid_tab:
.dw kid0 & $FFFF, :kid0, kid1 & $FFFF, :kid1, kid2 & $FFFF, :kid2, kid3 & $FFFF, :kid3
.dw kid4 & $FFFF, :kid4, kid5 & $FFFF, :kid5, kid6 & $FFFF, :kid6, kid7 & $FFFF, :kid7
.dw kid8 & $FFFF, :kid8, kid9 & $FFFF, :kid9, kid10 & $FFFF, :kid10, kid11 & $FFFF, :kid11
.ends
.section ".d172_babies" superfree
babies: .incbin "build/babies.bin"
babies_end:
.ends
.section ".t173_babies_ptr" superfree
babies_ptr:
.dw babies & $FFFF, :babies
.ends
.section ".t174_farmer_tab" superfree
farmer_tab:
.dw farmer0 & $FFFF, :farmer0, farmer1 & $FFFF, :farmer1, farmer2 & $FFFF, :farmer2, farmer3 & $FFFF, :farmer3
.dw farmer4 & $FFFF, :farmer4, farmer5 & $FFFF, :farmer5, farmer6 & $FFFF, :farmer6, farmer7 & $FFFF, :farmer7
.dw farmer8 & $FFFF, :farmer8, farmer9 & $FFFF, :farmer9, farmer10 & $FFFF, :farmer10, farmer11 & $FFFF, :farmer11
.ends
.section ".d175_ffarm0" superfree
ffarm0: .incbin "build/ffarm0.bin"
ffarm0_end:
.ends
.section ".d176_ffarm1" superfree
ffarm1: .incbin "build/ffarm1.bin"
ffarm1_end:
.ends
.section ".d177_ffarm2" superfree
ffarm2: .incbin "build/ffarm2.bin"
ffarm2_end:
.ends
.section ".d178_ffarm3" superfree
ffarm3: .incbin "build/ffarm3.bin"
ffarm3_end:
.ends
.section ".d179_ffarm4" superfree
ffarm4: .incbin "build/ffarm4.bin"
ffarm4_end:
.ends
.section ".d180_ffarm5" superfree
ffarm5: .incbin "build/ffarm5.bin"
ffarm5_end:
.ends
.section ".d181_ffarm6" superfree
ffarm6: .incbin "build/ffarm6.bin"
ffarm6_end:
.ends
.section ".d182_ffarm7" superfree
ffarm7: .incbin "build/ffarm7.bin"
ffarm7_end:
.ends
.section ".d183_ffarm8" superfree
ffarm8: .incbin "build/ffarm8.bin"
ffarm8_end:
.ends
.section ".d184_ffarm9" superfree
ffarm9: .incbin "build/ffarm9.bin"
ffarm9_end:
.ends
.section ".d185_ffarm10" superfree
ffarm10: .incbin "build/ffarm10.bin"
ffarm10_end:
.ends
.section ".d186_ffarm11" superfree
ffarm11: .incbin "build/ffarm11.bin"
ffarm11_end:
.ends
.section ".t187_fight_farm" superfree
fight_farm:
.dw ffarm0 & $FFFF, :ffarm0, ffarm1 & $FFFF, :ffarm1, ffarm2 & $FFFF, :ffarm2, ffarm3 & $FFFF, :ffarm3
.dw ffarm4 & $FFFF, :ffarm4, ffarm5 & $FFFF, :ffarm5, ffarm6 & $FFFF, :ffarm6, ffarm7 & $FFFF, :ffarm7
.dw ffarm8 & $FFFF, :ffarm8, ffarm9 & $FFFF, :ffarm9, ffarm10 & $FFFF, :ffarm10, ffarm11 & $FFFF, :ffarm11
.ends
.section ".d188_fnpc0" superfree
fnpc0: .incbin "build/fnpc0.bin"
fnpc0_end:
.ends
.section ".d189_fnpc1" superfree
fnpc1: .incbin "build/fnpc1.bin"
fnpc1_end:
.ends
.section ".d190_fnpc2" superfree
fnpc2: .incbin "build/fnpc2.bin"
fnpc2_end:
.ends
.section ".d191_fnpc3" superfree
fnpc3: .incbin "build/fnpc3.bin"
fnpc3_end:
.ends
.section ".d192_fnpc4" superfree
fnpc4: .incbin "build/fnpc4.bin"
fnpc4_end:
.ends
.section ".t193_fight_npc" superfree
fight_npc:
.dw fnpc0 & $FFFF, :fnpc0, fnpc1 & $FFFF, :fnpc1, fnpc2 & $FFFF, :fnpc2, fnpc3 & $FFFF, :fnpc3
.dw fnpc4 & $FFFF, :fnpc4
.ends
.section ".t194_fight_chr" superfree
fight_chr:
.db 5, 13, 15, 11, 17
.ends
.section ".t195_fight_who" superfree
fight_who:
.db 2, 10, 12, 8, 15
.ends
.section ".t196_look_skin" superfree
look_skin:
.dw 26527, 22302, 20254, 16027, 12856, 10676, 9617, 7470
.ends
.section ".t197_look_hair" superfree
look_hair:
.dw 5425, 4300, 5253, 3139, 13118, 8858, 5465, 4340
.dw 7570, 5422, 30620, 25335, 23102, 18873, 28204, 23976
.ends
.section ".t198_look_shirt" superfree
look_shirt:
.dw 10587, 7414, 12940, 9704, 28202, 22951, 13118, 8858
.dw 28119, 21841, 26303, 22043, 30686, 26425, 10504, 7366
.ends
.section ".t199_look_fixed" superfree
look_fixed:
.dw 9418, 18792, 14598, 7469, 31743, 16189, 11929, 22175
.dw 10473
.ends
.section ".d200_animals" superfree
animals: .incbin "build/animals.bin"
animals_end:
.ends
.section ".d201_animal_pal" superfree
animal_pal: .incbin "build/animal_pal.bin"
animal_pal_end:
.ends
.section ".t202_animals_ptr" superfree
animals_ptr:
.dw animals & $FFFF, :animals, animal_pal & $FFFF, :animal_pal
.ends
.section ".t203_npc_chr" superfree
npc_chr:
.db 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 3, 17
.ends
.section ".t204_npc_name" superfree
npc_name:
.dw 196, 216, 236, 256, 276, 296, 316, 336
.dw 356, 376, 396, 416, 436, 456, 476, 496
.ends
.section ".t205_npc_bday" superfree
npc_bday:
.db 0, 12, 2, 3, 1, 20, 3, 7, 1, 9, 0, 25, 2, 18, 3, 21
.db 1, 2, 0, 4, 2, 26, 3, 14, 0, 18, 1, 14, 3, 2, 2, 28
.ends
.section ".t206_npc_sched" superfree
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
.ends
.section ".t207_npc_almanac" superfree
npc_almanac:
.dw 197, 217, 237, 257, 277, 297, 317, 337
.dw 357, 377, 397, 417, 437, 457, 477, 497
.ends
.section ".t208_npc_love" superfree
npc_love:
.db 163, 85, 173, 69, 165, 92, 152, 156, 44, 73, 71, 40, 158, 38, 70, 164
.db 35, 37, 170, 42, 176, 133, 141, 155, 194, 45, 72, 155, 161, 99, 69, 68
.db 89, 58, 162, 44, 93, 163, 71, 48, 90, 72, 155, 165, 40, 166, 42, 194
.ends
.section ".t209_npc_like" superfree
npc_like:
.db 169, 171, 40, 58, 34, 155, 157, 153, 38, 155, 43, 53, 157, 48, 87, 41
.db 169, 42, 47, 169, 49, 130, 135, 154, 53, 41, 193, 159, 169, 43, 67, 63
.db 154, 61, 59, 165, 155, 53, 153, 40, 44, 193, 169, 102, 193, 154, 156, 49
.ends
.section ".t210_npc_hate" superfree
npc_hate:
.db 151, 59, 0, 96, 62, 0, 36, 60, 0, 154, 59, 0, 155, 36, 0, 151
.db 152, 0, 157, 158, 0, 40, 48, 0, 84, 62, 0, 152, 151, 0, 40, 85
.db 0, 60, 158, 0, 62, 37, 0, 63, 59, 0, 152, 63, 0, 85, 40, 0
.ends
.section ".t211_ln_intro" superfree
ln_intro:
.dw 198, 218, 238, 258, 278, 298, 318, 338
.dw 358, 378, 398, 418, 438, 458, 478, 498
.ends
.section ".t212_ln_chat" superfree
ln_chat:
.dw 199, 200, 201, 202, 203, 219, 220, 221
.dw 222, 223, 239, 240, 241, 242, 243, 259
.dw 260, 261, 262, 263, 279, 280, 281, 282
.dw 283, 299, 300, 301, 302, 303, 319, 320
.dw 321, 322, 323, 339, 340, 341, 342, 343
.dw 359, 360, 361, 362, 363, 379, 380, 381
.dw 382, 383, 399, 400, 401, 402, 403, 419
.dw 420, 421, 422, 423, 439, 440, 441, 442
.dw 443, 459, 460, 461, 462, 463, 479, 480
.dw 481, 482, 483, 499, 500, 501, 502, 503
.ends
.section ".t213_ln_season" superfree
ln_season:
.dw 204, 205, 206, 207, 224, 225, 226, 227
.dw 244, 245, 246, 247, 264, 265, 266, 267
.dw 284, 285, 286, 287, 304, 305, 306, 307
.dw 324, 325, 326, 327, 344, 345, 346, 347
.dw 364, 365, 366, 367, 384, 385, 386, 387
.dw 404, 405, 406, 407, 424, 425, 426, 427
.dw 444, 445, 446, 447, 464, 465, 466, 467
.dw 484, 485, 486, 487, 504, 505, 506, 507
.ends
.section ".t214_ln_hearts" superfree
ln_hearts:
.dw 208, 209, 210, 211, 228, 229, 230, 231
.dw 248, 249, 250, 251, 268, 269, 270, 271
.dw 288, 289, 290, 291, 308, 309, 310, 311
.dw 328, 329, 330, 331, 348, 349, 350, 351
.dw 368, 369, 370, 371, 388, 389, 390, 391
.dw 408, 409, 410, 411, 428, 429, 430, 431
.dw 448, 449, 450, 451, 468, 469, 470, 471
.dw 488, 489, 490, 491, 508, 509, 510, 511
.ends
.section ".t215_ln_love" superfree
ln_love:
.dw 212, 232, 252, 272, 292, 312, 332, 352
.dw 372, 392, 412, 432, 452, 472, 492, 512
.ends
.section ".t216_ln_like" superfree
ln_like:
.dw 213, 233, 253, 273, 293, 313, 333, 353
.dw 373, 393, 413, 433, 453, 473, 493, 513
.ends
.section ".t217_ln_meh" superfree
ln_meh:
.dw 214, 234, 254, 274, 294, 314, 334, 354
.dw 374, 394, 414, 434, 454, 474, 494, 514
.ends
.section ".t218_ln_hate" superfree
ln_hate:
.dw 215, 235, 255, 275, 295, 315, 335, 355
.dw 375, 395, 415, 435, 455, 475, 495, 515
.ends
.section ".t219_sign_text" superfree
sign_text:
.dw 516, 517, 518, 519, 520, 521, 522, 523
.dw 524, 525, 526, 527, 528, 529
.ends
.section ".t220_pig_names" superfree
pig_names:
.dw 791, 792, 793, 794, 795, 796, 797, 798
.dw 799, 800, 801, 802, 803, 804, 805, 806
.ends
.section ".t221_weather_text" superfree
weather_text:
.dw 807, 808, 809, 810
.ends
.section ".t222_season_text" superfree
season_text:
.dw 811, 812, 813, 814
.ends
.section ".t223_day_text" superfree
day_text:
.dw 815, 816, 817, 818, 819, 820, 821
.ends
.section ".t224_bundle_name" superfree
bundle_name:
.dw 890, 891, 892, 893, 894, 895, 896, 897
.dw 934, 904
.ends
.section ".d225_text_blob" superfree
text_blob: .incbin "build/text_blob.bin"
text_blob_end:
.ends
.section ".d226_text_blob1" superfree
text_blob1: .incbin "build/text_blob1.bin"
text_blob1_end:
.ends
.section ".t227_text_off" superfree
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
.dw 1884, 1892, 1896, 1901, 1907, 1919, 2068, 2198
.dw 2272, 2349, 2424, 2494, 2569, 2632, 2684, 2737
.dw 2810, 2874, 2952, 3020, 3099, 3158, 3202, 3228
.dw 3270, 3276, 3413, 3496, 3565, 3629, 3693, 3769
.dw 3843, 3893, 3943, 3989, 4038, 4116, 4190, 4262
.dw 4334, 4377, 4397, 4423, 4465, 4472, 4592, 4747
.dw 4819, 4887, 4968, 5038, 5105, 5168, 5224, 5281
.dw 5335, 5413, 5489, 5539, 5608, 5675, 5699, 5742
.dw 5794, 5798, 5943, 6061, 6138, 6185, 6255, 6322
.dw 6401, 6458, 6505, 6551, 6597, 6676, 6745, 6808
.dw 6870, 6901, 6922, 6942, 6988, 6994, 7168, 7248
.dw 7318, 7381, 7450, 7522, 7590, 7637, 7691, 7745
.dw 7789, 7853, 7902, 7975, 8041, 8085, 8101, 8119
.dw 8139, 8144, 8317, 8458, 8502, 8547, 8620, 8692
.dw 8763, 8798, 8845, 8879, 8924, 8959, 9025, 9085
.dw 9135, 9179, 9198, 9215, 9240, 9248, 9354, 9431
.dw 9483, 9542, 9614, 9687, 9756, 9796, 9842, 9867
.dw 9905, 9963, 10015, 10077, 10121, 10163, 10177, 10189
.dw 10220, 10228, 10371, 10504, 10575, 10616, 10684, 10742
.dw 10806, 10855, 10884, 10916, 10960, 11005, 11067, 11133
.dw 11200, 11240, 11258, 11271, 11297, 11302, 11411, 11492
.dw 11565, 11627, 11686, 11748, 11794, 11821, 11851, 11879
.dw 11910, 11968, 12036, 12109, 12173, 12200, 12220, 12230
.dw 12247, 12258, 12403, 12479, 12515, 12582, 12632, 12673
.dw 12742, 12775, 12794, 12814, 12852, 12899, 12947, 13001
.dw 13048, 13069, 13082, 13097, 13118, 13125, 13242, 13312
.dw 13390, 13441, 13486, 13536, 13586, 13611, 13636, 13669
.dw 13716, 13764, 13813, 13871, 13901, 13921, 13938, 13943
.dw 13958, 13963, 14106, 14187, 14239, 14288, 14333, 14379
.dw 14420, 14437, 14466, 14496, 14529, 14591, 14639, 14682
.dw 14708, 14729, 14744, 14750, 14756, 14762, 14871, 14940
.dw 14991, 15042, 15086, 15135, 15187, 15229, 15253, 15279
.dw 15305, 15342, 15395, 15441, 15466, 15483, 15497, 15508
.dw 15522, 15527, 15633, 15703, 15758, 15808, 15856, 15908
.dw 15962, 15986, 16010, 16037, 16068, 16139, 16187, 16238
.dw 16287, 16318, 16330, 16342, 16351, 16364, 16487, 16608
.dw 16748, 16877, 16983, 17112, 17244, 17341, 17426, 17530
.dw 17612, 17722, 17835, 17940, 18048, 18095, 18121, 18157
.dw 18196, 18204, 18316, 18389, 18434, 18479, 18518, 18560
.dw 18611, 18637, 18683, 18700, 18713, 18743, 18788, 18835
.dw 18887, 18911, 18920, 18924, 18945, 18946, 19019, 19087
.dw 19158, 19204, 19253, 19309, 19372, 19430, 19484, 19542
.dw 19607, 19671, 19741, 19758, 19815, 19837, 19856, 19880
.dw 19902, 19959, 20001, 20041, 20059, 20079, 20102, 20171
.dw 20209, 20245, 20287, 20340, 20375, 20438, 20497, 20570
.dw 20616, 20657, 20676, 20699, 20719, 20750, 20763, 20783
.dw 20799, 20814, 20965, 20999, 21037, 21117, 21138, 21162
.dw 21185, 21238, 21294, 21364, 21427, 21460, 21496, 21513
.dw 21601, 21662, 21709, 21767, 21966, 22000, 22015, 22076
.dw 22142, 22196, 22216, 22254, 22300, 22339, 22377, 22436
.dw 22504, 22526, 22569, 22615, 22673, 22733, 22796, 22841
.dw 22944, 22974, 23014, 23070, 23115, 23122, 23146, 23161
.dw 23249, 23293, 23364, 23401, 23446, 23519, 23545, 23585
.dw 23635, 23716, 23796, 23838, 23878, 23911, 23954, 24013
.dw 24045, 24099, 24133, 24211, 24251, 24292, 24340, 24354
.dw 24386, 24423, 24449, 24493, 24513, 24537, 24592, 24646
.dw 24699, 24756, 24785, 24836, 24927, 24997, 25085, 25151
.dw 25273, 25283, 25408, 25488, 25532, 25565, 25601, 25681
.dw 25764, 25849, 25895, 25969, 26063, 26145, 26231, 26303
.dw 26396, 26421, 26492, 26554, 26587, 26683, 26738, 26791
.dw 26856, 26888, 26932, 26983, 27019, 27074, 27141, 27214
.dw 27273, 27290, 27390, 27482, 27558, 27638, 27727, 27797
.dw 27853, 27898, 27940, 28003, 28033, 28078, 28141, 28202
.dw 28245, 28331, 28379, 28418, 28587, 28627, 28676, 28728
.dw 28784, 28868, 28910, 28943, 29136, 29203, 29274, 29364
.dw 29424, 29486, 29549, 29609, 29672, 29762, 29803, 29848
.dw 29895, 29952, 30011, 30067, 30162, 30202, 30263, 30293
.dw 30326, 30404, 30468, 30549, 30645, 30661, 30686, 30711
.dw 30730, 30750, 30788, 30819, 30914, 30949, 30984, 31065
.dw 31148, 31239, 31317, 31405, 31510, 31615, 31713, 31809
.dw 32768, 31906, 32876, 32970, 32988, 33012, 33139, 33217
.dw 33261, 33329, 33416, 33504, 33564, 33609, 33645, 33700
.dw 33722, 33738, 33790, 33876, 33898, 33988, 34027, 34042
.dw 34071, 34083, 34094, 34160, 34208, 34259, 34317, 34340
.dw 34380, 34424, 34439, 34445, 34573, 34695, 34819, 34947
.dw 34955, 34962, 34969, 34977, 34983, 34990, 34998, 35005
.dw 35011, 35016, 35021, 35028, 35037, 35046, 35051, 35058
.dw 35071, 35085, 35100, 35106, 35113, 35120, 35125, 35132
.dw 35136, 35140, 35144, 35148, 35152, 35156, 35160, 35183
.dw 35200, 35229, 35233, 35236, 35240, 35245, 35251, 35256
.dw 35261, 35267, 35272, 35277, 35281, 35286, 35295, 35304
.dw 35309, 35316, 35320, 35325, 35329, 35337, 35346, 35355
.dw 35364, 35373, 35382, 35391, 35396, 35401, 35405, 35410
.dw 35421, 35426, 35432, 35439, 35445, 35451, 35456, 35462
.dw 35467, 35476, 35482, 35493, 35497, 35514, 35529, 35541
.dw 35550, 35560, 35565, 35573, 35594, 35609, 35615, 35620
.dw 35628, 35634, 35641, 35646, 35651, 35659, 35667, 35671
.dw 35684, 35688, 35696, 35709, 35722, 35733, 35742, 35750
.dw 35759, 35766, 35775, 35780, 35785, 35794, 35799, 35812
.dw 35818, 35831, 35839, 35848, 35855, 35863, 35870, 35877
.dw 35880, 35888, 35895, 35906, 35913, 35922, 35931, 35940
.dw 35949, 35959, 35966, 35973, 35979, 35982, 35986, 35991
.dw 35996, 36004, 36012, 36017, 36029, 36038, 36046, 36055
.ends
.section ".d228_font" superfree
font: .incbin "build/font.bin"
font_end:
.ends
.section ".t229_font_ptr" superfree
font_ptr:
.dw font & $FFFF, :font
.ends
.section ".d230_text_pal" superfree
text_pal: .incbin "build/text_pal.bin"
text_pal_end:
.ends
.section ".t231_text_pal_ptr" superfree
text_pal_ptr:
.dw text_pal & $FFFF, :text_pal
.ends
.section ".t232_text_blob_ptr" superfree
text_blob_ptr:
.dw text_blob & $FFFF, :text_blob, text_blob1 & $FFFF, :text_blob1
.ends
