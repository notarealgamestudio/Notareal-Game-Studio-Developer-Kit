; ===================================================================== strings & asset pointer tables (bank 4)
str_reloaded:       .db "RELOADED", 0
str_fan:            .db "A NEW HOPE", 0
str_press_start:    .db "PRESS START", 0
str_blank16:        .db "                ", 0
str_blank20:        .db "                    ", 0
str_blank28:        .db "                            ", 0
str_rw_coop:        .db "CO-OP BONUS: REWARDS X2", 0
str_rw_veteran:     .db "VETERAN MEDAL! X9 RAILGUN", 0
str_rw_foxhound:    .db "FOXHOUND PATCH EARNED!", 0
str_rw_solid:       .db "SOLID HOUND MEDAL! 2 SKINS", 0
str_rw_teamwork:    .db "TEAMWORK LEADERSHIP MEDAL!", 0
str_rw_armour:      .db "4 BODY ARMOUR SETS -> LOCKER", 0
str_covert_hdr:     .db "- COVERT OPS -", 0
str_view3d:         .db "VIEW: 3D BEHIND   SEL CHANGE", 0
str_view2d:         .db "VIEW: CLASSIC 2D  SEL CHANGE", 0
str_blank32:        .db "                                ", 0
str_menu_campaign:  .db "NEW CAMPAIGN", 0
str_menu_continue:  .db "CONTINUE CAMPAIGN", 0
str_menu_reloaded:  .db "HOUNDS: RELOADED", 0
str_menu_settings:  .db "SETTINGS", 0
str_outpost:        .db "OUTPOST ZERO", 0
str_hub_cmd:        .db "COMMAND CENTER  ", 0
str_hub_mess:       .db "MESS HALL       ", 0
str_hub_med:        .db "MEDICAL LAB     ", 0
str_hub_ref:        .db "WEAPONS REFINERY", 0
str_hub_lock:       .db "LOCKER ROOM     ", 0
str_hub_help:       .db "< > TURN   A ENTER  SEL TITLE", 0
str_cleared:        .db "OPERATIONS CLEARED:   /8", 0
str_mission_board:  .db "MISSION BOARD", 0
str_loadout:        .db "LOADOUT", 0
str_loadout_help:   .db "<> CLASS  ^v WEAPON  A DEPLOY\nP2-P4: START JOIN, <> CLASS", 0
str_class_lbl:      .db "CLASS:", 0
str_weapon_lbl:     .db "PRIMARY:", 0
str_wlvl:           .db "UPGRADE: +", 0
str_press_join:     .db "PRESS START TO JOIN", 0
str_deploying:      .db "DEPLOYING HOUNDS SQUAD...", 0
str_mess_help:      .db "TALK TO THE SQUAD", 0
str_codex_help:     .db "<> BROWSE   B BACK", 0
str_entry:          .db "ENTRY", 0
str_unknown:        .db "?????", 0
str_codex_locked:   .db "NOT YET ENCOUNTERED.", 0
str_salvage_hdr:    .db "SALVAGE INVENTORY", 0
str_salvage_names:  .db " MIL   TISSUE  CORE   PLANS", 0
str_ref_weapon:     .db "WEAPON: <                >", 0
str_locked_bp:      .db "LOCKED - CRAFT WITH PLANS", 0
str_armor_lvl:      .db "ARMOR +", 0
str_ref_costs:      .db "UPG: MIL+CORE ARM: TISSUE+CORE\nCRAFT: 1 PLAN+4 MIL\nRECYCLE: 3 TISSUE = 1 CORE", 0
str_locker_help:    .db "<> ARMOR  ^v PLAYER  A EQUIP", 0
str_trophies:       .db "TROPHIES", 0
str_player_lbl:     .db "PLAYER", 0
str_scheme_locked:  .db "LOCKED", 0
str_reloaded_title: .db "HOUNDS: RELOADED", 0
str_rl_sub:         .db "COMBAT TRAINING SIMULATION", 0
str_rl_help:        .db "<> CHANGE   A START   B BACK", 0
str_rl_mode:        .db "MODE", 0
str_tdm:            .db "2 VS 2  ", 0
str_1v1:            .db "1 VS 1  ", 0
str_ffa:            .db "FFA (4) ", 0
str_rl_arena:       .db "ARENA", 0
str_rl_limit:       .db "KILL LIMIT", 0
str_rl_time:        .db "TIME LIMIT", 0
str_rl_ff:          .db "FRIENDLY FIRE", 0
str_on:             .db "ON ", 0
str_off:            .db "OFF", 0
str_rl_players:     .db "HUMAN PLAYERS", 0
str_rl_teams:       .db "TEAMS (2V2)", 0
str_coop:           .db "CO-OP VS BOTS", 0
str_versus:         .db "VERSUS       ", 0
str_rl_start:       .db "START MATCH", 0
str_rl_record:      .db "MATCHES WON", 0
str_paused:         .db "PAUSED", 0
str_cover_me:       .db "COVER ME! I'M RELOADING!", 0
str_clown_laugh:    .db "HA HA HA HA HA HAAA!", 0
str_down_hud:       .db "DOWN-REVIVE", 0
str_down_short:     .db "DOWN ", 0
str_reload_hud:     .db "RELOAD", 0
str_extraction:     .db "TARGET DOWN. EVAC INBOUND!", 0
str_boss_hud:       .db "BOSS", 0
str_obj_hud:        .db "OBJ:", 0
str_move_out:       .db "AREA SECURE - MOVE OUT!  >>>   ", 0
str_wave_hud:       .db "WAVE", 0
str_covert_tag:     .db "COVERT    ", 0
str_wave_of:        .db "/3  ", 0
str_red:            .db "RED", 0
str_blue:           .db "BLUE", 0
str_victory:        .db "VICTORY!", 0
str_defeat:         .db "DEFEAT", 0
str_unlock_scheme:  .db "NEW ARMOR SCHEME UNLOCKED!", 0
str_kd_hdr:         .db "SOLDIER   KILL DEATH", 0
str_mission_complete: .db "MISSION COMPLETE", 0
str_kills:          .db "INFECTED KILLED", 0
str_salvage_names2: .db "SALVAGE RECOVERED\n MILITARY COMPONENTS\n ALIEN TISSUE\n ENERGY CORES\n BLUEPRINTS", 0
str_xp_gain:        .db "CLASS EXPERIENCE GAINED", 0
str_mission_failed: .db "MISSION FAILED", 0
str_retreat:        .db "THE HOUNDS FALL BACK TO BASE.", 0

str_p1:   .db "P1", 0
str_p2:   .db "P2", 0
str_p3:   .db "P3", 0
str_p4:   .db "P4", 0
str_mrc:  .db "MRC", 0
str_bot:  .db "BOT", 0
hud_lbl_ptrs:
    .dw str_p1, str_p2, str_p3, str_p4, str_mrc, str_bot

talk_n0: .db "SGT. MERCER", 0
talk_n1: .db "CPL. REYES", 0
talk_n2: .db "ELIAS BROOKS", 0
talk_n3: .db "DR. ELENA VOSS", 0
talk_n4: .db "CMDR. VICTOR KANE", 0
talk_names:
    .dw talk_n0, talk_n1, talk_n2, talk_n3, talk_n4

ref_o0: .db "UPGRADE WEAPON", 0
ref_o1: .db "UPGRADE ARMOR", 0
ref_o2: .db "CRAFT WEAPON", 0
ref_o3: .db "RECYCLE TISSUE", 0
ref_o4: .db "LEAVE", 0
ref_opts:
    .dw ref_o0, ref_o1, ref_o2, ref_o3, ref_o4

arm0: .db "HOUND GREY", 0
arm1: .db "DESERT OPS", 0
arm2: .db "URBAN BLUE", 0
arm3: .db "ARCTIC", 0
arm4: .db "CRIMSON", 0
arm5: .db "BLACK OPS", 0
arm6: .db "DR. GRIN", 0
arm7: .db "KIRA", 0
armor_name_ptrs:
    .dw arm0, arm1, arm2, arm3, arm4, arm5, arm6, arm7

ar0: .db "WAREHOUSE      ", 0
ar1: .db "URBAN RUINS    ", 0
ar2: .db "UNDERGROUND    ", 0
ar3: .db "ALIEN FACILITY ", 0
arena_name_ptrs:
    .dw ar0, ar1, ar2, ar3
tm0: .db "3 MIN    ", 0
tm1: .db "5 MIN    ", 0
tm2: .db "UNLIMITED", 0
time_name_ptrs:
    .dw tm0, tm1, tm2
rp0: .db "1P+BOT VS BOTS", 0
rp1: .db "1P+2P VS BOTS ", 0
rp2: .db "1P VS 2P      ", 0
rlp_name_ptrs:
    .dw rp0, rp1, rp2

hub_intro:
    .db 0, "Welcome to Outpost Zero,", 10, "Hound. The last clean base.", 0
    .db 3, "Nine stations ring the yard.", 10, "Operations has the missions.", 10, "Turn with < >, A to enter.", 0
    .db 2, "Arkon builds, Electronica", 10, "upgrades, Sant breaks junk", 10, "down. Don't die, rookie.", 0
    .db $FF

; ---------------------------------------------------------------- asset pointer tables
theme_assets:   ; chr, bg2 (long + pad)
    .dl bg_checkpoint_chr
    .db 0
    .dl bg_checkpoint_bg2
    .db 0
    .dl bg_subway_chr
    .db 0
    .dl bg_subway_bg2
    .db 0
    .dl bg_city_chr
    .db 0
    .dl bg_city_bg2
    .db 0
    .dl bg_airbase_chr
    .db 0
    .dl bg_airbase_bg2
    .db 0
    .dl bg_hive_chr
    .db 0
    .dl bg_hive_bg2
    .db 0
    .dl bg_alien_chr
    .db 0
    .dl bg_alien_bg2
    .db 0
theme_lvl:
    .dl bg_checkpoint_lvl
    .db 0
    .dl bg_subway_lvl
    .db 0
    .dl bg_city_lvl
    .db 0
    .dl bg_airbase_lvl
    .db 0
    .dl bg_hive_lvl
    .db 0
    .dl bg_alien_lvl
    .db 0
theme_pal:
    .dl bg_checkpoint_pal
    .db 0
    .dl bg_subway_pal
    .db 0
    .dl bg_city_pal
    .db 0
    .dl bg_airbase_pal
    .db 0
    .dl bg_hive_pal
    .db 0
    .dl bg_alien_pal
    .db 0
theme_sky:
    .dl sky_checkpoint
    .db 0
    .dl sky_subway
    .db 0
    .dl sky_city
    .db 0
    .dl sky_airbase
    .db 0
    .dl sky_hive
    .db 0
    .dl sky_alien
    .db 0
boss_gfx:
    .dl spr_boss0
    .db 0
    .dl spr_boss1
    .db 0
    .dl spr_boss2
    .db 0
    .dl spr_boss3
    .db 0
    .dl spr_boss4
    .db 0
    .dl spr_boss5
    .db 0
    .dl spr_boss6
    .db 0
    .dl spr_boss7
    .db 0
.macro TDA name, idx
    .dl td_\name_chr
    .db 0
    .dl td_\name_map
    .db 0
    .dl td_\name_pal
    .db 0
    .dw td_rect_\idx
    .dw 0
.endm
td_assets:
    TDA lab1, 0
    TDA lab2, 1
    TDA lab3, 2
    TDA bossroom_lab, 3
    TDA facility1, 4
    TDA facility2, 5
    TDA facility3, 6
    TDA bossroom_fac, 7
    TDA arena_warehouse, 8
    TDA arena_urban, 9
    TDA arena_underground, 10
    TDA arena_alien, 11

; ---------------------------------------------------------------- base stations
st_n0: .db "OPERATIONS      ", 0
st_n1: .db "GENERAL STORE   ", 0
st_n2: .db "PRODUCTION      ", 0
st_n3: .db "ELECTRONICA     ", 0
st_n4: .db "FRAGMENTATION   ", 0
st_n5: .db "STORAGE         ", 0
st_n6: .db "SKILL TRAINER   ", 0
st_n7: .db "PRIVATE ROOM    ", 0
st_n8: .db "PVP LOBBY       ", 0
sn0: .db "KANE: OPERATIONS ARE GO.", 0
sn1: .db "QUARTERMASTER: SALVAGE TALKS.", 0
sn2: .db "[AAC] MAINTENANCE MAN ARKON", 0
sn3: .db "ELECTRONICA: NO REFUNDS.", 0
sn4: .db "SANT: EVERYTHING BREAKS DOWN.", 0
sn5: .db "[STORAGE] SHAW", 0
sn6: .db "TRAINER: EARN IT, THEN LEARN IT.", 0
sn7: .db "YOUR QUARTERS", 0
sn8: .db "", 0
st_npc:
    .dw sn0, sn1, sn2, sn3, sn4, sn5, sn6, sn7, sn8
o_mis:  .db "MISSION BOARD", 0
o_sq:   .db "SQUAD CHATTER", 0
o_int:  .db "INTEL: ENEMY CODEX", 0
o_lv:   .db "LEAVE", 0
o_bm:   .db "BUY MANUAL", 0
o_bp:   .db "GRENADE POUCH", 0
o_st:   .db "SELL TISSUE", 0
o_cw:   .db "PRODUCE WEAPON", 0
o_am:   .db "ARMOR MODIFICATION", 0
o_uw:   .db "UPGRADE WEAPON", 0
o_cc:   .db "CHANGE CLASS", 0
o_bt:   .db "FRAGMENT TISSUE", 0
o_sc:   .db "FRAGMENT COMPONENTS", 0
o_sv:   .db "SAVE DATA", 0
o_cs:   .db "TRAIN CLASS SKILL", 0
o_gs:   .db "TRAIN GUN SKILL", 0
ops_opts:   .dw o_mis, o_sq, o_int, o_lv
shop_opts:  .dw o_bm, o_bp, o_st, o_lv
shop2_opts: .dw o_sh_w, o_sh_m, o_sh_a, o_sh_s, o_bm, o_bp, o_lv
o_sh_w:     .db "WEAPON", 0
o_sh_m:     .db "MK2 UPGRADE 8M 4T 2C", 0
o_sh_a:     .db "BODY ARMOUR SETS", 0
o_sh_s:     .db "LOCKER SHARING", 0
str_sh_owned:   .db "OWNED", 0
str_sh_mk2:     .db "OWNED MK2", 0
str_sh_locked:  .db "LOCKED", 0
str_sh_price:   .db "BUY   MIL", 0
str_sh_on:      .db "ON ", 0
str_sh_off:     .db "OFF", 0
str_sh_bought:  .db "WEAPON ADDED TO YOUR LOCKER.", 0
str_sh_have:    .db "ALREADY IN YOUR LOCKER.", 0
str_sh_needm:   .db "UNLOCKED BY CAMPAIGN PROGRESS.", 0
str_sh_needt:   .db "NEEDS THE TEAMWORK MEDAL.", 0
str_sh_buyfirst: .db "BUY THE WEAPON FIRST.", 0
str_sh_mk2ok:   .db "MK2 STOCK: +1 DAMAGE GRADE.", 0
str_sh_noarm:   .db "PLAY RELOADED WITH FRIENDS.", 0
str_sh_arm:     .db "ARMOUR IS IN YOUR LOCKER.", 0
str_sh_shared:  .db "LOCKER SHARING CHANGED.", 0
prod_opts:  .dw o_cw, o_am, o_lv
elec_opts:  .dw o_uw, o_lv
elec2_opts: .dw o_uw, o_cc, o_lv
frag_opts:  .dw o_bt, o_sc, o_lv
stor_opts:  .dw o_sv, o_lv
train_opts: .dw o_cs, o_gs, o_lv
str_pouch:          .db "GRENADES PER MISSION", 0
str_shop_prices:    .db "MANUAL: 6 MIL\nPOUCH: 5 MIL + 2 TISSUE\nSELL: 2 TISSUE = 3 MIL", 0
str_bought_manual:  .db "MANUAL ACQUIRED.", 0
str_bought_pouch:   .db "POUCH FITTED: +1 GRENADE.", 0
str_sold:           .db "SOLD. 3 MIL ADDED.", 0
str_maxed:          .db "ALREADY AT MAXIMUM.", 0
str_need_manual:    .db "NEEDS A MANUAL TO PRODUCE", 0
str_owned:          .db "IN YOUR ARSENAL           ", 0
str_prod_costs:     .db "WEAPON: 1 MANUAL + 4 MIL\nARMOR: (LV+1)x3 TISSUE+2 CORE", 0
str_crafted:        .db "ARKON: SHE'S ALL YOURS.", 0
str_owned_already:  .db "YOU ALREADY HAVE THAT ONE.", 0
str_armor_done:     .db "ARMOR MODIFIED.", 0
str_grade:          .db "GRADE +", 0
str_chance:         .db "SUCCESS:", 0
str_max:            .db "MAX ", 0
str_elec_costs:     .db "COST: (GRADE+1)x2 MIL\n      + GRADE x1 CORE\nFAILURE LOSES THE MATERIALS", 0
str_up_ok:          .db "UPGRADE SUCCESSFUL!", 0
str_up_fail:        .db "UPGRADE FAILED. MATERIALS LOST.", 0
str_frag_costs:     .db "3 TISSUE -> 1 CORE\n4 MIL -> 1 TISSUE\n       (25% BONUS CORE)", 0
str_frag1:          .db "FRAGMENTED: +1 ENERGY CORE.", 0
str_frag2:          .db "FRAGMENTED: +1 ALIEN TISSUE.", 0
str_storage_more:   .db "ARMOR GRADE\nGRENADES\nINFECTED KILLED", 0
str_saved:          .db "SHAW: DATA STORED.", 0
str_sp:             .db "SKILL POINTS FREE:", 0
str_cls_skill:      .db "CLASS SKILL", 0
str_gun_skill:      .db "GUN SKILL", 0
str_train_help:     .db "CLASS SKILL: SHORTER COOLDOWN\nGUN SKILL: FASTER RELOAD\nCOST = NEXT RANK IN SP", 0
str_trained:        .db "TRAINING COMPLETE.", 0
str_no_sp:          .db "NOT ENOUGH SKILL POINTS.", 0
str_no_mats:        .db "NOT ENOUGH MATERIALS.", 0
