#include "JSystem/JUtility/JUTRect.hpp"
#include <System/GCLogoDir.hpp>
#include <dolphin/vi.h>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JDrama/JDRDStageGroup.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <JSystem/JDrama/JDRDStage.hpp>
#include <JSystem/JDrama/JDREfbCtrl.hpp>
#include <JSystem/JDrama/JDRCamera.hpp>
#include <JSystem/JDrama/JDRScreen.hpp>
#include <System/Application.hpp>
#include <System/MarioGamePad.hpp>
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
#include <System/CardManager.hpp>
#include <System/FlagManager.hpp>
#endif
#include <System/Resolution.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <GC2D/ScrnFader.hpp>
#include <GC2D/ProgSelect.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

void TNintendo2D::perform(u32 cue, JDrama::TGraphics*)
{
	if (cue & CUE_DRAW) {
		GXSetCullMode(GX_CULL_BACK);
		Mtx afStack_3c;
		MTXTrans(afStack_3c, 0.0, 0.0, 0.0);
		GXLoadPosMtxImm(afStack_3c, GX_PNMTX0);
		GXSetCurrentMtx(GX_PNMTX0);
		GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
		GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
		GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S8, 0);
		GXClearVtxDesc();
		GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
		GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
		GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
		GXSetNumChans(1);
		GXSetNumTexGens(1);
		GXSetNumTevStages(1);
		mLogoTex->load(GX_TEXMAP0);
		GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c,
		                  GX_FALSE, 0x7d);
		GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
		GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

		GXBegin(GX_QUADS, GX_VTXFMT0, 4);
		GXPosition3s16(mRect.x1, mRect.y1, 0);
		GXColor1u32(mColor);
		GXTexCoord2s8(0, 0);
		GXPosition3s16(mRect.x2, mRect.y1, 0);
		GXColor1u32(mColor);
		GXTexCoord2s8(1, 0);
		GXPosition3s16(mRect.x2, mRect.y2, 0);
		GXColor1u32(mColor);
		GXTexCoord2s8(1, 1);
		GXPosition3s16(mRect.x1, mRect.y2, 0);
		GXColor1u32(mColor);
		GXTexCoord2s8(0, 1);
		GXEnd();
	}
}

TGCLogoDir::TGCLogoDir()
    : JDrama::TDirector()
    , mOverallState(OVERALL_STATE_NLOGO)
    , mState(STATE_WAIT_FADE_IN)
{
	f32 sync       = SMSGetVSyncTimesPerSec();
	mLogoShowTimer = 0;
	mRefreshRate   = sync;
	unk3C          = 0;
	mBHoldTimer    = 0;
}

#ifdef VERSION_GMSP01_NX
inline JUTRect toWideScreen(s32 in_x1, s32 in_y1, s32 in_x2, s32 in_y2)
{
	f32 x1 = in_x1;
	f32 y1 = in_y1;
	f32 x2 = in_x2;
	f32 y2 = in_y2;

	f32 centerX = (x1 + x2) * 0.5f;
	f32 centerY = (y1 + y2) * 0.5f;

	f32 posX1 = 0.8035714f * ((x1 - centerX) / 1.13f);
	f32 posY1 = 0.8035714f * (y1 - centerY);
	f32 posX2 = 0.8035714f * ((x2 - centerX) / 1.13f);
	f32 posY2 = 0.8035714f * (y2 - centerY);

	return JUTRect(0.5f + posX1 + centerX, 0.5f + posY1 + centerY,
	               0.5f + posX2 + centerX, 0.5f + posY2 + centerY);
}
#endif

void TGCLogoDir::setup(JDrama::TDisplay* param_1, TMarioGamePad* param_2)
{
	unk14                = new JDrama::TDStageGroup(param_1);
	mGamePad             = param_2;
	mGamePad->getFlags() = TMarioGamePad::PAD_FLAG_MENU_INPUT;

	JDrama::TViewObjPtrListT<JDrama::TViewObj>* rootViewObjs
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("root View Objs");
	unk10 = rootViewObjs;

	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group2d
	    = new JDrama::TViewObjPtrListT<JDrama::TViewObj>("Group 2D");
	rootViewObjs->getChildren().push_back(group2d);

	mNintendoTexture = new JUTTexture(
	    (const ResTIMG*)JKRGetResource("/nintendo/timg/nintendo_376x104.bti"));
	mDolbyTexture = new JUTTexture(
	    (const ResTIMG*)JKRGetResource("/nintendo/timg/title_dolby_mark.bti"));
	mLogoView = new TNintendo2D(mNintendoTexture);

	group2d->getChildren().push_back(mLogoView);

	mProgSelect = new TProgSelect(0);
	mProgSelect->setGamePad(mGamePad);
	mProgSelect->getPerformFlags().on(0xffff);
	group2d->getChildren().push_back(mProgSelect);

	JDrama::TDStageDisp* stageDisp = new JDrama::TDStageDisp("<DStageDisp>");
	unk14->getChildren().push_back(stageDisp);
	JDrama::TRect logoRendArea(0, 0, SMSGetGCLogoRenderWidth(),
	                           SMSGetGCLogoRenderHeight());
	stageDisp->getEfbCtrlDisp()->TEfbCtrl::setSrcRect(logoRendArea);

	f32 h     = logoRendArea.getHeight() * 1.09375f;
	f32 fVar3 = (640 - logoRendArea.getWidth()) / 2;
	f32 fVar2 = (480 - h) / 2;

	JDrama::TOrthoProj* proj = new JDrama::TOrthoProj(
	    -1.0f, 1.0f, fVar2, fVar2 + h, fVar3, fVar3 + logoRendArea.getWidth());
	group2d->getChildren().push_back(proj);

	JDrama::TScreen* screen = new JDrama::TScreen(logoRendArea, "Screen 2D");
	stageDisp->getChildren().push_back(screen);
	screen->assignCamera(proj);
	screen->assignViewObj(group2d);

	SMSGetApplication()->getFader()->setColor(JUtility::TColor(0, 0, 0, 0));
	SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_IN, 0.4f,
	                                           0.0f);
}

TGCLogoDir::~TGCLogoDir()
{
	mGamePad->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
}

static inline bool checkProgressiveSelect(TGCLogoDir* director)
{
	bool selected = false;
	if (director->mProgSelect->getPerformFlags().check(0xffff)
	    && VIGetTvFormat() == 0 && VIGetDTVStatus() == 1) {
		if (OSGetProgressiveMode() == 1) {
			director->mProgSelect->getPerformFlags() = 0;
			selected                                 = true;
		} else if (director->mGamePad->getButton() & JUTGamePad::B) {
			director->mBHoldTimer += 1;
			if (director->mBHoldTimer / SMSGetVSyncTimesPerSec() > 1.0f) {
				director->mProgSelect->getPerformFlags() = 0;
				selected                                 = true;
			}
		} else {
			director->mBHoldTimer = 0;
		}
	}
	return selected;
}

int TGCLogoDir::direct()
{
	int desiredAppState = TApplication::APP_STATE_DEFAULT;
	JDrama::TDirector::direct();

	int nextState = mOverallState;
	switch (mOverallState) {
	case OVERALL_STATE_NLOGO:
		if (direct_nlogo()) {
#ifndef VERSION_GMSP01_NX
			if (mGamePad->isSomethingPushed()) {
				desiredAppState = TApplication::APP_STATE_DONE;
				break;
			}

			mProgSelect->getPerformFlags().on(0xffff);
			mLogoView->mLogoTex = mDolbyTexture;
			mLogoView->mRect    = JUTRect(254, 201, 404, 271);
			mLogoView->mColor   = JUtility::TColor(255, 255, 255, 255);
			SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_IN,
			                                           0.4f, 0.0f);
#endif
			nextState = OVERALL_STATE_DOLBY;
		}
		break;

	case OVERALL_STATE_DOLBY:
		if (direct_dolby())
			desiredAppState = TApplication::APP_STATE_DONE;
		break;
	}

	if (nextState != mOverallState) {
		mOverallState = nextState;
		mState        = STATE_WAIT_FADE_IN;
	}

	return desiredAppState;
}

bool TGCLogoDir::direct_nlogo()
{
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)
	bool ended    = false;
	int nextState = mState;
	switch (mState) {
	case STATE_WAIT_FADE_IN: {
		bool force60Hz = false;
		if (VIGetTvFormat() == VI_PAL) {
			if (OSGetEuRgb60Mode() == 1) {
				force60Hz = 1;
			} else {
				if (((float)mBHoldTimer / SMSGetVSyncTimesPerSec()) > 1.0f) {
					force60Hz = 1;
				} else if (mGamePad->mButton.mButton & JUTGamePad::B) {
					mBHoldTimer += 1;
				} else {
					mBHoldTimer = 0;
				}
			}
		}

		if (SMSGetApplication()->getFader()->isFullyFadedIn()) {
			nextState = force60Hz ? STATE_ASK_PROGRESSIVE : STATE_SHOW_LOGO;

			SMSGetMSound()->startSoundSystemSE(MSD_SE_MV_CHAO, 0, nullptr, 0);
			mLogoShowTimer = 0;
		}
		break;
	}

	case STATE_SHOW_LOGO: {
		bool force60Hz = false;
		if (VIGetTvFormat() == VI_PAL) {
			if (OSGetEuRgb60Mode() == 1) {
				force60Hz = 1;
			} else {
				if (mBHoldTimer / SMSGetVSyncTimesPerSec() > 1.0f) {
					force60Hz = 1;
				} else if (mGamePad->mButton.mButton & JUTGamePad::B) {
					mBHoldTimer += 1;
				} else {
					mBHoldTimer = 0;
				}
			}
		}

		if (force60Hz) {
			mLogoShowTimer = 0;
			nextState      = STATE_ASK_PROGRESSIVE;
		} else {
			mLogoShowTimer += 1;
			if (mLogoShowTimer / mRefreshRate >= 0.8f) {
				nextState = STATE_FADE_OUT;
				OSSetEuRgb60Mode(0);
			}
		}
		break;
	}

	case STATE_ASK_PROGRESSIVE:
		if (mProgSelect->mHideTextBoxes) {
			mLogoShowTimer = 0;
			nextState      = STATE_SHOW_PROG_RESULT;
		}
		break;

	case STATE_SHOW_PROG_RESULT:
		mLogoShowTimer += 1;
		if (mLogoShowTimer / mRefreshRate >= 2.0f)
			nextState = STATE_FADE_OUT;
		break;

	case STATE_FADE_OUT:
		if (!SMSGetApplication()->getFader()->isFullyFadedOut())
			ended = true;
		break;
	}

	if (mState != STATE_FADE_OUT && mGamePad->isSomethingPushed())
		nextState = STATE_FADE_OUT;

	if (nextState != mState) {
		if (mState == STATE_WAIT_FADE_IN) {
			s32 cardStatus;
			while ((cardStatus = gpCardManager->getLastStatus()) == -1) {
				OSYieldThread();
			}
			if (cardStatus == 0) {
				JSUMemoryInputStream stream;
				gpCardManager->getOptionReadStream(&stream);
				TFlagManager::getInstance()->loadOption(stream);
			}
		}

		switch (nextState) {
		case STATE_ASK_PROGRESSIVE:
			mProgSelect->setLang(
			    TFlagManager::getInstance()->getFlag(MSF_LANGUAGE));
			mProgSelect->getPerformFlags() = 0;
			break;
		case STATE_FADE_OUT:
			SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_OUT,
			                                           0.4f, 0.0f);
			break;
		}
		mState = nextState;
	}

	return ended;
#else
	bool ended    = false;
	int nextState = mState;
	switch (mState) {
	case STATE_WAIT_FADE_IN:
		if (SMSGetApplication()->getFader()->isFullyFadedIn()) {
			nextState = !mProgSelect->getPerformFlags().check(0xffff)
			                ? STATE_ASK_PROGRESSIVE
			                : STATE_SHOW_LOGO;

			SMSGetMSound()->startSoundSystemSE(MSD_SE_MV_CHAO, 0, nullptr, 0);
			mLogoShowTimer = 0;
		} else {
			checkProgressiveSelect(this);
		}
		break;

	case STATE_SHOW_LOGO:
		mLogoShowTimer += 1;
		if (mLogoShowTimer / mRefreshRate >= 0.8f) {
			nextState = STATE_FADE_OUT;
			OSSetProgressiveMode(0);
		} else {
			if (checkProgressiveSelect(this)) {
				mLogoShowTimer = 0;
				nextState      = STATE_ASK_PROGRESSIVE;
			}
		}
		break;

	case STATE_ASK_PROGRESSIVE:
		if (mProgSelect->mHideTextBoxes) {
			mLogoShowTimer = 0;
			nextState      = STATE_SHOW_PROG_RESULT;
		}
		break;

	case STATE_SHOW_PROG_RESULT:
		mLogoShowTimer += 1;
		if (mLogoShowTimer / mRefreshRate >= 2.0f)
			nextState = STATE_FADE_OUT;
		break;

	case STATE_FADE_OUT:
		if (SMSGetApplication()->getFader()->isFullyFadedOut())
			ended = true;
		break;
	}

	if (mState != STATE_FADE_OUT && mGamePad->isSomethingPushed())
		nextState = STATE_FADE_OUT;

	if (nextState != mState) {
		switch (nextState) {
		case STATE_FADE_OUT:
			SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_OUT,
			                                           0.4f, 0.0f);
			break;
		}
		mState = nextState;
	}

	return ended;
#endif
}

bool TGCLogoDir::direct_dolby()
{
	bool ended    = false;
	int nextState = mState;
	switch (mState) {
	case STATE_WAIT_FADE_IN:
		if (SMSGetApplication()->getFader()->isFullyFadedIn()) {
			mLogoShowTimer = 0;
			nextState      = STATE_SHOW_LOGO;
		}
		break;

	case STATE_SHOW_LOGO:
		mLogoShowTimer += 1;
		if (mLogoShowTimer / mRefreshRate >= 0.8f)
			nextState = STATE_FADE_OUT;
		break;

	case STATE_FADE_OUT:
		if (SMSGetApplication()->getFader()->isFullyFadedOut())
			ended = true;
		break;
	}

	if (mState != STATE_FADE_OUT && mGamePad->isSomethingPushed())
		nextState = STATE_FADE_OUT;

	if (nextState != mState) {
		switch (nextState) {
		case STATE_FADE_OUT:
			SMSGetApplication()->getFader()->startWipe(TSMSFader::WIPE_FADE_OUT,
			                                           0.4f, 0.0f);
			break;
		}
		mState = nextState;
	}

	return ended;
}
