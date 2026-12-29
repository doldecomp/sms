#include <System/MarDirector.hpp>
#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JKernel/JKRMemArchive.hpp>
#include <JSystem/JKernel/JKRDvdFile.hpp>
#include <JSystem/JKernel/JKRDvdRipper.hpp>
#include <THPPlayer/THPPlayer.h>
#include <System/Application.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <Enemy/BossHanachan.hpp>
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
#include <dolphin/vi.h>
#include <dolphin/dvd.h>
#endif
#include <version.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <M3DUtil/MActorAnm.hpp>

extern void* gpSceneCmnDat;
extern int gpSceneCmnDatSize;

bool gParticleFlagLoaded[0x201];
JPAResourceManager* gpResourceManager;
JPAEmitterManager* gpEmitterManager4D2;

int TMarDirector::loadResource()
{
	gpMarioParticleManager = new TMarioParticleManager;

	int particleNum = 1000;
	int emitterNum  = 0x100;
	int effectNum   = 0x20;

	switch (SMSGetMarDirector()->getCurrentStage()) {
	case 33:
		particleNum = 3000;
		effectNum   = 120;
		break;
	case 5:
		if (SMSGetMarDirector()->getCurrentScenario() == 1)
			particleNum = 1500;
		break;
	case 58:
		particleNum = 4000;
		break;
	case 56:
	case 57:
		particleNum = 3000;
		break;
	case 59:
		break;
	case 9:
		if (SMSGetMarDirector()->getCurrentScenario() == 0)
			particleNum = 1500;
		break;
	case 52:
		particleNum = 3000;
		break;
	case 4:
		if (SMSGetMarDirector()->getCurrentScenario() == 2)
			particleNum = 3000;
		break;
	case 60:
		particleNum = 5000;
		break;
	}

	gpMarioParticleManager->createEffectInfoAry(effectNum);
	gpResourceManager = new JPAResourceManager(0x201, 0x800, nullptr);
	gpMarioParticleManager->mEmitterManager = new JPAEmitterManager(
	    gpResourceManager, particleNum, emitterNum, emitterNum * 2, nullptr);
	gpEmitterManager4D2 = new JPAEmitterManager(
	    nullptr, VERSION_SELECT(270, GMSJ01(200)), 0x20, 0x40, nullptr);
	loadParticle();

	void* rawArch = SMSLoadArchive("/data/yoshi.arc", nullptr, 0, nullptr);
	JKRMemArchive* arch = new JKRMemArchive;
	if (!arch->mountFixed(rawArch, MBF_0))
		return 1;

	{
		JKRDvdFile sceneDvdFile;
		if (!sceneDvdFile.open("/data/scenecmn.bin"))
			return 1;

		gpSceneCmnDatSize = sceneDvdFile.getFileSize();
		gpSceneCmnDat     = JKRDvdRipper::loadToMainRAM(
            &sceneDvdFile, nullptr, EXPAND_SWITCH_DEFAULT, 0, nullptr,
            JKRDvdRipper::ALLOC_DIRECTION_FORWARD, 0, nullptr);
		if (gpSceneCmnDat == nullptr)
			return 1;
	}

	void* paramsBlob = new (-0x20) char[0x80000];
	if (!SMSLoadArchive("/data/params.arc", paramsBlob, 0x80000, nullptr))
		return 1;

	JKRMemArchive* paramsArch = new (-0x20) JKRMemArchive;
	if (!paramsArch->mountFixed(paramsBlob, MBF_0))
		return 1;

	unkB8 = SMSGetApplication()->mountStageArchive();
	if (!unkB8)
		return 1;

	if (SMSGetApplication()->getCurrArea().getStage() == 15) {
		void* optionBlob          = SMSLoadArchive("/data/option.arc", 0, 0, 0);
		JKRMemArchive* optionArch = new JKRMemArchive;
		if (!optionArch->mountFixed(optionBlob, MBF_0))
			return 1;
	}

#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
	load2DResource2Aram();
#endif
	m2DArchiveBuffer = new (0x20) char[0x64000];
	m2DArchive       = new JKRMemArchive;

	int errc = thpInit();
	if (errc)
		return errc;

	return 0;
}

void TMarDirector::initLoadParticle()
{
	for (int i = 0; i < 0x201; ++i)
		gParticleFlagLoaded[i] = 0;
}

void TMarDirector::loadParticle()
{
	void* pvVar1 = new (-0x20) char[0x200000];
	SMSLoadArchive("/data/particle.arc", pvVar1, 0x200000, nullptr);
	JKRMemArchive* this_00 = new (-0x20) JKRMemArchive;
	this_00->mountFixed(pvVar1, MBF_0);
	this_00->becomeCurrent("/");
	loadParticleMario();

	gpResourceManager->load("ms_shine_promi.jpa", PARTICLE_MS_SHINE_PROMI);
	gpResourceManager->load("ms_shine_senko.jpa", PARTICLE_MS_SHINE_SENKO);
	gpResourceManager->load("ms_shine_kira.jpa", PARTICLE_MS_SHINE_KIRA);
	gpResourceManager->load("ms_shine_bow.jpa", PARTICLE_MS_SHINE_BOW);
	gpResourceManager->load("ms_osendan.jpa", PARTICLE_MS_OSENDAN);
	gpResourceManager->load("ms_poi_sand.jpa", PARTICLE_MS_POI_SAND);
	gpResourceManager->load("ms_chu_jump.jpa", PARTICLE_MS_CHU_JUMP);
	gpResourceManager->load("ms_packn_ap_rock.jpa", PARTICLE_MS_PACKN_AP_ROCK);
	gpResourceManager->load("ms_packn_ap_smoke.jpa",
	                        PARTICLE_MS_PACKN_AP_SMOKE);
	gpResourceManager->load("ms_deadnamekli_m1.jpa",
	                        PARTICLE_MS_DEADNAMEKLI_M1);
	gpResourceManager->load("ms_deadnamekli_m2.jpa",
	                        PARTICLE_MS_DEADNAMEKLI_M2);
	gpResourceManager->load("ms_deadnamekli_n.jpa", PARTICLE_MS_DEADNAMEKLI_N);
	gpResourceManager->load("ms_deadnamekli_o.jpa", PARTICLE_MS_DEADNAMEKLI_O);
	gpResourceManager->load("ms_deaddorokli.jpa", PARTICLE_MS_DEADDOROKLI);
	gpResourceManager->load("ms_deaddorokli_w.jpa", PARTICLE_MS_DEADDOROKLI_W);
	gpResourceManager->load("ms_deadhamkli.jpa", PARTICLE_MS_DEADHAMKLI);
	gpResourceManager->load("ms_deadhamkli_w.jpa", PARTICLE_MS_DEADHAMKLI_W);
	gpResourceManager->load("ms_moe_fire_off.jpa", PARTICLE_MS_MOE_FIRE_OFF);
	gpResourceManager->load("ms_popo_bomb_a.jpa", PARTICLE_MS_POPO_BOMB_A);
	gpResourceManager->load("ms_popo_bomb_b.jpa", PARTICLE_MS_POPO_BOMB_B);
	gpResourceManager->load("ms_deadhanekli.jpa", PARTICLE_MS_DEADHANEKLI);
	gpResourceManager->load("ms_deadhanekli_w.jpa", PARTICLE_MS_DEADHANEKLI_W);
	gpResourceManager->load("ms_deadmoekli.jpa", PARTICLE_MS_DEADMOEKLI);
	gpResourceManager->load("ms_deadmoekli_w.jpa", PARTICLE_MS_DEADMOEKLI_W);
	gpResourceManager->load("ms_smb_kafun_ow.jpa", PARTICLE_MS_SMB_KAFUN_OW);
	gpResourceManager->load("ms_smb_kafun_oa.jpa", PARTICLE_MS_SMB_KAFUN_OA);
	gpResourceManager->load("ms_smb_kafun_cw.jpa", PARTICLE_MS_SMB_KAFUN_CW);
	gpResourceManager->load("ms_smb_kafun_ca.jpa", PARTICLE_MS_SMB_KAFUN_CA);
	gpResourceManager->load("ms_smb_ap_rock.jpa", PARTICLE_MS_SMB_AP_ROCK);
	gpResourceManager->load("ms_smb_ap_smoke.jpa", PARTICLE_MS_SMB_AP_SMOKE);
	gpResourceManager->load("ms_smb_hd_rock.jpa", PARTICLE_MS_SMB_HD_ROCK);
	gpResourceManager->load("ms_smb_hd_smoke.jpa", PARTICLE_MS_SMB_HD_SMOKE);
	gpResourceManager->load("ms_geso_dead.jpa", PARTICLE_MS_GESO_DEAD);
	gpResourceManager->load("ms_geso_cannon.jpa", PARTICLE_MS_GESO_CANNON);
	gpResourceManager->load("ms_geso_osenhit_a.jpa",
	                        PARTICLE_MS_GESO_OSENHIT_A);
	gpResourceManager->load("ms_geso_osenhit_b.jpa",
	                        PARTICLE_MS_GESO_OSENHIT_B);
	gpResourceManager->load("ms_pkh_toke.jpa", PARTICLE_MS_PKH_TOKE);
	gpResourceManager->load("ms_pkh_fumi.jpa", PARTICLE_MS_PKH_FUMI);
	gpResourceManager->load("ms_poi_dead.jpa", PARTICLE_MS_POI_DEAD);
	gpResourceManager->load("ms_petbtl_bomb_a.jpa", PARTICLE_MS_PETBTL_BOMB_A);
	gpResourceManager->load("ms_petbtl_bomb_b.jpa", PARTICLE_MS_PETBTL_BOMB_B);
	gpResourceManager->load("ms_petbtl_appear.jpa", PARTICLE_MS_PETBTL_APPEAR);
	gpResourceManager->load("ms_mnt_kira.jpa", PARTICLE_MS_MNT_KIRA);
	gpResourceManager->load("ms_mare_kira.jpa", PARTICLE_MS_MARE_KIRA);
	gpResourceManager->load("ms_mnt_yogore_b.jpa", PARTICLE_MS_MNT_YOGORE_B);
	gpResourceManager->load("ms_mnt_yogore_f.jpa", PARTICLE_MS_MNT_YOGORE_F);
	gpResourceManager->load("ms_mare_yogore.jpa", PARTICLE_MS_MARE_YOGORE);
	gpResourceManager->load("ms_kino_yogore.jpa", PARTICLE_MS_KINO_YOGORE);
	gpResourceManager->load("ms_cho_moku_a.jpa", PARTICLE_MS_CHO_MOKU_A);
	gpResourceManager->load("ms_cho_moku_b.jpa", PARTICLE_MS_CHO_MOKU_B);
	gpResourceManager->load("ms_cho_ase.jpa", PARTICLE_MS_CHO_ASE);
	gpResourceManager->load("ms_dnk_shibire_b.jpa", PARTICLE_MS_DNK_SHIBIRE_B);
	gpResourceManager->load("ms_iga_fumi_air.jpa", PARTICLE_MS_IGA_FUMI_AIR);
	gpResourceManager->load("ms_tama_flower.jpa", PARTICLE_MS_TAMA_FLOWER);
	gpResourceManager->load("ms_tls_change.jpa", PARTICLE_MS_TLS_CHANGE);
	gpResourceManager->load("ms_tls_dead.jpa", PARTICLE_MS_TLS_DEAD);
	gpResourceManager->load("ms_teppanfire_j.jpa", PARTICLE_MS_TEPPANFIRE_J);
	gpResourceManager->load("ms_enm_wallhit.jpa", PARTICLE_MS_ENM_WALLHIT);
	gpResourceManager->load("ms_enm_wallhit_o.jpa", PARTICLE_MS_ENM_WALLHIT_O);
	gpResourceManager->load("ms_enm_disap_a.jpa", PARTICLE_MS_ENM_DISAP_A);
	gpResourceManager->load("ms_enm_disap_a_w.jpa", PARTICLE_MS_ENM_DISAP_A_W);
	gpResourceManager->load("ms_enm_disap_b.jpa", PARTICLE_MS_ENM_DISAP_B);
	gpResourceManager->load("ms_enm_wathit.jpa", PARTICLE_MS_ENM_WATHIT);
	gpResourceManager->load("ms_ex_cube_disa.jpa", PARTICLE_MS_EX_CUBE_DISA);
	gpResourceManager->load("ms_poi_kizetsu.jpa", PARTICLE_MS_POI_KIZETSU);
	gpResourceManager->load("ms_chu_ase.jpa", PARTICLE_MS_CHU_ASE);
	gpResourceManager->load("ms_moe_fire_a.jpa", PARTICLE_MS_MOE_FIRE_A);
	gpResourceManager->load("ms_moe_fire_b.jpa", PARTICLE_MS_MOE_FIRE_B);
	gpResourceManager->load("ms_moe_fire_d.jpa", PARTICLE_MS_MOE_FIRE_D);
	gpResourceManager->load("ms_popo_shuwa_a.jpa", PARTICLE_MS_POPO_SHUWA_A);
	gpResourceManager->load("ms_popo_shuwa_b.jpa", PARTICLE_MS_POPO_SHUWA_B);
	gpResourceManager->load("ms_packn_hd_rock.jpa", PARTICLE_MS_PACKN_HD_ROCK);
	gpResourceManager->load("ms_packn_hd_smoke.jpa",
	                        PARTICLE_MS_PACKN_HD_SMOKE);
	gpResourceManager->load("ms_geso_kiseki.jpa", PARTICLE_MS_GESO_KISEKI);
	gpResourceManager->load("ms_npc_kokuen.jpa", PARTICLE_MS_NPC_KOKUEN);
	gpResourceManager->load("ms_npc_hamon_a.jpa", PARTICLE_MS_NPC_HAMON_A);
	gpResourceManager->load("ms_npc_hamon_b.jpa", PARTICLE_MS_NPC_HAMON_B);
	gpResourceManager->load("ms_mnt_wash.jpa", PARTICLE_MS_MNT_WASH);
	gpResourceManager->load("ms_mare_wash.jpa", PARTICLE_MS_MARE_WASH);
	gpResourceManager->load("ms_kil_smoke.jpa", PARTICLE_MS_KIL_SMOKE);
	gpResourceManager->load("ms_pkh_doro.jpa", PARTICLE_MS_PKH_DORO);
	gpResourceManager->load("ms_pkh_wash.jpa", PARTICLE_MS_PKH_WASH);
	gpResourceManager->load("ms_puku_pichi.jpa", PARTICLE_MS_PUKU_PICHI);
	gpResourceManager->load("ms_puku_awa.jpa", PARTICLE_MS_PUKU_AWA);
	gpResourceManager->load("ms_petbtl_smoke.jpa", PARTICLE_MS_PETBTL_SMOKE);
	gpResourceManager->load("ms_dnk_biri.jpa", PARTICLE_MS_DNK_BIRI);
	gpResourceManager->load("ms_dnk_spark_l.jpa", PARTICLE_MS_DNK_SPARK_L);
	gpResourceManager->load("ms_dnk_spark_r.jpa", PARTICLE_MS_DNK_SPARK_R);
	gpResourceManager->load("ms_dnk_shibire_a.jpa", PARTICLE_MS_DNK_SHIBIRE_A);
	gpResourceManager->load("ms_dnk_hibana.jpa", PARTICLE_MS_DNK_HIBANA);
	gpResourceManager->load("ms_bomb_limit.jpa", PARTICLE_MS_BOMB_LIMIT);
	gpResourceManager->load("ms_amn_biri.jpa", PARTICLE_MS_AMN_BIRI);
	gpResourceManager->load("ms_amn_spark_l.jpa", PARTICLE_MS_AMN_SPARK_L);
	gpResourceManager->load("ms_amn_spark_r.jpa", PARTICLE_MS_AMN_SPARK_R);
	gpResourceManager->load("ms_amn_spark_m.jpa", PARTICLE_MS_AMN_SPARK_M);
	gpResourceManager->load("ms_tama_hit.jpa", PARTICLE_MS_TAMA_HIT);
	gpResourceManager->load("ms_tama_blur.jpa", PARTICLE_MS_TAMA_BLUR);
	gpResourceManager->load("ms_tls_yodare_l.jpa", PARTICLE_MS_TLS_YODARE_L);
	gpResourceManager->load("ms_tls_yodare_s.jpa", PARTICLE_MS_TLS_YODARE_S);
	gpResourceManager->load("ms_ynb_onpu.jpa", PARTICLE_MS_YNB_ONPU);
	gpResourceManager->load("ms_teppanfire_a.jpa", PARTICLE_MS_TEPPANFIRE_A);
	gpResourceManager->load("ms_map_fire_a.jpa", PARTICLE_MS_MAP_FIRE_A);
	gpResourceManager->load("ms_map_fire_b.jpa", PARTICLE_MS_MAP_FIRE_B);
	gpResourceManager->load("ms_mpk_fire_a.jpa", PARTICLE_MS_MPK_FIRE_A);
	gpResourceManager->load("ms_mpk_fire_b.jpa", PARTICLE_MS_MPK_FIRE_B);
	gpResourceManager->load("ms_mari_rakuball.jpa", PARTICLE_MS_MARI_RAKUBALL);
	gpResourceManager->load("ms_mari_rakuhamon.jpa",
	                        PARTICLE_MS_MARI_RAKUHAMON);
	gpResourceManager->load("ms_raku_indawa.jpa", PARTICLE_MS_RAKU_INDAWA);
	gpResourceManager->load("ms_raku_kie.jpa", PARTICLE_MS_RAKU_KIE);
	gpResourceManager->load("ms_teppanfire_b.jpa", PARTICLE_MS_TEPPANFIRE_B);
	gpResourceManager->load("ms_name_indirect.jpa", PARTICLE_MS_NAME_INDIRECT);
	gpResourceManager->load("ms_moe_fire_c.jpa", PARTICLE_MS_MOE_FIRE_C);
	gpResourceManager->load("ms_map_fire_c.jpa", PARTICLE_MS_MAP_FIRE_C);
	SMS_LoadParticle("ms_sl_or_melt1.jpa", PARTICLE_MS_SL_OR_MELT1);
	SMS_LoadParticle("ms_sl_or_melt2.jpa", PARTICLE_MS_SL_OR_MELT2);
	SMS_LoadParticle("ms_sl_or_damage.jpa", PARTICLE_MS_SL_OR_DAMAGE);
	SMS_LoadParticle("ms_gene_dead.jpa", PARTICLE_MS_GENE_DEAD);
	SMS_LoadParticle("ms_gene_hit.jpa", PARTICLE_MS_GENE_HIT);
	gpResourceManager->load("ms_2d_pause_smo.jpa", PARTICLE_MS_2D_PAUSE_SMO);
	gpResourceManager->load("ms_2d_pause_sel.jpa", PARTICLE_MS_2D_PAUSE_SEL);
	gpResourceManager->load("ms_2d_icon_kira1.jpa", PARTICLE_MS_2D_ICON_KIRA1);
	gpResourceManager->load("ms_2d_icon_kira2.jpa", PARTICLE_MS_2D_ICON_KIRA2);
	gpResourceManager->load("ms_2d_go.jpa", PARTICLE_MS_2D_GO);
	gpResourceManager->load("ms_2d_get_a.jpa", PARTICLE_MS_2D_GET_A);
	gpResourceManager->load("ms_2d_get_b.jpa", PARTICLE_MS_2D_GET_B);
	gpResourceManager->load("ms_2d_elecflash.jpa", PARTICLE_MS_2D_ELECFLASH);

	gpEmitterManager4D2->mResourceManagers[0] = gpResourceManager;
	this_00->unmountFixed();

	if (mStage == 4 && mScenario == 2) {
		SMSLoadArchive("/data/bosshanachanJpa.arc", pvVar1, 0x200000, nullptr);
		this_00->mountFixed(pvVar1, MBF_0);
		this_00->becomeCurrent("/");
		TBossHanachan::staticLoadParticle();
		this_00->unmountFixed();
	}
	JKRHeap::getCurrentHeap()->freeTail();
}

void TMarDirector::loadParticleMario()
{
	SMS_LoadParticle("ms_m_rocket_a.jpa", PARTICLE_MS_M_ROCKET_A);
	SMS_LoadParticle("ms_m_rocket_b.jpa", PARTICLE_MS_M_ROCKET_B);
	SMS_LoadParticle("ms_m_rocket_b2.jpa", PARTICLE_MS_M_ROCKET_B2);
	SMS_LoadParticle("ms_m_rocket_c.jpa", PARTICLE_MS_M_ROCKET_C);
	SMS_LoadParticle("ms_m_rocket_d.jpa", PARTICLE_MS_M_ROCKET_D);
	SMS_LoadParticle("ms_firedmg_a.jpa", PARTICLE_MS_FIREDMG_A);
	SMS_LoadParticle("ms_fumi_a.jpa", PARTICLE_MS_FUMI_A);
	SMS_LoadParticle("ms_fumi_b.jpa", PARTICLE_MS_FUMI_B);
	SMS_LoadParticle("ms_fumi_c.jpa", PARTICLE_MS_FUMI_C);
	SMS_LoadParticle("ms_dmg_a.jpa", PARTICLE_MS_DMG_A);
	SMS_LoadParticle("ms_dmg_b.jpa", PARTICLE_MS_DMG_B);
	SMS_LoadParticle("ms_dmg_c.jpa", PARTICLE_MS_DMG_C);
	SMS_LoadParticle("ms_mariwalk1_a.jpa", PARTICLE_MS_MARIWALK1_A);
	SMS_LoadParticle("ms_mariwalk1_b.jpa", PARTICLE_MS_MARIWALK1_B);
	SMS_LoadParticle("ms_mariwalk1_c.jpa", PARTICLE_MS_MARIWALK1_C);
	SMS_LoadParticle("ms_ase.jpa", PARTICLE_MS_ASE);
	SMS_LoadParticle("ms_itemget1_a.jpa", PARTICLE_MS_ITEMGET1_A);
	SMS_LoadParticle("ms_itemget1_b.jpa", PARTICLE_MS_ITEMGET1_B);
	SMS_LoadParticle("ms_itemget1_a.jpa", PARTICLE_MS_ITEMGET1_A);
	SMS_LoadParticle("ms_itemget1_b.jpa", PARTICLE_MS_ITEMGET1_B);
	SMS_LoadParticle("ms_jump_ed_a.jpa", PARTICLE_MS_JUMP_ED_A);
	SMS_LoadParticle("ms_jump_ed_b.jpa", PARTICLE_MS_JUMP_ED_B);
	SMS_LoadParticle("ms_hipdrop_a.jpa", PARTICLE_MS_HIPDROP_A);
	SMS_LoadParticle("ms_hipdrop_b.jpa", PARTICLE_MS_HIPDROP_B);
	SMS_LoadParticle("ms_hipdrop_c.jpa", PARTICLE_MS_HIPDROP_C);
	SMS_LoadParticle("ms_wallkick_a.jpa", PARTICLE_MS_WALLKICK_A);
	SMS_LoadParticle("ms_wallkick_b.jpa", PARTICLE_MS_WALLKICK_B);
	SMS_LoadParticle("ms_marioap_body.jpa", PARTICLE_MS_MARIOAP_BODY);
	SMS_LoadParticle("ms_marioap_head.jpa", PARTICLE_MS_MARIOAP_HEAD);
	SMS_LoadParticle("ms_marioap_cap.jpa", PARTICLE_MS_MARIOAP_CAP);
	SMS_LoadParticle("ms_marioap_rhand.jpa", PARTICLE_MS_MARIOAP_RHAND);
	SMS_LoadParticle("ms_marioap_lhand.jpa", PARTICLE_MS_MARIOAP_LHAND);
	SMS_LoadParticle("ms_marioap_rleg.jpa", PARTICLE_MS_MARIOAP_RLEG);
	SMS_LoadParticle("ms_marioap_rfoot.jpa", PARTICLE_MS_MARIOAP_RFOOT);
	SMS_LoadParticle("ms_marioap_lleg.jpa", PARTICLE_MS_MARIOAP_LLEG);
	SMS_LoadParticle("ms_marioap_lfoot.jpa", PARTICLE_MS_MARIOAP_LFOOT);
	SMS_LoadParticle("ms_marioap_watgun.jpa", PARTICLE_MS_MARIOAP_WATGUN);
	SMS_LoadParticle("ms_watboost_on.jpa", PARTICLE_MS_WATBOOST_ON);
	SMS_LoadParticle("ms_m_tobikomi_a.jpa", PARTICLE_MS_M_TOBIKOMI_A);
	SMS_LoadParticle("ms_m_tobikomi_b.jpa", PARTICLE_MS_M_TOBIKOMI_B);
	SMS_LoadParticle("ms_m_tobikomi_s_a.jpa", PARTICLE_MS_M_TOBIKOMI_S_A);
	SMS_LoadParticle("ms_m_tobikomi_s_b.jpa", PARTICLE_MS_M_TOBIKOMI_S_B);
	SMS_LoadParticle("ms_m_awahamon.jpa", PARTICLE_MS_M_AWAHAMON);
	SMS_LoadParticle("ms_m_watrun_a.jpa", PARTICLE_MS_M_WATRUN_A);
	SMS_LoadParticle("ms_m_watrun_b.jpa", PARTICLE_MS_M_WATRUN_B);
	SMS_LoadParticle("ms_m_watrun_c.jpa", PARTICLE_MS_M_WATRUN_C);
	SMS_LoadParticle("ms_coinget_a.jpa", PARTICLE_MS_COINGET_A);
	SMS_LoadParticle("ms_coinget_b.jpa", PARTICLE_MS_COINGET_B);
	SMS_LoadParticle("ms_m_amiattack.jpa", PARTICLE_MS_M_AMIATTACK);
	SMS_LoadParticle("ms_m_walksand_a.jpa", PARTICLE_MS_M_WALKSAND_A);
	SMS_LoadParticle("ms_m_walksand_b.jpa", PARTICLE_MS_M_WALKSAND_B);
	SMS_LoadParticle("ms_yos_nomu_a.jpa", PARTICLE_MS_YOS_NOMU_A);
	SMS_LoadParticle("ms_yos_nomu_b.jpa", PARTICLE_MS_YOS_NOMU_B);
	SMS_LoadParticle("ms_yos_warp.jpa", PARTICLE_MS_YOS_WARP);
	SMS_LoadParticle("ms_m_gout_gate.jpa", PARTICLE_MS_M_GOUT_GATE);
	SMS_LoadParticle("ms_m_gout_dokan.jpa", PARTICLE_MS_M_GOUT_DOKAN);
	SMS_LoadParticle("ms_m_walkcloud.jpa", PARTICLE_MS_M_WALKCLOUD);
	SMS_LoadParticle("ms_m_sphipd_hit_a.jpa", PARTICLE_MS_M_SPHIPD_HIT_A);
	SMS_LoadParticle("ms_m_sphipd_hit_b.jpa", PARTICLE_MS_M_SPHIPD_HIT_B);
	SMS_LoadParticle("ms_m_sphipd_hit_c.jpa", PARTICLE_MS_M_SPHIPD_HIT_C);
	SMS_LoadParticle("ms_m_sphipd_hit_d.jpa", PARTICLE_MS_M_SPHIPD_HIT_D);
	SMS_LoadParticle("ms_redcoinget_1.jpa", PARTICLE_MS_REDCOINGET_1);
	SMS_LoadParticle("ms_redcoinget_2.jpa", PARTICLE_MS_REDCOINGET_2);
	SMS_LoadParticle("ms_redcoinget_3.jpa", PARTICLE_MS_REDCOINGET_3);
	SMS_LoadParticle("ms_redcoinget_4.jpa", PARTICLE_MS_REDCOINGET_4);
	SMS_LoadParticle("ms_redcoinget_5.jpa", PARTICLE_MS_REDCOINGET_5);
	SMS_LoadParticle("ms_redcoinget_6.jpa", PARTICLE_MS_REDCOINGET_6);
	SMS_LoadParticle("ms_redcoinget_7.jpa", PARTICLE_MS_REDCOINGET_7);
	SMS_LoadParticle("ms_redcoinget_8.jpa", PARTICLE_MS_REDCOINGET_8);
	SMS_LoadParticle("ms_watboost_a.jpa", PARTICLE_MS_WATBOOST_A);
	SMS_LoadParticle("ms_watboost_b.jpa", PARTICLE_MS_WATBOOST_B);
	SMS_LoadParticle("ms_hikage1_a.jpa", PARTICLE_MS_HIKAGE1_A);
	SMS_LoadParticle("ms_hikage1_b.jpa", PARTICLE_MS_HIKAGE1_B);
	SMS_LoadParticle("ms_mariwallsl1.jpa", PARTICLE_MS_MARIWALLSL1);
	SMS_LoadParticle("ms_m_slipsmoke.jpa", PARTICLE_MS_M_SLIPSMOKE);
	SMS_LoadParticle("ms_m_hamon_a.jpa", PARTICLE_MS_M_HAMON_A);
	SMS_LoadParticle("ms_m_hamon_c.jpa", PARTICLE_MS_M_HAMON_C);
	SMS_LoadParticle("ms_m_hamon_d.jpa", PARTICLE_MS_M_HAMON_D);
	SMS_LoadParticle("ms_m_blur3.jpa", PARTICLE_MS_M_BLUR3);
	SMS_LoadParticle("ms_m_blur2.jpa", PARTICLE_MS_M_BLUR2);
	SMS_LoadParticle("ms_m_blur2sp.jpa", PARTICLE_MS_M_BLUR2SP);
	SMS_LoadParticle("ms_m_awa.jpa", PARTICLE_MS_M_AWA);
	SMS_LoadParticle("ms_nozzlesmoke.jpa", PARTICLE_MS_NOZZLESMOKE);
	SMS_LoadParticle("ms_m_blur1.jpa", PARTICLE_MS_M_BLUR1);
	SMS_LoadParticle("ms_m_slidesand_a.jpa", PARTICLE_MS_M_SLIDESAND_A);
	SMS_LoadParticle("ms_m_slidesand_b.jpa", PARTICLE_MS_M_SLIDESAND_B);
	SMS_LoadParticle("ms_m_awa_s.jpa", PARTICLE_MS_M_AWA_S);
	SMS_LoadParticle("ms_m_watslide_b.jpa", PARTICLE_MS_M_WATSLIDE_B);
	SMS_LoadParticle("ms_m_watslide_c.jpa", PARTICLE_MS_M_WATSLIDE_C);
	SMS_LoadParticle("ms_m_spinshot_a.jpa", PARTICLE_MS_M_SPINSHOT_A);
	SMS_LoadParticle("ms_m_spinshot_b.jpa", PARTICLE_MS_M_SPINSHOT_B);
	SMS_LoadParticle("ms_m_biri_a.jpa", PARTICLE_MS_M_BIRI_A);
	SMS_LoadParticle("ms_m_biri_b.jpa", PARTICLE_MS_M_BIRI_B);
	SMS_LoadParticle("ms_m_biri_c.jpa", PARTICLE_MS_M_BIRI_C);
	SMS_LoadParticle("ms_yos_ase.jpa", PARTICLE_MS_YOS_ASE);
	SMS_LoadParticle("ms_gesosurf_b.jpa", PARTICLE_MS_GESOSURF_B);
	SMS_LoadParticle("ms_gesosurf_c.jpa", PARTICLE_MS_GESOSURF_C);
	SMS_LoadParticle("ms_gesosurf_d.jpa", PARTICLE_MS_GESOSURF_D);
	SMS_LoadParticle("ms_poi_zzz.jpa", PARTICLE_MS_POI_ZZZ);
	SMS_LoadParticle("ms_m_mzbhamon_a.jpa", PARTICLE_MS_M_MZBHAMON_A);
	SMS_LoadParticle("ms_m_mzbhamon_c.jpa", PARTICLE_MS_M_MZBHAMON_C);
	SMS_LoadParticle("ms_m_sphipd_a.jpa", PARTICLE_MS_M_SPHIPD_A);
	SMS_LoadParticle("ms_m_sphipd_b.jpa", PARTICLE_MS_M_SPHIPD_B);
	SMS_LoadParticle("ms_m_sphipd_c.jpa", PARTICLE_MS_M_SPHIPD_C);
	SMS_LoadParticle("ms_m_sphipd_d.jpa", PARTICLE_MS_M_SPHIPD_D);
	SMS_LoadParticle("ms_m_seasmoke.jpa", PARTICLE_MS_M_SEASMOKE);
	SMS_LoadParticle("ms_toro_wind.jpa", PARTICLE_MS_TORO_WIND);
	SMS_LoadParticle("ms_toro_hibana.jpa", PARTICLE_MS_TORO_HIBANA);
	SMS_LoadParticle("ms_m_tobikomi_c.jpa", PARTICLE_MS_M_TOBIKOMI_C);
	SMS_LoadParticle("ms_m_tobikomi_s_c.jpa", PARTICLE_MS_M_TOBIKOMI_S_C);
	SMS_LoadParticle("ms_gatein.jpa", PARTICLE_MS_GATEIN);
	SMS_LoadParticle("ms_m_hamon_b.jpa", PARTICLE_MS_M_HAMON_B);
	SMS_LoadParticle("ms_gesosurf_a.jpa", PARTICLE_MS_GESOSURF_A);
	SMS_LoadParticle("ms_m_mzbhamon_b.jpa", PARTICLE_MS_M_MZBHAMON_B);
	SMS_LoadParticle("ms_m_watslide_a.jpa", PARTICLE_MS_M_WATSLIDE_A);
	SMS_LoadParticle("ms_mpk_fire_c.jpa", PARTICLE_MS_MPK_FIRE_C);
}

int TMarDirector::thpInit()
{
	if (mStage == 1) {
		THPPlayerInit(0);
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
		const char* path = "/data/ex128x144_q0.thp";
		if (VIGetTvFormat() == VI_PAL) {
			char palPath[] = "/data/ex128x144_q0_pal.thp";
			if (DVDConvertPathToEntrynum(palPath) != -1)
				path = palPath;
		}
		if (!THPPlayerOpen(path, FALSE))
			return 1;
#else
		if (!THPPlayerOpen("/data/ex128x144_q0.thp", FALSE))
			return 1;
#endif
		u32 sz = THPPlayerCalcNeedMemory();
		THPPlayerSetBuffer(new (0x20) u8[sz]);
		if (!THPPlayerPrepare(0, 1, 0))
			return 1;
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
		s32 start = OSGetTick();
		while (true) {
			if (0.5f <= (f32)(s32)(OSGetTick() - start) / (f32)OS_TIMER_CLOCK)
				break;
			OSYieldThread();
		}
#endif
	}

	return 0;
}
