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
.dw 19936, 8224, 7904, 3168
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
.section ".d22_area0" superfree
area0: .incbin "build/area0.bin"
area0_end:
.ends
.section ".d23_area1" superfree
area1: .incbin "build/area1.bin"
area1_end:
.ends
.section ".d24_area2" superfree
area2: .incbin "build/area2.bin"
area2_end:
.ends
.section ".d25_area3" superfree
area3: .incbin "build/area3.bin"
area3_end:
.ends
.section ".d26_area4" superfree
area4: .incbin "build/area4.bin"
area4_end:
.ends
.section ".d27_area5" superfree
area5: .incbin "build/area5.bin"
area5_end:
.ends
.section ".d28_area6" superfree
area6: .incbin "build/area6.bin"
area6_end:
.ends
.section ".d29_area7" superfree
area7: .incbin "build/area7.bin"
area7_end:
.ends
.section ".d30_area8" superfree
area8: .incbin "build/area8.bin"
area8_end:
.ends
.section ".d31_area9" superfree
area9: .incbin "build/area9.bin"
area9_end:
.ends
.section ".d32_area10" superfree
area10: .incbin "build/area10.bin"
area10_end:
.ends
.section ".d33_area11" superfree
area11: .incbin "build/area11.bin"
area11_end:
.ends
.section ".d34_area12" superfree
area12: .incbin "build/area12.bin"
area12_end:
.ends
.section ".d35_area13" superfree
area13: .incbin "build/area13.bin"
area13_end:
.ends
.section ".d36_area14" superfree
area14: .incbin "build/area14.bin"
area14_end:
.ends
.section ".d37_area15" superfree
area15: .incbin "build/area15.bin"
area15_end:
.ends
.section ".d38_area16" superfree
area16: .incbin "build/area16.bin"
area16_end:
.ends
.section ".d39_area17" superfree
area17: .incbin "build/area17.bin"
area17_end:
.ends
.section ".d40_area18" superfree
area18: .incbin "build/area18.bin"
area18_end:
.ends
.section ".t41_area_tab" superfree
area_tab:
.dw area0 & $FFFF, :area0, area1 & $FFFF, :area1, area2 & $FFFF, :area2, area3 & $FFFF, :area3
.dw area4 & $FFFF, :area4, area5 & $FFFF, :area5, area6 & $FFFF, :area6, area7 & $FFFF, :area7
.dw area8 & $FFFF, :area8, area9 & $FFFF, :area9, area10 & $FFFF, :area10, area11 & $FFFF, :area11
.dw area12 & $FFFF, :area12, area13 & $FFFF, :area13, area14 & $FFFF, :area14, area15 & $FFFF, :area15
.dw area16 & $FFFF, :area16, area17 & $FFFF, :area17, area18 & $FFFF, :area18
.ends
.section ".d42_m7hS0" superfree
m7S_0: .incbin "build/m7hS0.bin" SKIP 0 READ 310
m7S_1: .incbin "build/m7hS0.bin" SKIP 310 READ 310
m7S_2: .incbin "build/m7hS0.bin" SKIP 620 READ 310
m7S_3: .incbin "build/m7hS0.bin" SKIP 930 READ 310
m7S_4: .incbin "build/m7hS0.bin" SKIP 1240 READ 310
m7S_5: .incbin "build/m7hS0.bin" SKIP 1550 READ 310
m7S_6: .incbin "build/m7hS0.bin" SKIP 1860 READ 310
m7S_7: .incbin "build/m7hS0.bin" SKIP 2170 READ 310
m7S_8: .incbin "build/m7hS0.bin" SKIP 2480 READ 310
m7S_9: .incbin "build/m7hS0.bin" SKIP 2790 READ 310
m7S_10: .incbin "build/m7hS0.bin" SKIP 3100 READ 310
m7S_11: .incbin "build/m7hS0.bin" SKIP 3410 READ 310
m7S_12: .incbin "build/m7hS0.bin" SKIP 3720 READ 310
m7S_13: .incbin "build/m7hS0.bin" SKIP 4030 READ 310
m7S_14: .incbin "build/m7hS0.bin" SKIP 4340 READ 310
m7S_15: .incbin "build/m7hS0.bin" SKIP 4650 READ 310
m7S_16: .incbin "build/m7hS0.bin" SKIP 4960 READ 310
m7S_17: .incbin "build/m7hS0.bin" SKIP 5270 READ 310
m7S_18: .incbin "build/m7hS0.bin" SKIP 5580 READ 310
m7S_19: .incbin "build/m7hS0.bin" SKIP 5890 READ 310
m7S_20: .incbin "build/m7hS0.bin" SKIP 6200 READ 310
m7S_21: .incbin "build/m7hS0.bin" SKIP 6510 READ 310
m7S_22: .incbin "build/m7hS0.bin" SKIP 6820 READ 310
m7S_23: .incbin "build/m7hS0.bin" SKIP 7130 READ 310
m7S_24: .incbin "build/m7hS0.bin" SKIP 7440 READ 310
m7S_25: .incbin "build/m7hS0.bin" SKIP 7750 READ 310
m7S_26: .incbin "build/m7hS0.bin" SKIP 8060 READ 310
m7S_27: .incbin "build/m7hS0.bin" SKIP 8370 READ 310
m7S_28: .incbin "build/m7hS0.bin" SKIP 8680 READ 310
m7S_29: .incbin "build/m7hS0.bin" SKIP 8990 READ 310
m7S_30: .incbin "build/m7hS0.bin" SKIP 9300 READ 310
m7S_31: .incbin "build/m7hS0.bin" SKIP 9610 READ 310
m7S_32: .incbin "build/m7hS0.bin" SKIP 9920 READ 310
m7S_33: .incbin "build/m7hS0.bin" SKIP 10230 READ 310
m7S_34: .incbin "build/m7hS0.bin" SKIP 10540 READ 310
m7S_35: .incbin "build/m7hS0.bin" SKIP 10850 READ 310
m7S_36: .incbin "build/m7hS0.bin" SKIP 11160 READ 310
m7S_37: .incbin "build/m7hS0.bin" SKIP 11470 READ 310
m7S_38: .incbin "build/m7hS0.bin" SKIP 11780 READ 310
m7S_39: .incbin "build/m7hS0.bin" SKIP 12090 READ 310
m7S_40: .incbin "build/m7hS0.bin" SKIP 12400 READ 310
m7S_41: .incbin "build/m7hS0.bin" SKIP 12710 READ 310
m7S_42: .incbin "build/m7hS0.bin" SKIP 13020 READ 310
m7S_43: .incbin "build/m7hS0.bin" SKIP 13330 READ 310
m7S_44: .incbin "build/m7hS0.bin" SKIP 13640 READ 310
m7S_45: .incbin "build/m7hS0.bin" SKIP 13950 READ 310
m7S_46: .incbin "build/m7hS0.bin" SKIP 14260 READ 310
m7S_47: .incbin "build/m7hS0.bin" SKIP 14570 READ 310
m7S_48: .incbin "build/m7hS0.bin" SKIP 14880 READ 310
m7S_49: .incbin "build/m7hS0.bin" SKIP 15190 READ 310
m7S_50: .incbin "build/m7hS0.bin" SKIP 15500 READ 310
m7S_51: .incbin "build/m7hS0.bin" SKIP 15810 READ 310
m7S_52: .incbin "build/m7hS0.bin" SKIP 16120 READ 310
m7S_53: .incbin "build/m7hS0.bin" SKIP 16430 READ 310
m7S_54: .incbin "build/m7hS0.bin" SKIP 16740 READ 310
m7S_55: .incbin "build/m7hS0.bin" SKIP 17050 READ 310
m7S_56: .incbin "build/m7hS0.bin" SKIP 17360 READ 310
m7S_57: .incbin "build/m7hS0.bin" SKIP 17670 READ 310
m7S_58: .incbin "build/m7hS0.bin" SKIP 17980 READ 310
m7S_59: .incbin "build/m7hS0.bin" SKIP 18290 READ 310
m7S_60: .incbin "build/m7hS0.bin" SKIP 18600 READ 310
m7S_61: .incbin "build/m7hS0.bin" SKIP 18910 READ 310
m7S_62: .incbin "build/m7hS0.bin" SKIP 19220 READ 310
m7S_63: .incbin "build/m7hS0.bin" SKIP 19530 READ 310
m7S_64: .incbin "build/m7hS0.bin" SKIP 19840 READ 310
m7S_65: .incbin "build/m7hS0.bin" SKIP 20150 READ 310
m7S_66: .incbin "build/m7hS0.bin" SKIP 20460 READ 310
m7S_67: .incbin "build/m7hS0.bin" SKIP 20770 READ 310
m7S_68: .incbin "build/m7hS0.bin" SKIP 21080 READ 310
m7S_69: .incbin "build/m7hS0.bin" SKIP 21390 READ 310
m7S_70: .incbin "build/m7hS0.bin" SKIP 21700 READ 310
m7S_71: .incbin "build/m7hS0.bin" SKIP 22010 READ 310
m7S_72: .incbin "build/m7hS0.bin" SKIP 22320 READ 310
m7S_73: .incbin "build/m7hS0.bin" SKIP 22630 READ 310
m7S_74: .incbin "build/m7hS0.bin" SKIP 22940 READ 310
m7S_75: .incbin "build/m7hS0.bin" SKIP 23250 READ 310
m7S_76: .incbin "build/m7hS0.bin" SKIP 23560 READ 310
m7S_77: .incbin "build/m7hS0.bin" SKIP 23870 READ 310
m7S_78: .incbin "build/m7hS0.bin" SKIP 24180 READ 310
m7S_79: .incbin "build/m7hS0.bin" SKIP 24490 READ 310
m7S_80: .incbin "build/m7hS0.bin" SKIP 24800 READ 310
m7S_81: .incbin "build/m7hS0.bin" SKIP 25110 READ 310
m7S_82: .incbin "build/m7hS0.bin" SKIP 25420 READ 310
m7S_83: .incbin "build/m7hS0.bin" SKIP 25730 READ 310
m7S_84: .incbin "build/m7hS0.bin" SKIP 26040 READ 310
m7S_85: .incbin "build/m7hS0.bin" SKIP 26350 READ 310
m7S_86: .incbin "build/m7hS0.bin" SKIP 26660 READ 310
m7S_87: .incbin "build/m7hS0.bin" SKIP 26970 READ 310
m7S_88: .incbin "build/m7hS0.bin" SKIP 27280 READ 310
m7S_89: .incbin "build/m7hS0.bin" SKIP 27590 READ 310
m7S_90: .incbin "build/m7hS0.bin" SKIP 27900 READ 310
m7S_91: .incbin "build/m7hS0.bin" SKIP 28210 READ 310
m7S_92: .incbin "build/m7hS0.bin" SKIP 28520 READ 310
m7S_93: .incbin "build/m7hS0.bin" SKIP 28830 READ 310
m7S_94: .incbin "build/m7hS0.bin" SKIP 29140 READ 310
m7S_95: .incbin "build/m7hS0.bin" SKIP 29450 READ 310
m7S_96: .incbin "build/m7hS0.bin" SKIP 29760 READ 310
m7S_97: .incbin "build/m7hS0.bin" SKIP 30070 READ 310
m7S_98: .incbin "build/m7hS0.bin" SKIP 30380 READ 310
m7S_99: .incbin "build/m7hS0.bin" SKIP 30690 READ 310
.ends
.section ".d43_m7hS100" superfree
m7S_100: .incbin "build/m7hS100.bin" SKIP 0 READ 310
m7S_101: .incbin "build/m7hS100.bin" SKIP 310 READ 310
m7S_102: .incbin "build/m7hS100.bin" SKIP 620 READ 310
m7S_103: .incbin "build/m7hS100.bin" SKIP 930 READ 310
m7S_104: .incbin "build/m7hS100.bin" SKIP 1240 READ 310
m7S_105: .incbin "build/m7hS100.bin" SKIP 1550 READ 310
m7S_106: .incbin "build/m7hS100.bin" SKIP 1860 READ 310
m7S_107: .incbin "build/m7hS100.bin" SKIP 2170 READ 310
m7S_108: .incbin "build/m7hS100.bin" SKIP 2480 READ 310
m7S_109: .incbin "build/m7hS100.bin" SKIP 2790 READ 310
m7S_110: .incbin "build/m7hS100.bin" SKIP 3100 READ 310
m7S_111: .incbin "build/m7hS100.bin" SKIP 3410 READ 310
m7S_112: .incbin "build/m7hS100.bin" SKIP 3720 READ 310
m7S_113: .incbin "build/m7hS100.bin" SKIP 4030 READ 310
m7S_114: .incbin "build/m7hS100.bin" SKIP 4340 READ 310
m7S_115: .incbin "build/m7hS100.bin" SKIP 4650 READ 310
m7S_116: .incbin "build/m7hS100.bin" SKIP 4960 READ 310
m7S_117: .incbin "build/m7hS100.bin" SKIP 5270 READ 310
m7S_118: .incbin "build/m7hS100.bin" SKIP 5580 READ 310
m7S_119: .incbin "build/m7hS100.bin" SKIP 5890 READ 310
m7S_120: .incbin "build/m7hS100.bin" SKIP 6200 READ 310
m7S_121: .incbin "build/m7hS100.bin" SKIP 6510 READ 310
m7S_122: .incbin "build/m7hS100.bin" SKIP 6820 READ 310
m7S_123: .incbin "build/m7hS100.bin" SKIP 7130 READ 310
m7S_124: .incbin "build/m7hS100.bin" SKIP 7440 READ 310
m7S_125: .incbin "build/m7hS100.bin" SKIP 7750 READ 310
m7S_126: .incbin "build/m7hS100.bin" SKIP 8060 READ 310
m7S_127: .incbin "build/m7hS100.bin" SKIP 8370 READ 310
m7S_128: .incbin "build/m7hS100.bin" SKIP 8680 READ 310
m7S_129: .incbin "build/m7hS100.bin" SKIP 8990 READ 310
m7S_130: .incbin "build/m7hS100.bin" SKIP 9300 READ 310
m7S_131: .incbin "build/m7hS100.bin" SKIP 9610 READ 310
m7S_132: .incbin "build/m7hS100.bin" SKIP 9920 READ 310
m7S_133: .incbin "build/m7hS100.bin" SKIP 10230 READ 310
m7S_134: .incbin "build/m7hS100.bin" SKIP 10540 READ 310
m7S_135: .incbin "build/m7hS100.bin" SKIP 10850 READ 310
m7S_136: .incbin "build/m7hS100.bin" SKIP 11160 READ 310
m7S_137: .incbin "build/m7hS100.bin" SKIP 11470 READ 310
m7S_138: .incbin "build/m7hS100.bin" SKIP 11780 READ 310
m7S_139: .incbin "build/m7hS100.bin" SKIP 12090 READ 310
m7S_140: .incbin "build/m7hS100.bin" SKIP 12400 READ 310
m7S_141: .incbin "build/m7hS100.bin" SKIP 12710 READ 310
m7S_142: .incbin "build/m7hS100.bin" SKIP 13020 READ 310
m7S_143: .incbin "build/m7hS100.bin" SKIP 13330 READ 310
m7S_144: .incbin "build/m7hS100.bin" SKIP 13640 READ 310
m7S_145: .incbin "build/m7hS100.bin" SKIP 13950 READ 310
m7S_146: .incbin "build/m7hS100.bin" SKIP 14260 READ 310
m7S_147: .incbin "build/m7hS100.bin" SKIP 14570 READ 310
m7S_148: .incbin "build/m7hS100.bin" SKIP 14880 READ 310
m7S_149: .incbin "build/m7hS100.bin" SKIP 15190 READ 310
m7S_150: .incbin "build/m7hS100.bin" SKIP 15500 READ 310
m7S_151: .incbin "build/m7hS100.bin" SKIP 15810 READ 310
m7S_152: .incbin "build/m7hS100.bin" SKIP 16120 READ 310
m7S_153: .incbin "build/m7hS100.bin" SKIP 16430 READ 310
m7S_154: .incbin "build/m7hS100.bin" SKIP 16740 READ 310
m7S_155: .incbin "build/m7hS100.bin" SKIP 17050 READ 310
m7S_156: .incbin "build/m7hS100.bin" SKIP 17360 READ 310
m7S_157: .incbin "build/m7hS100.bin" SKIP 17670 READ 310
m7S_158: .incbin "build/m7hS100.bin" SKIP 17980 READ 310
m7S_159: .incbin "build/m7hS100.bin" SKIP 18290 READ 310
m7S_160: .incbin "build/m7hS100.bin" SKIP 18600 READ 310
m7S_161: .incbin "build/m7hS100.bin" SKIP 18910 READ 310
m7S_162: .incbin "build/m7hS100.bin" SKIP 19220 READ 310
m7S_163: .incbin "build/m7hS100.bin" SKIP 19530 READ 310
m7S_164: .incbin "build/m7hS100.bin" SKIP 19840 READ 310
m7S_165: .incbin "build/m7hS100.bin" SKIP 20150 READ 310
m7S_166: .incbin "build/m7hS100.bin" SKIP 20460 READ 310
m7S_167: .incbin "build/m7hS100.bin" SKIP 20770 READ 310
m7S_168: .incbin "build/m7hS100.bin" SKIP 21080 READ 310
m7S_169: .incbin "build/m7hS100.bin" SKIP 21390 READ 310
m7S_170: .incbin "build/m7hS100.bin" SKIP 21700 READ 310
m7S_171: .incbin "build/m7hS100.bin" SKIP 22010 READ 310
m7S_172: .incbin "build/m7hS100.bin" SKIP 22320 READ 310
m7S_173: .incbin "build/m7hS100.bin" SKIP 22630 READ 310
m7S_174: .incbin "build/m7hS100.bin" SKIP 22940 READ 310
m7S_175: .incbin "build/m7hS100.bin" SKIP 23250 READ 310
m7S_176: .incbin "build/m7hS100.bin" SKIP 23560 READ 310
m7S_177: .incbin "build/m7hS100.bin" SKIP 23870 READ 310
m7S_178: .incbin "build/m7hS100.bin" SKIP 24180 READ 310
m7S_179: .incbin "build/m7hS100.bin" SKIP 24490 READ 310
m7S_180: .incbin "build/m7hS100.bin" SKIP 24800 READ 310
m7S_181: .incbin "build/m7hS100.bin" SKIP 25110 READ 310
m7S_182: .incbin "build/m7hS100.bin" SKIP 25420 READ 310
m7S_183: .incbin "build/m7hS100.bin" SKIP 25730 READ 310
m7S_184: .incbin "build/m7hS100.bin" SKIP 26040 READ 310
m7S_185: .incbin "build/m7hS100.bin" SKIP 26350 READ 310
m7S_186: .incbin "build/m7hS100.bin" SKIP 26660 READ 310
m7S_187: .incbin "build/m7hS100.bin" SKIP 26970 READ 310
m7S_188: .incbin "build/m7hS100.bin" SKIP 27280 READ 310
m7S_189: .incbin "build/m7hS100.bin" SKIP 27590 READ 310
m7S_190: .incbin "build/m7hS100.bin" SKIP 27900 READ 310
m7S_191: .incbin "build/m7hS100.bin" SKIP 28210 READ 310
m7S_192: .incbin "build/m7hS100.bin" SKIP 28520 READ 310
m7S_193: .incbin "build/m7hS100.bin" SKIP 28830 READ 310
m7S_194: .incbin "build/m7hS100.bin" SKIP 29140 READ 310
m7S_195: .incbin "build/m7hS100.bin" SKIP 29450 READ 310
m7S_196: .incbin "build/m7hS100.bin" SKIP 29760 READ 310
m7S_197: .incbin "build/m7hS100.bin" SKIP 30070 READ 310
m7S_198: .incbin "build/m7hS100.bin" SKIP 30380 READ 310
m7S_199: .incbin "build/m7hS100.bin" SKIP 30690 READ 310
.ends
.section ".d44_m7hS200" superfree
m7S_200: .incbin "build/m7hS200.bin" SKIP 0 READ 310
m7S_201: .incbin "build/m7hS200.bin" SKIP 310 READ 310
m7S_202: .incbin "build/m7hS200.bin" SKIP 620 READ 310
m7S_203: .incbin "build/m7hS200.bin" SKIP 930 READ 310
m7S_204: .incbin "build/m7hS200.bin" SKIP 1240 READ 310
m7S_205: .incbin "build/m7hS200.bin" SKIP 1550 READ 310
m7S_206: .incbin "build/m7hS200.bin" SKIP 1860 READ 310
m7S_207: .incbin "build/m7hS200.bin" SKIP 2170 READ 310
m7S_208: .incbin "build/m7hS200.bin" SKIP 2480 READ 310
m7S_209: .incbin "build/m7hS200.bin" SKIP 2790 READ 310
m7S_210: .incbin "build/m7hS200.bin" SKIP 3100 READ 310
m7S_211: .incbin "build/m7hS200.bin" SKIP 3410 READ 310
m7S_212: .incbin "build/m7hS200.bin" SKIP 3720 READ 310
m7S_213: .incbin "build/m7hS200.bin" SKIP 4030 READ 310
m7S_214: .incbin "build/m7hS200.bin" SKIP 4340 READ 310
m7S_215: .incbin "build/m7hS200.bin" SKIP 4650 READ 310
m7S_216: .incbin "build/m7hS200.bin" SKIP 4960 READ 310
m7S_217: .incbin "build/m7hS200.bin" SKIP 5270 READ 310
m7S_218: .incbin "build/m7hS200.bin" SKIP 5580 READ 310
m7S_219: .incbin "build/m7hS200.bin" SKIP 5890 READ 310
m7S_220: .incbin "build/m7hS200.bin" SKIP 6200 READ 310
m7S_221: .incbin "build/m7hS200.bin" SKIP 6510 READ 310
m7S_222: .incbin "build/m7hS200.bin" SKIP 6820 READ 310
m7S_223: .incbin "build/m7hS200.bin" SKIP 7130 READ 310
m7S_224: .incbin "build/m7hS200.bin" SKIP 7440 READ 310
m7S_225: .incbin "build/m7hS200.bin" SKIP 7750 READ 310
m7S_226: .incbin "build/m7hS200.bin" SKIP 8060 READ 310
m7S_227: .incbin "build/m7hS200.bin" SKIP 8370 READ 310
m7S_228: .incbin "build/m7hS200.bin" SKIP 8680 READ 310
m7S_229: .incbin "build/m7hS200.bin" SKIP 8990 READ 310
m7S_230: .incbin "build/m7hS200.bin" SKIP 9300 READ 310
m7S_231: .incbin "build/m7hS200.bin" SKIP 9610 READ 310
m7S_232: .incbin "build/m7hS200.bin" SKIP 9920 READ 310
m7S_233: .incbin "build/m7hS200.bin" SKIP 10230 READ 310
m7S_234: .incbin "build/m7hS200.bin" SKIP 10540 READ 310
m7S_235: .incbin "build/m7hS200.bin" SKIP 10850 READ 310
m7S_236: .incbin "build/m7hS200.bin" SKIP 11160 READ 310
m7S_237: .incbin "build/m7hS200.bin" SKIP 11470 READ 310
m7S_238: .incbin "build/m7hS200.bin" SKIP 11780 READ 310
m7S_239: .incbin "build/m7hS200.bin" SKIP 12090 READ 310
m7S_240: .incbin "build/m7hS200.bin" SKIP 12400 READ 310
m7S_241: .incbin "build/m7hS200.bin" SKIP 12710 READ 310
m7S_242: .incbin "build/m7hS200.bin" SKIP 13020 READ 310
m7S_243: .incbin "build/m7hS200.bin" SKIP 13330 READ 310
m7S_244: .incbin "build/m7hS200.bin" SKIP 13640 READ 310
m7S_245: .incbin "build/m7hS200.bin" SKIP 13950 READ 310
m7S_246: .incbin "build/m7hS200.bin" SKIP 14260 READ 310
m7S_247: .incbin "build/m7hS200.bin" SKIP 14570 READ 310
m7S_248: .incbin "build/m7hS200.bin" SKIP 14880 READ 310
m7S_249: .incbin "build/m7hS200.bin" SKIP 15190 READ 310
m7S_250: .incbin "build/m7hS200.bin" SKIP 15500 READ 310
m7S_251: .incbin "build/m7hS200.bin" SKIP 15810 READ 310
m7S_252: .incbin "build/m7hS200.bin" SKIP 16120 READ 310
m7S_253: .incbin "build/m7hS200.bin" SKIP 16430 READ 310
m7S_254: .incbin "build/m7hS200.bin" SKIP 16740 READ 310
m7S_255: .incbin "build/m7hS200.bin" SKIP 17050 READ 310
.ends
.section ".d45_m7hT0" superfree
m7T_0: .incbin "build/m7hT0.bin" SKIP 0 READ 310
m7T_1: .incbin "build/m7hT0.bin" SKIP 310 READ 310
m7T_2: .incbin "build/m7hT0.bin" SKIP 620 READ 310
m7T_3: .incbin "build/m7hT0.bin" SKIP 930 READ 310
m7T_4: .incbin "build/m7hT0.bin" SKIP 1240 READ 310
m7T_5: .incbin "build/m7hT0.bin" SKIP 1550 READ 310
m7T_6: .incbin "build/m7hT0.bin" SKIP 1860 READ 310
m7T_7: .incbin "build/m7hT0.bin" SKIP 2170 READ 310
m7T_8: .incbin "build/m7hT0.bin" SKIP 2480 READ 310
m7T_9: .incbin "build/m7hT0.bin" SKIP 2790 READ 310
m7T_10: .incbin "build/m7hT0.bin" SKIP 3100 READ 310
m7T_11: .incbin "build/m7hT0.bin" SKIP 3410 READ 310
m7T_12: .incbin "build/m7hT0.bin" SKIP 3720 READ 310
m7T_13: .incbin "build/m7hT0.bin" SKIP 4030 READ 310
m7T_14: .incbin "build/m7hT0.bin" SKIP 4340 READ 310
m7T_15: .incbin "build/m7hT0.bin" SKIP 4650 READ 310
m7T_16: .incbin "build/m7hT0.bin" SKIP 4960 READ 310
m7T_17: .incbin "build/m7hT0.bin" SKIP 5270 READ 310
m7T_18: .incbin "build/m7hT0.bin" SKIP 5580 READ 310
m7T_19: .incbin "build/m7hT0.bin" SKIP 5890 READ 310
m7T_20: .incbin "build/m7hT0.bin" SKIP 6200 READ 310
m7T_21: .incbin "build/m7hT0.bin" SKIP 6510 READ 310
m7T_22: .incbin "build/m7hT0.bin" SKIP 6820 READ 310
m7T_23: .incbin "build/m7hT0.bin" SKIP 7130 READ 310
m7T_24: .incbin "build/m7hT0.bin" SKIP 7440 READ 310
m7T_25: .incbin "build/m7hT0.bin" SKIP 7750 READ 310
m7T_26: .incbin "build/m7hT0.bin" SKIP 8060 READ 310
m7T_27: .incbin "build/m7hT0.bin" SKIP 8370 READ 310
m7T_28: .incbin "build/m7hT0.bin" SKIP 8680 READ 310
m7T_29: .incbin "build/m7hT0.bin" SKIP 8990 READ 310
m7T_30: .incbin "build/m7hT0.bin" SKIP 9300 READ 310
m7T_31: .incbin "build/m7hT0.bin" SKIP 9610 READ 310
m7T_32: .incbin "build/m7hT0.bin" SKIP 9920 READ 310
m7T_33: .incbin "build/m7hT0.bin" SKIP 10230 READ 310
m7T_34: .incbin "build/m7hT0.bin" SKIP 10540 READ 310
m7T_35: .incbin "build/m7hT0.bin" SKIP 10850 READ 310
m7T_36: .incbin "build/m7hT0.bin" SKIP 11160 READ 310
m7T_37: .incbin "build/m7hT0.bin" SKIP 11470 READ 310
m7T_38: .incbin "build/m7hT0.bin" SKIP 11780 READ 310
m7T_39: .incbin "build/m7hT0.bin" SKIP 12090 READ 310
m7T_40: .incbin "build/m7hT0.bin" SKIP 12400 READ 310
m7T_41: .incbin "build/m7hT0.bin" SKIP 12710 READ 310
m7T_42: .incbin "build/m7hT0.bin" SKIP 13020 READ 310
m7T_43: .incbin "build/m7hT0.bin" SKIP 13330 READ 310
m7T_44: .incbin "build/m7hT0.bin" SKIP 13640 READ 310
m7T_45: .incbin "build/m7hT0.bin" SKIP 13950 READ 310
m7T_46: .incbin "build/m7hT0.bin" SKIP 14260 READ 310
m7T_47: .incbin "build/m7hT0.bin" SKIP 14570 READ 310
m7T_48: .incbin "build/m7hT0.bin" SKIP 14880 READ 310
m7T_49: .incbin "build/m7hT0.bin" SKIP 15190 READ 310
m7T_50: .incbin "build/m7hT0.bin" SKIP 15500 READ 310
m7T_51: .incbin "build/m7hT0.bin" SKIP 15810 READ 310
m7T_52: .incbin "build/m7hT0.bin" SKIP 16120 READ 310
m7T_53: .incbin "build/m7hT0.bin" SKIP 16430 READ 310
m7T_54: .incbin "build/m7hT0.bin" SKIP 16740 READ 310
m7T_55: .incbin "build/m7hT0.bin" SKIP 17050 READ 310
m7T_56: .incbin "build/m7hT0.bin" SKIP 17360 READ 310
m7T_57: .incbin "build/m7hT0.bin" SKIP 17670 READ 310
m7T_58: .incbin "build/m7hT0.bin" SKIP 17980 READ 310
m7T_59: .incbin "build/m7hT0.bin" SKIP 18290 READ 310
m7T_60: .incbin "build/m7hT0.bin" SKIP 18600 READ 310
m7T_61: .incbin "build/m7hT0.bin" SKIP 18910 READ 310
m7T_62: .incbin "build/m7hT0.bin" SKIP 19220 READ 310
m7T_63: .incbin "build/m7hT0.bin" SKIP 19530 READ 310
m7T_64: .incbin "build/m7hT0.bin" SKIP 19840 READ 310
m7T_65: .incbin "build/m7hT0.bin" SKIP 20150 READ 310
m7T_66: .incbin "build/m7hT0.bin" SKIP 20460 READ 310
m7T_67: .incbin "build/m7hT0.bin" SKIP 20770 READ 310
m7T_68: .incbin "build/m7hT0.bin" SKIP 21080 READ 310
m7T_69: .incbin "build/m7hT0.bin" SKIP 21390 READ 310
m7T_70: .incbin "build/m7hT0.bin" SKIP 21700 READ 310
m7T_71: .incbin "build/m7hT0.bin" SKIP 22010 READ 310
m7T_72: .incbin "build/m7hT0.bin" SKIP 22320 READ 310
m7T_73: .incbin "build/m7hT0.bin" SKIP 22630 READ 310
m7T_74: .incbin "build/m7hT0.bin" SKIP 22940 READ 310
m7T_75: .incbin "build/m7hT0.bin" SKIP 23250 READ 310
m7T_76: .incbin "build/m7hT0.bin" SKIP 23560 READ 310
m7T_77: .incbin "build/m7hT0.bin" SKIP 23870 READ 310
m7T_78: .incbin "build/m7hT0.bin" SKIP 24180 READ 310
m7T_79: .incbin "build/m7hT0.bin" SKIP 24490 READ 310
m7T_80: .incbin "build/m7hT0.bin" SKIP 24800 READ 310
m7T_81: .incbin "build/m7hT0.bin" SKIP 25110 READ 310
m7T_82: .incbin "build/m7hT0.bin" SKIP 25420 READ 310
m7T_83: .incbin "build/m7hT0.bin" SKIP 25730 READ 310
m7T_84: .incbin "build/m7hT0.bin" SKIP 26040 READ 310
m7T_85: .incbin "build/m7hT0.bin" SKIP 26350 READ 310
m7T_86: .incbin "build/m7hT0.bin" SKIP 26660 READ 310
m7T_87: .incbin "build/m7hT0.bin" SKIP 26970 READ 310
m7T_88: .incbin "build/m7hT0.bin" SKIP 27280 READ 310
m7T_89: .incbin "build/m7hT0.bin" SKIP 27590 READ 310
m7T_90: .incbin "build/m7hT0.bin" SKIP 27900 READ 310
m7T_91: .incbin "build/m7hT0.bin" SKIP 28210 READ 310
m7T_92: .incbin "build/m7hT0.bin" SKIP 28520 READ 310
m7T_93: .incbin "build/m7hT0.bin" SKIP 28830 READ 310
m7T_94: .incbin "build/m7hT0.bin" SKIP 29140 READ 310
m7T_95: .incbin "build/m7hT0.bin" SKIP 29450 READ 310
m7T_96: .incbin "build/m7hT0.bin" SKIP 29760 READ 310
m7T_97: .incbin "build/m7hT0.bin" SKIP 30070 READ 310
m7T_98: .incbin "build/m7hT0.bin" SKIP 30380 READ 310
m7T_99: .incbin "build/m7hT0.bin" SKIP 30690 READ 310
.ends
.section ".d46_m7hT100" superfree
m7T_100: .incbin "build/m7hT100.bin" SKIP 0 READ 310
m7T_101: .incbin "build/m7hT100.bin" SKIP 310 READ 310
m7T_102: .incbin "build/m7hT100.bin" SKIP 620 READ 310
m7T_103: .incbin "build/m7hT100.bin" SKIP 930 READ 310
m7T_104: .incbin "build/m7hT100.bin" SKIP 1240 READ 310
m7T_105: .incbin "build/m7hT100.bin" SKIP 1550 READ 310
m7T_106: .incbin "build/m7hT100.bin" SKIP 1860 READ 310
m7T_107: .incbin "build/m7hT100.bin" SKIP 2170 READ 310
m7T_108: .incbin "build/m7hT100.bin" SKIP 2480 READ 310
m7T_109: .incbin "build/m7hT100.bin" SKIP 2790 READ 310
m7T_110: .incbin "build/m7hT100.bin" SKIP 3100 READ 310
m7T_111: .incbin "build/m7hT100.bin" SKIP 3410 READ 310
m7T_112: .incbin "build/m7hT100.bin" SKIP 3720 READ 310
m7T_113: .incbin "build/m7hT100.bin" SKIP 4030 READ 310
m7T_114: .incbin "build/m7hT100.bin" SKIP 4340 READ 310
m7T_115: .incbin "build/m7hT100.bin" SKIP 4650 READ 310
m7T_116: .incbin "build/m7hT100.bin" SKIP 4960 READ 310
m7T_117: .incbin "build/m7hT100.bin" SKIP 5270 READ 310
m7T_118: .incbin "build/m7hT100.bin" SKIP 5580 READ 310
m7T_119: .incbin "build/m7hT100.bin" SKIP 5890 READ 310
m7T_120: .incbin "build/m7hT100.bin" SKIP 6200 READ 310
m7T_121: .incbin "build/m7hT100.bin" SKIP 6510 READ 310
m7T_122: .incbin "build/m7hT100.bin" SKIP 6820 READ 310
m7T_123: .incbin "build/m7hT100.bin" SKIP 7130 READ 310
m7T_124: .incbin "build/m7hT100.bin" SKIP 7440 READ 310
m7T_125: .incbin "build/m7hT100.bin" SKIP 7750 READ 310
m7T_126: .incbin "build/m7hT100.bin" SKIP 8060 READ 310
m7T_127: .incbin "build/m7hT100.bin" SKIP 8370 READ 310
m7T_128: .incbin "build/m7hT100.bin" SKIP 8680 READ 310
m7T_129: .incbin "build/m7hT100.bin" SKIP 8990 READ 310
m7T_130: .incbin "build/m7hT100.bin" SKIP 9300 READ 310
m7T_131: .incbin "build/m7hT100.bin" SKIP 9610 READ 310
m7T_132: .incbin "build/m7hT100.bin" SKIP 9920 READ 310
m7T_133: .incbin "build/m7hT100.bin" SKIP 10230 READ 310
m7T_134: .incbin "build/m7hT100.bin" SKIP 10540 READ 310
m7T_135: .incbin "build/m7hT100.bin" SKIP 10850 READ 310
m7T_136: .incbin "build/m7hT100.bin" SKIP 11160 READ 310
m7T_137: .incbin "build/m7hT100.bin" SKIP 11470 READ 310
m7T_138: .incbin "build/m7hT100.bin" SKIP 11780 READ 310
m7T_139: .incbin "build/m7hT100.bin" SKIP 12090 READ 310
m7T_140: .incbin "build/m7hT100.bin" SKIP 12400 READ 310
m7T_141: .incbin "build/m7hT100.bin" SKIP 12710 READ 310
m7T_142: .incbin "build/m7hT100.bin" SKIP 13020 READ 310
m7T_143: .incbin "build/m7hT100.bin" SKIP 13330 READ 310
m7T_144: .incbin "build/m7hT100.bin" SKIP 13640 READ 310
m7T_145: .incbin "build/m7hT100.bin" SKIP 13950 READ 310
m7T_146: .incbin "build/m7hT100.bin" SKIP 14260 READ 310
m7T_147: .incbin "build/m7hT100.bin" SKIP 14570 READ 310
m7T_148: .incbin "build/m7hT100.bin" SKIP 14880 READ 310
m7T_149: .incbin "build/m7hT100.bin" SKIP 15190 READ 310
m7T_150: .incbin "build/m7hT100.bin" SKIP 15500 READ 310
m7T_151: .incbin "build/m7hT100.bin" SKIP 15810 READ 310
m7T_152: .incbin "build/m7hT100.bin" SKIP 16120 READ 310
m7T_153: .incbin "build/m7hT100.bin" SKIP 16430 READ 310
m7T_154: .incbin "build/m7hT100.bin" SKIP 16740 READ 310
m7T_155: .incbin "build/m7hT100.bin" SKIP 17050 READ 310
m7T_156: .incbin "build/m7hT100.bin" SKIP 17360 READ 310
m7T_157: .incbin "build/m7hT100.bin" SKIP 17670 READ 310
m7T_158: .incbin "build/m7hT100.bin" SKIP 17980 READ 310
m7T_159: .incbin "build/m7hT100.bin" SKIP 18290 READ 310
m7T_160: .incbin "build/m7hT100.bin" SKIP 18600 READ 310
m7T_161: .incbin "build/m7hT100.bin" SKIP 18910 READ 310
m7T_162: .incbin "build/m7hT100.bin" SKIP 19220 READ 310
m7T_163: .incbin "build/m7hT100.bin" SKIP 19530 READ 310
m7T_164: .incbin "build/m7hT100.bin" SKIP 19840 READ 310
m7T_165: .incbin "build/m7hT100.bin" SKIP 20150 READ 310
m7T_166: .incbin "build/m7hT100.bin" SKIP 20460 READ 310
m7T_167: .incbin "build/m7hT100.bin" SKIP 20770 READ 310
m7T_168: .incbin "build/m7hT100.bin" SKIP 21080 READ 310
m7T_169: .incbin "build/m7hT100.bin" SKIP 21390 READ 310
m7T_170: .incbin "build/m7hT100.bin" SKIP 21700 READ 310
m7T_171: .incbin "build/m7hT100.bin" SKIP 22010 READ 310
m7T_172: .incbin "build/m7hT100.bin" SKIP 22320 READ 310
m7T_173: .incbin "build/m7hT100.bin" SKIP 22630 READ 310
m7T_174: .incbin "build/m7hT100.bin" SKIP 22940 READ 310
m7T_175: .incbin "build/m7hT100.bin" SKIP 23250 READ 310
m7T_176: .incbin "build/m7hT100.bin" SKIP 23560 READ 310
m7T_177: .incbin "build/m7hT100.bin" SKIP 23870 READ 310
m7T_178: .incbin "build/m7hT100.bin" SKIP 24180 READ 310
m7T_179: .incbin "build/m7hT100.bin" SKIP 24490 READ 310
m7T_180: .incbin "build/m7hT100.bin" SKIP 24800 READ 310
m7T_181: .incbin "build/m7hT100.bin" SKIP 25110 READ 310
m7T_182: .incbin "build/m7hT100.bin" SKIP 25420 READ 310
m7T_183: .incbin "build/m7hT100.bin" SKIP 25730 READ 310
m7T_184: .incbin "build/m7hT100.bin" SKIP 26040 READ 310
m7T_185: .incbin "build/m7hT100.bin" SKIP 26350 READ 310
m7T_186: .incbin "build/m7hT100.bin" SKIP 26660 READ 310
m7T_187: .incbin "build/m7hT100.bin" SKIP 26970 READ 310
m7T_188: .incbin "build/m7hT100.bin" SKIP 27280 READ 310
m7T_189: .incbin "build/m7hT100.bin" SKIP 27590 READ 310
m7T_190: .incbin "build/m7hT100.bin" SKIP 27900 READ 310
m7T_191: .incbin "build/m7hT100.bin" SKIP 28210 READ 310
m7T_192: .incbin "build/m7hT100.bin" SKIP 28520 READ 310
m7T_193: .incbin "build/m7hT100.bin" SKIP 28830 READ 310
m7T_194: .incbin "build/m7hT100.bin" SKIP 29140 READ 310
m7T_195: .incbin "build/m7hT100.bin" SKIP 29450 READ 310
m7T_196: .incbin "build/m7hT100.bin" SKIP 29760 READ 310
m7T_197: .incbin "build/m7hT100.bin" SKIP 30070 READ 310
m7T_198: .incbin "build/m7hT100.bin" SKIP 30380 READ 310
m7T_199: .incbin "build/m7hT100.bin" SKIP 30690 READ 310
.ends
.section ".d47_m7hT200" superfree
m7T_200: .incbin "build/m7hT200.bin" SKIP 0 READ 310
m7T_201: .incbin "build/m7hT200.bin" SKIP 310 READ 310
m7T_202: .incbin "build/m7hT200.bin" SKIP 620 READ 310
m7T_203: .incbin "build/m7hT200.bin" SKIP 930 READ 310
m7T_204: .incbin "build/m7hT200.bin" SKIP 1240 READ 310
m7T_205: .incbin "build/m7hT200.bin" SKIP 1550 READ 310
m7T_206: .incbin "build/m7hT200.bin" SKIP 1860 READ 310
m7T_207: .incbin "build/m7hT200.bin" SKIP 2170 READ 310
m7T_208: .incbin "build/m7hT200.bin" SKIP 2480 READ 310
m7T_209: .incbin "build/m7hT200.bin" SKIP 2790 READ 310
m7T_210: .incbin "build/m7hT200.bin" SKIP 3100 READ 310
m7T_211: .incbin "build/m7hT200.bin" SKIP 3410 READ 310
m7T_212: .incbin "build/m7hT200.bin" SKIP 3720 READ 310
m7T_213: .incbin "build/m7hT200.bin" SKIP 4030 READ 310
m7T_214: .incbin "build/m7hT200.bin" SKIP 4340 READ 310
m7T_215: .incbin "build/m7hT200.bin" SKIP 4650 READ 310
m7T_216: .incbin "build/m7hT200.bin" SKIP 4960 READ 310
m7T_217: .incbin "build/m7hT200.bin" SKIP 5270 READ 310
m7T_218: .incbin "build/m7hT200.bin" SKIP 5580 READ 310
m7T_219: .incbin "build/m7hT200.bin" SKIP 5890 READ 310
m7T_220: .incbin "build/m7hT200.bin" SKIP 6200 READ 310
m7T_221: .incbin "build/m7hT200.bin" SKIP 6510 READ 310
m7T_222: .incbin "build/m7hT200.bin" SKIP 6820 READ 310
m7T_223: .incbin "build/m7hT200.bin" SKIP 7130 READ 310
m7T_224: .incbin "build/m7hT200.bin" SKIP 7440 READ 310
m7T_225: .incbin "build/m7hT200.bin" SKIP 7750 READ 310
m7T_226: .incbin "build/m7hT200.bin" SKIP 8060 READ 310
m7T_227: .incbin "build/m7hT200.bin" SKIP 8370 READ 310
m7T_228: .incbin "build/m7hT200.bin" SKIP 8680 READ 310
m7T_229: .incbin "build/m7hT200.bin" SKIP 8990 READ 310
m7T_230: .incbin "build/m7hT200.bin" SKIP 9300 READ 310
m7T_231: .incbin "build/m7hT200.bin" SKIP 9610 READ 310
m7T_232: .incbin "build/m7hT200.bin" SKIP 9920 READ 310
m7T_233: .incbin "build/m7hT200.bin" SKIP 10230 READ 310
m7T_234: .incbin "build/m7hT200.bin" SKIP 10540 READ 310
m7T_235: .incbin "build/m7hT200.bin" SKIP 10850 READ 310
m7T_236: .incbin "build/m7hT200.bin" SKIP 11160 READ 310
m7T_237: .incbin "build/m7hT200.bin" SKIP 11470 READ 310
m7T_238: .incbin "build/m7hT200.bin" SKIP 11780 READ 310
m7T_239: .incbin "build/m7hT200.bin" SKIP 12090 READ 310
m7T_240: .incbin "build/m7hT200.bin" SKIP 12400 READ 310
m7T_241: .incbin "build/m7hT200.bin" SKIP 12710 READ 310
m7T_242: .incbin "build/m7hT200.bin" SKIP 13020 READ 310
m7T_243: .incbin "build/m7hT200.bin" SKIP 13330 READ 310
m7T_244: .incbin "build/m7hT200.bin" SKIP 13640 READ 310
m7T_245: .incbin "build/m7hT200.bin" SKIP 13950 READ 310
m7T_246: .incbin "build/m7hT200.bin" SKIP 14260 READ 310
m7T_247: .incbin "build/m7hT200.bin" SKIP 14570 READ 310
m7T_248: .incbin "build/m7hT200.bin" SKIP 14880 READ 310
m7T_249: .incbin "build/m7hT200.bin" SKIP 15190 READ 310
m7T_250: .incbin "build/m7hT200.bin" SKIP 15500 READ 310
m7T_251: .incbin "build/m7hT200.bin" SKIP 15810 READ 310
m7T_252: .incbin "build/m7hT200.bin" SKIP 16120 READ 310
m7T_253: .incbin "build/m7hT200.bin" SKIP 16430 READ 310
m7T_254: .incbin "build/m7hT200.bin" SKIP 16740 READ 310
m7T_255: .incbin "build/m7hT200.bin" SKIP 17050 READ 310
.ends
.section ".t48_m7ptr" superfree
m7_ptr:
.dw m7S_0 & $FFFF, :m7S_0, m7T_0 & $FFFF, :m7T_0
.dw m7S_1 & $FFFF, :m7S_1, m7T_1 & $FFFF, :m7T_1
.dw m7S_2 & $FFFF, :m7S_2, m7T_2 & $FFFF, :m7T_2
.dw m7S_3 & $FFFF, :m7S_3, m7T_3 & $FFFF, :m7T_3
.dw m7S_4 & $FFFF, :m7S_4, m7T_4 & $FFFF, :m7T_4
.dw m7S_5 & $FFFF, :m7S_5, m7T_5 & $FFFF, :m7T_5
.dw m7S_6 & $FFFF, :m7S_6, m7T_6 & $FFFF, :m7T_6
.dw m7S_7 & $FFFF, :m7S_7, m7T_7 & $FFFF, :m7T_7
.dw m7S_8 & $FFFF, :m7S_8, m7T_8 & $FFFF, :m7T_8
.dw m7S_9 & $FFFF, :m7S_9, m7T_9 & $FFFF, :m7T_9
.dw m7S_10 & $FFFF, :m7S_10, m7T_10 & $FFFF, :m7T_10
.dw m7S_11 & $FFFF, :m7S_11, m7T_11 & $FFFF, :m7T_11
.dw m7S_12 & $FFFF, :m7S_12, m7T_12 & $FFFF, :m7T_12
.dw m7S_13 & $FFFF, :m7S_13, m7T_13 & $FFFF, :m7T_13
.dw m7S_14 & $FFFF, :m7S_14, m7T_14 & $FFFF, :m7T_14
.dw m7S_15 & $FFFF, :m7S_15, m7T_15 & $FFFF, :m7T_15
.dw m7S_16 & $FFFF, :m7S_16, m7T_16 & $FFFF, :m7T_16
.dw m7S_17 & $FFFF, :m7S_17, m7T_17 & $FFFF, :m7T_17
.dw m7S_18 & $FFFF, :m7S_18, m7T_18 & $FFFF, :m7T_18
.dw m7S_19 & $FFFF, :m7S_19, m7T_19 & $FFFF, :m7T_19
.dw m7S_20 & $FFFF, :m7S_20, m7T_20 & $FFFF, :m7T_20
.dw m7S_21 & $FFFF, :m7S_21, m7T_21 & $FFFF, :m7T_21
.dw m7S_22 & $FFFF, :m7S_22, m7T_22 & $FFFF, :m7T_22
.dw m7S_23 & $FFFF, :m7S_23, m7T_23 & $FFFF, :m7T_23
.dw m7S_24 & $FFFF, :m7S_24, m7T_24 & $FFFF, :m7T_24
.dw m7S_25 & $FFFF, :m7S_25, m7T_25 & $FFFF, :m7T_25
.dw m7S_26 & $FFFF, :m7S_26, m7T_26 & $FFFF, :m7T_26
.dw m7S_27 & $FFFF, :m7S_27, m7T_27 & $FFFF, :m7T_27
.dw m7S_28 & $FFFF, :m7S_28, m7T_28 & $FFFF, :m7T_28
.dw m7S_29 & $FFFF, :m7S_29, m7T_29 & $FFFF, :m7T_29
.dw m7S_30 & $FFFF, :m7S_30, m7T_30 & $FFFF, :m7T_30
.dw m7S_31 & $FFFF, :m7S_31, m7T_31 & $FFFF, :m7T_31
.dw m7S_32 & $FFFF, :m7S_32, m7T_32 & $FFFF, :m7T_32
.dw m7S_33 & $FFFF, :m7S_33, m7T_33 & $FFFF, :m7T_33
.dw m7S_34 & $FFFF, :m7S_34, m7T_34 & $FFFF, :m7T_34
.dw m7S_35 & $FFFF, :m7S_35, m7T_35 & $FFFF, :m7T_35
.dw m7S_36 & $FFFF, :m7S_36, m7T_36 & $FFFF, :m7T_36
.dw m7S_37 & $FFFF, :m7S_37, m7T_37 & $FFFF, :m7T_37
.dw m7S_38 & $FFFF, :m7S_38, m7T_38 & $FFFF, :m7T_38
.dw m7S_39 & $FFFF, :m7S_39, m7T_39 & $FFFF, :m7T_39
.dw m7S_40 & $FFFF, :m7S_40, m7T_40 & $FFFF, :m7T_40
.dw m7S_41 & $FFFF, :m7S_41, m7T_41 & $FFFF, :m7T_41
.dw m7S_42 & $FFFF, :m7S_42, m7T_42 & $FFFF, :m7T_42
.dw m7S_43 & $FFFF, :m7S_43, m7T_43 & $FFFF, :m7T_43
.dw m7S_44 & $FFFF, :m7S_44, m7T_44 & $FFFF, :m7T_44
.dw m7S_45 & $FFFF, :m7S_45, m7T_45 & $FFFF, :m7T_45
.dw m7S_46 & $FFFF, :m7S_46, m7T_46 & $FFFF, :m7T_46
.dw m7S_47 & $FFFF, :m7S_47, m7T_47 & $FFFF, :m7T_47
.dw m7S_48 & $FFFF, :m7S_48, m7T_48 & $FFFF, :m7T_48
.dw m7S_49 & $FFFF, :m7S_49, m7T_49 & $FFFF, :m7T_49
.dw m7S_50 & $FFFF, :m7S_50, m7T_50 & $FFFF, :m7T_50
.dw m7S_51 & $FFFF, :m7S_51, m7T_51 & $FFFF, :m7T_51
.dw m7S_52 & $FFFF, :m7S_52, m7T_52 & $FFFF, :m7T_52
.dw m7S_53 & $FFFF, :m7S_53, m7T_53 & $FFFF, :m7T_53
.dw m7S_54 & $FFFF, :m7S_54, m7T_54 & $FFFF, :m7T_54
.dw m7S_55 & $FFFF, :m7S_55, m7T_55 & $FFFF, :m7T_55
.dw m7S_56 & $FFFF, :m7S_56, m7T_56 & $FFFF, :m7T_56
.dw m7S_57 & $FFFF, :m7S_57, m7T_57 & $FFFF, :m7T_57
.dw m7S_58 & $FFFF, :m7S_58, m7T_58 & $FFFF, :m7T_58
.dw m7S_59 & $FFFF, :m7S_59, m7T_59 & $FFFF, :m7T_59
.dw m7S_60 & $FFFF, :m7S_60, m7T_60 & $FFFF, :m7T_60
.dw m7S_61 & $FFFF, :m7S_61, m7T_61 & $FFFF, :m7T_61
.dw m7S_62 & $FFFF, :m7S_62, m7T_62 & $FFFF, :m7T_62
.dw m7S_63 & $FFFF, :m7S_63, m7T_63 & $FFFF, :m7T_63
.dw m7S_64 & $FFFF, :m7S_64, m7T_64 & $FFFF, :m7T_64
.dw m7S_65 & $FFFF, :m7S_65, m7T_65 & $FFFF, :m7T_65
.dw m7S_66 & $FFFF, :m7S_66, m7T_66 & $FFFF, :m7T_66
.dw m7S_67 & $FFFF, :m7S_67, m7T_67 & $FFFF, :m7T_67
.dw m7S_68 & $FFFF, :m7S_68, m7T_68 & $FFFF, :m7T_68
.dw m7S_69 & $FFFF, :m7S_69, m7T_69 & $FFFF, :m7T_69
.dw m7S_70 & $FFFF, :m7S_70, m7T_70 & $FFFF, :m7T_70
.dw m7S_71 & $FFFF, :m7S_71, m7T_71 & $FFFF, :m7T_71
.dw m7S_72 & $FFFF, :m7S_72, m7T_72 & $FFFF, :m7T_72
.dw m7S_73 & $FFFF, :m7S_73, m7T_73 & $FFFF, :m7T_73
.dw m7S_74 & $FFFF, :m7S_74, m7T_74 & $FFFF, :m7T_74
.dw m7S_75 & $FFFF, :m7S_75, m7T_75 & $FFFF, :m7T_75
.dw m7S_76 & $FFFF, :m7S_76, m7T_76 & $FFFF, :m7T_76
.dw m7S_77 & $FFFF, :m7S_77, m7T_77 & $FFFF, :m7T_77
.dw m7S_78 & $FFFF, :m7S_78, m7T_78 & $FFFF, :m7T_78
.dw m7S_79 & $FFFF, :m7S_79, m7T_79 & $FFFF, :m7T_79
.dw m7S_80 & $FFFF, :m7S_80, m7T_80 & $FFFF, :m7T_80
.dw m7S_81 & $FFFF, :m7S_81, m7T_81 & $FFFF, :m7T_81
.dw m7S_82 & $FFFF, :m7S_82, m7T_82 & $FFFF, :m7T_82
.dw m7S_83 & $FFFF, :m7S_83, m7T_83 & $FFFF, :m7T_83
.dw m7S_84 & $FFFF, :m7S_84, m7T_84 & $FFFF, :m7T_84
.dw m7S_85 & $FFFF, :m7S_85, m7T_85 & $FFFF, :m7T_85
.dw m7S_86 & $FFFF, :m7S_86, m7T_86 & $FFFF, :m7T_86
.dw m7S_87 & $FFFF, :m7S_87, m7T_87 & $FFFF, :m7T_87
.dw m7S_88 & $FFFF, :m7S_88, m7T_88 & $FFFF, :m7T_88
.dw m7S_89 & $FFFF, :m7S_89, m7T_89 & $FFFF, :m7T_89
.dw m7S_90 & $FFFF, :m7S_90, m7T_90 & $FFFF, :m7T_90
.dw m7S_91 & $FFFF, :m7S_91, m7T_91 & $FFFF, :m7T_91
.dw m7S_92 & $FFFF, :m7S_92, m7T_92 & $FFFF, :m7T_92
.dw m7S_93 & $FFFF, :m7S_93, m7T_93 & $FFFF, :m7T_93
.dw m7S_94 & $FFFF, :m7S_94, m7T_94 & $FFFF, :m7T_94
.dw m7S_95 & $FFFF, :m7S_95, m7T_95 & $FFFF, :m7T_95
.dw m7S_96 & $FFFF, :m7S_96, m7T_96 & $FFFF, :m7T_96
.dw m7S_97 & $FFFF, :m7S_97, m7T_97 & $FFFF, :m7T_97
.dw m7S_98 & $FFFF, :m7S_98, m7T_98 & $FFFF, :m7T_98
.dw m7S_99 & $FFFF, :m7S_99, m7T_99 & $FFFF, :m7T_99
.dw m7S_100 & $FFFF, :m7S_100, m7T_100 & $FFFF, :m7T_100
.dw m7S_101 & $FFFF, :m7S_101, m7T_101 & $FFFF, :m7T_101
.dw m7S_102 & $FFFF, :m7S_102, m7T_102 & $FFFF, :m7T_102
.dw m7S_103 & $FFFF, :m7S_103, m7T_103 & $FFFF, :m7T_103
.dw m7S_104 & $FFFF, :m7S_104, m7T_104 & $FFFF, :m7T_104
.dw m7S_105 & $FFFF, :m7S_105, m7T_105 & $FFFF, :m7T_105
.dw m7S_106 & $FFFF, :m7S_106, m7T_106 & $FFFF, :m7T_106
.dw m7S_107 & $FFFF, :m7S_107, m7T_107 & $FFFF, :m7T_107
.dw m7S_108 & $FFFF, :m7S_108, m7T_108 & $FFFF, :m7T_108
.dw m7S_109 & $FFFF, :m7S_109, m7T_109 & $FFFF, :m7T_109
.dw m7S_110 & $FFFF, :m7S_110, m7T_110 & $FFFF, :m7T_110
.dw m7S_111 & $FFFF, :m7S_111, m7T_111 & $FFFF, :m7T_111
.dw m7S_112 & $FFFF, :m7S_112, m7T_112 & $FFFF, :m7T_112
.dw m7S_113 & $FFFF, :m7S_113, m7T_113 & $FFFF, :m7T_113
.dw m7S_114 & $FFFF, :m7S_114, m7T_114 & $FFFF, :m7T_114
.dw m7S_115 & $FFFF, :m7S_115, m7T_115 & $FFFF, :m7T_115
.dw m7S_116 & $FFFF, :m7S_116, m7T_116 & $FFFF, :m7T_116
.dw m7S_117 & $FFFF, :m7S_117, m7T_117 & $FFFF, :m7T_117
.dw m7S_118 & $FFFF, :m7S_118, m7T_118 & $FFFF, :m7T_118
.dw m7S_119 & $FFFF, :m7S_119, m7T_119 & $FFFF, :m7T_119
.dw m7S_120 & $FFFF, :m7S_120, m7T_120 & $FFFF, :m7T_120
.dw m7S_121 & $FFFF, :m7S_121, m7T_121 & $FFFF, :m7T_121
.dw m7S_122 & $FFFF, :m7S_122, m7T_122 & $FFFF, :m7T_122
.dw m7S_123 & $FFFF, :m7S_123, m7T_123 & $FFFF, :m7T_123
.dw m7S_124 & $FFFF, :m7S_124, m7T_124 & $FFFF, :m7T_124
.dw m7S_125 & $FFFF, :m7S_125, m7T_125 & $FFFF, :m7T_125
.dw m7S_126 & $FFFF, :m7S_126, m7T_126 & $FFFF, :m7T_126
.dw m7S_127 & $FFFF, :m7S_127, m7T_127 & $FFFF, :m7T_127
.dw m7S_128 & $FFFF, :m7S_128, m7T_128 & $FFFF, :m7T_128
.dw m7S_129 & $FFFF, :m7S_129, m7T_129 & $FFFF, :m7T_129
.dw m7S_130 & $FFFF, :m7S_130, m7T_130 & $FFFF, :m7T_130
.dw m7S_131 & $FFFF, :m7S_131, m7T_131 & $FFFF, :m7T_131
.dw m7S_132 & $FFFF, :m7S_132, m7T_132 & $FFFF, :m7T_132
.dw m7S_133 & $FFFF, :m7S_133, m7T_133 & $FFFF, :m7T_133
.dw m7S_134 & $FFFF, :m7S_134, m7T_134 & $FFFF, :m7T_134
.dw m7S_135 & $FFFF, :m7S_135, m7T_135 & $FFFF, :m7T_135
.dw m7S_136 & $FFFF, :m7S_136, m7T_136 & $FFFF, :m7T_136
.dw m7S_137 & $FFFF, :m7S_137, m7T_137 & $FFFF, :m7T_137
.dw m7S_138 & $FFFF, :m7S_138, m7T_138 & $FFFF, :m7T_138
.dw m7S_139 & $FFFF, :m7S_139, m7T_139 & $FFFF, :m7T_139
.dw m7S_140 & $FFFF, :m7S_140, m7T_140 & $FFFF, :m7T_140
.dw m7S_141 & $FFFF, :m7S_141, m7T_141 & $FFFF, :m7T_141
.dw m7S_142 & $FFFF, :m7S_142, m7T_142 & $FFFF, :m7T_142
.dw m7S_143 & $FFFF, :m7S_143, m7T_143 & $FFFF, :m7T_143
.dw m7S_144 & $FFFF, :m7S_144, m7T_144 & $FFFF, :m7T_144
.dw m7S_145 & $FFFF, :m7S_145, m7T_145 & $FFFF, :m7T_145
.dw m7S_146 & $FFFF, :m7S_146, m7T_146 & $FFFF, :m7T_146
.dw m7S_147 & $FFFF, :m7S_147, m7T_147 & $FFFF, :m7T_147
.dw m7S_148 & $FFFF, :m7S_148, m7T_148 & $FFFF, :m7T_148
.dw m7S_149 & $FFFF, :m7S_149, m7T_149 & $FFFF, :m7T_149
.dw m7S_150 & $FFFF, :m7S_150, m7T_150 & $FFFF, :m7T_150
.dw m7S_151 & $FFFF, :m7S_151, m7T_151 & $FFFF, :m7T_151
.dw m7S_152 & $FFFF, :m7S_152, m7T_152 & $FFFF, :m7T_152
.dw m7S_153 & $FFFF, :m7S_153, m7T_153 & $FFFF, :m7T_153
.dw m7S_154 & $FFFF, :m7S_154, m7T_154 & $FFFF, :m7T_154
.dw m7S_155 & $FFFF, :m7S_155, m7T_155 & $FFFF, :m7T_155
.dw m7S_156 & $FFFF, :m7S_156, m7T_156 & $FFFF, :m7T_156
.dw m7S_157 & $FFFF, :m7S_157, m7T_157 & $FFFF, :m7T_157
.dw m7S_158 & $FFFF, :m7S_158, m7T_158 & $FFFF, :m7T_158
.dw m7S_159 & $FFFF, :m7S_159, m7T_159 & $FFFF, :m7T_159
.dw m7S_160 & $FFFF, :m7S_160, m7T_160 & $FFFF, :m7T_160
.dw m7S_161 & $FFFF, :m7S_161, m7T_161 & $FFFF, :m7T_161
.dw m7S_162 & $FFFF, :m7S_162, m7T_162 & $FFFF, :m7T_162
.dw m7S_163 & $FFFF, :m7S_163, m7T_163 & $FFFF, :m7T_163
.dw m7S_164 & $FFFF, :m7S_164, m7T_164 & $FFFF, :m7T_164
.dw m7S_165 & $FFFF, :m7S_165, m7T_165 & $FFFF, :m7T_165
.dw m7S_166 & $FFFF, :m7S_166, m7T_166 & $FFFF, :m7T_166
.dw m7S_167 & $FFFF, :m7S_167, m7T_167 & $FFFF, :m7T_167
.dw m7S_168 & $FFFF, :m7S_168, m7T_168 & $FFFF, :m7T_168
.dw m7S_169 & $FFFF, :m7S_169, m7T_169 & $FFFF, :m7T_169
.dw m7S_170 & $FFFF, :m7S_170, m7T_170 & $FFFF, :m7T_170
.dw m7S_171 & $FFFF, :m7S_171, m7T_171 & $FFFF, :m7T_171
.dw m7S_172 & $FFFF, :m7S_172, m7T_172 & $FFFF, :m7T_172
.dw m7S_173 & $FFFF, :m7S_173, m7T_173 & $FFFF, :m7T_173
.dw m7S_174 & $FFFF, :m7S_174, m7T_174 & $FFFF, :m7T_174
.dw m7S_175 & $FFFF, :m7S_175, m7T_175 & $FFFF, :m7T_175
.dw m7S_176 & $FFFF, :m7S_176, m7T_176 & $FFFF, :m7T_176
.dw m7S_177 & $FFFF, :m7S_177, m7T_177 & $FFFF, :m7T_177
.dw m7S_178 & $FFFF, :m7S_178, m7T_178 & $FFFF, :m7T_178
.dw m7S_179 & $FFFF, :m7S_179, m7T_179 & $FFFF, :m7T_179
.dw m7S_180 & $FFFF, :m7S_180, m7T_180 & $FFFF, :m7T_180
.dw m7S_181 & $FFFF, :m7S_181, m7T_181 & $FFFF, :m7T_181
.dw m7S_182 & $FFFF, :m7S_182, m7T_182 & $FFFF, :m7T_182
.dw m7S_183 & $FFFF, :m7S_183, m7T_183 & $FFFF, :m7T_183
.dw m7S_184 & $FFFF, :m7S_184, m7T_184 & $FFFF, :m7T_184
.dw m7S_185 & $FFFF, :m7S_185, m7T_185 & $FFFF, :m7T_185
.dw m7S_186 & $FFFF, :m7S_186, m7T_186 & $FFFF, :m7T_186
.dw m7S_187 & $FFFF, :m7S_187, m7T_187 & $FFFF, :m7T_187
.dw m7S_188 & $FFFF, :m7S_188, m7T_188 & $FFFF, :m7T_188
.dw m7S_189 & $FFFF, :m7S_189, m7T_189 & $FFFF, :m7T_189
.dw m7S_190 & $FFFF, :m7S_190, m7T_190 & $FFFF, :m7T_190
.dw m7S_191 & $FFFF, :m7S_191, m7T_191 & $FFFF, :m7T_191
.dw m7S_192 & $FFFF, :m7S_192, m7T_192 & $FFFF, :m7T_192
.dw m7S_193 & $FFFF, :m7S_193, m7T_193 & $FFFF, :m7T_193
.dw m7S_194 & $FFFF, :m7S_194, m7T_194 & $FFFF, :m7T_194
.dw m7S_195 & $FFFF, :m7S_195, m7T_195 & $FFFF, :m7T_195
.dw m7S_196 & $FFFF, :m7S_196, m7T_196 & $FFFF, :m7T_196
.dw m7S_197 & $FFFF, :m7S_197, m7T_197 & $FFFF, :m7T_197
.dw m7S_198 & $FFFF, :m7S_198, m7T_198 & $FFFF, :m7T_198
.dw m7S_199 & $FFFF, :m7S_199, m7T_199 & $FFFF, :m7T_199
.dw m7S_200 & $FFFF, :m7S_200, m7T_200 & $FFFF, :m7T_200
.dw m7S_201 & $FFFF, :m7S_201, m7T_201 & $FFFF, :m7T_201
.dw m7S_202 & $FFFF, :m7S_202, m7T_202 & $FFFF, :m7T_202
.dw m7S_203 & $FFFF, :m7S_203, m7T_203 & $FFFF, :m7T_203
.dw m7S_204 & $FFFF, :m7S_204, m7T_204 & $FFFF, :m7T_204
.dw m7S_205 & $FFFF, :m7S_205, m7T_205 & $FFFF, :m7T_205
.dw m7S_206 & $FFFF, :m7S_206, m7T_206 & $FFFF, :m7T_206
.dw m7S_207 & $FFFF, :m7S_207, m7T_207 & $FFFF, :m7T_207
.dw m7S_208 & $FFFF, :m7S_208, m7T_208 & $FFFF, :m7T_208
.dw m7S_209 & $FFFF, :m7S_209, m7T_209 & $FFFF, :m7T_209
.dw m7S_210 & $FFFF, :m7S_210, m7T_210 & $FFFF, :m7T_210
.dw m7S_211 & $FFFF, :m7S_211, m7T_211 & $FFFF, :m7T_211
.dw m7S_212 & $FFFF, :m7S_212, m7T_212 & $FFFF, :m7T_212
.dw m7S_213 & $FFFF, :m7S_213, m7T_213 & $FFFF, :m7T_213
.dw m7S_214 & $FFFF, :m7S_214, m7T_214 & $FFFF, :m7T_214
.dw m7S_215 & $FFFF, :m7S_215, m7T_215 & $FFFF, :m7T_215
.dw m7S_216 & $FFFF, :m7S_216, m7T_216 & $FFFF, :m7T_216
.dw m7S_217 & $FFFF, :m7S_217, m7T_217 & $FFFF, :m7T_217
.dw m7S_218 & $FFFF, :m7S_218, m7T_218 & $FFFF, :m7T_218
.dw m7S_219 & $FFFF, :m7S_219, m7T_219 & $FFFF, :m7T_219
.dw m7S_220 & $FFFF, :m7S_220, m7T_220 & $FFFF, :m7T_220
.dw m7S_221 & $FFFF, :m7S_221, m7T_221 & $FFFF, :m7T_221
.dw m7S_222 & $FFFF, :m7S_222, m7T_222 & $FFFF, :m7T_222
.dw m7S_223 & $FFFF, :m7S_223, m7T_223 & $FFFF, :m7T_223
.dw m7S_224 & $FFFF, :m7S_224, m7T_224 & $FFFF, :m7T_224
.dw m7S_225 & $FFFF, :m7S_225, m7T_225 & $FFFF, :m7T_225
.dw m7S_226 & $FFFF, :m7S_226, m7T_226 & $FFFF, :m7T_226
.dw m7S_227 & $FFFF, :m7S_227, m7T_227 & $FFFF, :m7T_227
.dw m7S_228 & $FFFF, :m7S_228, m7T_228 & $FFFF, :m7T_228
.dw m7S_229 & $FFFF, :m7S_229, m7T_229 & $FFFF, :m7T_229
.dw m7S_230 & $FFFF, :m7S_230, m7T_230 & $FFFF, :m7T_230
.dw m7S_231 & $FFFF, :m7S_231, m7T_231 & $FFFF, :m7T_231
.dw m7S_232 & $FFFF, :m7S_232, m7T_232 & $FFFF, :m7T_232
.dw m7S_233 & $FFFF, :m7S_233, m7T_233 & $FFFF, :m7T_233
.dw m7S_234 & $FFFF, :m7S_234, m7T_234 & $FFFF, :m7T_234
.dw m7S_235 & $FFFF, :m7S_235, m7T_235 & $FFFF, :m7T_235
.dw m7S_236 & $FFFF, :m7S_236, m7T_236 & $FFFF, :m7T_236
.dw m7S_237 & $FFFF, :m7S_237, m7T_237 & $FFFF, :m7T_237
.dw m7S_238 & $FFFF, :m7S_238, m7T_238 & $FFFF, :m7T_238
.dw m7S_239 & $FFFF, :m7S_239, m7T_239 & $FFFF, :m7T_239
.dw m7S_240 & $FFFF, :m7S_240, m7T_240 & $FFFF, :m7T_240
.dw m7S_241 & $FFFF, :m7S_241, m7T_241 & $FFFF, :m7T_241
.dw m7S_242 & $FFFF, :m7S_242, m7T_242 & $FFFF, :m7T_242
.dw m7S_243 & $FFFF, :m7S_243, m7T_243 & $FFFF, :m7T_243
.dw m7S_244 & $FFFF, :m7S_244, m7T_244 & $FFFF, :m7T_244
.dw m7S_245 & $FFFF, :m7S_245, m7T_245 & $FFFF, :m7T_245
.dw m7S_246 & $FFFF, :m7S_246, m7T_246 & $FFFF, :m7T_246
.dw m7S_247 & $FFFF, :m7S_247, m7T_247 & $FFFF, :m7T_247
.dw m7S_248 & $FFFF, :m7S_248, m7T_248 & $FFFF, :m7T_248
.dw m7S_249 & $FFFF, :m7S_249, m7T_249 & $FFFF, :m7T_249
.dw m7S_250 & $FFFF, :m7S_250, m7T_250 & $FFFF, :m7T_250
.dw m7S_251 & $FFFF, :m7S_251, m7T_251 & $FFFF, :m7T_251
.dw m7S_252 & $FFFF, :m7S_252, m7T_252 & $FFFF, :m7T_252
.dw m7S_253 & $FFFF, :m7S_253, m7T_253 & $FFFF, :m7T_253
.dw m7S_254 & $FFFF, :m7S_254, m7T_254 & $FFFF, :m7T_254
.dw m7S_255 & $FFFF, :m7S_255, m7T_255 & $FFFF, :m7T_255
.ends
.section ".t49_m7_sin" superfree
m7_sin:
.dw 0, 6, 13, 19, 25, 31, 38, 44
.dw 50, 56, 62, 68, 74, 80, 86, 92
.dw 98, 104, 109, 115, 121, 126, 132, 137
.dw 142, 147, 152, 157, 162, 167, 172, 177
.dw 181, 185, 190, 194, 198, 202, 206, 209
.dw 213, 216, 220, 223, 226, 229, 231, 234
.dw 237, 239, 241, 243, 245, 247, 248, 250
.dw 251, 252, 253, 254, 255, 255, 256, 256
.dw 256, 256, 256, 255, 255, 254, 253, 252
.dw 251, 250, 248, 247, 245, 243, 241, 239
.dw 237, 234, 231, 229, 226, 223, 220, 216
.dw 213, 209, 206, 202, 198, 194, 190, 185
.dw 181, 177, 172, 167, 162, 157, 152, 147
.dw 142, 137, 132, 126, 121, 115, 109, 104
.dw 98, 92, 86, 80, 74, 68, 62, 56
.dw 50, 44, 38, 31, 25, 19, 13, 6
.dw 0, 65530, 65523, 65517, 65511, 65505, 65498, 65492
.dw 65486, 65480, 65474, 65468, 65462, 65456, 65450, 65444
.dw 65438, 65432, 65427, 65421, 65415, 65410, 65404, 65399
.dw 65394, 65389, 65384, 65379, 65374, 65369, 65364, 65359
.dw 65355, 65351, 65346, 65342, 65338, 65334, 65330, 65327
.dw 65323, 65320, 65316, 65313, 65310, 65307, 65305, 65302
.dw 65299, 65297, 65295, 65293, 65291, 65289, 65288, 65286
.dw 65285, 65284, 65283, 65282, 65281, 65281, 65280, 65280
.dw 65280, 65280, 65280, 65281, 65281, 65282, 65283, 65284
.dw 65285, 65286, 65288, 65289, 65291, 65293, 65295, 65297
.dw 65299, 65302, 65305, 65307, 65310, 65313, 65316, 65320
.dw 65323, 65327, 65330, 65334, 65338, 65342, 65346, 65351
.dw 65355, 65359, 65364, 65369, 65374, 65379, 65384, 65389
.dw 65394, 65399, 65404, 65410, 65415, 65421, 65427, 65432
.dw 65438, 65444, 65450, 65456, 65462, 65468, 65474, 65480
.dw 65486, 65492, 65498, 65505, 65511, 65517, 65523, 65530
.ends
.section ".d50_m7map0" superfree
m7map0: .incbin "build/m7map0.bin"
m7map0_end:
.ends
.section ".d51_m7chr0" superfree
m7chr0: .incbin "build/m7chr0.bin"
m7chr0_end:
.ends
.section ".d52_m7pal0" superfree
m7pal0: .incbin "build/m7pal0.bin"
m7pal0_end:
.ends
.section ".d53_m7skt0" superfree
m7skt0: .incbin "build/m7skt0.bin"
m7skt0_end:
.ends
.section ".d54_m7skm0" superfree
m7skm0: .incbin "build/m7skm0.bin"
m7skm0_end:
.ends
.section ".d55_m7skp0" superfree
m7skp0: .incbin "build/m7skp0.bin"
m7skp0_end:
.ends
.section ".d56_m7map1" superfree
m7map1: .incbin "build/m7map1.bin"
m7map1_end:
.ends
.section ".d57_m7chr1" superfree
m7chr1: .incbin "build/m7chr1.bin"
m7chr1_end:
.ends
.section ".d58_m7pal1" superfree
m7pal1: .incbin "build/m7pal1.bin"
m7pal1_end:
.ends
.section ".d59_m7skt1" superfree
m7skt1: .incbin "build/m7skt1.bin"
m7skt1_end:
.ends
.section ".d60_m7skm1" superfree
m7skm1: .incbin "build/m7skm1.bin"
m7skm1_end:
.ends
.section ".d61_m7skp1" superfree
m7skp1: .incbin "build/m7skp1.bin"
m7skp1_end:
.ends
.section ".d62_m7map2" superfree
m7map2: .incbin "build/m7map2.bin"
m7map2_end:
.ends
.section ".d63_m7chr2" superfree
m7chr2: .incbin "build/m7chr2.bin"
m7chr2_end:
.ends
.section ".d64_m7pal2" superfree
m7pal2: .incbin "build/m7pal2.bin"
m7pal2_end:
.ends
.section ".d65_m7skt2" superfree
m7skt2: .incbin "build/m7skt2.bin"
m7skt2_end:
.ends
.section ".d66_m7skm2" superfree
m7skm2: .incbin "build/m7skm2.bin"
m7skm2_end:
.ends
.section ".d67_m7skp2" superfree
m7skp2: .incbin "build/m7skp2.bin"
m7skp2_end:
.ends
.section ".d68_m7map3" superfree
m7map3: .incbin "build/m7map3.bin"
m7map3_end:
.ends
.section ".d69_m7chr3" superfree
m7chr3: .incbin "build/m7chr3.bin"
m7chr3_end:
.ends
.section ".d70_m7pal3" superfree
m7pal3: .incbin "build/m7pal3.bin"
m7pal3_end:
.ends
.section ".d71_m7skt3" superfree
m7skt3: .incbin "build/m7skt3.bin"
m7skt3_end:
.ends
.section ".d72_m7skm3" superfree
m7skm3: .incbin "build/m7skm3.bin"
m7skm3_end:
.ends
.section ".d73_m7skp3" superfree
m7skp3: .incbin "build/m7skp3.bin"
m7skp3_end:
.ends
.section ".d74_m7fact" superfree
m7fact: .incbin "build/m7fact.bin"
m7fact_end:
.ends
.section ".d75_m7facm" superfree
m7facm: .incbin "build/m7facm.bin"
m7facm_end:
.ends
.section ".d76_m7facp" superfree
m7facp: .incbin "build/m7facp.bin"
m7facp_end:
.ends
.section ".t77_m7_scn" superfree
m7_scn:
.dw m7map0 & $FFFF, :m7map0, m7chr0 & $FFFF, :m7chr0, m7pal0 & $FFFF, :m7pal0, m7skt0 & $FFFF, :m7skt0
.dw 11264, m7skm0 & $FFFF, :m7skm0, m7skp0 & $FFFF, :m7skp0, m7map1 & $FFFF, :m7map1, m7chr1 & $FFFF
.dw :m7chr1, m7pal1 & $FFFF, :m7pal1, m7skt1 & $FFFF, :m7skt1, 7488, m7skm1 & $FFFF, :m7skm1
.dw m7skp1 & $FFFF, :m7skp1, m7map2 & $FFFF, :m7map2, m7chr2 & $FFFF, :m7chr2, m7pal2 & $FFFF, :m7pal2
.dw m7skt2 & $FFFF, :m7skt2, 5344, m7skm2 & $FFFF, :m7skm2, m7skp2 & $FFFF, :m7skp2, m7map3 & $FFFF
.dw :m7map3, m7chr3 & $FFFF, :m7chr3, m7pal3 & $FFFF, :m7pal3, m7skt3 & $FFFF, :m7skt3, 10912
.dw m7skm3 & $FFFF, :m7skm3, m7skp3 & $FFFF, :m7skp3, m7fact & $FFFF, :m7fact, 9152, m7facm & $FFFF
.dw :m7facm, m7facp & $FFFF, :m7facp
.ends
.section ".d78_m7surf0" superfree
m7surf0: .incbin "build/m7surf0.bin"
m7surf0_end:
.ends
.section ".t79_m7wp0" superfree
m7wp0:
.dw 200, 820, 188, 783, 182, 745, 180, 706
.dw 179, 668, 180, 629, 181, 591, 184, 552
.dw 187, 514, 192, 475, 197, 437, 203, 399
.dw 212, 361, 223, 324, 237, 289, 257, 255
.dw 281, 226, 311, 201, 346, 185, 383, 176
.dw 422, 171, 460, 169, 499, 169, 537, 170
.dw 576, 172, 614, 175, 653, 180, 690, 188
.dw 727, 201, 760, 220, 787, 248, 808, 280
.dw 824, 315, 835, 352, 841, 390, 837, 428
.dw 813, 458, 782, 480, 749, 501, 719, 524
.dw 700, 557, 710, 594, 732, 626, 756, 655
.dw 782, 684, 805, 715, 820, 750, 808, 786
.dw 782, 815, 751, 837, 717, 855, 681, 870
.dw 644, 881, 606, 885, 567, 883, 529, 878
.dw 491, 872, 453, 865, 415, 859, 376, 858
.dw 338, 861, 299, 863, 261, 861, 225, 848
.ends
.section ".d80_m7surf1" superfree
m7surf1: .incbin "build/m7surf1.bin"
m7surf1_end:
.ends
.section ".t81_m7wp1" superfree
m7wp1:
.dw 160, 860, 133, 819, 122, 772, 119, 724
.dw 122, 675, 128, 627, 136, 579, 148, 532
.dw 172, 490, 202, 452, 233, 414, 256, 372
.dw 256, 324, 236, 281, 211, 239, 195, 193
.dw 226, 160, 272, 144, 320, 135, 368, 132
.dw 416, 138, 455, 167, 482, 207, 507, 249
.dw 535, 287, 580, 294, 615, 261, 645, 222
.dw 676, 185, 716, 160, 763, 171, 803, 197
.dw 839, 231, 867, 270, 883, 316, 887, 364
.dw 885, 412, 877, 460, 865, 507, 845, 551
.dw 807, 580, 760, 589, 711, 591, 663, 597
.dw 642, 633, 670, 673, 703, 708, 737, 742
.dw 771, 777, 803, 814, 820, 858, 782, 885
.dw 734, 894, 686, 898, 637, 900, 589, 900
.dw 540, 900, 491, 900, 443, 901, 394, 902
.dw 346, 901, 297, 899, 249, 894, 202, 883
.ends
.section ".d82_m7surf2" superfree
m7surf2: .incbin "build/m7surf2.bin"
m7surf2_end:
.ends
.section ".t83_m7wp2" superfree
m7wp2:
.dw 180, 860, 180, 801, 180, 742, 180, 683
.dw 180, 625, 180, 566, 180, 507, 180, 448
.dw 180, 390, 180, 331, 180, 272, 180, 213
.dw 205, 180, 263, 180, 322, 180, 381, 180
.dw 440, 180, 460, 218, 460, 277, 460, 336
.dw 460, 395, 473, 440, 532, 440, 591, 440
.dw 650, 440, 708, 440, 767, 440, 820, 433
.dw 820, 375, 820, 316, 820, 257, 820, 198
.dw 860, 180, 900, 198, 900, 257, 900, 316
.dw 900, 375, 900, 433, 900, 492, 900, 551
.dw 900, 610, 900, 668, 900, 727, 900, 786
.dw 900, 845, 856, 860, 797, 860, 738, 860
.dw 680, 860, 621, 860, 600, 822, 600, 763
.dw 600, 705, 600, 646, 547, 640, 488, 640
.dw 430, 640, 380, 648, 380, 707, 380, 766
.dw 380, 825, 356, 860, 297, 860, 238, 860
.ends
.section ".t84_m7_course" superfree
m7_course:
.dw m7surf0 & $FFFF, :m7surf0, m7wp0 & $FFFF, :m7wp0, m7surf1 & $FFFF, :m7surf1, m7wp1 & $FFFF, :m7wp1
.dw m7surf2 & $FFFF, :m7surf2, m7wp2 & $FFFF, :m7wp2
.ends
.section ".d85_m7spr" superfree
m7spr: .incbin "build/m7spr.bin"
m7spr_end:
.ends
.section ".d86_m7spr_pal" superfree
m7spr_pal: .incbin "build/m7spr_pal.bin"
m7spr_pal_end:
.ends
.section ".t87_m7spr_ptr" superfree
m7spr_ptr:
.dw m7spr & $FFFF, :m7spr, m7spr_pal & $FFFF, :m7spr_pal
.ends
.section ".d88_logo_t" superfree
logo_t: .incbin "build/logo_t.bin"
logo_t_end:
.ends
.section ".d89_logo_p" superfree
logo_p: .incbin "build/logo_p.bin"
logo_p_end:
.ends
.section ".t90_logo_ptr" superfree
logo_ptr:
.dw logo_t & $FFFF, :logo_t, 1024, logo_p & $FFFF, :logo_p
.ends
.section ".d91_hk_tiles" superfree
hk_tiles: .incbin "build/hk_tiles.bin"
hk_tiles_end:
.ends
.section ".d92_hk_map" superfree
hk_map: .incbin "build/hk_map.bin"
hk_map_end:
.ends
.section ".d93_hk_pal" superfree
hk_pal: .incbin "build/hk_pal.bin"
hk_pal_end:
.ends
.section ".d94_hk_spr" superfree
hk_spr: .incbin "build/hk_spr.bin"
hk_spr_end:
.ends
.section ".d95_hk_spr_pal" superfree
hk_spr_pal: .incbin "build/hk_spr_pal.bin"
hk_spr_pal_end:
.ends
.section ".t96_hk_ptr" superfree
hk_ptr:
.dw hk_tiles & $FFFF, :hk_tiles, 2432, hk_map & $FFFF, :hk_map, hk_pal & $FFFF, :hk_pal, hk_spr & $FFFF
.dw :hk_spr, 2048, hk_spr_pal & $FFFF, :hk_spr_pal
.ends
.section ".d97_cl_tiles" superfree
cl_tiles: .incbin "build/cl_tiles.bin"
cl_tiles_end:
.ends
.section ".d98_cl_map" superfree
cl_map: .incbin "build/cl_map.bin"
cl_map_end:
.ends
.section ".d99_cl_pal" superfree
cl_pal: .incbin "build/cl_pal.bin"
cl_pal_end:
.ends
.section ".d100_cl_spr" superfree
cl_spr: .incbin "build/cl_spr.bin"
cl_spr_end:
.ends
.section ".d101_cl_spr_pal" superfree
cl_spr_pal: .incbin "build/cl_spr_pal.bin"
cl_spr_pal_end:
.ends
.section ".t102_cl_ptr" superfree
cl_ptr:
.dw cl_tiles & $FFFF, :cl_tiles, 4896, cl_map & $FFFF, :cl_map, cl_pal & $FFFF, :cl_pal, cl_spr & $FFFF
.dw :cl_spr, 2048, cl_spr_pal & $FFFF, :cl_spr_pal
.ends
.section ".d103_pl_spr" superfree
pl_spr: .incbin "build/pl_spr.bin"
pl_spr_end:
.ends
.section ".d104_pl_spr_pal" superfree
pl_spr_pal: .incbin "build/pl_spr_pal.bin"
pl_spr_pal_end:
.ends
.section ".t105_pl_spr_ptr" superfree
pl_spr_ptr:
.dw pl_spr & $FFFF, :pl_spr, 16384, pl_spr_pal & $FFFF, :pl_spr_pal
.ends
.section ".t106_pl_rooms" superfree
pl_rooms:
.db 10, 1, 0, 8, 11, 1, 8, 8, 12, 1, 16, 2, 13, 2, 18, 10
.db 14, 2, 28, 8, 15, 2, 36, 2, 16, 3, 38, 9, 17, 3, 47, 8
.db 18, 3, 55, 3
.ends
.section ".t107_pl_ents" superfree
pl_ents:
.db 0, 2, 10, 1, 10, 10, 2, 22, 9, 1, 35, 10, 3, 38, 5, 4
.db 50, 5, 1, 58, 10, 5, 55, 10, 0, 1, 10, 2, 18, 10, 3, 20
.db 4, 4, 32, 8, 1, 38, 10, 1, 42, 10, 3, 54, 5, 5, 60, 10
.db 0, 2, 10, 6, 11, 9, 0, 2, 10, 4, 9, 10, 2, 20, 10, 3
.db 23, 4, 1, 33, 4, 4, 37, 4, 2, 47, 10, 1, 52, 10, 3, 57
.db 4, 5, 61, 10, 0, 1, 10, 4, 16, 8, 1, 31, 10, 2, 35, 10
.db 3, 37, 5, 4, 50, 10, 1, 56, 10, 5, 61, 10, 0, 2, 10, 6
.db 11, 9, 0, 2, 10, 1, 8, 10, 4, 20, 6, 2, 30, 10, 3, 34
.db 4, 4, 48, 7, 1, 55, 10, 3, 59, 4, 5, 62, 10, 0, 1, 10
.db 4, 19, 10, 2, 23, 10, 1, 35, 9, 3, 38, 3, 4, 52, 10, 1
.db 57, 10, 5, 61, 10, 0, 2, 10, 6, 11, 5, 7, 13, 2
.ends
.section ".t108_area_music" superfree
area_music:
.db 0, 1, 2, 3, 4, 5, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5
.db 5, 5, 5
.ends
.section ".t109_item_name" superfree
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
.dw 104, 105
.ends
.section ".t110_item_kind" superfree
item_kind:
.db 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2
.db 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 6, 6
.db 6, 6, 7, 7, 7, 7, 7, 8, 8, 8, 8, 8, 8, 8, 8, 9
.db 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 10, 10
.db 11, 11, 11, 11, 5, 5, 5, 5, 5, 5
.ends
.section ".t111_item_price" superfree
item_price:
.dw 0, 299, 299, 399, 499, 599, 699, 699
.dw 1299, 1999, 699, 599, 399, 899, 1499, 499
.dw 199, 199, 999, 1499, 299, 899, 399, 199
.dw 799, 1999, 599, 299, 99, 699, 299, 999
.dw 199, 399, 599, 499, 1299, 299, 199, 999
.dw 2999, 1999, 999, 499, 799, 1499, 2499, 2999
.dw 199, 99, 199, 399, 199, 299, 799, 299
.dw 399, 499, 299, 399, 299, 999, 399, 599
.dw 1499, 199, 1999, 1299, 599, 999, 299, 499
.dw 399, 299, 599, 2499, 499, 4999, 599, 1200
.dw 200, 800, 700, 700, 0, 300, 400, 200
.dw 200, 200, 200, 100, 100, 100, 0, 0
.dw 600, 700, 900, 500, 899, 699, 999, 799
.dw 599, 1199
.ends
.section ".t112_item_energy" superfree
item_energy:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 120
.db 25, 80, 60, 70, 5, 45, 40, 15, 20, 25, 20, 30, 45, 35, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t113_item_rare" superfree
item_rare:
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t114_item_section" superfree
item_section:
.db 3, 3, 3, 1, 1, 1, 3, 3, 3, 3, 3, 1, 3, 0, 0, 0
.db 2, 2, 3, 1, 3, 3, 3, 1, 0, 0, 3, 0, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.db 3, 3, 3, 3, 3, 3, 3, 3, 3, 3
.ends
.section ".d115_icons_a" superfree
icons_a: .incbin "build/icons_a.bin"
icons_a_end:
.ends
.section ".d116_icons_b" superfree
icons_b: .incbin "build/icons_b.bin"
icons_b_end:
.ends
.section ".d117_icon_pal" superfree
icon_pal: .incbin "build/icon_pal.bin"
icon_pal_end:
.ends
.section ".t118_icons_ptr" superfree
icons_ptr:
.dw icons_a & $FFFF, :icons_a, icons_b & $FFFF, :icons_b, icon_pal & $FFFF, :icon_pal
.ends
.section ".t119_don_clothes" superfree
don_clothes:
.db 1, 23, 2, 17, 3, 14, 4, 12, 5, 12, 6, 12, 7, 9, 8, 5
.db 9, 3, 10, 17, 11, 9, 12, 9, 13, 8, 14, 3, 15, 7, 16, 11
.db 17, 8, 18, 8, 19, 5, 20, 7, 21, 2, 22, 5, 23, 6, 24, 7
.db 25, 2, 26, 6, 27, 6, 62, 9, 63, 6, 64, 2, 65, 6
.ends
.section ".t120_don_wares" superfree
don_wares:
.db 28, 21, 29, 7, 30, 9, 31, 5, 32, 13, 33, 7, 34, 5, 35, 6
.db 36, 3, 37, 7, 38, 6, 39, 4, 40, 2, 41, 3, 42, 3, 43, 3
.db 44, 3, 45, 2, 46, 2, 47, 1, 48, 16, 49, 11, 50, 11, 51, 5
.db 52, 16, 53, 6, 54, 3, 55, 9, 56, 5, 57, 6, 58, 6, 59, 4
.db 60, 5, 61, 3, 66, 2, 67, 3, 68, 4, 69, 2, 70, 5, 71, 2
.db 72, 2, 73, 2, 74, 2, 75, 1, 76, 4, 77, 1, 78, 8
.ends
.section ".t121_don_all" superfree
don_all:
.db 1, 11, 2, 8, 3, 7, 4, 6, 5, 6, 6, 6, 7, 4, 8, 2
.db 9, 2, 10, 8, 11, 4, 12, 4, 13, 4, 14, 2, 15, 3, 16, 5
.db 17, 4, 18, 4, 19, 2, 20, 3, 21, 1, 22, 2, 23, 3, 24, 3
.db 25, 1, 26, 3, 27, 3, 28, 11, 29, 4, 30, 4, 31, 3, 32, 7
.db 33, 4, 34, 3, 35, 3, 36, 2, 37, 4, 38, 3, 39, 2, 40, 1
.db 41, 1, 42, 2, 43, 2, 44, 2, 45, 1, 46, 1, 47, 1, 48, 8
.db 49, 5, 50, 5, 51, 3, 52, 8, 53, 3, 54, 2, 55, 4, 56, 3
.db 57, 3, 58, 3, 59, 2, 60, 3, 61, 2, 62, 4, 63, 3, 64, 1
.db 65, 3, 66, 1, 67, 2, 68, 2, 69, 1, 70, 3, 71, 1, 72, 1
.db 73, 1, 74, 1, 75, 1, 76, 2, 77, 1, 78, 2
.ends
.section ".t122_shop_buffet" superfree
shop_buffet:
.db 79, 80, 81, 82, 83, 87, 0
.ends
.section ".t123_shop_papa" superfree
shop_papa:
.db 85, 86, 87, 0
.ends
.section ".t124_shop_vending" superfree
shop_vending:
.db 87, 88, 89, 0
.ends
.section ".t125_shop_flea" superfree
shop_flea:
.db 90, 89, 87, 76, 71, 72, 73, 100, 101, 102, 103, 104, 105, 0
.ends
.section ".t126_shop_binmart" superfree
shop_binmart:
.db 62, 28, 52, 55, 48, 0
.ends
.section ".t127_shop_tab" superfree
shop_tab:
.dw shop_buffet & $FFFF, :shop_buffet, shop_papa & $FFFF, :shop_papa, shop_vending & $FFFF, :shop_vending, shop_flea & $FFFF, :shop_flea
.dw shop_binmart & $FFFF, :shop_binmart
.ends
.section ".d128_chr0" superfree
chr0: .incbin "build/chr0.bin"
chr0_end:
.ends
.section ".d129_chr0_pal" superfree
chr0_pal: .incbin "build/chr0_pal.bin"
chr0_pal_end:
.ends
.section ".d130_chr1" superfree
chr1: .incbin "build/chr1.bin"
chr1_end:
.ends
.section ".d131_chr1_pal" superfree
chr1_pal: .incbin "build/chr1_pal.bin"
chr1_pal_end:
.ends
.section ".d132_chr2" superfree
chr2: .incbin "build/chr2.bin"
chr2_end:
.ends
.section ".d133_chr2_pal" superfree
chr2_pal: .incbin "build/chr2_pal.bin"
chr2_pal_end:
.ends
.section ".d134_chr3" superfree
chr3: .incbin "build/chr3.bin"
chr3_end:
.ends
.section ".d135_chr3_pal" superfree
chr3_pal: .incbin "build/chr3_pal.bin"
chr3_pal_end:
.ends
.section ".d136_chr4" superfree
chr4: .incbin "build/chr4.bin"
chr4_end:
.ends
.section ".d137_chr4_pal" superfree
chr4_pal: .incbin "build/chr4_pal.bin"
chr4_pal_end:
.ends
.section ".d138_chr5" superfree
chr5: .incbin "build/chr5.bin"
chr5_end:
.ends
.section ".d139_chr5_pal" superfree
chr5_pal: .incbin "build/chr5_pal.bin"
chr5_pal_end:
.ends
.section ".d140_chr6" superfree
chr6: .incbin "build/chr6.bin"
chr6_end:
.ends
.section ".d141_chr6_pal" superfree
chr6_pal: .incbin "build/chr6_pal.bin"
chr6_pal_end:
.ends
.section ".d142_chr7" superfree
chr7: .incbin "build/chr7.bin"
chr7_end:
.ends
.section ".d143_chr7_pal" superfree
chr7_pal: .incbin "build/chr7_pal.bin"
chr7_pal_end:
.ends
.section ".d144_chr8" superfree
chr8: .incbin "build/chr8.bin"
chr8_end:
.ends
.section ".d145_chr8_pal" superfree
chr8_pal: .incbin "build/chr8_pal.bin"
chr8_pal_end:
.ends
.section ".d146_chr9" superfree
chr9: .incbin "build/chr9.bin"
chr9_end:
.ends
.section ".d147_chr9_pal" superfree
chr9_pal: .incbin "build/chr9_pal.bin"
chr9_pal_end:
.ends
.section ".d148_chr10" superfree
chr10: .incbin "build/chr10.bin"
chr10_end:
.ends
.section ".d149_chr10_pal" superfree
chr10_pal: .incbin "build/chr10_pal.bin"
chr10_pal_end:
.ends
.section ".d150_chr11" superfree
chr11: .incbin "build/chr11.bin"
chr11_end:
.ends
.section ".d151_chr11_pal" superfree
chr11_pal: .incbin "build/chr11_pal.bin"
chr11_pal_end:
.ends
.section ".d152_chr12" superfree
chr12: .incbin "build/chr12.bin"
chr12_end:
.ends
.section ".d153_chr12_pal" superfree
chr12_pal: .incbin "build/chr12_pal.bin"
chr12_pal_end:
.ends
.section ".d154_chr13" superfree
chr13: .incbin "build/chr13.bin"
chr13_end:
.ends
.section ".d155_chr13_pal" superfree
chr13_pal: .incbin "build/chr13_pal.bin"
chr13_pal_end:
.ends
.section ".d156_chr14" superfree
chr14: .incbin "build/chr14.bin"
chr14_end:
.ends
.section ".d157_chr14_pal" superfree
chr14_pal: .incbin "build/chr14_pal.bin"
chr14_pal_end:
.ends
.section ".t158_chr_tab" superfree
chr_tab:
.dw chr0 & $FFFF, :chr0, chr1 & $FFFF, :chr1, chr2 & $FFFF, :chr2, chr3 & $FFFF, :chr3
.dw chr4 & $FFFF, :chr4, chr5 & $FFFF, :chr5, chr6 & $FFFF, :chr6, chr7 & $FFFF, :chr7
.dw chr8 & $FFFF, :chr8, chr9 & $FFFF, :chr9, chr10 & $FFFF, :chr10, chr11 & $FFFF, :chr11
.dw chr12 & $FFFF, :chr12, chr13 & $FFFF, :chr13, chr14 & $FFFF, :chr14
.ends
.section ".t159_chr_pal_tab" superfree
chr_pal_tab:
.dw chr0_pal & $FFFF, :chr0_pal, chr1_pal & $FFFF, :chr1_pal, chr2_pal & $FFFF, :chr2_pal, chr3_pal & $FFFF, :chr3_pal
.dw chr4_pal & $FFFF, :chr4_pal, chr5_pal & $FFFF, :chr5_pal, chr6_pal & $FFFF, :chr6_pal, chr7_pal & $FFFF, :chr7_pal
.dw chr8_pal & $FFFF, :chr8_pal, chr9_pal & $FFFF, :chr9_pal, chr10_pal & $FFFF, :chr10_pal, chr11_pal & $FFFF, :chr11_pal
.dw chr12_pal & $FFFF, :chr12_pal, chr13_pal & $FFFF, :chr13_pal, chr14_pal & $FFFF, :chr14_pal
.ends
.section ".d160_farmer0" superfree
farmer0: .incbin "build/farmer0.bin"
farmer0_end:
.ends
.section ".d161_farmer1" superfree
farmer1: .incbin "build/farmer1.bin"
farmer1_end:
.ends
.section ".d162_farmer2" superfree
farmer2: .incbin "build/farmer2.bin"
farmer2_end:
.ends
.section ".d163_farmer3" superfree
farmer3: .incbin "build/farmer3.bin"
farmer3_end:
.ends
.section ".d164_farmer4" superfree
farmer4: .incbin "build/farmer4.bin"
farmer4_end:
.ends
.section ".d165_farmer5" superfree
farmer5: .incbin "build/farmer5.bin"
farmer5_end:
.ends
.section ".d166_farmer6" superfree
farmer6: .incbin "build/farmer6.bin"
farmer6_end:
.ends
.section ".d167_farmer7" superfree
farmer7: .incbin "build/farmer7.bin"
farmer7_end:
.ends
.section ".d168_farmer8" superfree
farmer8: .incbin "build/farmer8.bin"
farmer8_end:
.ends
.section ".d169_farmer9" superfree
farmer9: .incbin "build/farmer9.bin"
farmer9_end:
.ends
.section ".d170_farmer10" superfree
farmer10: .incbin "build/farmer10.bin"
farmer10_end:
.ends
.section ".d171_farmer11" superfree
farmer11: .incbin "build/farmer11.bin"
farmer11_end:
.ends
.section ".t172_farmer_tab" superfree
farmer_tab:
.dw farmer0 & $FFFF, :farmer0, farmer1 & $FFFF, :farmer1, farmer2 & $FFFF, :farmer2, farmer3 & $FFFF, :farmer3
.dw farmer4 & $FFFF, :farmer4, farmer5 & $FFFF, :farmer5, farmer6 & $FFFF, :farmer6, farmer7 & $FFFF, :farmer7
.dw farmer8 & $FFFF, :farmer8, farmer9 & $FFFF, :farmer9, farmer10 & $FFFF, :farmer10, farmer11 & $FFFF, :farmer11
.ends
.section ".t173_look_skin" superfree
look_skin:
.dw 26527, 22302, 20254, 16027, 12856, 10676, 9617, 7470
.ends
.section ".t174_look_hair" superfree
look_hair:
.dw 5425, 4300, 5253, 3139, 13118, 8858, 5465, 4340
.dw 7570, 5422, 30620, 25335, 23102, 18873, 28204, 23976
.ends
.section ".t175_look_shirt" superfree
look_shirt:
.dw 10587, 7414, 12940, 9704, 28202, 22951, 13118, 8858
.dw 28119, 21841, 26303, 22043, 30686, 26425, 10504, 7366
.ends
.section ".t176_look_fixed" superfree
look_fixed:
.dw 9418, 18792, 14598, 7469, 31743, 16189, 11929, 22175
.dw 10473
.ends
.section ".t177_npc_moody" superfree
npc_moody:
.db 0, 64, 0, 0, 110, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
.ends
.section ".t178_npc_chr" superfree
npc_chr:
.db 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14
.ends
.section ".t179_npc_name" superfree
npc_name:
.dw 106, 130, 154, 178, 202, 226, 250, 274
.dw 298, 322, 346, 370, 394, 418, 442
.ends
.section ".t180_npc_bday" superfree
npc_bday:
.db 1, 8, 0, 19, 2, 3, 3, 11, 0, 27, 3, 25, 1, 15, 2, 21
.db 2, 9, 0, 4, 1, 28, 3, 2, 1, 3, 2, 14, 0, 12
.ends
.section ".t181_npc_sched" superfree
npc_sched:
.db 1, 15, 5, 1, 14, 4, 1, 13, 7, 1, 10, 18, 255, 0, 0, 1
.db 15, 5, 1, 14, 4, 1, 13, 7, 1, 10, 18, 255, 0, 0, 1, 15
.db 5, 1, 14, 4, 1, 13, 7, 1, 10, 18, 255, 0, 0, 1, 15, 5
.db 1, 14, 4, 1, 13, 7, 1, 10, 18, 255, 0, 0, 1, 15, 5, 1
.db 14, 4, 1, 13, 7, 1, 10, 18, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 15, 5, 1, 18, 4, 4
.db 6, 9, 1, 18, 25, 255, 0, 0, 1, 15, 5, 1, 18, 4, 4, 6
.db 9, 1, 18, 25, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255
.db 0, 0, 255, 0, 0, 1, 15, 5, 1, 18, 4, 4, 6, 9, 1, 18
.db 25, 255, 0, 0, 1, 15, 5, 1, 18, 4, 4, 6, 9, 1, 18, 25
.db 255, 0, 0, 1, 15, 5, 1, 18, 4, 4, 6, 9, 1, 18, 25, 255
.db 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 1, 15, 5, 1, 6, 25, 3, 5, 10, 1, 14, 25, 255, 0, 0, 1
.db 15, 5, 1, 6, 25, 3, 5, 10, 1, 14, 25, 255, 0, 0, 1, 15
.db 5, 1, 6, 25, 3, 5, 10, 1, 14, 25, 255, 0, 0, 1, 15, 5
.db 1, 6, 25, 3, 5, 10, 1, 14, 25, 255, 0, 0, 1, 15, 5, 1
.db 6, 25, 3, 5, 10, 1, 14, 25, 255, 0, 0, 1, 15, 5, 1, 37
.db 8, 1, 16, 7, 1, 37, 9, 255, 0, 0, 1, 15, 5, 1, 37, 8
.db 1, 16, 7, 1, 37, 9, 255, 0, 0, 1, 15, 5, 1, 37, 8, 1
.db 16, 7, 1, 37, 9, 255, 0, 0, 1, 15, 5, 1, 37, 8, 1, 16
.db 7, 1, 37, 9, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 1, 15, 5, 1, 37, 8, 1, 16, 7, 1
.db 37, 9, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 1, 15, 5, 1, 5, 5, 1, 13, 8, 1, 6, 5, 255
.db 0, 0, 1, 15, 5, 1, 5, 5, 1, 13, 8, 1, 6, 5, 255, 0
.db 0, 1, 15, 5, 1, 5, 5, 1, 13, 8, 1, 6, 5, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 1
.db 15, 5, 1, 5, 5, 1, 13, 8, 1, 6, 5, 255, 0, 0, 1, 15
.db 5, 1, 5, 5, 1, 13, 8, 1, 6, 5, 255, 0, 0, 1, 15, 5
.db 1, 31, 16, 1, 16, 8, 1, 33, 16, 255, 0, 0, 1, 15, 5, 1
.db 31, 16, 1, 16, 8, 1, 33, 16, 255, 0, 0, 1, 15, 5, 1, 31
.db 16, 1, 16, 8, 1, 33, 16, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 15, 5, 1, 31, 16, 1
.db 16, 8, 1, 33, 16, 255, 0, 0, 1, 15, 5, 1, 31, 16, 1, 16
.db 8, 1, 33, 16, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 1, 15, 5, 1, 10, 5, 4, 11, 9, 1
.db 30, 20, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 1, 15, 5, 1, 10, 5, 4, 11, 9, 1, 30, 20
.db 255, 0, 0, 1, 15, 5, 1, 10, 5, 4, 11, 9, 1, 30, 20, 255
.db 0, 0, 1, 15, 5, 1, 10, 5, 4, 11, 9, 1, 30, 20, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 1, 15, 5, 1, 10, 5, 4, 11, 9, 1, 30, 20, 255, 0, 0, 255
.db 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 15
.db 5, 1, 12, 25, 5, 24, 15, 1, 4, 25, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 15, 5, 1
.db 12, 25, 5, 24, 15, 1, 4, 25, 255, 0, 0, 1, 15, 5, 1, 12
.db 25, 5, 24, 15, 1, 4, 25, 255, 0, 0, 1, 15, 5, 1, 12, 25
.db 5, 24, 15, 1, 4, 25, 255, 0, 0, 1, 15, 5, 1, 12, 25, 5
.db 24, 15, 1, 4, 25, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 22, 6
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255
.db 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 1, 22, 6, 255, 0
.db 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0
.db 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255
.db 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0
.db 0, 255, 0, 0, 5, 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5
.db 255, 0, 0, 5, 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255
.db 0, 0, 5, 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255, 0
.db 0, 5, 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255, 0, 0
.db 5, 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255, 0, 0, 5
.db 18, 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255, 0, 0, 5, 18
.db 5, 5, 22, 9, 5, 18, 5, 5, 19, 5, 255, 0, 0, 3, 16, 5
.db 3, 16, 5, 3, 16, 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3
.db 16, 5, 3, 16, 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3, 16
.db 5, 3, 16, 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3, 16, 5
.db 3, 16, 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3, 16, 5, 3
.db 16, 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3, 16, 5, 3, 16
.db 5, 3, 16, 5, 255, 0, 0, 3, 16, 5, 3, 16, 5, 3, 16, 5
.db 3, 16, 5, 255, 0, 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4
.db 10, 8, 255, 0, 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10
.db 8, 255, 0, 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10, 8
.db 255, 0, 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10, 8, 255
.db 0, 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10, 8, 255, 0
.db 0, 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10, 8, 255, 0, 0
.db 4, 9, 8, 4, 8, 8, 4, 9, 8, 4, 10, 8, 255, 0, 0, 8
.db 8, 8, 8, 8, 8, 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8
.db 8, 8, 8, 8, 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8, 8
.db 8, 8, 8, 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8, 8, 8
.db 8, 8, 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8, 8, 8, 8
.db 8, 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8, 8, 8, 8, 8
.db 8, 8, 8, 255, 0, 0, 255, 0, 0, 8, 8, 8, 8, 8, 8, 8
.db 8, 8, 255, 0, 0, 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19
.db 14, 255, 0, 0, 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14
.db 255, 0, 0, 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14, 255
.db 0, 0, 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14, 255, 0
.db 0, 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14, 255, 0, 0
.db 255, 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14, 255, 0, 0, 255
.db 0, 0, 6, 19, 14, 0, 12, 8, 6, 19, 14, 255, 0, 0, 7, 11
.db 5, 7, 8, 7, 7, 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5
.db 7, 8, 7, 7, 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5, 7
.db 8, 7, 7, 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5, 7, 8
.db 7, 7, 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5, 7, 8, 7
.db 7, 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5, 7, 8, 7, 7
.db 9, 6, 7, 8, 8, 255, 0, 0, 7, 11, 5, 7, 8, 7, 7, 9
.db 6, 7, 8, 8, 255, 0, 0
.ends
.section ".t182_npc_love" superfree
npc_love:
.db 90, 64, 69, 54, 85, 40, 82, 76, 14, 46, 51, 90, 8, 83, 73, 64
.db 22, 53, 77, 86, 41, 89, 75, 13, 19, 36, 79, 72, 74, 71, 29, 30
.db 70, 54, 18, 42, 75, 76, 25, 55, 37, 52, 59, 61, 58
.ends
.section ".t183_npc_like" superfree
npc_like:
.db 91, 68, 32, 86, 72, 87, 24, 50, 90, 44, 63, 80, 18, 55, 88, 90
.db 84, 70, 42, 85, 71, 81, 24, 50, 90, 20, 44, 90, 85, 56, 90, 32
.db 68, 87, 20, 72, 24, 62, 82, 90, 63, 80, 55, 60, 92
.ends
.section ".t184_npc_hate" superfree
npc_hate:
.db 87, 49, 0, 64, 53, 0, 19, 89, 0, 54, 82, 0, 90, 23, 0, 87
.db 54, 0, 55, 15, 0, 49, 19, 0, 13, 62, 0, 64, 69, 0, 89, 87
.db 0, 53, 64, 0, 19, 35, 0, 54, 42, 0, 87, 89, 0
.ends
.section ".t185_ln_intro" superfree
ln_intro:
.dw 107, 131, 155, 179, 203, 227, 251, 275
.dw 299, 323, 347, 371, 395, 419, 443
.ends
.section ".t186_ln_chat" superfree
ln_chat:
.dw 108, 109, 110, 111, 112, 132, 133, 134
.dw 135, 136, 156, 157, 158, 159, 160, 180
.dw 181, 182, 183, 184, 204, 205, 206, 207
.dw 208, 228, 229, 230, 231, 232, 252, 253
.dw 254, 255, 256, 276, 277, 278, 279, 280
.dw 300, 301, 302, 303, 304, 324, 325, 326
.dw 327, 328, 348, 349, 350, 351, 352, 372
.dw 373, 374, 375, 376, 396, 397, 398, 399
.dw 400, 420, 421, 422, 423, 424, 444, 445
.dw 446, 447, 448
.ends
.section ".t187_ln_season" superfree
ln_season:
.dw 113, 114, 115, 116, 137, 138, 139, 140
.dw 161, 162, 163, 164, 185, 186, 187, 188
.dw 209, 210, 211, 212, 233, 234, 235, 236
.dw 257, 258, 259, 260, 281, 282, 283, 284
.dw 305, 306, 307, 308, 329, 330, 331, 332
.dw 353, 354, 355, 356, 377, 378, 379, 380
.dw 401, 402, 403, 404, 425, 426, 427, 428
.dw 449, 450, 451, 452
.ends
.section ".t188_ln_hearts" superfree
ln_hearts:
.dw 117, 118, 119, 120, 141, 142, 143, 144
.dw 165, 166, 167, 168, 189, 190, 191, 192
.dw 213, 214, 215, 216, 237, 238, 239, 240
.dw 261, 262, 263, 264, 285, 286, 287, 288
.dw 309, 310, 311, 312, 333, 334, 335, 336
.dw 357, 358, 359, 360, 381, 382, 383, 384
.dw 405, 406, 407, 408, 429, 430, 431, 432
.dw 453, 454, 455, 456
.ends
.section ".t189_ln_love" superfree
ln_love:
.dw 121, 145, 169, 193, 217, 241, 265, 289
.dw 313, 337, 361, 385, 409, 433, 457
.ends
.section ".t190_ln_like" superfree
ln_like:
.dw 122, 146, 170, 194, 218, 242, 266, 290
.dw 314, 338, 362, 386, 410, 434, 458
.ends
.section ".t191_ln_meh" superfree
ln_meh:
.dw 123, 147, 171, 195, 219, 243, 267, 291
.dw 315, 339, 363, 387, 411, 435, 459
.ends
.section ".t192_ln_hate" superfree
ln_hate:
.dw 124, 148, 172, 196, 220, 244, 268, 292
.dw 316, 340, 364, 388, 412, 436, 460
.ends
.section ".t193_ln_alt" superfree
ln_alt:
.dw 125, 126, 127, 128, 129, 149, 150, 151
.dw 152, 153, 173, 174, 175, 176, 177, 197
.dw 198, 199, 200, 201, 221, 222, 223, 224
.dw 225, 245, 246, 247, 248, 249, 269, 270
.dw 271, 272, 273, 293, 294, 295, 296, 297
.dw 317, 318, 319, 320, 321, 341, 342, 343
.dw 344, 345, 365, 366, 367, 368, 369, 389
.dw 390, 391, 392, 393, 413, 414, 415, 416
.dw 417, 437, 438, 439, 440, 441, 461, 462
.dw 463, 464, 465
.ends
.section ".t194_sign_text" superfree
sign_text:
.dw 466, 467, 468, 469, 470
.ends
.section ".d195_text_blob" superfree
text_blob: .incbin "build/text_blob.bin"
text_blob_end:
.ends
.section ".d196_text_blob1" superfree
text_blob1: .incbin "build/text_blob1.bin"
text_blob1_end:
.ends
.section ".t197_text_off" superfree
text_off:
.dw 0, 1, 11, 23, 34, 46, 54, 61
.dw 69, 81, 93, 104, 111, 118, 127, 139
.dw 145, 154, 166, 175, 186, 195, 206, 217
.dw 225, 231, 245, 254, 263, 274, 284, 295
.dw 306, 320, 337, 347, 358, 370, 384, 393
.dw 397, 410, 417, 425, 440, 446, 454, 468
.dw 479, 483, 492, 501, 514, 524, 533, 544
.dw 555, 569, 580, 594, 604, 614, 630, 643
.dw 656, 662, 673, 686, 698, 709, 721, 735
.dw 750, 761, 772, 783, 795, 806, 822, 837
.dw 850, 859, 882, 893, 901, 916, 928, 941
.dw 946, 952, 962, 969, 984, 993, 1000, 1011
.dw 1024, 1039, 1052, 1063, 1078, 1094, 1110, 1125
.dw 1142, 1159, 1173, 1179, 1275, 1348, 1419, 1510
.dw 1593, 1689, 1771, 1846, 1911, 1965, 2061, 2141
.dw 2230, 2307, 2387, 2429, 2448, 2507, 2580, 2651
.dw 2742, 2825, 2921, 2930, 3035, 3087, 3154, 3228
.dw 3304, 3342, 3378, 3414, 3488, 3549, 3626, 3706
.dw 3751, 3825, 3874, 3887, 3901, 3940, 3978, 4020
.dw 4076, 4100, 4165, 4173, 4273, 4357, 4420, 4493
.dw 4551, 4634, 4668, 4717, 4745, 4781, 4862, 4933
.dw 4996, 5037, 5059, 5071, 5082, 5102, 5186, 5249
.dw 5322, 5380, 5463, 5468, 5568, 5662, 5727, 5776
.dw 5863, 5924, 5960, 6006, 6075, 6108, 6204, 6261
.dw 6327, 6388, 6416, 6437, 6451, 6493, 6587, 6652
.dw 6701, 6788, 6849, 6857, 6954, 7054, 7152, 7245
.dw 7347, 7429, 7462, 7491, 7507, 7541, 7620, 7680
.dw 7735, 7763, 7786, 7803, 7815, 7841, 7941, 8000
.dw 8095, 8196, 8279, 8283, 8382, 8461, 8530, 8593
.dw 8653, 8702, 8740, 8779, 8810, 8839, 8881, 8932
.dw 8958, 9001, 9031, 9047, 9067, 9091, 9170, 9239
.dw 9302, 9362, 9411, 9416, 9500, 9577, 9648, 9709
.dw 9770, 9831, 9879, 9910, 9945, 9982, 10027, 10072
.dw 10127, 10157, 10188, 10198, 10206, 10216, 10293, 10364
.dw 10425, 10486, 10547, 10555, 10649, 10717, 10791, 10861
.dw 10929, 10997, 11030, 11073, 11105, 11147, 11183, 11220
.dw 11267, 11305, 11329, 11342, 11356, 11370, 11438, 11512
.dw 11582, 11650, 11718, 11726, 11795, 11799, 11846, 11874
.dw 11898, 11937, 11941, 11945, 11949, 11953, 11982, 12048
.dw 12111, 12157, 12173, 12185, 12189, 12196, 12200, 12247
.dw 12275, 12299, 12338, 12344, 12436, 12504, 12574, 12640
.dw 12710, 12779, 12816, 12855, 12886, 12940, 12993, 13027
.dw 13077, 13112, 13147, 13170, 13183, 13222, 13290, 13360
.dw 13426, 13496, 13565, 13574, 13667, 13704, 13750, 13826
.dw 13864, 13920, 13961, 14012, 14042, 14077, 14138, 14182
.dw 14217, 14253, 14289, 14311, 14322, 14333, 14370, 14416
.dw 14492, 14530, 14586, 14593, 14678, 14739, 14787, 14849
.dw 14893, 14964, 15003, 15040, 15072, 15107, 15164, 15200
.dw 15250, 15275, 15303, 15316, 15331, 15346, 15407, 15455
.dw 15517, 15561, 15632, 15636, 15719, 15763, 15796, 15843
.dw 15881, 15936, 15958, 15982, 16009, 16043, 16075, 16105
.dw 16139, 16168, 16194, 16211, 16222, 16231, 16275, 16308
.dw 16355, 16393, 16448, 16453, 16542, 16608, 16638, 16699
.dw 16768, 16811, 16851, 16873, 16894, 16925, 16967, 17009
.dw 17041, 17064, 17102, 17120, 17128, 17137, 17203, 17233
.dw 17294, 17363, 17406, 17417, 17515, 17559, 17615, 17653
.dw 17698, 17748, 17783, 17822, 17840, 17883, 17924, 17971
.dw 18005, 18047, 18076, 18094, 18112, 18138, 18182, 18238
.dw 18276, 18321, 18371, 18439, 18486, 18539, 18567, 18635
.dw 18658, 18676, 18686, 18703, 18742, 18776, 18804, 18824
.dw 18874, 18908, 18945, 18990, 19046, 19078, 19122, 19172
.dw 19193, 19227, 19256, 19284, 19309, 19404, 19485, 19545
.dw 19632, 19709, 19742, 19769, 19819, 19830, 19854, 19899
.dw 19935, 19987, 20056, 20128, 20187, 20231, 20318, 20371
.dw 20430, 20495, 20543, 20615, 20678, 20731, 20827, 20932
.dw 21026, 21125, 21147, 21166, 21187, 21200, 21243, 21281
.dw 21327, 21367, 21401, 21470, 21515, 21554, 21567, 21612
.dw 21634, 21682, 21753, 21790, 21885, 21918, 22021, 22096
.dw 22157, 22241, 22345, 22474, 22589, 22646, 22736, 22825
.dw 22920, 22991, 23067, 23159, 23256, 23354, 23450, 23544
.dw 23642, 23708, 23798, 23939, 24022, 24058, 24106, 24170
.dw 24240, 24319, 24397, 24401, 24404, 24408, 24413, 24418
.dw 24422, 24427, 24432, 24437, 24442, 24453, 24459, 24466
.dw 24472, 24478, 24484, 24488, 24493, 24505, 24525, 24546
.dw 24576, 24585, 24594, 24603, 24613, 24622, 24632, 24647
.dw 24660, 24677, 24693, 24708, 24724, 24732, 24749, 24762
.dw 24770, 24778, 24786, 24795, 24811, 24827, 24843, 24856
.dw 24864, 24869, 24879, 24884, 24893, 24899, 24905, 24911
.dw 24916, 24921, 24932, 24951, 24964, 24975, 24984, 24993
.dw 25001, 25010, 25021, 25032, 25040, 25045, 25053, 25060
.dw 25074, 25086, 25094, 25101, 25109, 25119, 25132, 25142
.dw 25150, 25156, 25161, 25167, 25176, 25182, 25187, 25194
.dw 25203, 25214, 25225, 25230, 25251, 25264, 25278, 25287
.dw 25308, 25313, 25319, 25324, 25327, 25329, 25336, 25342
.dw 25346, 25350, 25355, 25359, 25365, 25369, 25373, 25391
.dw 25405, 25413, 25420, 25428, 25438, 25445, 25455, 25459
.dw 25463, 25467, 25471, 25475, 25479, 25483, 25487, 25492
.dw 25496, 25503, 25509, 25515
.ends
.section ".d198_font" superfree
font: .incbin "build/font.bin"
font_end:
.ends
.section ".t199_font_ptr" superfree
font_ptr:
.dw font & $FFFF, :font
.ends
.section ".d200_text_pal" superfree
text_pal: .incbin "build/text_pal.bin"
text_pal_end:
.ends
.section ".t201_text_pal_ptr" superfree
text_pal_ptr:
.dw text_pal & $FFFF, :text_pal
.ends
.section ".t202_text_blob_ptr" superfree
text_blob_ptr:
.dw text_blob & $FFFF, :text_blob, text_blob1 & $FFFF, :text_blob1
.ends
.section ".d203_snd_driver" superfree
snd_driver: .incbin "build/snd_driver.bin"
snd_driver_end:
.ends
.section ".d204_snd_data0" superfree
snd_data0: .incbin "build/snd_data0.bin"
snd_data0_end:
.ends
.section ".t205_snd_blocks" superfree
snd_blocks:
.dw 512, snd_driver & $FFFF, :snd_driver, 1450, 2048, snd_data0 & $FFFF, :snd_data0, 29044
.dw 0, 0, 0, 0
.ends
