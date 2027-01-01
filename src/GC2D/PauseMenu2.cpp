#include <GC2D/CardSave.hpp>
#include <GC2D/GCConsole2.hpp>
#include <GC2D/MessageUtil.hpp>
#include <GC2D/PauseMenu2.hpp>
#include <JSystem/J2D/J2DOrthoGraph.hpp>
#include <JSystem/J2D/J2DPicture.hpp>
#include <JSystem/J2D/J2DScreen.hpp>
#include <JSystem/J2D/J2DTextBox.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JDrama/JDRViewObj.hpp>
#include <JSystem/JGeometry/JGVec3.hpp>
#include <JSystem/JKernel/JKRArchive.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JSupport/JSUMemoryInputStream.hpp>
#include <JSystem/JUtility/JUTColor.hpp>
#include <JSystem/JUtility/JUTRect.hpp>
#include <JSystem/JUtility/JUTResFont.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <MSound/MSound.hpp>
#include <System/Application.hpp>
#include <System/Application.hpp>
#include <System/FlagManager.hpp>
#include <System/MarDirector.hpp>
#include <System/MarDirector.hpp>
#include <System/MarioGamePad.hpp>
#include <System/StageUtil.hpp>
#include <GC2D/ShineTable.hpp>
#include <System/Particles.hpp>
#include <stdio.h>
#include <version.h>

extern JPAEmitterManager* gpEmitterManager4D2;

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

TPauseMenu2::TPauseMenu2(const char* pName)
    : JDrama::TViewObj(pName)
    , mState(MENU_CLOSED)
    , mScreen(nullptr)
    , mBackground(nullptr)
    , mMenuPane(nullptr)
    , mStageName(nullptr)
    , mStagePane(nullptr)
    , mScenarioName(nullptr)
    , mSelectedItem(0)
    , mBounceAnim(0.0f)
    , mFadeAnim(0.0f)
    , mFirstItemAngle(0)
    , unkFC(6)
    , mEffectKeyFrame(3)
    , mEffectStretch(129)
    , mNumItems(3)
    , mPressedB(false)
    , mSelectionConfirmed(false)
    , mEmitter(nullptr)
    , unk114(0)
{
}

void TPauseMenu2::load(JSUMemoryInputStream& pStream)
{
	JDrama::TViewObj::load(pStream);

	JKRArchive* arch = (JKRArchive*)JKRFileLoader::getVolume("game_6");
	mScreen          = new J2DSetScreen("pause_1.blo", arch);
	mScreen->setCullBack(GX_CULL_BACK);

	if (SMSGetApplication()->getCurrArea().mStage <= 1) {
		// Hide "Exit Area" option in Delfino Plaza.
		mNumItems = 2;
	}

	mBackground = mScreen->search('mask');
#ifdef VERSION_GMSP01_NX
	J2DPane* mask  = mBackground;
	JUTRect bounds = mask->getBounds();
	mask->add(-110, 0);
	mask->resize(bounds.getWidth() + 220, bounds.getHeight());
#endif
	mMenuPane = mScreen->search('t_0');

	for (s32 i = 0; i < 5; i++) {
		mPauseLetters[i] = (J2DPicture*)mScreen->search('pa00' + i);
	}

	for (s32 i = 0; i < 3; i++) {
		mMenuItems[i] = (J2DPicture*)mScreen->search('tx_1' + i);

		if (mNumItems == 2) {
			mMenuItems[i]->add(0, 20);
		}
		mMenuItems[i]->hide();
	}

#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)                      \
    || defined(VERSION_GMSJ01_01)
	unk20 = mScreen->search('brek');
#endif

	mStageName = (J2DTextBox*)mScreen->search('map');
	mStageName->setFont(gpSystemFont);

	mScenarioName = (J2DTextBox*)mScreen->search('task');
	SMSMakeTextBuffer(mScenarioName, 0x80);
	mScenarioName->setFont(gpSystemFont);

	mStagePane = mScreen->search('brek');

	u32 shineStage = SMS_getShineStage(SMSGetMarDirector()->getCurrentStage());
	s32 flag       = TFlagManager::getInstance()->getFlag(MSF_EPISODE);

#if defined(VERSION_GMSP01) || defined(VERSION_GMSJ01_01)                      \
    || defined(VERSION_GMSP01_NX)
	void* stageBmg = JKRFileLoader::getGlbResource(VERSION_SELECT(
	    "/cmn2d/stagename.bmg", GMSJ01_01("/common/2d/stagename.bmg")));
	if (SMSGetMarDirector()->getCurrentStage() == 0x14)
		shineStage = 0;
	mStageName->setString(SMSGetMessageData(stageBmg, shineStage));
#else
	mStageName->setString(SMSGetMessageData(
	    JKRFileLoader::getGlbResource("/common/2d/stagename.bmg"), shineStage));
#endif

	if (SMSGetMarDirector()->getCurrentStage() != 0xF) {
		void* scenarioBmg = JKRFileLoader::getGlbResource(VERSION_SELECT(
		    "/common/2d/scenarioname.bmg", GMSP01("/cmn2d/scenarioname.bmg"),
		    GMSP01_NX("/cmn2d/scenarioname.bmg")));
		s16 shineID       = SMS_getShineID(shineStage, flag, false);
		const char* scenarioName;
		if (scenarioBmg == nullptr || shineID == -1 || shineStage == 0) {
			scenarioName = "";
			mStageName->add(0, 0xF);
			mMenuPane->add(0, 0x1E);
		} else {
			scenarioName
			    = SMSGetMessageData(scenarioBmg, SMS_getNormalStage(shineID));
		}
		snprintf(mScenarioName->getStringPtr(), 0x80, "%s", scenarioName);
	}
}

void TPauseMenu2::loadAfter()
{
	// "Save data"
	mCardSave
	    = static_cast<TCardSave*>(JDrama::TNameRefGen::search("データセーブ"));

	mItemColor = mMenuItems[0]->getWhite();

	for (s32 i = 0; i < mNumItems; i++) {
		mOrigItemBounds[i] = mMenuItems[i]->getBounds();
	}

	for (s32 i = 0; i < 5; i++) {
		mOrigLetterBounds[i] = mPauseLetters[i]->getBounds();
		mOrigLetterAngles[i] = mPauseLetters[i]->getRotate();
	}

	mBackgroundAlpha       = mBackground->getAlpha();
	mBackgroundFadeInSpeed = mBackgroundAlpha / 45.0f;

	mFirstItemAngle = mMenuItems[0]->getRotate();

	if (mFirstItemAngle > 180) {
		mFirstItemAngle -= 360;
	}

	mGamePad = SMSGetMarDirector()->getGamePad();
}

void TPauseMenu2::appearWindow()
{
	if (mFadeAnim <= 45.0f) {
		for (s32 i = 0; i < 5; i++) {
			// Animate each letter with a delay.
			f32 letterAnim = mFadeAnim - 5.0f * i;
			drawAppearPane(mPauseLetters[i], letterAnim, mOrigLetterBounds[i],
			               (180.0f + mOrigLetterAngles[i] - 9.0f * letterAnim));
		}

		// Fade in background.
		s32 bgrAlpha = mBackgroundFadeInSpeed * mFadeAnim * 1.5f;
		bgrAlpha = bgrAlpha > mBackgroundAlpha ? mBackgroundAlpha : bgrAlpha;
		mBackground->setAlpha(bgrAlpha);
	}

	// Fade in stage/shine panel.
	s32 stageAlpha = mFadeAnim * mBackgroundFadeInSpeed * 1.5f;
	if (stageAlpha > mBackgroundAlpha) {
		stageAlpha = 0xFF;
	}
	mStagePane->setAlpha(stageAlpha);

	// Animate in menu items.
	if (mFadeAnim >= 30.0f) {
		for (s32 i = 0; i < mNumItems; ++i) {
			if (!mMenuItems[i]->isVisible()) {
				mMenuItems[i]->show();
				mMenuItems[i]->setAlpha(0);
			}

			JUTRect rect = mOrigItemBounds[i];

			if (mFadeAnim <= 40.0f) {
				s32 hx = 3.0f * (mFadeAnim - 35.0f);
				s32 hy = 1.5f * (mFadeAnim - 35.0f);
				rect.reform(-hx, -hy, hx, hy);

				mMenuItems[i]->place(rect);

				// TODO: This looks a bit fake...
				f32 alphaF = 26.0f * (mFadeAnim - 30.0f);
				s32 alpha  = alphaF;
				if ((s32)alphaF > 0xFF) {
					alpha = 0xFF;
				}
				mMenuItems[i]->setAlpha(alpha);

				// The first item gets some extra "bounce".
				if (i == 0) {
					s16 angle = mFirstItemAngle * 0.1f * (mFadeAnim - 30.0f);
					mMenuItems[i]->rotate(angle);
				}
			} else if (mFadeAnim <= 45.0f) {
				s32 hx = 3.0f * (mFadeAnim - 45.0f);
				s32 hy = 1.5f * (mFadeAnim - 45.0f);
				rect.reform(hx, hy, -hx, -hy);

				mMenuItems[i]->place(rect);
			} else if (mFadeAnim >= 46.0f) {
				// Fade in animation complete; set state to open.
				if (mState != MENU_OPEN) {
					mState = MENU_OPEN;
				}
			}
		}
	}

	mFadeAnim += 0.5f;
}

void TPauseMenu2::disappearWindow()
{
	// Delete emitter and reset selected item back to its original size.
	if (mFadeAnim == 0.0f && mEmitter != 0) {
		gpEmitterManager4D2->forceDeleteEmitter(mEmitter);
		JUTRect& bounds = mOrigItemBounds[mSelectedItem];
		mMenuItems[mSelectedItem]->place(bounds);
	}

	if (mFadeAnim <= 10.0f) {

		// Fade out menu, background, and shine/stage panel.
		s32 alpha
		    = (mMenuPane->getAlpha() - 12) < 0 ? 0 : mMenuPane->getAlpha() - 12;

		mMenuPane->setAlpha(alpha);

		if (alpha < mBackground->getAlpha()) {
			mBackground->setAlpha(alpha);
		}

		if (alpha < mStagePane->getAlpha()) {
			mStagePane->setAlpha(alpha);
		}

		// Shrink letters...
		for (s32 i = 0; i < 5; i++) {
			JUTRect rect = mPauseLetters[i]->getBounds();

			rect.add(0.025f * -rect.x1 + 0.01f * rect.getWidth(),
			         0.025f * -rect.y1 + 0.01f * rect.getHeight());

			rect.resize(0.98f * rect.getWidth(), 0.98f * rect.getHeight());

			mPauseLetters[i]->place(rect);
		}

		// ... and now shrink the menu items in the same manner.
		for (s32 i = 0; i < mNumItems; i++) {
			JUTRect rect = mMenuItems[i]->getBounds();
			rect.add(0.025f * -rect.x1 + 0.01f * rect.getWidth(),
			         0.025f * -rect.y1 + 0.01f * rect.getHeight());
			rect.resize(0.98f * rect.getWidth(), 0.98f * rect.getHeight());
			mMenuItems[i]->place(rect);
		}

		// Rotate menu clockwise.
		mMenuPane->rotate(-mFadeAnim * 2.0f);
	} else {
		// Fade out animation complete; set state to MENU_CLOSED.
		mState = MENU_CLOSED;
	}

	mFadeAnim += 0.5f;
}

void TPauseMenu2::movement()
{
	switch (mState) {
	case MENU_APPEARING:
		appearWindow();
		break;
	case MENU_OPEN: {
		s32 curSelectedItem = mSelectedItem;
		if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_START
		                                | TMarioGamePad::MEANING_MENU_A)) {
			// Confirm currently selected item.
			switch (curSelectedItem) {
			case 0:
				mSelectionConfirmed = true;
				setDrawEnd();
				break;
			case 2:
				mSelectionConfirmed = true;
				setDrawEnd();
				break;
			case 3:
				mSelectionConfirmed = true;
				setDrawEnd();
				break;
			case 1:
				SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_PAUSE_ON, 0,
				                                   nullptr, 0);

				mSelectionConfirmed = true;
				mCardSave->init(TCardSave::PURPOSE_SAVE);
				mState = MENU_SAVING;
			default:
				break;
			}
		} else if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_MENU_B)) {
			// Close pause menu by pressing B.
			mPressedB = true;
			mFadeAnim = 0.0f;
			setDrawEnd();
		} else if (mGamePad->checkFrameMeaning(
		               TMarioGamePad::MEANING_MENU_DOWN)) {
			// Select the next item.
			if (mNumItems > 2) {
				mSelectedItem = curSelectedItem < (mNumItems - 1)
				                    ? curSelectedItem + 1
				                    : 0;
			} else {
				// don't loop back around with less than three items
				mSelectedItem = mNumItems - 1;
			}
			if (mSelectedItem != curSelectedItem) {
				SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_CURSOR, 0, nullptr,
				                                   0);

				JUTRect& bounds = mOrigItemBounds[curSelectedItem];
				mMenuItems[mSelectedItem]->setWhite(mItemColor);
				mMenuItems[curSelectedItem]->setWhite(JUtility::TColor());
				mMenuItems[curSelectedItem]->place(bounds);

				mBounceAnim = 0.0f; // reset animation

				// Remove spark particles.
				if (mEmitter != nullptr) {
					gpEmitterManager4D2->forceDeleteEmitter(mEmitter);
				}
			}
		} else if (mGamePad->checkFrameMeaning(
		               TMarioGamePad::MEANING_MENU_UP)) {
			// Select the previous item.
			if (mNumItems > 2) {
				mSelectedItem = (curSelectedItem == 0u) ? mNumItems - 1
				                                        : curSelectedItem - 1;
			} else {
				mSelectedItem = 0;
			}

			if (mSelectedItem != curSelectedItem) {
				SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_CURSOR, 0, nullptr,
				                                   0);

				JUTRect& bounds = mOrigItemBounds[curSelectedItem];
				mMenuItems[mSelectedItem]->setWhite(mItemColor);
				mMenuItems[curSelectedItem]->setWhite(JUtility::TColor());
				mMenuItems[curSelectedItem]->place(bounds);

				mBounceAnim = 0.0f;

				if (mEmitter != nullptr) {
					gpEmitterManager4D2->forceDeleteEmitter(mEmitter);
				}
			}
		}

		JUTRect animItemBounds = mOrigItemBounds[mSelectedItem];
		if (mBounceAnim == mEffectKeyFrame) {
			// Spawn a "spark" effect from the selected item.
			f32 width        = mMenuItems[mSelectedItem]->getWidth();
			f32 emitterWidth = width / mEffectStretch;

			JUTRect itemBounds = mMenuItems[mSelectedItem]->getGlbBounds();

			JGeometry::TVec3<f32> emitterPos(
			    itemBounds.x1 + 0.5f * itemBounds.getWidth(),
			    itemBounds.y1 + 0.5f * itemBounds.getHeight(), 0.0f);
			gpEmitterManager4D2->createEmitter(emitterPos,
			                                   PARTICLE_MS_2D_PAUSE_SEL);

			mEmitter = gpEmitterManager4D2->unkC8[0];
			mEmitter->setEmitterScale(
			    JGeometry::TVec3<f32>(4.0f * emitterWidth, 1.0f, 1.0f));
		}

		if (mBounceAnim < 18.0f) {
			s32 hw = mBounceAnim;
			s32 hh = 0.5f * mBounceAnim;
			animItemBounds.reform(-hw, -hh, hw, hh);
			mMenuItems[mSelectedItem]->place(animItemBounds);

			s32 colorShift = 10.0f * mBounceAnim;
			mMenuItems[mSelectedItem]->setWhite(mItemColor
			                                    + (colorShift << 24));
		} else if (mBounceAnim < 35.0f) {
			s32 hw = mBounceAnim - 35.0f;
			s32 hh = 0.5f * (mBounceAnim - 35.0f);
			animItemBounds.reform(hw, hh, -hw, -hh);
			mMenuItems[mSelectedItem]->place(animItemBounds);

			s32 colorShift = (35.0f - mBounceAnim) * 10.0f;
			mMenuItems[mSelectedItem]->setWhite(mItemColor
			                                    + (colorShift << 24));
		} else {
			// Loop animation.
			mBounceAnim = -0.5f;
			unkFC *= -1;
		}

		mBounceAnim += 0.5f;
	} break;
	case MENU_DISAPPEARING:
		disappearWindow();
		break;
	default:
		break;
	}
}

void TPauseMenu2::draw(JDrama::TGraphics* gfx)
{
	switch (mState) {
	case MENU_APPEARING: {
		const JDrama::TRect& viewport = gfx->getViewport();
		J2DOrthoGraph graph(viewport);
		graph.setup2D();
		mScreen->draw(0, 0, &graph);
		const JDrama::TRect& scissor = gfx->getScissor();
		gfx->setScissor(scissor);
	} break;

	case MENU_OPEN:
	case UNK2:
	case MENU_SAVING:
	case MENU_DISAPPEARING: {
		const JDrama::TRect& scissor  = gfx->getScissor();
		const JDrama::TRect& viewport = gfx->getViewport();
		J2DOrthoGraph graph(viewport);
		graph.setup2D();
		mScreen->draw(0, 0, &graph);
		gfx->setScissor(scissor);
	} break;

	default:
		break;
	}
}

void TPauseMenu2::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (SMSGetMarDirector()->getState() == TMarDirector::STATE_PAUSE_MENU) {
		if (mState == MENU_SAVING) {
			if (cue & CUE_MOVE) {
				if (mCardSave->unk2DF != 0) {
					mSelectionConfirmed = false;
					mState              = MENU_OPEN;
				}

				s16 alpha = mMenuPane->getAlpha();

				alpha -= 16;
				if (alpha < 0) {
					alpha = 0;
				}

				mMenuPane->setAlpha(alpha);
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)                      \
    || defined(VERSION_GMSJ01_01)
				unk20->setAlpha(alpha);
#endif
			}
			if (cue & CUE_DRAW)
				draw(graphics);
		} else {
			if (cue & CUE_MOVE)
				movement();

			if (cue & CUE_DRAW)
				draw(graphics);
		}
	}
}

u8 TPauseMenu2::getNextState()
{
	u8 state = 2;
	if (mSelectionConfirmed) {
		switch (mSelectedItem) {
		case 0:
			if (mState == MENU_CLOSED) {
				state = 0;
			}
			break;
		case 1:
			if (mState == MENU_CLOSED) {
				state = mCardSave->getNextState();
			}
			break;
		case 2:
			if (mState == MENU_CLOSED) {
				state = 5;
			}
			break;
		default:
			state = 0;
			break;
		}
	} else {
		if (mPressedB && mState == MENU_CLOSED) {
			state = 0;
		}
	}
	return state;
}

void TPauseMenu2::setDrawStart()
{
	mPressedB           = false;
	mSelectionConfirmed = false;
	mSelectedItem       = 0;
	mFadeAnim           = 0.0f;
	mState              = MENU_APPEARING;
	mBounceAnim         = 0.0f;
	mMenuItems[0]->setWhite(mItemColor);
	mMenuItems[0]->hide();

	for (s32 i = 1; i < mNumItems; ++i) {
		mMenuItems[i]->setWhite(0xFFFFFFFF);
		mMenuItems[i]->hide();
	}

	for (s32 i = 0; i < ARRAY_COUNT(mPauseLetters); ++i) {
		f32 rotation = 180.0f + mOrigLetterAngles[i];
		mPauseLetters[i]->rotate(u16(rotation));
	}

	mMenuPane->setAlpha(255);
#if defined(VERSION_GMSP01) || defined(VERSION_GMSP01_NX)                      \
    || defined(VERSION_GMSJ01_01)
	unk20->setAlpha(255);
#endif
	mMenuPane->rotate(0.0f);
	SMSGetMarDirector()->getConsole()->pauseIn();
	SMSRumbleMgr->startPause();
	SMSGetMSound()->pauseOn(true);
}

void TPauseMenu2::setDrawEnd()
{
	SMSRumbleMgr->finishPause();
	SMSGetMSound()->pauseOff(0);
	SMSGetMarDirector()->getConsole()->pauseOut();
	mFadeAnim = 0.0f;
	mState    = MENU_DISAPPEARING;
}

void TPauseMenu2::drawAppearPane(J2DPicture* picture, f32 anim, JUTRect& rect,
                                 f32 rotation)
{
	if (anim < 0.0f) {
		if (picture->isVisible()) {
			picture->hide();
		}
	} else if (!(anim >= 20.0f)) {
		if (!picture->isVisible()) {
			picture->show();
			picture->setAlpha(0);
		}

		if (anim == 2.0f) {
			JUTRect rect = picture->getGlbBounds();

			JGeometry::TVec3<f32> emitterPos(rect.x1 + 0.5f * rect.getWidth(),
			                                 rect.y1 + 0.5f * rect.getHeight(),
			                                 0.0f);
			gpEmitterManager4D2->createEmitter(emitterPos,
			                                   PARTICLE_MS_2D_PAUSE_SMO);
		}

		f32 normalisedAngle = 0.05f * anim;
		s32 shrink = 2.0f * normalisedAngle * (1.0f - normalisedAngle) * 80.0f;
		s32 offset = 0.75f * (19.0f - anim);
		picture->rotate(rotation);
		picture->place(JUTRect(rect.x1 + offset, rect.y1 - shrink + offset,
		                       rect.x2 - offset, rect.y2 - shrink - offset));

		u16 alpha = anim * 12.8f;
		if (alpha > 255) {
			alpha = 255;
		}
		picture->setAlpha(alpha);
	}
}
