/* The native equivalence tests of FUNCTIONAL game functions (`pc_functest`, docs/pc-port.md, "FUNCTIONAL equivalence tests"; docs/PLAN.md REQ-5).
 * One function per test file: `src/pc/functest/<function>.c` defines `void functest_<function>(void)`, which builds synthetic PS1-layout
 * data in `ps1ram` (no game data), calls the real compiled game function and compares its result with an expectation derived in the
 * test from the original asm, not by calling the C. main.c lists the tests in its table. */
#ifndef FUNCTEST_H
#define FUNCTEST_H

/* one check: `what` is the condition's text, printed with the failing line */
void functest_check(int ok, const char *what, const char *file, int line);

#define FT_CHECK(cond) functest_check((cond) != 0, #cond, __FILE__, __LINE__)

void functest_st08_func_8010F32C(void);

/* compile-time: the two expressions have compatible types (a function and the type it is called through, a wrapper and its declaration) */
#define FT_SAME_TYPE(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(b))

void functest_func_800203A8(void);
void functest_func_8002196C(void);
void functest_func_80037CD8(void);
void functest_func_80038648(void);
void functest_func_800123FC(void);
void functest_func_800133D8(void);
void functest_func_80013578(void);
void functest_func_80019DE0(void);
void functest_Cd_supervise(void);
void functest_func_800433FC(void);
void functest_func_8003450C(void);
void functest_func_8005DE28(void);
void functest_st0a_func_8010B548(void);
void functest_st0c_Stg_entry_setup(void);
void functest_st00_Stg_entry_setup(void);
void functest_st00_func_80119580(void);
void functest_st0a_func_8010AC9C(void);
void functest_func_800137D4(void);
void functest_func_80015DB4(void);
void functest_func_800238B4(void);
void functest_func_80051BE4(void);
void functest_func_80027678(void);
void functest_func_8001A968(void);
void functest_func_8002F420(void);
void functest_func_800177F8(void);
void functest_func_80017820(void);
void functest_func_80017860(void);
void functest_func_80045FE4(void);
void functest_func_80046008(void);
void functest_func_80057A24(void);
void functest_func_8003B4BC(void);
void functest_func_8005D6E8(void);
void functest_func_8006227C(void);
void functest_func_8005BFC0(void);
void functest_func_8003A264(void);
void functest_func_80067B7C(void);
void functest_func_80030D30(void);
void functest_func_80035C90(void);
void functest_func_80047354(void);
void functest_func_80047EC8(void);
void functest_func_8002D9A0(void);
void functest_func_800272D0(void);
void functest_func_8002AEE4(void);
void functest_func_8001AA8C(void);
void functest_func_8001DD88(void);
void functest_Model_table_entry(void);
void functest_func_800176DC(void);
void functest_func_80017734(void);
void functest_func_8001782C(void);
void functest_func_80020A4C(void);
void functest_func_80020BB4(void);
void functest_func_800179FC(void);
void functest_Stage_copy_halfwords(void);
void functest_func_800176A4(void);
void functest_func_800177CC(void);
void functest_func_800177E0(void);
void functest_func_8002DD1C(void);
void functest_func_8002D464(void);
void functest_Hud_row_take(void);
void functest_func_80048A40(void);
void functest_Stage_idx_damage(void);
void functest_func_80037818(void);
void functest_st05_func_8010301C(void);
void functest_st19_func_80110630(void);
void functest_st19_func_80111B1C(void);
void functest_st19_func_8010FCD4(void);
void functest_st19_func_80114E60(void);
void functest_st18_func_80100AE8(void);
void functest_st18_func_80101644(void);
void functest_st18_func_801019CC(void);
void functest_st16_func_80100A7C(void);
void functest_st16_func_8010163C(void);
void functest_st16_func_80101B88(void);
void functest_st16_func_801010D4(void);
void functest_st16_func_801012A0(void);
void functest_st16_func_80101D24(void);
void functest_st16_func_801006A8(void);
void functest_st07_func_80100ED0(void);
void functest_st07_func_80101810(void);
void functest_st07_func_801047E0(void);
void functest_st19_func_8010B64C(void);
void functest_st19_func_8010720C(void);
void functest_Stage_idx_debris(void);
void functest_Camera_yaw_distance(void);
void functest_func_80031824(void);
void functest_func_8001A6DC(void);
void functest_func_8001AEF0(void);
void functest_func_8001B33C(void);
void functest_func_80031418(void);
void functest_func_80031734(void);
void functest_func_800316BC(void);
void functest_func_80031498(void);
void functest_func_80031618(void);
void functest_func_8001DCD0(void);
void functest_func_80039820(void);
void functest_st00_func_80117740(void);
void functest_func_80031AA4(void);
void functest_func_80031D5C(void);
void functest_Load_screen_quads_init(void);
void functest_func_8005DC10(void);
void functest_func_8004E304(void);
void functest_Camera_yaw_limit(void);
void functest_func_800679B8(void);
void functest_func_80022FD4(void);
void functest_func_8002D0D0(void);
void functest_func_8002D004(void);
void functest_func_80017B24(void);
void functest_func_80018BB8(void);
void functest_func_80019210(void);
void functest_Load_screen_end_step(void);
void functest_func_8003A538(void);
void functest_func_8003A918(void);
void functest_func_8003606C(void);
void functest_func_80037FB4(void);
void functest_func_8003A744(void);
void functest_func_80012BC4(void);
void functest_func_8005D298(void);
void functest_func_8005D39C(void);
void functest_func_80044C94(void);
void functest_func_8004E490(void);
void functest_func_8004E750(void);
void functest_func_8002D320(void);
void functest_Map_clear_near_bits(void);
void functest_func_80039A60(void);
void functest_Map_cells_around_point(void);
void functest_func_8005C8A4(void);
void functest_func_80052528(void);
void functest_func_80067E6C(void);
void functest_func_800664BC(void);
void functest_func_80042238(void);
void functest_func_800323FC(void);
void functest_func_80031F84(void);
void functest_func_80051F08(void);
void functest_Contact_probe_floor(void);
void functest_func_80052B04(void);
void functest_func_8001F828(void);
void functest_func_8001DA8C(void);
void functest_func_8005851C(void);
void functest_func_8001F5E4(void);
void functest_func_8002E7A8(void);
void functest_func_80033A28(void);
void functest_func_8002FA38(void);
void functest_func_8001456C(void);
void functest_func_800329D4(void);
void functest_Actor_pose_build(void);
void functest_func_800514FC(void);
void functest_func_80050C2C(void);
void functest_func_80051A78(void);
void functest_func_8004B6AC(void);
void functest_func_8004B414(void);
void functest_func_8002C794(void);
void functest_func_80027BE0(void);
void functest_func_80027D94(void);
void functest_func_8002786C(void);
void functest_func_80027F78(void);
void functest_func_80019C20(void);
void functest_fntwins(void);
void functest_func_8003BE6C(void);
void functest_func_80036D40(void);
void functest_func_80034EB8(void);
void functest_func_8002C8CC(void);
void functest_Pool_free_below_entry_area(void);
void functest_func_8001E968(void);
void functest_func_8001F070(void);
void functest_func_8001EC0C(void);
void functest_func_8004A060(void);
void functest_func_800477A0(void);
void functest_func_80048EA4(void);
void functest_func_8004AF28(void);
void functest_func_8004920C(void);
void functest_func_800441CC(void);
void functest_func_8004441C(void);
void functest_StgFx_spray(void);
void functest_func_80046B34(void);
void functest_func_80063C30(void);
void functest_func_8003C88C(void);
void functest_func_800319F4(void);
void functest_func_80031A4C(void);
void functest_func_80029608(void);
void functest_func_800289A0(void);
void functest_func_80023EA8(void);
void functest_func_80024BAC(void);
void functest_func_800267AC(void);
void functest_func_80026B04(void);
void functest_func_80022A94(void);
void functest_Tile_faces(void);
void functest_func_80029C18(void);
void functest_func_8002A6E8(void);
void functest_func_8002CB18(void);
void functest_func_8002CBDC(void);
void functest_func_8002D50C(void);
void functest_func_8002466C(void);
void functest_func_8002626C(void);
void functest_func_8001BB4C(void);
void functest_func_80025900(void);
void functest_func_80024F30(void);
void functest_func_8002EA50(void);
void functest_func_80023144(void);
void functest_func_8004EF90(void);
void functest_func_8004EA10(void);
void functest_func_8004ECD0(void);
void functest_func_8004F150(void);
void functest_func_8004F8BC(void);
void functest_func_8004FBE8(void);
void functest_func_8004FF14(void);
void functest_func_800501E8(void);
void functest_func_80050400(void);
void functest_func_80053B40(void);
void functest_func_8004F44C(void);
void functest_func_800497CC(void);
void functest_func_80040818(void);
void functest_func_80037440(void);
void functest_func_80040E9C(void);
void functest_func_80040E00(void);
void functest_func_80040B68(void);
void functest_func_8004BDC8(void);
void functest_func_800341BC(void);
void functest_func_8003430C(void);
void functest_func_800318D8(void);
void functest_func_80031930(void);
void functest_func_8002EE90(void);
void functest_func_8005E144(void);
void functest_func_8003DA34(void);
void functest_func_8003DC5C(void);
void functest_func_8003EEC0(void);
void functest_Actor_turn_heading(void);
void functest_func_80042094(void);
void functest_func_80061E0C(void);
void functest_func_80062118(void);
void functest_func_80061A2C(void);
void functest_func_80061C50(void);
void functest_func_80058EA0(void);
void functest_func_80058788(void);
void functest_func_80046F38(void);
void functest_func_80062028(void);
void functest_func_8005B5D8(void);
void functest_func_8005B85C(void);
void functest_Moji_draw_D6_text_request(void);
void functest_Moji_draw_E5_short_list_text_request(void);
void functest_func_800598C8(void);
void functest_Moji_cmd_B8_answer_list_build(void);
void functest_Moji_cmd_CE_name_entry(void);
void functest_Moji_cmd_E9_number_entry(void);
void functest_func_8005A634(void);
void functest_func_80046A0C(void);
void functest_Model_draw_jointed(void);
void functest_func_8002DEEC(void);
void functest_func_8002DE5C(void); /* func_8002DEEC.c */
void functest_func_8002E3D0(void);
void functest_func_8002B2C8(void);
void functest_func_8002B644(void);
void functest_func_8002C0C4(void);
void functest_func_8002BD48(void);
void functest_func_80058F18(void);
void functest_func_8006430C(void);
void functest_func_8005ECE0(void);
void functest_func_80039630(void);
void functest_func_8003D6DC(void);
void functest_func_800394AC(void);
void functest_func_80039E50(void);
void functest_Camera_move_start(void);
void functest_main_func_80035508(void);
void functest_main_func_80039B80(void);
void functest_main_Camera_move_start_scene_hold(void);
void functest_func_80016E90(void);
void functest_Nearobj_mask_clear(void);
void functest_func_8004AC8C(void);
void functest_func_80035724(void);
void functest_func_8003545C(void);
void functest_func_80031598(void);
void functest_Player_hit_react(void);
void functest_Actor_seek_target(void);
void functest_func_800414F0(void);
void functest_func_8003B140(void);
void functest_func_8003AD14(void);
void functest_func_80038894(void);
void functest_func_8003B540(void);
void functest_func_8003B5B4(void);
void functest_func_800317AC(void);
void functest_func_8005CCF4(void);
void functest_func_8003AC24(void);
void functest_st00_func_8011216C(void);
void functest_st00_func_80111718(void);
void functest_st00_func_80111810(void);
void functest_st05_Stg_entry_setup(void);
void functest_st05_Stg_entry_setup_dbl(void);
void functest_st03_Stg_entry_setup(void);
void functest_st03_func_80100BF8(void);
void functest_st03_func_80111F98(void);
void functest_st03_func_8010A4EC(void);
void functest_st03_func_8010D3E4(void);
void functest_st13_func_80107D40(void);
void functest_stg_spawn_pass(void);
void functest_st13_func_80108090(void);
void functest_st1d_func_80111D78(void);
void functest_st1d_Stg_tile_restore_tick(void);
void functest_st09_func_80105870(void);
void functest_st09_func_801088B0(void);
void functest_st09_func_80116C14(void);
void functest_st1d_func_8010E384(void);
void functest_st1d_func_8010D27C(void);
void functest_st1d_func_80109F78(void);
void functest_st1d_func_80113788(void);
void functest_st00_func_80107060(void);
void functest_st1d_func_80101DFC(void);
void functest_st1d_func_80100920(void);
void functest_st1d_func_80109C28(void);
void functest_st1d_func_8010B77C(void);
void functest_st1d_func_8010EB88(void);
void functest_st1d_func_8010A040(void);
void functest_st1d_func_8010EC50(void);
void functest_st1d_func_8010CF78(void);
void functest_st1d_func_80102B54(void);
void functest_st1d_func_80102864(void);
void functest_st1a_func_8012C1C0(void);
void functest_st1a_func_8011FFAC(void);
void functest_st19_St19_fire_muzzle(void);
void functest_st14_Stg_test_flag529_scene_zero(void);
void functest_st1e_func_80100D84(void);
void functest_st1e_func_80102FD8(void);
void functest_st04_func_80106C5C(void);
void functest_st04_func_80107264(void);
void functest_st05_Stg_route_point_reached(void);
void functest_st05_func_8012B948(void);
void functest_st05_func_8012B788(void);
void functest_st0e_func_8010D9F8(void);
void functest_st0e_func_8010DC00(void);
void functest_st0e_func_8010E2D4(void);
void functest_st0e_func_80102104(void);
void functest_st0e_func_801081AC(void);
void functest_st0e_func_80104F10(void);
void functest_st0e_func_8010714C(void);
void functest_st0b_func_80115270(void);
void functest_st0b_func_80114DAC(void);
void functest_st0b_func_80114A14(void);
void functest_st0b_func_801071D0(void);
void functest_st0b_func_80111E90(void);
void functest_st0b_func_80115068(void);
void functest_st0b_func_80117B14(void);
void functest_st0b_func_80115780(void);
void functest_st0d_func_8010B29C(void);
void functest_st0b_func_80115BCC(void);
void functest_st0a_func_80109364(void);
void functest_st0b_func_8011602C(void);
void functest_st0d_func_8010B6E8(void);
void functest_st0b_func_80113324(void);
void functest_st1a_Stg_actor_init(void);
void functest_st14_Stg_actor_init(void);
void functest_st09_Stg_actor_init(void);
void functest_st09_func_801110E8(void);
void functest_st09_func_8010E248(void);
void functest_st13_func_8010E244(void);
void functest_st13_func_8010E30C(void);
void functest_st13_func_8010DEF4(void);
void functest_st13_Stg_actor_reaction_begin(void);
void functest_st13_func_80107340(void);
void functest_st13_func_8010D928(void);
void functest_st13_func_80103B44(void);
void functest_st14_func_8010A948(void);
void functest_st14_func_8010AA10(void);
void functest_st14_func_8010A5F8(void);
void functest_st14_func_8010CDB0(void);
void functest_st14_Stg_snapshot_anim_step(void);
void functest_st14_func_8010E03C(void);
void functest_st14_Stg_countdown_gate_step(void);
void functest_st14_func_80105D28(void);
void functest_st1a_func_80117B0C(void);
void functest_st1a_func_8011C080(void);
void functest_st1a_func_80117658(void);
void functest_st1a_func_80118270(void);
void functest_st1a_func_8010160C(void);
void functest_st1a_func_80122A24(void);
void functest_st1a_func_80116874(void);
void functest_st13_func_80100CA0(void);
void functest_st1a_func_80100DFC(void);
void functest_st1a_func_80121ED4(void);
void functest_st1a_func_80102DD8(void);
void functest_st1a_func_80129714(void);
void functest_st1a_func_80129BD8(void);
void functest_st1a_St1a_draw_screen_flash(void);
void functest_st1a_func_80122DEC(void);
void functest_st06_func_801067CC(void);
void functest_st06_func_8011C0CC(void);
void functest_st06_func_80119B78(void);
void functest_st06_func_8011CEB4(void);
void functest_st06_func_8011CA58(void);
void functest_st06_func_8011FC94(void);
void functest_st12_func_80105DA0(void);
void functest_st10_Stg_timed_retreat_step(void);
void functest_st03_func_8011137C(void);
void functest_st03_func_801125F8(void);
void functest_st0d_func_801042D0(void);
void functest_st0d_func_801060A4(void);
void functest_st0d_Stg_row_table_alloc(void);
void functest_st12_func_80106F28(void);
void functest_st0c_func_80109974(void);
void functest_st0d_func_80108040(void);
void functest_st1b_func_8010A380(void);
void functest_st05_func_80123878(void);
void functest_st08_func_8010B0A0(void);
void functest_st19_func_80111458(void);
void functest_st10_func_80103010(void);
void functest_func_8002DC84(void);
void functest_st03_func_8010D400(void);
void functest_st05_func_80103B10(void);
void functest_st05_func_80118DE0(void);
void functest_st05_func_8010A9EC(void);
void functest_st05_func_80122C54(void);
void functest_st05_func_80118FF8(void);
void functest_st05_func_8010FE4C(void);
void functest_st05_func_80115430(void);
void functest_st05_func_80116A2C(void);
void functest_st05_func_8011B0B4(void);
void functest_st17_St17_apply_first_hit(void);
void functest_st17_func_8010A884(void);
void functest_st17_func_80113234(void);
void functest_st17_func_80114060(void);
void functest_st17_func_80111AB8(void);
void functest_st17_func_80115C24(void);
void functest_st17_func_80115274(void);
void functest_st17_func_801153D0(void);
void functest_st17_func_801136C4(void);
void functest_st17_func_8010B68C(void);
void functest_st17_func_8010B7A4(void);
void functest_st05_func_80121314(void);
void functest_st08_func_80109FBC(void);
void functest_st05_func_8012114C(void);
void functest_st06_func_8011C890(void);
void functest_st08_func_80109DF4(void);
void functest_st05_func_801214A0(void);
void functest_st06_func_8011CBE4(void);
void functest_st08_func_8010A148(void);
void functest_st05_func_8012478C(void);
void functest_st05_func_8012A16C(void);
void functest_st06_func_8011A59C(void);
void functest_st08_func_8010F6C4(void);
void functest_st05_func_8011B534(void);
void functest_st05_func_8011DA0C(void);
void functest_st05_func_8011D1E0(void);
void functest_st05_func_8011E92C(void);
void functest_st05_func_8011EFF8(void);
void functest_st05_Stg_anim_palette_step(void);
void functest_st05_orb_shift(void);
void functest_st05_near_obj_register(void);
void functest_st08_func_80101604(void);
void functest_st08_func_80105F1C(void);
void functest_st08_func_801082F0(void);
void functest_st08_func_8010A418(void);
void functest_st05_func_80121770(void);
void functest_st05_func_80101A70(void);
void functest_st05_func_801188C0(void);
void functest_st08_func_80108F00(void);
void functest_st08_func_8010C784(void);
void functest_st00_func_80115B64(void);
void functest_st00_func_80115D38(void);
void functest_st00_func_801159F8(void);
void functest_st00_func_8010D9A8(void);
void functest_st00_func_801129D4(void);
void functest_st02_func_80100524(void);
void functest_st02_Stg_scene_pair_spawn(void);
void functest_st02_func_80105AB8(void);
void functest_st02_func_80100F88(void);
void functest_st02_func_80102ADC(void);
void functest_st02_func_8010348C(void);
void functest_st02_func_80100694(void);
void functest_st02_Stg_scene_pair_start(void);
void functest_st02_func_80101CC0(void);
void functest_st00_func_80112F70(void);
void functest_st02_func_8010469C(void);
void functest_st02_func_801028C8(void);
void functest_st02_func_80103F08(void);
void functest_st02_func_80101FD8(void);
void functest_st02_func_80102D54(void);
void functest_st02_func_80103704(void);
void functest_st00_func_8011917C(void);
void functest_st00_func_8011085C(void);
void functest_st00_func_8010E6E0(void);
void functest_support_func_801D81B0(void);
void functest_support_Support_roll_talk_step(void);
void functest_support_Support_roll_change_weapon(void);
void functest_support_Support_roll_enhance_weapon(void);
void functest_support_func_801D9C74(void);
void functest_support_func_801DA7DC(void);
void functest_support_Support_data_talk_step(void);
void functest_support_Support_roll_enhance_choice(void);
void functest_st05_Stg_turn_shoot_substate(void);
void functest_st05_func_80111F80(void);
void functest_st0a_func_8010E164(void);
void functest_st0a_Stg_step_angle_away(void);
void functest_st0a_func_8010CB1C(void);
void functest_st0a_Stg_timed_retreat_step(void);
void functest_st0a_func_8010B444(void);
void functest_st0a_func_8010BECC(void);
void functest_st0a_func_801056F0(void);
void functest_st0a_func_801029CC(void);
void functest_st0a_Stg_entry_setup(void);
void functest_st01_Stg_entry_setup(void);
void functest_st02_Stg_entry_setup(void);
void functest_st07_Stg_entry_setup(void);
void functest_st0d_Stg_entry_setup(void);
void functest_st0f_Stg_entry_setup(void);
void functest_st1c_Stg_entry_setup(void);
void functest_st14_Stg_entry_setup(void);
void functest_st15_Stg_entry_setup(void);
void functest_st16_Stg_entry_setup(void);
void functest_st17_Stg_entry_setup(void);
void functest_st18_Stg_entry_setup(void);
void functest_st1d_Stg_entry_setup(void);
void functest_st1e_Stg_entry_setup(void);
void functest_st0a_func_80111680(void);
void functest_st0a_func_80112638(void);
void functest_support_func_801D8490(void);
void functest_support_func_801D9388(void);
void functest_st00_func_80112568(void);
void functest_st09_func_80118704(void);
void functest_st09_func_80114A18(void);
void functest_Card_free_blocks(void);
void functest_card_layer(void);
void functest_card_pack(void);
void functest_func_80031518(void);
void functest_st00_func_80111CD0(void);
void functest_st00_func_80104A08(void);
void functest_st00_func_80102600(void);
void functest_st00_func_80102FC0(void);
void functest_st00_func_80106B10(void);
void functest_st00_func_8010324C(void);
void functest_st00_func_8010A844(void);
void functest_st00_func_8010C35C(void);
void functest_st00_func_80102C9C(void);
void functest_func_8005382C(void);
void functest_Card_choose_card(void);
void functest_Card_load_slots(void);
void functest_func_80065384(void);
void functest_Save_image_check(void);
void functest_Card_slot_save_load(void);
void functest_func_8005AB78(void);
void functest_func_800346AC(void);
void functest_func_8005BCE4(void);
void functest_func_8005ACA8(void);
void functest_Moji_cmd_97_choice_select(void);
void functest_func_8001FE38(void);
void functest_func_8003D124(void);
void functest_func_8003F97C(void);
void functest_func_80049C54(void);
void functest_func_80049470(void);
void functest_Moji_sub_00_frame_unfold(void);
void functest_Moji_cmd_A4_wait_frames(void);
void functest_func_800545C8(void);
void functest_func_80065AA8(void);
void functest_func_8001E4C4(void);
void functest_func_8003AC9C(void);
void functest_func_800364B0(void);
void functest_func_80033F04(void);
void functest_func_80016798(void);
void functest_Island_map_step(void);
void functest_Dbg_menu_step(void);
void functest_Mode_menu_step(void);
void functest_Island_map_marker_draw(void);
void functest_func_80060618(void);
void functest_func_8005C2B8(void);

void functest_st00_func_80108C18(void);
void functest_st0b_func_80105DF4(void);
void functest_st0b_func_80116728(void);
void functest_st00_func_80108220(void);
void functest_st1a_func_80122268(void);
void functest_st1a_func_80121418(void);
void functest_st1a_func_8011BDD8(void);
void functest_st1a_func_801066A0(void);
void functest_st1a_func_80121968(void);
void functest_st1a_func_80121C14(void);
void functest_st1a_func_8011CB80(void);
void functest_st1a_func_8011BA74(void);
void functest_st1a_func_80103CB8(void);
void functest_st1a_func_8010441C(void);
void functest_st1a_func_80129EC4(void);
void functest_st0b_func_80117F30(void);

void functest_st05_func_80113E6C(void);
void functest_st0b_func_801048FC(void);
void functest_st0b_func_801045F8(void);
void functest_st19_func_801141F4(void);
void functest_st19_func_801158C4(void);
void functest_st08_func_801018CC(void);

void functest_st1a_func_801226E4(void);
void functest_st1a_func_80103ECC(void);
void functest_st05_func_80125880(void);
void functest_st0b_func_801058E4(void);

void functest_st14_func_80105578(void);
void functest_st14_func_8010AF40(void);
void functest_famport1_angles_toward(void);

void functest_st11_func_80106D00(void);
void functest_st10_func_801080E8(void);
void functest_st0c_func_801083C4(void);


void functest_famport1_angles(void);
void functest_stagefam8_200(void);
void functest_stagefam8_236(void);
void functest_stagefam8_340(void);
void functest_st19_func_80104124(void);
void functest_st19_func_80106238(void);
void functest_st06_func_80103438(void);
void functest_st06_func_80114F48(void);
void functest_st19_func_80104E94(void);
void functest_st06_func_80115F34(void);
void functest_st06_Stg_child_refresh_or_release(void);
void functest_st06_func_80114DC4(void);
void functest_st19_func_80113460(void);
void functest_st0e_func_80106898(void);
void functest_st06_Stg_advance_player_entry1(void);
void functest_st06_Stg_advance_player_entry4(void);
void functest_st06_func_8011EEBC(void);
void functest_st0e_func_8010E8A0(void);
void functest_shl_02_Shl_initialize_aimed_shot(void);
void functest_shl_0b_Shl_update_timed_effect(void);
void functest_shl_06_Shl06_update_shot(void);
void functest_shl_06_func_800D8854(void);
void functest_shl_03_Shl03_update_shot(void);
void functest_st12_func_801019EC(void);
void functest_st03_func_8010B6D0(void);
void functest_shl_05_func_800D935C(void);
void functest_shl_05_func_800D8928(void);
void functest_shl_0d_func_800D8D08(void);
void functest_st15_func_80101DF8(void);
void functest_st03_func_8010885C(void);
void functest_st08_func_8010386C(void);
void functest_st00_func_801075D0(void);
void functest_st09_func_8010ABFC(void);
void functest_st0e_func_80101F4C(void);
void functest_st0b_func_80107F78(void);
void functest_st03_func_80108EC0(void);
void functest_st04_func_80103498(void);
void functest_st05_func_8010E73C(void);
void functest_st06_func_8010A684(void);
void functest_st08_func_80103ED0(void);
void functest_st03_func_8010AFC0(void);
void functest_st1c_func_801010C0(void);
void functest_st12_func_801027E0(void);
void functest_st0f_func_80101C4C(void);
void functest_st03_func_8010AA28(void);
void functest_st10_func_80101F5C(void);
void functest_st0f_func_80103A74(void);
void functest_st03_func_8010AB8C(void);
void functest_st03_func_8010641C(void);
void functest_st03_Stg_anim_palette_step(void);
void functest_st03_func_80113DB8(void);
void functest_st12_func_80102E44(void);
void functest_st11_func_8010011C(void);
void functest_st13_func_8011465C(void);
void functest_st13_func_8010405C(void);
void functest_st15_func_801003A0(void);
void functest_shl_0d_func_800D8988(void);
void functest_shl_04_func_800D8AE4(void);
void functest_shl_04_Shl04_update_follow(void);

void functest_st0a_func_8010B0A8(void);
void functest_st0a_func_8010A02C(void);
void functest_st0a_func_80110AC4(void);
void functest_st0a_func_80110D60(void);
void functest_st0a_func_80101F80(void);


void functest_st14_func_8010C39C(void);
void functest_st14_func_8010D984(void);
void functest_st13_func_8010D9F8(void);
void functest_st14_func_8010D9F8(void);
void functest_st14_func_801059A8(void);
void functest_st14_func_80112868(void);
void functest_st09_Stg_turn_toward_player(void);
void functest_st04_Stg_pick_weighted_branch(void);
void functest_st05_Title_intro_camera_request(void);
void functest_st05_func_80110214(void);
void functest_st08_Stg_init_animated_object(void);
void functest_st05_func_8010CE38(void);

void functest_st0a_func_801099DC(void);

void functest_func_8005D528(void);

void functest_st0c_func_801028DC(void);
void functest_st11_func_80101218(void);

void functest_st11_func_801022CC(void);
void functest_st11_Stg_shot_init(void);

#endif

void functest_st19_func_80104548(void);

void functest_st0e_func_801080AC(void);

void functest_st0e_func_80105228(void);

void functest_st0e_func_80107C94(void);

void functest_st08_Stg_init_inward_slide(void);

void functest_st05_func_80101420(void);
void functest_st04_func_801061D8(void);
void functest_st05_Stg_init_actor_companion(void);
void functest_st05_Stg_init_animation_block(void);
void functest_st05_func_8011CC64(void);

void functest_st00_func_80110070(void);

void functest_st06_func_8011DEA8(void);

void functest_st17_func_8010787C(void);

void functest_st17_func_80109CA4(void);

void functest_st06_func_8010DD70(void);

void functest_st06_func_8010E234(void);

void functest_st06_func_8010C0F4(void);

void functest_st06_func_80112C9C(void);

void functest_st06_func_80112F34(void);

void functest_st06_func_8010C408(void);

void functest_st00_func_80112E80(void);

void functest_st00_func_8010C6B8(void);

void functest_st00_func_80105DEC(void);

void functest_st06_func_80108F6C(void);

void functest_st06_func_80114988(void);

void functest_st00_func_801164A8(void);

void functest_st00_func_80114170(void);

void functest_st0b_func_80111558(void);

void functest_st0b_func_80103858(void);

void functest_st0b_func_80102AA8(void);

void functest_st0b_func_80103724(void);

void functest_st0b_func_80103F3C(void);

void functest_st0b_func_80104254(void);

void functest_st0b_func_801042DC(void);

void functest_st0b_func_80102B30(void);

void functest_st0b_func_801041A8(void);

void functest_st0b_func_8010403C(void);

void functest_st0b_func_801040E8(void);

void functest_st0b_func_8010395C(void);

void functest_st0b_func_80103E68(void);

void functest_st0b_func_80102BDC(void);

void functest_st0b_func_80102CB4(void);

void functest_st0b_func_80103240(void);

void functest_st0b_func_8010179C(void);

void functest_st0b_func_801028E8(void);

void functest_st0b_func_80102F24(void);

void functest_st0b_func_8010355C(void);

void functest_st0b_func_80103D5C(void);

void functest_st0b_func_8010295C(void);

void functest_st0b_func_80104364(void);

void functest_st09_func_8011661C(void);

void functest_st09_func_80113878(void);

void functest_st05_func_80122764(void);

void functest_st09_func_80116104(void);

void functest_st09_func_801161E0(void);

void functest_st09_func_8010DB84(void);

void functest_st09_Stg_actor_reaction_begin(void);

void functest_st09_func_8010BED8(void);

void functest_st05_func_801090AC(void);

void functest_st09_Stg_actor_variant_init(void);

void functest_st09_func_8010A68C(void);

void functest_st09_func_8010F8E8(void);

void functest_st09_func_8010D6EC(void);

void functest_st09_func_8010E94C(void);

void functest_st05_func_8010B438(void);

void functest_st09_func_80109C94(void);

void functest_st08_func_80108D18(void);

void functest_st09_func_80118DC0(void);

void functest_st14_Stg_actor_reaction_begin(void);

void functest_st1d_Stg_actor_reaction_begin(void);

void functest_st1d_Stg_actor_reaction_begin_alt(void);

void functest_st14_func_801107AC(void);

void functest_st14_func_80103810(void);

void functest_st1d_func_8010253C(void);

void functest_st14_func_8010BCD8(void);

void functest_st1d_func_8010E278(void);

void functest_st14_func_8010E0B0(void);

void functest_st14_Stg_actor_variant_init(void);

void functest_st1d_Stg_actor_variant_init(void);

void functest_st14_Stg_obj_init_child(void);

void functest_st14_func_80103B10(void);

void functest_st14_func_801087E0(void);

void functest_st14_func_8010B840(void);

void functest_st14_func_801023E4(void);

void functest_st1d_func_80113238(void);

void functest_st06_func_80105D20(void);

void functest_st13_func_80103C20(void);
void functest_st19_func_80113930(void);
void functest_st19_func_80113048(void);
void functest_st19_func_80114CC0(void);
void functest_st19_func_8010522C(void);
void functest_st19_func_801074A4(void);
void functest_st19_func_80107724(void);
void functest_st19_func_801039B8(void);
void functest_st19_func_8010556C(void);
void functest_func_80038370(void);
void functest_st13_func_8010C0DC(void);
void functest_st13_func_8010F4A0(void);
void functest_st13_func_80109BEC(void);
void functest_st13_func_8011043C(void);
void functest_st13_Stg_actor_variant_init(void);
void functest_st13_Stg_obj_init_child(void);
void functest_func_80028DE0(void);
void functest_st13_func_80107640(void);
void functest_st13_func_80105F14(void);
void functest_func_8001B89C(void);
void functest_func_8001CC7C(void);
void functest_func_80012A5C(void);
void functest_func_80018534(void);
void functest_func_80011C90(void);
void functest_func_80011DA8(void);

void functest_st0e_Stg_actor_reaction_begin(void);

void functest_st0e_func_8010645C(void);

void functest_st1a_func_8010DDAC(void);

void functest_st0e_func_80103710(void);

void functest_st0e_func_80106380(void);

void functest_st0e_func_8010B6D0(void);
void functest_st1e_func_80101CB8(void);
void functest_st1e_func_80101AF0(void);
void functest_st1e_func_8010227C(void);
void functest_st1e_func_80102A88(void);
void functest_st1e_func_80101350(void);
void functest_st1e_func_801016EC(void);
void functest_st15_func_80100FF0(void);
void functest_st15_func_80101524(void);
void functest_st15_func_801019D0(void);
void functest_st15_func_80101B94(void);
void functest_st0b_func_80107130(void);
void functest_st0b_func_8010AE94(void);
void functest_st0b_func_8010B3F4(void);
void functest_st0b_func_8010E574(void);
void functest_st0b_func_801030BC(void);
void functest_st0b_func_8010B118(void);
void functest_st0b_func_8010B6D8(void);
void functest_st0b_func_8010D118(void);
void functest_st0b_func_8010CC94(void);

void functest_st1a_func_80105DD8(void);

void functest_st0e_Stg_actor_variant_init(void);

void functest_st0e_func_80100BAC(void);

void functest_st0e_Stg_obj_init_child(void);

void functest_st1a_func_8010D124(void);

void functest_st0e_func_801019DC(void);

void functest_st1a_func_8010EB74(void);

void functest_st1a_func_8010FB10(void);

void functest_st1a_func_8010D914(void);

void functest_st0e_func_8010B9D0(void);

void functest_st0e_func_8010A2A4(void);

void functest_st07_func_801026F8(void);

void functest_st07_func_8010212C(void);

void functest_st07_func_80102B28(void);

void functest_st07_func_80103EDC(void);
void functest_st07_func_80102D84(void);
void functest_st07_func_8010384C(void);
void functest_st03_func_8010A5D0(void);
void functest_st03_func_8010B63C(void);
void functest_st03_func_8010BA38(void);
void functest_st03_func_8010BA38_case(void (*fn)(unsigned char *), unsigned addr);
void functest_st03_func_8010C6A8(void);
void functest_st03_func_8010CB4C(void);
void functest_st03_func_8010D020(void);
void functest_st03_func_8010D130(void);
void functest_st03_func_8010D9A4(void);
void functest_st0a_func_80102E8C(void);
void functest_st0a_func_80103098(void);
void functest_st0a_func_801038EC(void);
void functest_st0a_func_8010B938(void);
void functest_st0a_func_8010BCC0(void);
void functest_st0a_func_80104030(void);
void functest_st0a_func_80107428(void);
void functest_st0a_func_8010F774(void);
void functest_st0a_func_8010F1F0(void);
void functest_st06_func_8011692C(void);
void functest_st06_func_80116048(void);
void functest_st06_func_80116488(void);
void functest_st06_func_8011620C(void);
void functest_st06_func_80116304(void);
void functest_st06_func_80115524(void);
void functest_st06_func_80115FA8(void);
void functest_st06_func_80116570(void);
void functest_st06_func_80116760(void);
void functest_st06_func_8011611C(void);
void functest_st06_func_8011594C(void);
void functest_st06_func_80115BAC(void);
void functest_st06_func_8011661C(void);

void functest_st17_func_80108998(void);
void functest_st17_func_801078F0(void);
void functest_st17_func_80108B28(void);
void functest_st19_func_80114DAC(void);
void functest_st17_func_80107970(void);
void functest_st17_func_80108864(void);
void functest_st12_func_80105308(void);
void functest_st17_func_80108A28(void);
void functest_st17_func_80108668(void);
void functest_st17_func_80107C38(void);
void functest_st17_func_80108040(void);
void functest_st17_func_8010702C(void);
void functest_st17_func_8010761C(void);

void functest_st0b_func_80103DE0(void);
void functest_st0b_func_80102F98(void);
void functest_st0b_func_80103FC4(void);
void functest_st0b_func_80103020(void);
void functest_st0b_func_801038C0(void);
void functest_st0b_func_801037AC(void);
void functest_st0b_func_80103144(void);
void functest_st1a_func_80118440(void);
void functest_st0b_func_801035D0(void);
void functest_shl_0a_func_800D8A88(void);
void functest_st0b_func_80103A1C(void);
void functest_st0b_Stg_near_actor_init(void);
void functest_st19_Stg_near_actor_init(void);

void functest_st06_func_801160B4(void);
void functest_st06_func_80116294(void);
void functest_st06_func_80116394(void);
void functest_st06_func_80115128(void);
void functest_st06_func_801157A0(void);
void functest_st06_func_80116994(void);
void functest_st06_func_8011680C(void);
void functest_st06_func_80116D28(void);
void functest_st06_func_801144DC(void);
void functest_st0f_func_801043CC(void);
void functest_st12_func_801045E4(void);
void functest_support_func_801D8704(void);
void functest_st12_Stg_near_actor_init(void);


void functest_st1a_func_80114A7C(void);

void functest_st1a_func_80114DD8(void);

void functest_st1a_func_80115A90(void);

void functest_st1a_func_80113E04(void);

void functest_st1a_func_80116EBC(void);

void functest_st1a_func_801146D8(void);

void functest_st1a_func_80114CB8(void);

void functest_st1a_func_80115970(void);

void functest_st03_func_80112348(void);

void functest_st0e_func_80106E9C(void);

void functest_st1a_Stg_near_actor_init(void);

void functest_st0c_func_801088B8(void);

void functest_st0c_func_80106478(void);


void functest_st19_func_801137F0(void);
void functest_st19_func_80113874(void);
void functest_st19_func_80113350(void);
void functest_st19_func_80113548(void);
void functest_st19_func_8011327C(void);
void functest_st19_func_801135FC(void);
void functest_st19_func_80113708(void);
void functest_st19_func_80113134(void);
void functest_st08_func_80107AE4(void);
void functest_st08_func_80107C70(void);
void functest_st1a_func_801206A0(void);
void functest_st01_func_8010080C(void);
void functest_st06_func_8011D4AC(void);

void functest_st14_func_8010E800(void);
void functest_st14_func_8010EFF8(void);
void functest_st10_func_801085DC(void);
void functest_st14_func_80111330(void);
void functest_st10_func_8010619C(void);
void functest_st1a_func_80110090(void);
void functest_st00_func_80102410(void);
void functest_st1a_func_801074DC(void);
void functest_st14_func_8010EE98(void);
void functest_st14_func_8010ED0C(void);
void functest_st14_func_8010F110(void);
void functest_st14_func_8010F268(void);
void functest_st06_func_8011146C(void);
void functest_st14_func_8010EB70(void);
void functest_st17_func_8010D6EC(void);
void functest_st14_func_80107440(void);

void functest_st0d_func_80102168(void);
void functest_st0d_func_80102B14(void);
void functest_st00_func_8010648C(void);
void functest_st00_func_80106974(void);
void functest_st03_func_8010B2CC(void);
void functest_st0f_func_80103C28(void);
void functest_st1a_func_80117AB4(void);
void functest_st13_func_8010103C(void);
void functest_st13_func_80100DDC(void);
void functest_st09_func_80107D28(void);
void functest_st14_func_8010C70C(void);
void functest_st0f_Stg_near_actor_init(void);
void functest_st0d_func_80102068(void);
void functest_st0d_func_801029D4(void);
void functest_st0d_func_80103828(void);
void functest_st0d_func_80103474(void);
void functest_st0d_func_8010390C(void);

void functest_st1e_func_801013FC(void);
void functest_st1e_func_801014A8(void);
void functest_st1e_func_80101554(void);
void functest_st1e_func_80101798(void);
void functest_st1e_func_80101600(void);
void functest_st1e_func_80101844(void);
void functest_st1d_Stg_obj_init_links(void);
void functest_st1d_func_80100720(void);
void functest_st00_func_801078B8(void);
void functest_st09_func_801131FC(void);

void functest_st03_func_8010E300(void);
void functest_st03_func_8010E5C8(void);
void functest_st05_func_801244DC(void);
void functest_st05_func_8011A87C(void);
void functest_st1c_func_80102E3C(void);
void functest_st05_func_8011DE74(void);
void functest_st1c_Stg_near_actor_init(void);
void functest_st05_func_8011ADB4(void);
void functest_st14_func_80105FC4(void);
void functest_st13_func_801012E8(void);
void functest_st05_func_8011F720(void);


void functest_st17_func_80109FD4(void);

void functest_st17_func_80109E5C(void);

void functest_st17_func_80109F28(void);

void functest_st17_func_8010A04C(void);

void functest_st17_func_8010A1B4(void);

void functest_st17_func_8010B458(void);

void functest_st06_func_8010C5C4(void);

void functest_st05_func_80116668(void);

void functest_st03_Stg_near_actor_init(void);

void functest_st06_Stg_near_actor_init(void);

void functest_st06_func_80108394(void);

void functest_st0a_func_801094F8(void);

void functest_st03_func_80105360(void);

void functest_st00_func_8010F0B4(void);
void functest_st00_func_8010E928(void);
void functest_st04_func_801051EC(void);
void functest_st04_func_80106048(void);
void functest_st0c_func_80105794(void);
void functest_st04_func_80104BA8(void);
void functest_st04_func_801054B0(void);
void functest_st11_func_80104DB4(void);
void functest_st0c_func_80101D04(void);
void functest_st04_Stg_near_actor_init(void);
void functest_st05_Stg_near_actor_init(void);
void functest_st0a_Stg_near_actor_init(void);
void functest_st0c_Stg_near_actor_init(void);

void functest_st1b_func_80106A54(void);
void functest_st08_func_80107620(void);
void functest_st05_func_80110C64(void);
void functest_st08_func_8010683C(void);
void functest_st08_func_80105C2C(void);
void functest_st08_func_801055A4(void);
void functest_st08_Stg_near_actor_init(void);
void functest_st13_func_80111E90(void);
void functest_st13_func_801119CC(void);
void functest_st13_func_80112638(void);
void functest_st13_func_80112348(void);


void functest_st15_func_80101C40(void);
void functest_st0d_func_8010964C(void);
void functest_st0d_func_80109834(void);
void functest_st0d_func_80109944(void);
void functest_st0d_func_80107EF8(void);
void functest_st13_func_801102D4(void);
void functest_st13_func_8010FD0C(void);
void functest_st0d_Stg_near_actor_init(void);
void functest_st13_Stg_near_actor_init(void);
void functest_st1b_func_80108EDC(void);
void functest_st05_func_8012BD2C(void);
void functest_st1d_func_80107AF0(void);


void functest_st04_func_80106568(void);

void functest_st04_func_80107C24(void);

void functest_st0b_func_8010DB7C(void);

void functest_st04_func_801067A8(void);
void functest_st04_func_8010967C(void);

void functest_st1d_func_8010B988(void);

void functest_st1d_func_8010ADCC(void);

void functest_st1d_func_8010CDE4(void);

void functest_st1b_Stg_near_actor_init(void);
void functest_st1b_func_8010C3EC(void);

void functest_st09_func_80111218(void);

void functest_st09_func_80110018(void);

void functest_st09_func_8010FD88(void);

void functest_st06_func_801134B8(void);
void functest_st06_func_80113DE4(void);
void functest_st06_func_8010D7E8(void);
void functest_st06_func_80110CFC(void);
void functest_st06_func_8010DAE0(void);
void functest_st06_func_80111EE4(void);
void functest_st06_func_80117160(void);
void functest_st05_func_80117130(void);
void functest_st05_func_801179D4(void);
void functest_st05_func_80117380(void);
void functest_st05_func_8011049C(void);
void functest_st05_func_8010BBFC(void);
void functest_st05_func_8010B8B0(void);
void functest_st05_func_8010C1F4(void);
void functest_st05_func_8010A860(void);
void functest_st05_func_80107FF0(void);
void functest_st05_func_8012C6A0(void);
void functest_st05_func_8012C344(void);
void functest_st05_func_8012BF74(void);
void functest_st05_func_80111CEC(void);
void functest_st06_func_8010F35C(void);

void functest_st0a_func_80102F58(void);
void functest_st10_func_801054B8(void);
void functest_st11_func_801040D0(void);
void functest_st0a_func_80101DF4(void);
void functest_st10_func_80101384(void);
void functest_st11_func_80100640(void);
void functest_st10_func_80104D84(void);
void functest_st10_Stg_near_actor_init(void);
void functest_st11_Stg_near_actor_init(void);
void functest_st09_Stg_obj_init_links(void);
void functest_st09_func_801035F4(void);
void functest_st1d_func_80105724(void);

void functest_func_800175D8(void);
void functest_func_80017618(void);

void functest_Cd_enqueue_4_id(void);

void functest_func_8001E550(void);
void functest_func_800221E0(void);

void functest_st17_func_80100BD0(void);
void functest_st17_func_80100F10(void);
void functest_st17_func_80101130(void);
void functest_st17_func_8010130C(void);
void functest_st17_func_80102B28(void);
void functest_st17_func_80102D3C(void);
void functest_st17_func_801050C8(void);
void functest_st17_Stg_rowtab_create(void);
void functest_st0a_func_8010DD20(void);
void functest_st0b_func_8011285C(void);
