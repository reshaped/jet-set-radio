/* every archive's file name. the includer defines ARCHIVE(symbol, path):
 * names.c to define each array, and partitions.c to declare it. the order is
 * the arrays' order in each release's program. a #define makes a symbol
 * another's array where a release has no file of its own for it */
ARCHIVE(afs_segalogo, "SEGALOGO.AFS")
ARCHIVE(afs_title, "TITLE.AFS")
ARCHIVE(afs_game, "GAME.AFS")
ARCHIVE(afs_etc, "ETC.AFS")
ARCHIVE(afs_player, "PLAYER.AFS")
ARCHIVE(afs_stage1, "STAGE1.AFS")
ARCHIVE(afs_stage1txp_all, "STAGE1TXP_ALL.AFS")
ARCHIVE(afs_stage1txp_area1, "STAGE1TXP_AREA1.AFS")
ARCHIVE(afs_stage1txp_area2, "STAGE1TXP_AREA2.AFS")
ARCHIVE(afs_stage1txp_area3, "STAGE1TXP_AREA3.AFS")
ARCHIVE(afs_stage1txp_area4, "STAGE1TXP_AREA4.AFS")
ARCHIVE(afs_stage2, "STAGE2.AFS")
ARCHIVE(afs_stage2txp_all, "STAGE2TXP_ALL.AFS")
ARCHIVE(afs_stage2txp_area1, "STAGE2TXP_AREA1.AFS")
ARCHIVE(afs_stage2txp_area2, "STAGE2TXP_AREA2.AFS")
ARCHIVE(afs_stage2txp_area3, "STAGE2TXP_AREA3.AFS")
ARCHIVE(afs_stage2txp_area4, "STAGE2TXP_AREA4.AFS")
ARCHIVE(afs_stage3, "STAGE3.AFS")
ARCHIVE(afs_stage3txp_all, "STAGE3TXP_ALL.AFS")
ARCHIVE(afs_stage3txp_zone1, "STAGE3TXP_ZONE1.AFS")
ARCHIVE(afs_stage3txp_zone2, "STAGE3TXP_ZONE2.AFS")
ARCHIVE(afs_garage, "GARAGE.AFS")
ARCHIVE(afs_fontmain, "FONTMAIN.AFS")
ARCHIVE(afs_fontbasic, "FONTBASIC.AFS")
ARCHIVE(afs_fontsimple, "FONTSIMPLE.AFS")
ARCHIVE(afs_enemy, "ENEMY.AFS")
ARCHIVE(afs_grf, "GRF.AFS")
ARCHIVE(afs_missiondata, "MISSIONDATA.AFS")
#ifdef JGR_PAL50
ARCHIVE(afs_pal_missionset, "MISSIONSET_P50.AFS")
#else
ARCHIVE(afs_missionset, "MISSIONSET.AFS")
#define afs_pal_missionset afs_missionset
#endif
ARCHIVE(afs_e_snd_se, "E_SND_SE.AFS")
ARCHIVE(afs_e_snd_musen, "E_SND_MUSEN.AFS")
ARCHIVE(afs_snd_djtalk, "SND_DJTALK.AFS")
ARCHIVE(afs_demo01, "DEMO01.AFS")
ARCHIVE(afs_demo02, "DEMO02.AFS")
ARCHIVE(afs_demo03, "DEMO03.AFS")
ARCHIVE(afs_demo04, "DEMO04.AFS")
ARCHIVE(afs_demo05, "DEMO05.AFS")
ARCHIVE(afs_demo06, "DEMO06.AFS")
ARCHIVE(afs_demo07, "DEMO07.AFS")
ARCHIVE(afs_demo08, "DEMO08.AFS")
ARCHIVE(afs_demo09, "DEMO09.AFS")
ARCHIVE(afs_demo10, "DEMO10.AFS")
ARCHIVE(afs_demo11, "DEMO11.AFS")
ARCHIVE(afs_demo12, "DEMO12.AFS")
ARCHIVE(afs_demo13, "DEMO13.AFS")
ARCHIVE(afs_demo14, "DEMO14.AFS")
ARCHIVE(afs_demo15, "DEMO15.AFS")
ARCHIVE(afs_demo16, "DEMO16.AFS")
ARCHIVE(afs_demo17, "DEMO17.AFS")
ARCHIVE(afs_demo18, "DEMO18.AFS")
ARCHIVE(afs_demo19, "DEMO19.AFS")
ARCHIVE(afs_demo20, "DEMO20.AFS")
ARCHIVE(afs_demo21, "DEMO21.AFS")
ARCHIVE(afs_demo22, "DEMO22.AFS")
ARCHIVE(afs_demo23, "DEMO23.AFS")
ARCHIVE(afs_demo24, "DEMO24.AFS")
ARCHIVE(afs_demo25, "DEMO25.AFS")
ARCHIVE(afs_demo26, "DEMO26.AFS")
ARCHIVE(afs_demo27, "DEMO27.AFS")
ARCHIVE(afs_demo28, "DEMO28.AFS")
ARCHIVE(afs_demo29, "DEMO29.AFS")
ARCHIVE(afs_demo30, "DEMO30.AFS")
ARCHIVE(afs_demo31, "DEMO31.AFS")
ARCHIVE(afs_demo32, "DEMO32.AFS")
ARCHIVE(afs_demo33, "DEMO33.AFS")
ARCHIVE(afs_demo34, "DEMO34.AFS")
ARCHIVE(afs_demo35, "DEMO35.AFS")
ARCHIVE(afs_event, "EVENT.AFS")
ARCHIVE(afs_testplay, "TESTPLAY.AFS")
ARCHIVE(afs_promo, "PROMO.AFS")
#ifdef JGR_PAL50
ARCHIVE(afs_pal_playdemo, "PLAYDEMO_P50.AFS")
#else
ARCHIVE(afs_playdemo, "PLAYDEMO.AFS")
#define afs_pal_playdemo afs_playdemo
#endif
ARCHIVE(afs_markedit, "MARKEDIT.AFS")
ARCHIVE(afs_font3dtex, "FONT3DTEX.AFS")
ARCHIVE(afs_font3de, "FONT3DE.AFS")
ARCHIVE(afs_font3dj, "FONT3DJ.AFS")
#if defined(JGR_EU) || defined(JGR_JP)
ARCHIVE(afs_e_load, "E_LOAD.AFS")
#else
ARCHIVE(afs_load, "LOAD.AFS")
#define afs_e_load afs_load
#define afs_g_load afs_load
#define afs_f_load afs_load
#define afs_s_load afs_load
#endif
ARCHIVE(afs_sysoption, "SYSOPTION.AFS")
ARCHIVE(afs_stagelast, "STAGELAST.AFS")
ARCHIVE(afs_stage5, "STAGE5.AFS")
ARCHIVE(afs_stage6, "STAGE6.AFS")
ARCHIVE(afs_stagechk, "STAGECHK.AFS")
ARCHIVE(afs_tutorial, "TUTORIAL.AFS")
ARCHIVE(afs_e_segalogo, "E_SEGALOGO.AFS")
#ifdef JGR_JP
#define afs_e_title afs_title
#else
ARCHIVE(afs_e_title, "E_TITLE.AFS")
#endif
ARCHIVE(afs_e_game, "E_GAME.AFS")
ARCHIVE(afs_e_garage, "E_GARAGE.AFS")
ARCHIVE(afs_e_fontmain, "E_FONTMAIN.AFS")
ARCHIVE(afs_e_fontbasic, "E_FONTBASIC.AFS")
ARCHIVE(afs_e_fontsimple, "E_FONTSIMPLE.AFS")
#ifdef JGR_JP
#define afs_e_grf afs_grf
ARCHIVE(afs_e_demo26, "E_DEMO26.AFS")
ARCHIVE(afs_e_demo30, "E_DEMO30.AFS")
#else
ARCHIVE(afs_e_grf, "E_GRF.AFS")
#define afs_e_demo26 afs_demo26
#define afs_e_demo30 afs_demo30
#endif
ARCHIVE(afs_e_markedit, "E_MARKEDIT.AFS")
ARCHIVE(afs_e_sysoption, "E_SYSOPTION.AFS")
ARCHIVE(afs_e_tutorial, "E_TUTORIAL.AFS")
ARCHIVE(afs_d_missiondata, "D_MISSIONDATA.AFS")
#ifdef JGR_PAL50
ARCHIVE(afs_pal_d_missionset, "D_MISSIONSET_P50.AFS")
#else
ARCHIVE(afs_d_missionset, "D_MISSIONSET.AFS")
#define afs_pal_d_missionset afs_d_missionset
#endif
ARCHIVE(afs_e_demo01, "E_DEMO01.AFS")
ARCHIVE(afs_e_demo02, "E_DEMO02.AFS")
ARCHIVE(afs_u_segalogo, "U_SEGALOGO.AFS")
ARCHIVE(afs_u_title, "U_TITLE.AFS")
ARCHIVE(afs_u_game, "U_GAME.AFS")
ARCHIVE(afs_u_garage, "U_GARAGE.AFS")
ARCHIVE(afs_u_grf, "U_GRF.AFS")
#ifdef JGR_PAL50
ARCHIVE(afs_missionset, "MISSIONSET.AFS")
ARCHIVE(afs_playdemo, "PLAYDEMO.AFS")
#endif
#if defined(JGR_EU) || defined(JGR_JP)
ARCHIVE(afs_u_markedit, "U_MARKEDIT.AFS")
#else
#define afs_u_markedit afs_e_markedit
#endif
ARCHIVE(afs_u_sysoption, "U_SYSOPTION.AFS")
#ifdef JGR_PAL50
ARCHIVE(afs_d_missionset, "D_MISSIONSET.AFS")
#endif
ARCHIVE(afs_g_segalogo, "G_SEGALOGO.AFS")
ARCHIVE(afs_g_game, "G_GAME.AFS")
ARCHIVE(afs_g_garage, "G_GARAGE.AFS")
ARCHIVE(afs_g_markedit, "G_MARKEDIT.AFS")
#if defined(JGR_EU) || defined(JGR_JP)
ARCHIVE(afs_g_load, "G_LOAD.AFS")
#endif
ARCHIVE(afs_g_sysoption, "G_SYSOPTION.AFS")
ARCHIVE(afs_g_tutorial, "G_TUTORIAL.AFS")
ARCHIVE(afs_f_segalogo, "F_SEGALOGO.AFS")
ARCHIVE(afs_f_game, "F_GAME.AFS")
ARCHIVE(afs_f_garage, "F_GARAGE.AFS")
ARCHIVE(afs_f_markedit, "F_MARKEDIT.AFS")
#if defined(JGR_EU) || defined(JGR_JP)
ARCHIVE(afs_f_load, "F_LOAD.AFS")
#endif
ARCHIVE(afs_f_sysoption, "F_SYSOPTION.AFS")
ARCHIVE(afs_f_tutorial, "F_TUTORIAL.AFS")
ARCHIVE(afs_s_segalogo, "S_SEGALOGO.AFS")
ARCHIVE(afs_s_game, "S_GAME.AFS")
ARCHIVE(afs_s_garage, "S_GARAGE.AFS")
ARCHIVE(afs_s_markedit, "S_MARKEDIT.AFS")
#if defined(JGR_EU) || defined(JGR_JP)
ARCHIVE(afs_s_load, "S_LOAD.AFS")
#endif
ARCHIVE(afs_s_sysoption, "S_SYSOPTION.AFS")
ARCHIVE(afs_s_tutorial, "S_TUTORIAL.AFS")
