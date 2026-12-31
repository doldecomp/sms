#include <System/SelectDir.hpp>

#include <dolphin/os.h>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JKernel/JKRMemArchive.hpp>
#include <JSystem/JDrama/JDRDStageGroup.hpp>
#include <JSystem/JDrama/JDRDStage.hpp>
#include <JSystem/JDrama/JDRCamera.hpp>
#include <JSystem/JDrama/JDREfbCtrl.hpp>
#include <JSystem/JDrama/JDRScreen.hpp>
#include <JSystem/JDrama/JDRViewObjPtrList.hpp>
#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>
#include <GC2D/ScrnFader.hpp>
#include <GC2D/SelectMenu.hpp>
#include <GC2D/SelectShine2.hpp>
#include <MSound/MSound.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <System/Application.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <System/FlagManager.hpp>
#include <System/MarioGamePad.hpp>
#include <System/Resolution.hpp>
#include <version.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

extern OSThread gSetupThread;
extern u8* gpSetupThreadStack;

TSelectDir::TSelectDir()
    : unk20(0)
    , unk24(0)
    , unk28(0)
    , unk2C(0)
    , unk30(0)
    , unk34(0)
    , unk38(false)
    , unk3C(0)
    , unk40(0)
    , unk44(0)
    , unk48(0)
    , unk4C(false)
{
}

TSelectDir::~TSelectDir()
{
	JKRMemArchive* arc = (JKRMemArchive*)JKRFileLoader::getVolume("select");
	if (arc)
		arc->unmountFixed();

	unk18->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
}

void TSelectDir::setup(JDrama::TDisplay* display, TMarioGamePad* gamePad,
                       unsigned char stage)
{
	unk1C = display;
	unk18 = gamePad;
	SMSRumbleMgr->reset();
	unk40 = stage;

	OSCreateThread(&gSetupThread, &setupThreadFunc, this,
	               gpSetupThreadStack + 0x10000, 0x10000, 0x11, 0);
	OSResumeThread(&gSetupThread);
}

void* TSelectDir::setupThreadFunc(void* param_1)
{
	((TSelectDir*)param_1)->rsetup();
}

int TSelectDir::rsetup()
{
#ifdef VERSION_GMSP01
	static const char* selectNames[] = {
		"/data/select_en.arc", "/data/select_ge.arc", "/data/select_fr.arc",
		"/data/select_sp.arc", "/data/select_it.arc",
	};
#elif defined(VERSION_GMSP01_NX)
	static const char* selectNames[] = {
		nullptr,
		nullptr,
		nullptr,
		nullptr,
		nullptr,
		"/data/select_jp.arc",
		"/data/select_us.arc",
		"/data/select_en.arc",
		"/data/select_ge.arc",
		"/data/select_fr.arc",
		"/data/select_sp.arc",
		"/data/select_it.arc",
	};
#endif
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
	void* arcData = SMSLoadArchive(
	    selectNames[TFlagManager::getInstance()->getFlag(MSF_LANGUAGE)], 0, 0,
	    0);
#else
	void* arcData = SMSLoadArchive("/data/select.arc", 0, 0, 0);
#endif

	JKRMemArchive* archive = new JKRMemArchive;
	if (!archive->mountFixed(arcData, MBF_0))
		return 1;

	unk2C = archive;

	JDrama::TViewObjPtrListT<JDrama::TViewObj>* root
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("root View Objs");
	unk10 = root;

	unk14 = new JDrama::TDStageGroup(unk1C);
	unk20 = new TSelectMenu("<TSelectMenu>");
	unk28 = new TSelectShineManager("<SelectShineManger>");
	unk24 = new TSelectGrad("<TSelectGrad>");
	unk24->setStageColor(unk40);

	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group3D
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("Group 3D");
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group2D
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("Group 2D");
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* groupGrad
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("Group Grad");
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group2DParticle
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("Group 2D Particle");

	root->getChildren().push_back(group2D);
	root->getChildren().push_back(group3D);
	root->getChildren().push_back(groupGrad);
	root->getChildren().push_back(group2DParticle);

	group2D->getChildren().push_back(unk20);
	group3D->getChildren().push_back(unk28);
	groupGrad->getChildren().push_back(unk24);

	unk18->getFlags() = TMarioGamePad::PAD_FLAG_MENU_INPUT;
	unk20->mGamePad   = unk18;

	JPAResourceManager* resourceManager2D = new JPAResourceManager(9, 0x200, 0);
	JPAResourceManager* resourceManager3D = new JPAResourceManager(9, 0x200, 0);

	resourceManager2D->load("/select/particle/ms_2d_shine_promi.jpa",
	                        SELECT_PARTICLE_MS_2D_SHINE_PROMI);
	resourceManager2D->load("/select/particle/ms_2d_shine_senko.jpa",
	                        SELECT_PARTICLE_MS_2D_SHINE_SENKO);
	resourceManager2D->load("/select/particle/ms_2d_shine_kira.jpa",
	                        SELECT_PARTICLE_MS_2D_SHINE_KIRA);
	resourceManager2D->load("/select/particle/ms_2d_shine_kira_em.jpa",
	                        SELECT_PARTICLE_MS_2D_SHINE_KIRA_EM);
	resourceManager3D->load("/select/particle/ms_2d_scsel_on_a.jpa",
	                        SELECT_PARTICLE_MS_2D_SCSEL_ON_A);
	resourceManager3D->load("/select/particle/ms_2d_scsel_on_a2.jpa",
	                        SELECT_PARTICLE_MS_2D_SCSEL_ON_A2);
	resourceManager3D->load("/select/particle/ms_2d_scsel_on_b.jpa",
	                        SELECT_PARTICLE_MS_2D_SCSEL_ON_B);
	resourceManager3D->load("/select/particle/ms_2d_scsel_on_c.jpa",
	                        SELECT_PARTICLE_MS_2D_SCSEL_ON_C);
	resourceManager3D->load("/select/particle/ms_2d_scsel_on_d.jpa",
	                        SELECT_PARTICLE_MS_2D_SCSEL_ON_D);

	unk30 = new JPAEmitterManager(resourceManager2D, 0x400, 0x80, 0x100, 0);
	unk34 = new JPAEmitterManager(resourceManager3D, 0x400, 0x80, 0x100, 0);

	TEmitterViewObj* emitterView2D = new TEmitterViewObj(unk30);
	group3D->getChildren().push_back(emitterView2D);

	TEmitterViewObj* emitterView3D = new TEmitterViewObj(unk34);
	group2DParticle->getChildren().push_back(emitterView3D);

	JDrama::TDStageDisp* stageDisp = new JDrama::TDStageDisp("<DStageDisp>");
	unk14->getChildren().push_back(stageDisp);

	JDrama::TRect rect(0, 0, SMSGetTitleRenderWidth(),
	                   SMSGetTitleRenderHeight());
	stageDisp->getEfbCtrlDisp()->TEfbCtrl::setSrcRect(rect);

	JDrama::TOrthoProj* gradCamera
	    = new JDrama::TOrthoProj(-100.0f, 100.0f, 16.0f, 464.0f, 0.0f, 600.0f);
	groupGrad->getChildren().push_back(gradCamera);

	JDrama::TScreen* gradScreen = new JDrama::TScreen(rect, "Screen Grad");
	stageDisp->getChildren().push_back(gradScreen);
	gradScreen->assignCamera(gradCamera);
	gradScreen->assignViewObj(groupGrad);

	JDrama::TOrthoProj* screen2DCamera
	    = new JDrama::TOrthoProj(-100.0f, 100.0f, 16.0f, 464.0f, 0.0f, 600.0f);
	group2D->getChildren().push_back(screen2DCamera);

	JDrama::TScreen* screen2D = new JDrama::TScreen(rect, "Screen 2D");
	stageDisp->getChildren().push_back(screen2D);
	screen2D->assignCamera(screen2DCamera);
	screen2D->assignViewObj(group2D);
	unk48 = screen2D;

	JDrama::TLookAtCamera* camera3D = new JDrama::TLookAtCamera(
	    JGeometry::TVec3<f32>(300.0f, 240.0f, 1300.0f),
	    JGeometry::TVec3<f32>(0.0f, 1.0f, 0.0f),
	    JGeometry::TVec3<f32>(300.0f, 240.0f, 0.0f), 30.0f, 1.3333334f, 50.0f,
	    10000.0f, "<TLookAtCamera>");
	group3D->getChildren().push_back(camera3D);

	JDrama::TScreen* screen3D = new JDrama::TScreen(rect, "Screen 3D");
	stageDisp->getChildren().push_back(screen3D);
	screen3D->assignCamera(camera3D);
	screen3D->assignViewObj(group3D);

	JDrama::TOrthoProj* screen2DCamera2
	    = new JDrama::TOrthoProj(-100.0f, 100.0f, 16.0f, 464.0f, 0.0f, 600.0f);
	group2D->getChildren().push_back(screen2DCamera2);

	JDrama::TScreen* screen2D2 = new JDrama::TScreen(rect, "Screen 2D");
	stageDisp->getChildren().push_back(screen2D2);
	screen2D2->assignCamera(screen2DCamera2);
	screen2D2->assignViewObj(group2D);
	unk44 = screen2D2;

	JDrama::TOrthoProj* particleCamera
	    = new JDrama::TOrthoProj(-500.0f, 500.0f, 16.0f, 464.0f, 0.0f, 600.0f);
	group2DParticle->getChildren().push_back(particleCamera);

	JDrama::TScreen* particleScreen = new JDrama::TScreen(rect, "Screen Grad");
	stageDisp->getChildren().push_back(particleScreen);
	particleScreen->assignCamera(particleCamera);
	particleScreen->assignViewObj(group2DParticle);

	unk44->getPerformFlags().off(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
	unk48->getPerformFlags().on(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);

	return 0;
}

void TSelectDir::changeOrder()
{
	unk44->getPerformFlags().on(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
	unk48->getPerformFlags().off(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
}

int TSelectDir::direct()
{
	if (!unk38) {
		if (!OSIsThreadTerminated(&gSetupThread))
			return TApplication::APP_STATE_WAIT;

		void* res;
		OSJoinThread(&gSetupThread, &res);
		if (res != 0)
			return TApplication::APP_STATE_GAMEPLAY;

		unk38 = true;
		unk20->initData(unk40, unk2C, unk28, this);
		unk20->startMove();
		unk20->startOpenWindow();

		SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_IN,
		                                           0.4f, 0.0f);
		SMSGetApplication()->getFader()->setColor(
		    unk40 == 9 ? JUtility::TColor(0xff, 0xff, 0xff, 0xff)
		               : JUtility::TColor(0, 0, 0, 0xff));
		SMSGetMSound()->initSound();
		return TApplication::APP_STATE_WAIT;
	}

	JDrama::TDirector::direct();

	switch (SMSGetApplication()->getFader()->mFadeStatus) {
	case TSMSFader::FADE_STATUS_FULLY_FADED_IN:
	case TSMSFader::FADE_STATUS_FADING_IN:
		if (unk20->unk14B)
			return TApplication::APP_STATE_DONE;

		if (unk20->mCloseMenu) {
			SMSGetApplication()->getNextArea().mScenario
			    = unk20->mSelectedShine;
			TFlagManager::getInstance()->setFlag(MSF_EPISODE,
			                                     unk20->mSelectedShine);
			SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_OUT,
			                                           1.0f, 0.0f);
			SMSGetApplication()->getFader()->setColor(
			    JUtility::TColor(0xff, 0xff, 0xff, 0xff));
			SMSGetMSound()->fadeOutAllSound(SMSGetVSyncTimesPerSec());
		}
		break;
	}

	if (unk18->isSomethingPushed() && !unk4C) {
		unk4C = true;
		SMSGetApplication()->getFader()->startWipe(
		    TSMSFader::WIPE_CORNER_CIRCLES_OUT, 1.0f, 0.0f);
		SMSGetMSound()->fadeOutAllSound(SMSGetVSyncTimesPerSec() * 0.4f);
		unk10->getPerformFlags().on(CUE_MOVE | CUE_CALC_ANIM);
	}

	if (SMSGetApplication()->getFader()->mFadeStatus
	    == TSMSFader::FADE_STATUS_FULLY_FADED_OUT) {
		SMSGetMSound()->stopAllSound();
		if (unk18->isSomethingPushed())
			return TApplication::APP_STATE_DONE;
		else
			return TApplication::APP_STATE_GAMEPLAY;
	}

	return TApplication::APP_STATE_DEFAULT;
}
