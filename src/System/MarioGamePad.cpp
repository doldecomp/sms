#include <System/MarioGamePad.hpp>
#include <System/Application.hpp>

JDrama::TFlagT<u16> TMarioGamePad::mResetFlag;

void TMarioGamePad::reset()
{
	setButtonRepeat(0xf00000f, 20.0f / SMSGetAnmFrameRate(),
	                6.0f / SMSGetAnmFrameRate());
	mNeutralKeyTimer = 0;
	mDisabledFrames  = 0;
}

void TMarioGamePad::updateMeaning()
{
	if (mDisabledFrames > 0)
		mDisabledFrames -= 1;

	u16 dc = _DC;
	_DC    = 0;

	if (mButton.mButton & (DPAD_UP | DPAD_DOWN | DPAD_LEFT | DPAD_RIGHT))
		_DC |= 1;

	if ((dc & 1) != 0) {
		if (mButton.mAnalogRf > 0.25f)
			_DC |= 1;
	} else if (mButton.mAnalogRf > 0.5f) {
		_DC |= 1;
	}

	_DE = _DC & ~dc;
	_E0 = dc & ~_DC;

	for (int i = 0; i < 2 * VARIANTS; i++)
		mCompSPos[i] = 0.0f;

	JDrama::TFlagT<u32> prevMeaning = mMeaning;
	mMeaning.set(0);

	updateMeaning(START, MEANING_START, prevMeaning);

	if (checkFlag(PAD_FLAG_GUIDE_INPUT)) {
		updateMeaning(A, MEANING_MENU_A, prevMeaning);
		updateMeaning(B, MEANING_MENU_B, prevMeaning);
		mCompSPos[4 * 2]     = mMainStick.mPosX;
		mCompSPos[4 * 2 + 1] = mMainStick.mPosY;
		goto finalize;
	}

	if (checkFlag(PAD_FLAG_MENU_INPUT)) {
		// Some kind of 2d menu navigation, i think maybe for debug menu
		if (mButton.mRepeat & (MAINSTICK_UP | DPAD_UP))
			mMeaning.on(MEANING_MENU_UP);
		if (mButton.mRepeat & (MAINSTICK_DOWN | DPAD_DOWN))
			mMeaning.on(MEANING_MENU_DOWN);
		if (mButton.mRepeat & (MAINSTICK_LEFT | DPAD_LEFT))
			mMeaning.on(MEANING_MENU_LEFT);
		if (mButton.mRepeat & (MAINSTICK_RIGHT | DPAD_RIGHT))
			mMeaning.on(MEANING_MENU_RIGHT);

		updateMeaning(A, MEANING_MENU_A, prevMeaning);
		updateMeaning(B, MEANING_MENU_B, prevMeaning);
		goto finalize;
	}

	if (!checkFlag(PAD_FLAG_GAME_INPUT))
		goto finalize;

	if (checkFlag(PAD_FLAG_TALK_SELECT)) {
		// Menu navigation
		if (mButton.mRepeat & (MAINSTICK_UP | DPAD_UP))
			mMeaning.on(MEANING_SELECT_UP);
		if (mButton.mRepeat & (MAINSTICK_DOWN | DPAD_DOWN))
			mMeaning.on(MEANING_SELECT_DOWN);

		updateMeaning(A, MEANING_SELECT_A, prevMeaning);
		updateMeaning(B, MEANING_SELECT_B, prevMeaning);
		mCompSPos[1 * 2]     = (f32)(mButton.mAnalogL);
		mCompSPos[1 * 2 + 1] = (f32)(mButton.mAnalogR);
		updateMeaning(R, MEANING_R, prevMeaning);
		updateMeaning(Z, MEANING_Z, prevMeaning);
		updateMeaning(L, MEANING_L, prevMeaning);
		goto finalize;
	}

	if (checkFlag(PAD_FLAG_NO_INPUT))
		goto finalize;

	if (mDisabledFrames <= 0) {
		bool isLButtonCameraSpecifyMode = gpCamera->isLButtonCamera();
		if (isLButtonCameraSpecifyMode) {
			// This is for when in y camera
			mCompSPos[1 * 2]     = (f32)mButton.mAnalogL;
			mCompSPos[1 * 2 + 1] = (f32)mButton.mAnalogR;

			updateMeaning(R, MEANING_R, prevMeaning);
			updateMeaning(Z, MEANING_Z, prevMeaning);
			updateMeaning(L, MEANING_L, prevMeaning);
			mCompSPos[2 * 2]     = mMainStick.mPosX;
			mCompSPos[2 * 2 + 1] = mMainStick.mPosY;
			updateMeaning(A, MEANING_CAM_AB, prevMeaning);
			updateMeaning(B, MEANING_CAM_AB, prevMeaning);
			updateMeaning(Y, MEANING_Y, prevMeaning);

			if (((_DE & 0x1) != 0)
			    || (((_DC & 1) != 0
			         && ((prevMeaning.get() & MEANING_UNK200) != 0)))) {
				mMeaning.on(MEANING_UNK200);
			}

			updateMeaning(X, MEANING_X, prevMeaning);
		} else {
			f32 stickRatio;
			if (considerMarioStick(&stickRatio)) {
				mCompSPos[0 * 2]     = stickRatio * mMainStick.mPosX;
				mCompSPos[0 * 2 + 1] = stickRatio * mMainStick.mPosY;
			} else {
				mCompSPos[0 * 2]     = mMainStick.mPosX;
				mCompSPos[0 * 2 + 1] = mMainStick.mPosY;
			}

			mCompSPos[1 * 2]     = (f32)mButton.mAnalogL;
			mCompSPos[1 * 2 + 1] = (f32)mButton.mAnalogR;
			updateMeaning(A, MEANING_A, prevMeaning);

			if (checkFlag(PAD_FLAG_TALK_NPC))
				updateMeaning(B, MEANING_TALK_B, prevMeaning);
			else if (!checkFlag(PAD_FLAG_NO_B))
				updateMeaning(B, MEANING_B, prevMeaning);

			updateMeaning(R, MEANING_R, prevMeaning);
			updateMeaning(Z, MEANING_Z, prevMeaning);
			updateMeaning(L, MEANING_L, prevMeaning);

			mCompSPos[3 * 2]     = mSubStick.mPosX;
			mCompSPos[3 * 2 + 1] = mSubStick.mPosY;

			updateMeaning(Y, MEANING_Y, prevMeaning);
			updateMeaning(L, MEANING_CAM_L, prevMeaning);

			if (((_DE & 0x1) != 0)
			    || (((_DC & 1) != 0
			         && ((prevMeaning.get() & MEANING_UNK200) != 0)))) {
				mMeaning.on(MEANING_UNK200);
			}

			updateMeaning(X, MEANING_X, prevMeaning);
		}
	}

finalize:
	mEnabledFrameMeaning  = mMeaning.get() & ~prevMeaning.get();
	mDisabledFrameMeaning = prevMeaning.get() & ~mMeaning.get();
}

bool TMarioGamePad::considerMarioStick(f32* ratio)
{
	bool isScaled = false;
	*ratio        = 1.0f;

	if (0 < mNeutralKeyTimer)
		mNeutralKeyTimer -= 1;

	if (0 < mNeutralKeyTimer) {
		s16 frame = 0x3d - mNeutralKeyTimer;
		isScaled  = true;
		if (frame <= 0x28)
			*ratio = 0.0f;
		else
			*ratio = CLBCalcRatio<s16>(0x28, 0x3c, frame);
	}

	return isScaled;
}

void TMarioGamePad::onNeutralMarioKey() { mNeutralKeyTimer = 0x3c; }

void TMarioGamePad::read()
{
	JUTGamePad::read();

	s32 resetPort = 0;
	if (checkReset(&resetPort)) {
		if (resetPort == EPortInvalid)
			mResetFlag.on(0xf);
		else
			mResetFlag.on(1 << resetPort);
		JUTGamePad::clearResetOccurred();
	}
}

void TMarioGamePad::rumble(TType type, u32 length) { }

void TMarioGamePad::keepRumble(TType type) { }
