#include <Player/Mario.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <System/Particles.hpp>
#include <Map/MapData.hpp>
#include <MSound/MSound.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

void TMario::isSwimWaiting() { }

void TMario::doSwimming()
{
	if (mInput & INPUT_ACTION_PRESSED) {
		changePlayerStatus(MARIO_STATUS_SWIM_DIVE, 0, false);
		return;
	}

	if (mGroundHeight + mSwimParams.mEndDepth.get() > mWaterHeight) {
		changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
		return;
	}

	f32 velIncrement = mIntendedMag * mSwimParams.mMoveSp.get();
	mForwardVel += 0.03125f * velIncrement;
	mForwardVel *= mSwimParams.mMoveBrake.get();

	f32 rotMinF, rotMaxF;
	if (isUpperPumpingStyle()) {
		rotMinF = (f32)mSwimParams.mPumpingRotSpMin.get();
		rotMaxF = (f32)mSwimParams.mPumpingRotSpMax.get();
	} else {
		rotMinF = (f32)mSwimParams.mSwimmingRotSpMin.get();
		rotMaxF = (f32)mSwimParams.mSwimmingRotSpMax.get();
	}

	f32 rotRange     = rotMaxF - rotMinF;
	f32 rotIncrement = mForwardVel * rotRange;
	s16 rotSp        = 0.03125f * rotIncrement + rotMinF;

	s16 diff     = mIntendedYaw - mFaceAngle.y;
	mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);

	setPlayerVelocity(mForwardVel);

	mVel.y -= mSwimParams.mGravity.get();

	f32 depth      = mWaterHeight - mPosition.y;
	f32 depthRatio = depth / mSwimParams.mFloatHeight.get();
	if (depthRatio < 0.0f)
		depthRatio = 0.0f;
	if (depthRatio > 1.0f)
		depthRatio = 1.0f;

	f32 buoyancy;
	if (mAnimationId == ANIM_SWIM_WAIT || mAnimationId == ANIM_SWIM_START
	    || mStatus == MARIO_STATUS_SWIM_WAIT)
		buoyancy = depthRatio * mSwimParams.mWaitBouyancy.get();
	else
		buoyancy = depthRatio * mSwimParams.mMoveBouyancy.get();

	mVel.y += buoyancy;
	mVel.y *= mSwimParams.mUpDownBrake.get();

	switch (jumpProcess(1)) {
	case 1:
		break;
	case 2:
		if (checkFlag(MARIO_FLAG_FLUDD_EMITTING)) {
			if (isUnderWater()) {
				mForwardVel = 0.8f * -mForwardVel;
				changePlayerStatus(MARIO_STATUS_SWIM_P_DAMAGE, 0, true);
			} else {
				changePlayerStatus(MARIO_STATUS_JUMP_BACK_DOWN, 0, true);
				mForwardVel = 0.8f * -mForwardVel;
				mVel.y      = 50.0f;
			}
		} else {
			setPlayerVelocity(0.0f);
			mVel.y = 0.0f;
		}
		break;
	}

	if (mWaterHeight > mGroundHeight + 400.0f
	    && mPosition.y < mGroundHeight + 100.0f
	    && mStatus != MARIO_STATUS_SWIM_WAIT) {
		mFootprintPos   = mPosition;
		mFootprintPos.y = mGroundHeight;
		gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_M_SEASMOKE,
		                                            &mFootprintPos, 1, this);
	}

	if (mPosition.y < mGroundHeight + 35.0f)
		mPosition.y = mGroundHeight + 35.0f;
}

BOOL TMario::checkSwimJump()
{
	if (mInput & INPUT_A_PRESSED) {
		if (checkFlag(MARIO_FLAG_FLUDD_EMITTING) && !isUnderWater()) {
			mPosition.y = 1.0f + mWaterHeight;
			startSoundActor(MSD_SE_MA_SURF_JUMP);
			return changePlayerJumping(MARIO_STATUS_BROAD_JUMP, 0);
		}

		f32 limit = mWaterHeight - mSwimParams.mCanJumpDepth.get();
		if (limit < mPosition.y) {
			bool doJump = false;
			if (mIntendedMag == 0.0f)
				doJump = true;
			if (mWallPlane != nullptr)
				doJump = true;
			s16 diff = mModelFaceAngle - mIntendedYaw;
			if (diff < -0x5555 || diff > 0x5555)
				doJump = true;
			if (doJump == true) {
				inOutWaterEffect(mWaterHeight);
				changePlayerStatus(MARIO_STATUS_JUMP, 0, false);
				return 1;
			}
		}

		if (mIntendedMag == 0.0f)
			return changePlayerStatus(MARIO_STATUS_SWIM_UP, 0, false);
		return changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_START, 0, false);
	}
	return 0;
}

BOOL TMario::checkSwimToHangFence()
{
	if (mIntendedMag > 0.0f && mWallPlane != nullptr && mWallPlane->isFence()) {
		s16 wallAng
		    = matan(mWallPlane->getNormal().z, mWallPlane->getNormal().x);
		s16 diff = mFaceAngle.y - wallAng;
		if (diff < -0x5555 || diff > 0x5555) {
			mFaceAngle.y    = wallAng + 0x8000;
			mModelFaceAngle = mFaceAngle.y;
			mPosition.y += 100.0f;
			return changePlayerStatus(MARIO_STATUS_FENCE_CATCH, 0, false);
		}
	}
	return 0;
}

BOOL TMario::swimStart()
{
	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	setAnimation(ANIM_PADDLE_SWIM_START, 1.0f);

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_SWIM_WAIT, 0, false);

	return 0;
}

BOOL TMario::swimWait()
{
	setAnimation(ANIM_PADDLE_SWIM_WAIT, 1.0f);

	if (mInput & INPUT_STICK_ACTIVE)
		return changePlayerStatus(MARIO_STATUS_SWIM_WAIT_TO_PADDLE, 0, false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	setAnimation(ANIM_PADDLE_SWIM_WAIT, 1.0f);

	SMSGetMSound()->startSeRandPlay(MSD_SE_MA_WATER_WAIT, 0);
	return 0;
}

BOOL TMario::swimWaitToPaddle()
{
	setAnimation(ANIM_WAIT_TO_PADDLE, 1.0f);

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_START, 0, false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimPaddleStart()
{
	setAnimation(ANIM_PADDLE_START, 1.0f);
	mForwardVel += mSwimParams.mPaddleSpeedUp.get();
	mVel.y += mSwimParams.mPaddleJumpUp.get();

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_SWIM_PADDLE, 0, false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimPaddle()
{
	f32 anmRate  = 0.5f;
	BOOL dashing = checkFlag(MARIO_FLAG_FLUDD_EMITTING);
	if (dashing)
		anmRate = 5.0f;
	setAnimation(ANIM_PADDLE_SWIM, anmRate);

	dashing = checkFlag(MARIO_FLAG_FLUDD_EMITTING);
	if (dashing) {
		setPlayerVelocity(mDeParams.mDashMax.get());
		startSoundActor(MSD_SE_PO_SPREAD);
		startSoundActor(MSD_SE_MA_SURF_WATER);
	}

	if (mIntendedMag == 0.0f)
		changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_END, 0, false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	dashing = checkFlag(MARIO_FLAG_FLUDD_EMITTING);
	if (dashing && !isUnderWater())
		surfingEffect();

	return 0;
}

BOOL TMario::swimPaddleEnd()
{
	setAnimation(ANIM_PADDLE_END, 1.0f);

	if (isLast1AnimeFrame())
		return changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_END_TO_WAIT, 0,
		                          false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimPaddleEndToWait()
{
	setAnimation(ANIM_PADDLE_TO_WAIT, 1.0f);

	if (isLast1AnimeFrame())
		return changePlayerStatus(MARIO_STATUS_SWIM_WAIT, 0, false);

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimUp()
{
	setAnimation(ANIM_FLOAT, 1.0f);
	mVel.y += mSwimParams.mFloatUp.get();

	if (isLast1AnimeFrame()) {
		setAnimation(ANIM_PADDLE_SWIM_WAIT, 1.0f);
		return changePlayerStatus(MARIO_STATUS_SWIM_WAIT, 0, false);
	}

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimDive()
{
	setAnimation(ANIM_SWIM_DIVE, 1.0f);

	if (getMotionFrameCtrl().checkPass(16.0f))
		unk366 = mSwimParams.mWaitSinkTime.get();

	if (unk366 > 0) {
		unk366 -= 1;
		mVel.y -= mSwimParams.mWaitSinkSpeed.get();
	}

	if (isLast1AnimeFrame()) {
		setAnimation(ANIM_PADDLE_SWIM_WAIT, 1.0f);
		return changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_END, 0, false);
	}

	doSwimming();

	if (!checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
		return 1;

	return 0;
}

BOOL TMario::swimPDamage()
{
	doSwimming();
	jumpingDemoCommon(MARIO_STATUS_SWIM_P_DAMAGE, ANIM_SWIM_P_DAMAGE, 0.0f);

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_SWIM_WAIT, 0, false);

	return 0;
}

BOOL TMario::swimDown()
{
	doSwimming();
	jumpingDemoCommon(MARIO_STATUS_SWIM_DOWN, ANIM_SWIM_DOWN, 0.0f);
	return 0;
}

BOOL TMario::swimPDown()
{
	doSwimming();
	jumpingDemoCommon(MARIO_STATUS_SWIM_P_DOWN, ANIM_SWIM_P_DOWN, 0.0f);
	return 0;
}

BOOL TMario::swimMain()
{
	if (checkFlag(MARIO_FLAG_GAME_OVER) != 0)
		changePlayerStatus(MARIO_STATUS_SWIM_P_DOWN, 0, false);

	if (checkSwimJump() == 1)
		return 0;

	int result = checkSwimToHangFence();

	f32 limit = mWaterHeight - mSwimParams.mFloatHeight.get();
	if (mPosition.y >= limit)
		mPosition.y = limit;

	unk2A8.y = mWaterHeight;

	if (checkFlag(MARIO_FLAG_FLUDD_EMITTING) != 0)
		if (mStatus != MARIO_STATUS_SWIM_PADDLE_START
		    && mStatus != MARIO_STATUS_SWIM_PADDLE)
			return changePlayerStatus(MARIO_STATUS_SWIM_PADDLE_START, 0, false);

	switch (mStatus) {
	case MARIO_STATUS_SWIM_START:
		result = swimStart();
		break;

	case MARIO_STATUS_SWIM_WAIT:
		result = swimWait();
		break;

	case MARIO_STATUS_SWIM_WAIT_TO_PADDLE:
		result = swimWaitToPaddle();
		break;

	case MARIO_STATUS_SWIM_PADDLE_START:
		result = swimPaddleStart();
		break;

	case MARIO_STATUS_SWIM_PADDLE:
		result = swimPaddle();
		break;

	case MARIO_STATUS_SWIM_PADDLE_END:
		result = swimPaddleEnd();
		break;

	case MARIO_STATUS_SWIM_PADDLE_END_TO_WAIT:
		result = swimPaddleEndToWait();
		break;

	case MARIO_STATUS_SWIM_UP:
		result = swimUp();
		break;

	case MARIO_STATUS_SWIM_DIVE:
		result = swimDive();
		break;

	case MARIO_STATUS_SWIM_P_DAMAGE:
		result = swimPDamage();
		break;

	case MARIO_STATUS_SWIM_DOWN:
		result = swimDown();
		break;

	case MARIO_STATUS_SWIM_P_DOWN:
		result = swimPDown();
		break;
	}

	return result;
}
