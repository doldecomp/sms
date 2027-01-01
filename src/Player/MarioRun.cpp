#include <Player/Mario.hpp>
#include <Player/WaterGun.hpp>
#include <Player/NozzleTrigger.hpp>
#include <System/Particles.hpp>
#include <Map/MapData.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <JSystem/JMath.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <Map/PollutionManager.hpp>
#include <Map/PollutionLayer.hpp>
#include <Map/Map.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <M3DUtil/M3UModelMario.hpp>

BOOL TMario::considerRotateStart()
{
	int direction;
	if (checkStickRotate(&direction) == 1 && mWaterGun != nullptr
	    && mWaterGun->isEmitting()) {
		if (direction > 0)
			return changePlayerStatus(MARIO_STATUS_ROTATE_L, 0, false);
		else
			return changePlayerStatus(MARIO_STATUS_ROTATE_R, 0, false);
	}

	return FALSE;
}

BOOL TMario::isThrowStart()
{
	if (THitActor* held = getHeldObject()) {
		if (mInput & INPUT_B_PRESSED ? true : false) {
			if (held->isHitCategory(HIT_CATEGORY_ENEMY))
				return changePlayerStatus(MARIO_STATUS_PITCHING, 0, false);

			switch (held->getActorType()) {
			case ACTOR_TYPE_MARIO:
				return changePlayerStatus(MARIO_STATUS_PITCHING, 0, false);

			default:
				if (mForwardVel > 16.0f)
					return changePlayerStatus(MARIO_STATUS_PITCHING, 0, false);
				if (canPut())
					return changePlayerStatus(MARIO_STATUS_PUTTING, 0, false);
				break;
			}
		}
	}

	return 0;
}

void TMario::postureControl() { onUnk114(UNK114_FLAG_ALIGN_TO_GROUND); }

void TMario::clashStandard(u32 status_on_clash, u32 status_on_stop)
{
	if (mForwardVel > 16.0f) {
		playerRefrection(1);
		changePlayerDropping(status_on_clash, 0);
	} else {
		setPlayerVelocity(0.0f);
		changePlayerStatus(status_on_stop, 0, false);
	}
}

BOOL TMario::changePlayerPower(f32 speed, u32 status, u32 status_arg)
{
	mFaceAngle.y = mIntendedYaw;
	setPlayerVelocity(speed);
	return changePlayerStatus(status, status_arg, false);
}

BOOL TMario::isRunningSlipStart()
{
	if ((mInput & INPUT_SLIP) && (mForwardVel <= 0.1f || isFrontSlip(0)))
		return true;
	else
		return false;
}

BOOL TMario::isRunningTurnning()
{
	if (isUpperPumpingStyle())
		return false;

	if (onYoshi())
		return false;

	bool result = true;
	s16 yawDiff = mIntendedYaw - mFaceAngle.y;
	if (-0x471C <= yawDiff && yawDiff <= 0x471C)
		result = false;

	return result;
}

BOOL TMario::changePlayerCatching()
{
	if ((mInput & INPUT_ACTION_PRESSED)
	    && mForwardVel > mRunParams.mDoJumpCatchSp.get()
	    && mIntendedMag > 0.75f) {
		mVel.y = 20.0f;
		return changePlayerStatus(MARIO_STATUS_JUMP_CATCH, 1, false);
	}

	return 0;
}

bool TMario::isRunningInWater()
{
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER)) {
		f32 swimHeight = mPosition.y + mRunParams.mSwimDepth.get();
		if (mWaterHeight < swimHeight)
			return true;
	}

	return false;
}

f32 TMario::getRunningInWaterBrake()
{
	f32 depth      = mWaterHeight - mPosition.y;
	f32 depthRatio = depth / mRunParams.mSwimDepth.get();
	f32 maxLoss    = 1.0f - mRunParams.mInWaterBrake.get();
	return 1.0f - depthRatio * maxLoss;
}

BOOL TMario::doRunningAnimation()
{
	BOOL loop = true;

	f32 rate;
	f32 sp;

	sp = mIntendedMag > mForwardVel ? mIntendedMag : mForwardVel;

	if (sp < 4.0f)
		sp = 4.0f;

#ifdef VERSION_GMSP01
	int count = 0;
#endif
	while (loop) {
		switch (mAnimationId) {
		default:
		case ANIM_RUN2:
			if (mForwardVel >= mDeParams.mDashMax.get() - 1.0f) {
				setAnimation(ANIM_TURBO_DASH, 1.0f);
				loop = false;
			} else if (sp < mRunParams.mWalk2Soft.get()) {
				setAnimation(ANIM_SSTEP, 1.0f);
				loop = false;
			} else {
				rate = sp * mRunParams.mRunAnmSpeedMult.get()
				       + mRunParams.mRunAnmSpeedBase.get();
				if (isRunningInWater()) {
					rate *= getRunningInWaterBrake()
					        * mRunParams.mInWaterAnmBrake.get();
				}
				setAnimation(ANIM_RUN2, rate);
				f32 lo = mRunParams.mMotBlendWalkSp.get();
				f32 hi = mRunParams.mMotBlendRunSp.get();
				f32 mix;
				if (rate < lo)
					mix = 0.0f;
				if (hi < rate)
					mix = 1.0f;
				if (lo <= rate && rate <= hi)
					mix = (rate - lo) / (hi - lo);
				unk414.z = 1.0f - mix;
				if (onYoshi()) {
					mModel->unk20->unk18->mMotionBlendRatio = 0.0f;
				} else {
					mModel->unk20->unk18->mMotionBlendRatio = unk414.z;
				}
				loop = false;
			}
			break;
		case ANIM_SSTEP:
			if (sp > mRunParams.mSoft2Walk.get()) {
				setAnimation(ANIM_RUN2, 1.0f);
				loop = false;
			} else {
				f32 rate2;
				if ((rate2 = sp) < 0.1f)
					rate2 = 0.1f;
				rate2 *= mRunParams.mSoftStepAnmMult.get();
				setAnimation(ANIM_SSTEP, rate2);
				loop = false;
			}
			break;
		case ANIM_TURBO_DASH:
			if (mForwardVel < mDeParams.mDashMax.get() - 1.0f) {
				setAnimation(ANIM_RUN2, 1.0f);
				loop = false;
			} else {
				f32 sp2 = sp * mRunParams.mRunAnmSpeedMult.get()
				          + mRunParams.mRunAnmSpeedBase.get();
				setAnimation(ANIM_TURBO_DASH, sp2);
				loop = false;
			}
			break;
		}
#ifdef VERSION_GMSP01
		++count;
		if (count++ > 4)
			break;
#endif
	}
	return 1;
}

void TMario::getSlopeNormalAccele(f32* arg0, f32* arg1)
{
	if (isForceSlip()) {
		*arg0 = mSlipParamsAll.mSlopeAcceleUp.get();
		*arg1 = mSlipParamsAll.mSlopeAcceleDown.get();
		return;
	}

	if (mGroundPlane->isSlider()) {
		*arg0 = mSlipParamsAllSlider.mSlopeAcceleUp.get();
		*arg1 = mSlipParamsAllSlider.mSlopeAcceleDown.get();
		return;
	}

	if (mGroundPlane->isUnk2()) {
		*arg0 = mSlipParams45.mSlopeAcceleUp.get();
		*arg1 = mSlipParams45.mSlopeAcceleDown.get();
		return;
	}

	if (mGroundPlane->isWetGround()) {
		if (mGroundPlane->getNormal().y > 0.99f) {
			*arg0 = mSlipParamsWaterGround.mSlopeAcceleUp.get();
			*arg1 = mSlipParamsWaterGround.mSlopeAcceleDown.get();
		} else {
			*arg0 = mSlipParamsWaterSlope.mSlopeAcceleUp.get();
			*arg1 = mSlipParamsWaterSlope.mSlopeAcceleDown.get();
		}
		return;
	}

	*arg0 = mSlipParamsNormal.mSlopeAcceleUp.get();
	*arg1 = mSlipParamsNormal.mSlopeAcceleDown.get();
}

void TMario::getSlopeSlideAccele(f32* arg0, f32* arg1)
{
	if (isForceSlip()) {
		*arg0 = mSlipParamsAll.mSlideAcceleUp.get();
		*arg1 = mSlipParamsAll.mSlideAcceleDown.get();
		return;
	}

	if (mGroundPlane->isSlider()) {
		*arg0 = mSlipParamsAllSlider.mSlideAcceleUp.get();
		*arg1 = mSlipParamsAllSlider.mSlideAcceleDown.get();
		return;
	}

	if (mGroundPlane->isUnk2()) {
		*arg0 = mSlipParams45.mSlideAcceleUp.get();
		*arg1 = mSlipParams45.mSlideAcceleDown.get();
		return;
	}

	if (mGroundPlane->isWetGround()) {
		if (mGroundPlane->getNormal().y > 0.99f) {
			*arg0 = mSlipParamsWaterGround.mSlideAcceleUp.get();
			*arg1 = mSlipParamsWaterGround.mSlideAcceleDown.get();
		} else {
			*arg0 = mSlipParamsWaterSlope.mSlideAcceleUp.get();
			*arg1 = mSlipParamsWaterSlope.mSlideAcceleDown.get();
		}
		return;
	}
	*arg0 = mSlipParamsNormal.mSlideAcceleUp.get();
	*arg1 = mSlipParamsNormal.mSlideAcceleDown.get();
}

f32 TMario::getChangeAngleSpeed()
{
	f32 angSp;
	if (isForceSlip()) {
		angSp = (f32)mSlipParamsAll.mSlideAngleYSp.get();
	} else {
		if (mGroundPlane->isSlider()) {
			angSp = (f32)mSlipParamsAllSlider.mSlideAngleYSp.get();
		} else if (mGroundPlane->isUnk2()) {
			angSp = (f32)mSlipParams45.mSlideAngleYSp.get();
		} else if (mGroundPlane->isWetGround()) {
			if (mGroundPlane->getNormal().y > 0.99f) {
				angSp = (f32)mSlipParamsWaterGround.mSlideAngleYSp.get();
			} else {
				angSp = (f32)mSlipParamsWaterSlope.mSlideAngleYSp.get();
			}
		} else {
			angSp = (f32)mSlipParamsNormal.mSlideAngleYSp.get();
		}
	}
	return 0.03125f * (angSp * mForwardVel);
}

f32 TMario::getSlideStickMult()
{
	(void)0;
	(void)0;
	(void)0;
	(void)0;
	(void)0;

	f32 result;
	if (isForceSlip())
		result = mSlipParamsAll.mStickSlideMult.get();
	else if (mGroundPlane->isSlider())
		result = mSlipParamsAllSlider.mStickSlideMult.get();
	else if (mGroundPlane->isUnk2())
		result = mSlipParams45.mStickSlideMult.get();
	else
		result = mSlipParamsNormal.mStickSlideMult.get();
	return result;
}

void TMario::slideProcess(f32 baseAcc, f32 friction)
{
	const TBGCheckData* ground = mGroundPlane;

	s16 dirAng = matan(ground->getNormal().z, ground->getNormal().x);

	f32 mag = MsSqrtf(ground->getNormal().x * ground->getNormal().x
	                  + ground->getNormal().z * ground->getNormal().z);

	s16 angDiff = mSlopeAngle - mFaceAngle.y;
	f32 slopeUp;
	f32 slopeDown;
	getSlopeSlideAccele(&slopeUp, &slopeDown);
	if (angDiff > -0x4000 && angDiff < 0x4000)
		baseAcc += slopeUp * mag;
	else
		baseAcc += slopeDown * mag;

	mSlideVelX += baseAcc * JMASSin(dirAng);
	mSlideVelZ += baseAcc * JMASCos(dirAng);
	mSlideVelX *= friction;
	mSlideVelZ *= friction;
	unk9E = matan(mSlideVelZ, mSlideVelX);

	int turn;
	if (!(-0.1f < mSlideVelX && mSlideVelX < 0.1f && -0.1f < mSlideVelZ
	      && mSlideVelZ < 0.1f)) {
		turn = (s16)(mFaceAngle.y - unk9E);
		if (turn > 0 && turn <= 0x4000) {
			turn = ((f32)turn - getChangeAngleSpeed());
			if (turn < 0)
				turn = 0;
		} else if (turn > -0x4000 && turn < 0) {
			turn = ((f32)turn + getChangeAngleSpeed());
			if (turn > 0)
				turn = 0;
		} else if (turn > 0x4000 && turn < 0x8000) {
			turn = ((f32)turn + getChangeAngleSpeed());
			if (turn > 0x8000)
				turn = 0x8000;
		} else if (turn > -0x8000 && turn < -0x4000) {
			turn = ((f32)turn - getChangeAngleSpeed());
			if (turn < -0x8000)
				turn = -0x8000;
		}
		mFaceAngle.y = unk9E + turn;
	}

	mVel.x      = mSlideVelX;
	mVel.y      = 0.0f;
	mVel.z      = mSlideVelZ;
	mForwardVel = MsSqrtf(mSlideVelX * mSlideVelX + mSlideVelZ * mSlideVelZ);

	if (mForwardVel > 100.0f) {
		mSlideVelX = (100.0f * mSlideVelX) / mForwardVel;
		mSlideVelZ = (100.0f * mSlideVelZ) / mForwardVel;
	}

	if (turn < -0x4000 || turn > 0x4000)
		mForwardVel *= -1.0f;
}

BOOL TMario::doSliding(f32 stopThreshold)
{
	BOOL stopped = false;
	f32 cs       = JMASCos((s16)(mIntendedYaw - unk9E));
	f32 sn       = JMASSin((s16)(mIntendedYaw - unk9E));
	if (cs < 0.0f && mForwardVel >= 0.0f)
		cs *= 0.01f * (0.5f * mForwardVel) + 0.5f;

	f32 slipFr;
	if (mStatus == MARIO_STATUS_OIL_SLIP) {
		slipFr = mSlipParamsOil.mSlipFriction.get();
	} else if (isForceSlip()) {
		slipFr = mSlipParamsAll.mSlipFriction.get();
	} else if (mGroundPlane->isSlider()) {
		slipFr = mSlipParamsAllSlider.mSlipFriction.get();
	} else if (mGroundPlane->isUnk2()) {
		slipFr = mSlipParams45.mSlipFriction.get();
	} else if (mGroundPlane->isWetGround()) {
		const TBGCheckData* ground = mGroundPlane;
		if (ground->getNormal().y > 0.99f)
			slipFr = mSlipParamsWaterGround.mSlipFriction.get();
		else
			slipFr = mSlipParamsWaterSlope.mSlipFriction.get();
	} else if (onYoshi()) {
		slipFr = mSlipParamsYoshi.mSlipFriction.get();
	} else {
		slipFr = mSlipParamsNormal.mSlipFriction.get();
		if (mStatus == MARIO_STATUS_CATCH) {
			if (mStatusState == 1)
				slipFr = mDeParams.mWasOnWaterSlip.get();
			if (checkFlag(MARIO_FLAG_IN_ANY_WATER))
				slipFr = mDeParams.mInWaterSlip.get();
		}
	}

	f32 mult   = (0.02f * (mIntendedMag / 32.0f * cs)) + slipFr;
	f32 oldMag = MsSqrtf(mSlideVelX * mSlideVelX + mSlideVelZ * mSlideVelZ);

	mSlideVelX
	    += sn * (mSlideVelZ * (mIntendedMag / 32.0f)) * getSlideStickMult();
	mSlideVelZ
	    = -((sn * (mSlideVelX * (mIntendedMag / 32.0f)) * getSlideStickMult())
	        - mSlideVelZ);

	f32 newMag = MsSqrtf(mSlideVelX * mSlideVelX + mSlideVelZ * mSlideVelZ);
	if (oldMag > 0.0f && newMag > 0.0f) {
		mSlideVelX = (mSlideVelX * oldMag) / newMag;
		mSlideVelZ = (mSlideVelZ * oldMag) / newMag;
	}

	slideProcess(0.0f, mult);

	if (!mGroundPlane->isUnk1() && !mGroundPlane->isSlider()) {
		if (mForwardVel * mForwardVel < stopThreshold * stopThreshold) {
			setPlayerVelocity(0.0f);
			stopped = true;
			mInput &= ~INPUT_SLIP;
		}
	}

	return stopped;
}

void TMario::slopeProcess()
{
	f32 mag = std::sqrtf(
	    mGroundPlane->getNormal().x * mGroundPlane->getNormal().x
	    + mGroundPlane->getNormal().z * mGroundPlane->getNormal().z);

	s16 angDiff = mSlopeAngle - mFaceAngle.y;
	f32 slopeUp;
	f32 slopeDown;
	getSlopeNormalAccele(&slopeUp, &slopeDown);
	if (angDiff > -0x4000 && angDiff < 0x4000) {
		mForwardVel += slopeUp * mag;
	} else {
		mForwardVel = -(slopeDown * mag - mForwardVel);
	}

	if (mForwardVel > mDeParams.mRunningMax.get())
		mForwardVel = mDeParams.mRunningMax.get();

	unk9E      = mFaceAngle.y;
	mSlideVelX = mForwardVel * JMASSin(mFaceAngle.y);
	mSlideVelZ = mForwardVel * JMASCos(mFaceAngle.y);
	mVel.x     = mSlideVelX;
	mVel.y     = 0.0f;
	mVel.z     = mSlideVelZ;
}

BOOL TMario::doSlipping(f32 brake)
{
	BOOL stopped = false;
	slopeProcess();
	mForwardVel *= brake;
	if (mForwardVel * mForwardVel < 1.0f) {
		setPlayerVelocity(0.0f);
		stopped = true;
	}
	return stopped;
}

BOOL TMario::doStopping()
{
	BOOL zeroed = false;
	f32 v       = FConverge(mForwardVel, 0.0f, 1.0f, 1.0f);
	mForwardVel = v;
	if (v == 0.0f)
		zeroed = true;

	setPlayerVelocity(mForwardVel);
	return zeroed;
}

void TMario::doRunning()
{
	f32 maxSpeed = mRunParams.mMaxSpeed.get();
	f32 sp       = mIntendedMag < maxSpeed ? mIntendedMag : maxSpeed;

	if (onYoshi())
		sp *= mYoshiParams.mRunYoshiMult.get();

	if (mForwardVel <= 0.0f) {
		mForwardVel += mRunParams.mVelMinusBrake.get();
	} else if (mForwardVel <= sp) {
		f32 accel = mRunParams.mAddBase.get()
		            - mForwardVel * mRunParams.mAddVelDiv.get();
		mForwardVel += accel;
	} else {
		f32 normalY = mGroundPlane->getNormal().y;
		if (normalY >= mRunParams.mDecStartNrmY.get()) {
			mForwardVel -= mRunParams.mDecBrake.get();
			mForwardVel -= mYoshiParams.mDecBrake.get();
		}
	}

	if (mForwardVel < 0.0f)
		mForwardVel = 0.0f;

	s16 rotSp;
	if (isUpperPumpingStyle()) {
		s16 rotMin        = mDeParams.mPumpingRotSpMin.get();
		s16 rotMax        = mDeParams.mPumpingRotSpMax.get();
		f32 range         = rotMax - rotMin;
		f32 weightedRange = mForwardVel * range;
		rotSp             = 0.03125f * weightedRange + rotMin;
	} else {
		s16 rotMin        = mDeParams.mRunningRotSpMin.get();
		s16 rotMax        = mDeParams.mRunningRotSpMax.get();
		f32 range         = rotMax - rotMin;
		f32 weightedRange = mForwardVel * range;
		rotSp             = 0.03125f * weightedRange + rotMin;
	}

	if (onYoshi())
		rotSp = (s16)((f32)rotSp * mYoshiParams.mRotYoshiMult.get());

	if (checkFlag(MARIO_FLAG_FLUDD_EMITTING))
		rotSp = mRunParams.mDashRotSp.get();

	if (isRunningInWater()) {
		mForwardVel *= getRunningInWaterBrake();
	}

	s16 diff     = mIntendedYaw - mFaceAngle.y;
	mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);

	slopeProcess();
}

TMario::TSurfingParams* TMario::getSurfingParamsWater()
{
	switch (mSurfGessoType) {
	case SURF_GESSO_TYPE_YELLOW:
		return &mSurfingParamsWaterYellow;
	case SURF_GESSO_TYPE_GREEN:
		return &mSurfingParamsWaterGreen;
	default:
		return &mSurfingParamsWaterRed;
	}
}

TMario::TSurfingParams* TMario::getSurfingParamsGround()
{
	switch (mSurfGessoType) {
	case SURF_GESSO_TYPE_YELLOW:
		return &mSurfingParamsGroundYellow;
	case SURF_GESSO_TYPE_GREEN:
		return &mSurfingParamsGroundGreen;
	default:
		return &mSurfingParamsGroundRed;
	}
}

void TMario::doSurfing()
{
	f32 want, ratio;
	f32 rotMin, rotMax;
	f32 powMin, powMax;

	const TBGCheckData* below;
	gpMap->checkGround(mPosition.x, mPosition.y - mVel.y, mPosition.z, &below);

	if (below->isWaterSurface()) {
		rotMin = getSurfingParamsWater()->mRotMin.get();
		rotMax = getSurfingParamsWater()->mRotMax.get();
		powMin = getSurfingParamsWater()->mPowMin.get();
		powMax = getSurfingParamsWater()->mPowMax.get();
	} else {
		rotMin = getSurfingParamsGround()->mRotMin.get();
		rotMax = getSurfingParamsGround()->mRotMax.get();
		powMin = getSurfingParamsGround()->mPowMin.get();
		powMax = getSurfingParamsGround()->mPowMax.get();
	}

	want = 2.0f * mIntendedMag;
	if (want > powMax)
		want = powMax;
	if (want < powMin)
		want = powMin;

	if (mForwardVel <= 0.0f) {
		mForwardVel += 1.1f;
	} else if (mForwardVel <= want) {
		f32 accel;
		if (mGroundPlane->isWaterSurface())
			accel = getSurfingParamsWater()->mAccel.get();
		else
			accel = getSurfingParamsGround()->mAccel.get();
		f32 velIncrement = 1.1f - (mForwardVel / accel);
		mForwardVel += velIncrement;
	} else if (mGroundPlane->getNormal().y >= 0.95f) {
		mForwardVel -= 1.0f;
	}

	if (mForwardVel > powMax)
		mForwardVel = powMax;

	ratio        = (want - powMin) / (powMax - powMin);
	s16 rotSp    = ratio * (rotMax - rotMin) + rotMin;
	s16 diff     = mIntendedYaw - mFaceAngle.y;
	mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);
	slopeProcess();

	if (below->isWaterSurface())
		surfingEffect();
}

BOOL TMario::doBraking(f32 brake)
{
	BOOL zeroed = false;
	f32 v       = FConverge(mForwardVel, 0.0f, brake, brake);
	mForwardVel = v;
	if (v == 0.0f)
		zeroed = true;

	slopeProcess();
	return zeroed;
}

BOOL TMario::changePlayerWaiting()
{
	if (mStatusState == 1) {
		mFaceAngle.y = (s16)mStatusArg;
		return changePlayerStatus(MARIO_STATUS_UNKC400209, 0, false);
	}

	if (mStatusTimer > 240 && mForwardVel >= 16.0f) {
		f32 normalY = mGroundPlane->getNormal().y;
		if (normalY >= 0.17364818f)
			return changePlayerStatus(MARIO_STATUS_BRAKE, 0, false);
	}

	return changePlayerStatus(MARIO_STATUS_WALK_END, 0, false);
}

void TMario::doPushingAnimation(const Vec& vec)
{
	f32 dx = mPosition.x - vec.x;
	f32 dz = mPosition.z - vec.z;
	if (mForwardVel > 6.0f)
		setPlayerVelocity(6.0f);

	s16 wallAngle;
	s16 angDiff;
	if (mWallPlane != nullptr) {
		wallAngle = getWallAngle();
		angDiff   = wallAngle - mFaceAngle.y;
	}

	if (mWallPlane == nullptr || angDiff < -0x71C7 || angDiff > 0x71C7) {
		setAnimation(ANIM_PUSH, 1.0f);
		startVoice(MSD_SE_MV16_EXERT_CONT_01);
		return;
	}

	f32 rate = 2.0f * MsSqrtf(dx * dx + dz * dz);
	if (angDiff < 0)
		setAnimation(ANIM_SWLKR, rate);
	else
		setAnimation(ANIM_SWLKL, rate);

	mFaceAngle.x    = 0;
	mModelFaceAngle = wallAngle + 0x8000;
}

BOOL TMario::running()
{
	mStatusTimer++;

	if (isThrowStart())
		return 1;

	if (isRunningSlipStart())
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

	if (mInput & INPUT_UNK10)
		return changePlayerWaiting();

	if (checkFlag(MARIO_FLAG_FLUDD_EMITTING) && (mInput & INPUT_A_PRESSED)
	    && mForwardVel > mDeParams.mDashMax.get() - 1.0f)
		return changePlayerJumping(MARIO_STATUS_BROAD_JUMP, 0);

	if (mInput & INPUT_A_PRESSED)
		return changePlayerTriJump();

	if (!onYoshi() && (mInput & INPUT_ACTION_PRESSED)) {
		if (changePlayerCatching())
			return 1;
		changePlayerStatus(MARIO_STATUS_TAKE_POSE, 0, false);
	}

	if (mInput & INPUT_IDLE)
		return changePlayerWaiting();

	if (isRunningTurnning() && mForwardVel >= mRunParams.mTurnNeedSp.get()) {
		emitParticle(PARTICLE_MS_MARIWALK1_A, mFaceAngle.y + 0x8000);
		emitParticle(PARTICLE_MS_MARIWALK1_C, mFaceAngle.y + 0x8000);
		emitParticle(PARTICLE_MS_MARIWALK1_B, mFaceAngle.y + 0x8000);
		return changePlayerStatus(MARIO_STATUS_TURN, 0, false);
	}

	if (canSquat()) {
		setPlayerVelocity(0.0f);
		return changePlayerStatus(MARIO_STATUS_SQUAT, 0, false);
	}

	if (rocketCheck()) {
		unk314 = mGroundHeight + mWaterGun->getParams()->mHHoverHeight.get();
		return changePlayerStatus(MARIO_STATUS_ROCKET, 0, false);
	}

	mStatusState                  = 0;
	JGeometry::TVec3<f32> prevPos = mPosition;
	doRunning();
	setNormalAttackArea();

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
		setAnimation(ANIM_LAND, 1.0f);
		break;
	case 1:
		doRunningAnimation();
		break;
	case 2:
		if (onYoshi()) {
			setPlayerVelocity(0.0f);
			break;
		}

		if (!checkFlag(MARIO_FLAG_VISIBLE)) {
			if (mForwardVel > mDeParams.mClashSpeed.get()) {
				emitParticle(PARTICLE_MS_DMG_C);
				return changePlayerDropping(MARIO_STATUS_JUMP_SHORT_BACK_DOWN,
				                            0);
			}

			if (mInput & INPUT_A_PRESSED) {
				f32 checkY = mPosition.y + mDeParams.mJumpWallHeight.get();
				if (gpMap->isTouchedOneWall(mPosition.x, checkY, mPosition.z,
				                            50.0f)
				    == true) {
					mVel.y = 52.0f;
					mFaceAngle.y += 0x8000;
					setPlayerVelocity(50.0f);
					return changePlayerStatus(MARIO_STATUS_WALL_JUMP, 0, false);
				}
			}

			if (mWallPlane != nullptr && mWallPlane->isFence()) {
				mFaceAngle.y = matan(mWallPlane->getNormal().z,
				                     mWallPlane->getNormal().x)
				               + 0x8000;
				mModelFaceAngle = mFaceAngle.y;
				return changePlayerStatus(MARIO_STATUS_FENCE_CATCH, 0, false);
			}

			doPushingAnimation(prevPos);
			mDashTimer = 0;
			offFlag(MARIO_FLAG_FLUDD_EMITTING);
		}
		break;
	}

	checkDescent();
	if (checkFlag(MARIO_FLAG_FLUDD_EMITTING)) {
		setPlayerVelocity(mDeParams.mDashMax.get());
		startSoundActor(MSD_SE_PO_SPREAD);
	}
	return 0;
}

BOOL TMario::rotating()
{
	if (mInput & INPUT_A_PRESSED) {
		if (mStatus == MARIO_STATUS_ROTATE_L)
			return changePlayerStatus(MARIO_STATUS_RIGHT_ROTATE_JUMP, 0, false);
		else
			return changePlayerStatus(MARIO_STATUS_LEFT_ROTATE_JUMP, 0, false);
	}

	setAnimation(ANIM_SPIN_P, 1.0f);
	emitRotateShootEffect();
	emitBlurSpinJump();

	mStatusTimer++;
	if (mStatusTimer > 0x78)
		return changePlayerStatus(MARIO_STATUS_WAIT, 0, false);

	doRunning();

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
		break;
	}

	if (mStatus == MARIO_STATUS_ROTATE_L)
		mModelFaceAngle = mStatusTimer * 4096;
	else
		mModelFaceAngle = mStatusTimer * -4096;

	return 0;
}

BOOL TMario::turnning()
{
	if (isThrowStart())
		return true;

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

	if (mInput & INPUT_A_PRESSED)
		return changePlayerJumping(MARIO_STATUS_U_TURN_JUMP, 0);

	if (considerRotateStart())
		return true;

	if (mInput & INPUT_IDLE)
		return changePlayerStatus(MARIO_STATUS_BRAKE, 0, false);

	if (!isRunningTurnning())
		return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	if (doBraking(4.0f))
		return changePlayerPower(8.0f, MARIO_STATUS_TURN_END, 0);

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
		break;
	}

	if (mForwardVel >= 18.0f) {
		setAnimation(ANIM_TURN, 1.0f);
	} else {
		setAnimation(ANIM_TRNED, 1.0f);
		if (isLast1AnimeFrame()) {
			if (mForwardVel > 0.0f)
				changePlayerPower(-mForwardVel, MARIO_STATUS_RUN, 0);
			else
				changePlayerPower(8.0f, MARIO_STATUS_RUN, 0);
		}
	}
	return 0;
}

BOOL TMario::turnEnd()
{
	if (isThrowStart())
		return true;

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

	if (mInput & INPUT_A_PRESSED)
		return changePlayerJumping(MARIO_STATUS_U_TURN_JUMP, 0);

	if (considerRotateStart())
		return true;

	doRunning();
	setAnimation(ANIM_TRNED, 1.0f);

	if (!walkProcess())
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	mFaceAngle.x = 0;
	mModelFaceAngle += 0x8000;
	return 0;
}

BOOL TMario::braking()
{
	if (!(mInput & INPUT_UNK10)
	    && (mInput
	        & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED | INPUT_OFF_GROUND
	           | INPUT_SLIP)))
		return checkAllMotions();

	if (doBraking(4.0f))
		return changePlayerStatus(MARIO_STATUS_BRAKE_END, 0, false);

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
		break;

	case 1:
		break;

	case 2:
		clashStandard(MARIO_STATUS_SHORT_BACK_DOWN, MARIO_STATUS_BRAKE_END);
		break;
	}
	setAnimation(ANIM_BRAKE, 1.0f);
	return 0;
}

BOOL TMario::surfing()
{
	setAnimation(ANIM_RIDE_SHELL, 1.0f);
	if (mStatusTimer != 0) {
		mStatusTimer--;
		return 0;
	}

	if (mInput & INPUT_A_PRESSED) {
		mPosition.y += 1.0f;
		return changePlayerStatus(MARIO_STATUS_SURF_JUMP, 0, false);
	}

	doSurfing();
	walkProcess();

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_SURF_FALL, 0, false);
		break;
	case 2: {
		if (mWallPlane == nullptr) {
			setPlayerVelocity(0.0f);
			loserExec();
			break;
		}

		s16 wallToFace
		    = matan(mWallPlane->getNormal().z, mWallPlane->getNormal().x)
		      - mFaceAngle.y;

		s16 maxAngle;
		f32 minSpeed;

		if (mGroundPlane->isWaterSurface()) {
			maxAngle = getSurfingParamsWater()->mClashAngle.get();
			minSpeed = getSurfingParamsWater()->mClashSpeed.get();
		} else {
			maxAngle = getSurfingParamsGround()->mClashAngle.get();
			minSpeed = getSurfingParamsGround()->mClashSpeed.get();
		}

		if ((wallToFace < -maxAngle || maxAngle < wallToFace)
		    && mForwardVel > minSpeed) {
			int damage = mDeParams.mHPMax.get();
			decHP(damage);
			BOOL ret = changePlayerStatus(MARIO_STATUS_JUMP_BACK_DOWN, 0, true);
			f32 reboundSpeed = 0.8f * -mForwardVel;
			mForwardVel      = reboundSpeed;
			mVel.y           = 50.0f;
#if !defined(VERSION_GMSJ01)
			SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_DAMAGE, 0, nullptr, 0);
#endif
			return ret;
		}
		setPlayerVelocity(0.0f);
		break;
	}
	}

	return 0;
}

BOOL TMario::toroccoing()
{
	soundTorocco();
	toroccoEffect();
	return 0;
}

BOOL TMario::walkEnd()
{
	if (!(mInput & INPUT_UNK10)) {
		if (isRunningSlipStart())
			return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

		if (mInput & INPUT_A_PRESSED)
			return changePlayerTriJump();

		if (mInput & INPUT_STICK_ACTIVE)
			return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

		if (mInput & INPUT_ACTION_PRESSED)
			return changePlayerStatus(MARIO_STATUS_TAKE_POSE, 0, false);
	}

	if (considerRotateStart())
		return true;

	if (doStopping())
		return changePlayerStatus(MARIO_STATUS_WAIT, 0, false);

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
		break;
	case 2:
		setPlayerVelocity(0.0f);
		break;
	}

	f32 rate = mForwardVel / 4.0f;
	if (rate < 0.1f)
		rate = 0.1f;
	setAnimation(ANIM_RUN1, rate);
	return 0;
}

BOOL TMario::speedSliding()
{
	s16 savedFace = mFaceAngle.y;

	if (doSliding(getSlideStopNormal()))
		return changePlayerStatus(MARIO_STATUS_SLIP_END, 0, false);

	slippingBasic(MARIO_STATUS_SLIP_END, MARIO_STATUS_SLIP_FALL, 0xF);
	mFaceAngle.y = savedFace;
	return 0;
}

BOOL TMario::fireDashing()
{
	if (mInput & INPUT_A_PRESSED)
		return changePlayerStatus(MARIO_STATUS_FIRE_JUMP, 0, false);

	if (mStatusTimer++ > 0xA0)
		return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	if (checkFlag(MARIO_FLAG_IN_ANY_WATER))
		return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	if (mForwardVel < 8.0f)
		mForwardVel = 8.0f;

	if (mForwardVel > 48.0f)
		mForwardVel = 48.0f;

	mForwardVel = FConverge(mForwardVel, 32.0f, 4.0f, 1.0f);
	if (mInput & INPUT_STICK_ACTIVE) {
		mFaceAngle.y
		    = mIntendedYaw
		      - IConverge((s16)(mIntendedYaw - mFaceAngle.y), 0, 0x600, 0x600);
	}
	slopeProcess();
	if (!walkProcess()) {
		changePlayerStatus(MARIO_STATUS_FIRE_LAND, 0, false);
	}
	setAnimation(ANIM_FIREJMP, 0.1f * (0.5f * mForwardVel));
	return 0;
}

void TMario::slippingBasic(int statusOnStop, int statusOnFall, int slipAnim)
{
	isForceSlip();
	if ((mInput & INPUT_A_PRESSED) && canSlipJump() == 1) {
		changePlayerStatus(MARIO_STATUS_JUMP, 0, false);
		return;
	}
	if (mInput & INPUT_ACTION_PRESSED) {
		mVel.y = 20.0f;
		changePlayerStatus(MARIO_STATUS_JUMP_CATCH, 1, false);
		return;
	}

	switch (walkProcess()) {
	case 0:
		changePlayerStatus(statusOnFall, 0, false);
		return;
	case 1:
		setAnimation(slipAnim, 1.0f);
		postureControl();
		frontSlipEffect();
		return;
	case 2:
		if (onYoshi()) {
			setPlayerVelocity(0.0f);
			return;
		}
		{
			f32 absVel = mForwardVel;
			if (absVel < 0.0f)
				absVel = -absVel;
			if (absVel > mDeParams.mClashSpeed.get())
				emitParticle(PARTICLE_MS_DMG_C);
		}
		if (isSlipStart()) {
			if (mWallPlane != nullptr) {
				s16 wallAng = matan(mWallPlane->getNormal().z,
				                    mWallPlane->getNormal().x);

				f32 newMag = MsSqrtf(mSlideVelX * mSlideVelX
				                     + mSlideVelZ * mSlideVelZ);
				newMag *= 0.9;
				if (newMag < 4.0f)
					newMag = 4.0f;

				unk9E  = (wallAng - (s16)(unk9E - wallAng)) + 0x8000;
				mVel.x = mSlideVelX = newMag * JMASSin(unk9E);
				mVel.z = mSlideVelZ = newMag * JMASCos(unk9E);
				u32 sndId           = SMSGetMSound()->getWallSound(
                    mWallPlane->getSoundMaterial(), mForwardVel);
				SMSGetMSound()->startSoundActor(sndId, &mPosition, 0, nullptr,
				                                0, 4);
			}
		} else {
			clashStandard(MARIO_STATUS_CATCH_DOWN, statusOnStop);
		}
		postureControl();
		return;
	}
}

BOOL TMario::slipForeCommon(int arg0, int arg1, int arg2, int arg3)
{
	if (mStatusTimer > 20 && canSlipJump()) {
		if (mInput & INPUT_A_PRESSED)
			return changePlayerJumping(arg1, 0);
	} else {
		mStatusTimer++;
	}

	if (doSliding(getSlideStopNormal()))
		return changePlayerStatus(arg0, 0, false);

	slippingBasic(arg0, arg2, arg3);
	return 0;
}

BOOL TMario::slipFore()
{
	return slipForeCommon(MARIO_STATUS_SLIP_END, MARIO_STATUS_JUMP,
	                      MARIO_STATUS_SLIP_FALL, 0x91);
}

BOOL TMario::slipBackCommon(int arg0, int arg1, int arg2)
{
	if (mStatusTimer > 20) {
		if (!(mInput & INPUT_SLIP) && (mInput & INPUT_A_PRESSED)
		    && canSlipJump())
			return changePlayerDropping(MARIO_STATUS_CATCH_STOP, 0);
	} else {
		mStatusTimer++;
	}

	if (doSliding(getSlideStopNormal()))
		return changePlayerStatus(arg0, 0, false);

	slippingBasic(arg0, arg1, arg2);
	return 0;
}

BOOL TMario::slipBack()
{
	return slipBackCommon(MARIO_STATUS_CATCH_LOST, MARIO_STATUS_LANDING, 0x89);
}

BOOL TMario::catching()
{
	if (!(mInput & INPUT_SLIP) && (mInput & INPUT_A_PRESSED)) {
		if (mForwardVel > mJumpParams.mRotBroadEnableV.get()) {
			return changePlayerStatus(MARIO_STATUS_ROTATE_BROAD_JUMP, 0, false);
		} else {
			return changePlayerStatus(MARIO_STATUS_CATCH_STOP, 0, false);
		}
	}

	bool nearGroundWaterParticle = checkFlag(MARIO_FLAG_RECENTLY_LEFT_WATER);
	if (nearGroundWaterParticle) {
		mStatusState = 1;
	}

	if (doSliding(getSlideStopCatch())) {
		setPlayerVelocity(0.0f);
		return changePlayerStatus(MARIO_STATUS_CATCH_LOST, 0, false);
	}

	slippingBasic(MARIO_STATUS_CATCH_LOST, MARIO_STATUS_LANDING, 0x88);

	SMSGetMSound()->startSoundActor(MSD_SE_MA_SLIP, &mPosition, 0, nullptr, 0,
	                                4);

	if (getMotionFrameCtrl().getFrame() > 50.0f)
		getMotionFrameCtrl().setFrame(50.0f);

	return FALSE;
}

BOOL TMario::squatSlipping()
{
	setNormalAttackArea();

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP_FORE, 0, false);

	if (mInput & INPUT_A_PRESSED)
		return changePlayerJumping(MARIO_STATUS_JUMP, 0);

	if (mInput & INPUT_UNK10)
		return changePlayerStatus(MARIO_STATUS_BRAKE, 0, false);

	return slipForeCommon(MARIO_STATUS_SQUAT, MARIO_STATUS_JUMP,
	                      MARIO_STATUS_LANDING, 0x97);
}

BOOL TMario::oilRun()
{
	if (mInput & INPUT_A_PRESSED) {
		setPlayerVelocity(0.0f);
		return changePlayerJumping(MARIO_STATUS_JUMP, 0);
	}

	if (mInput & INPUT_ACTION_PRESSED) {
		mVel.y = 20.0f;
		return changePlayerStatus(MARIO_STATUS_JUMP_CATCH, 1, false);
	}

	if (-1.0f < mVel.x && mVel.x < 1.0f) {
		if (-1.0f < mVel.z && mVel.z < 1.0f) {
			setPlayerVelocity(0.0f);
			return changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
		}
	}

	gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z,
	                     mDirtyParams.mPolSizeRun.get());

	// probably still fake, f32 cast makes no sense
	s16 rotSp    = (f32)mDirtyParams.mSlipRotate.get();
	s16 diff     = mIntendedYaw - mFaceAngle.y;
	mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);

	mVel.x
	    += mIntendedMag * JMASSin(mFaceAngle.y) * mDirtyParams.mSlipRunSp.get();
	mVel.z
	    += mIntendedMag * JMASCos(mFaceAngle.y) * mDirtyParams.mSlipRunSp.get();
	mDirtyTimer--;
	if (mDirtyTimer <= 0) {
		mDirtyTimer = 0;
		mOilBrake   = 0.0f;
	}
	mVel.x *= mOilBrake;
	mVel.z *= mOilBrake;
	mForwardVel = 0.0f;
	mSlideVelX  = 0.0f;
	mSlideVelZ  = 0.0f;
	if (mIntendedMag == 0.0f) {
		if (mInput & INPUT_B_HELD) {
			setAnimation(ANIM_SQWAT, 0.5f);
		} else {
			setAnimation(ANIM_WAIT, 0.5f);
		}
	} else {
		f32 rate = 0.5f * mIntendedMag * mDirtyParams.mSlipAnmSpeed.get();
		setAnimation(ANIM_RUN2, rate);
		startVoiceIfNoVoice(MSD_SE_MV28_SPRISE_SMALL_01);
		SMSGetMSound()->startSoundActor(MSD_SE_MA_SLIP_POLLUT, &mPosition, 0,
		                                nullptr, 0, 4);
	}

	switch (walkProcess()) {
	case 0:
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
	case 1:
	case 2:
		break;
	}

	return 0;
}

BOOL TMario::oilSlip()
{
	if (mInput & INPUT_A_PRESSED) {
		setPlayerVelocity(0.0f);
		return changePlayerJumping(MARIO_STATUS_JUMP, 0);
	}

	// probably still fake, f32 cast makes no sense
	s16 rotSp    = (f32)mDirtyParams.mSlipCatchRotate.get();
	s16 diff     = mIntendedYaw - mFaceAngle.y;
	mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);

	mDirtyTimer--;
	if (mDirtyTimer <= 0) {
		mDirtyTimer = 0;
		mOilBrake   = 0.0f;
		changePlayerStatus(MARIO_STATUS_CATCH, 0, false);
	}

	gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z,
	                     mDirtyParams.mPolSizeSlip.get());
	SMSGetMSound()->startSoundActor(MSD_SE_MA_SLIP_POLLUT_CP, &mPosition, 0,
	                                nullptr, 0, 4);

	s16 angleDiff = mFaceAngle.y - mIntendedYaw;
	mForwardVel
	    += mIntendedMag * JMASCos(angleDiff) * mDirtyParams.mSlipCatchSp.get();
	mForwardVel *= mOilBrake;
	setPlayerVelocity(mForwardVel);

	if (-1.0f < mForwardVel && mForwardVel < 1.0f) {
		setPlayerVelocity(0.0f);
		return changePlayerStatus(MARIO_STATUS_CATCH_LOST, 0, false);
	}

	switch (walkProcess()) {
	case 0:
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);

	case 1:
	case 2:
	default:
		if (getMotionFrameCtrl().getFrame() > 50.0f)
			getMotionFrameCtrl().setFrame(50.0f);
		return 0;
	}
}

BOOL TMario::oilSlope()
{
	mDirtyTimer--;
	if (mDirtyTimer <= 0) {
		mDirtyTimer = 0;
		mOilBrake   = 0.0f;
		changePlayerStatus(MARIO_STATUS_CATCH, 0, false);
	}
	gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z,
	                     mDirtyParams.mPolSizeSlip.get());
	return slipBackCommon(MARIO_STATUS_CATCH_LOST, MARIO_STATUS_LANDING, 0x89);
}

f32 TMario::downingCommon(int anim, f32 limit, int arg2)
{
	f32 animRate = setAnimation(anim, 1.0f);
	if (animRate < limit) {
		doSlipping(0.96f);
	} else {
		if (mForwardVel >= 0.0f)
			setPlayerVelocity(0.1f);
		else
			setPlayerVelocity(-0.1f);
	}

	if (!walkProcess()) {
		if (mForwardVel >= 0.0f)
			changePlayerStatus(MARIO_STATUS_JUMP_SHORT_FORE_DOWN, arg2, false);
		else
			changePlayerStatus(MARIO_STATUS_JUMP_SHORT_BACK_DOWN, arg2, false);

	} else if (isLast1AnimeFrame()) {
		changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	}

	return animRate;
}

BOOL TMario::backDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(1, 86.0f, mStatusArg);
	return 0;
}

BOOL TMario::foreDown()
{

	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SDWNF, 42.0f, mStatusArg);
	return 0;
}

BOOL TMario::shortBackDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SDOWN, 88.0f, mStatusArg);
	return 0;
}

BOOL TMario::shortForeDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SHFDN, 80.0f, mStatusArg);
	return 0;
}

BOOL TMario::safeBackDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SFBDN, 200.0f, mStatusArg);
	return 0;
}

BOOL TMario::safeForeDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SFFDN, 100.0f, mStatusArg);
	return 0;
}

BOOL TMario::catchDown()
{
	if (mStatusTimer == 0) {
		mStatusTimer++;
		emitParticle(PARTICLE_MS_DMG_C);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
	}
	downingCommon(ANIM_SLDWN, 128.0f, mStatusArg);
	return 0;
}

BOOL TMario::loserDown()
{
	doSlipping(0.9f);

	setAnimation(ANIM_DIE, 1.0f);
	switch (mStatusState) {
	case 0:
		startVoice(MSD_SE_MV08A_DOWN_01);
		mStatusState++;
		break;
	case 1:
		if (!SMSGetMSound()->checkMarioVoicePlaying(MSVoiceStatus_Mario)) {
			mStatusTimer = 0;
			mStatusState++;
		}
		break;
	case 2:
		if (mStatusTimer++ > 60)
			mStatusState++;
		break;
	case 3:
		startVoice(MSD_SE_MV08B_DOWN_REACT_01);
		mStatusState++;
		break;
	case 4:
		break;
	}

	return 0;
}

BOOL TMario::jumpSlipCommon(s16 anim, u32 status)
{
	if (mInput & INPUT_STICK_ACTIVE) {
		doSlipping(0.98f);
	} else {
		if (mForwardVel >= 16.0f) {
			doBraking(4.0f);
		} else {
			mVel.y = 0.0f;
		}
	}
	BOOL wp = walkProcess();
	switch (wp) {
	case 0:
		changePlayerStatus(status, 0, false);
		break;
	case 2:
		setAnimation(ANIM_PUSH, 1.0f);
		break;
	}
	setAnimation(anim, 1.0f);
	return wp;
}

BOOL TMario::jumpSlipEvents(JumpSlipRecord* rec)
{
	if (mInput & INPUT_UNK10)
		return changePlayerStatus(rec->mEndStatus, 0, false);

	mStatusTimer++;

	if (mStatusTimer >= rec->mMaxTimer)
		return changePlayerStatus(rec->mEndStatus, 0, false);

	if (mInput & INPUT_A_PRESSED) {
		if (rec->mJumpStatus == MARIO_STATUS_SECOND_JUMP)
			if (mForwardVel >= mJumpParams.mSecJumpEnableSp.get())
				return changePlayerJumping(MARIO_STATUS_SECOND_JUMP, 0);

		if (rec->mJumpStatus == MARIO_STATUS_ULTRA_JUMP)
			if (mForwardVel >= mJumpParams.mTriJumpEnableSp.get())
				return changePlayerJumping(MARIO_STATUS_ULTRA_JUMP, 0);

		return changePlayerJumping(MARIO_STATUS_JUMP, 0);
	}

	if (mInput & INPUT_ACTION_PRESSED) {
		mVel.y = 20.0f;
		return changePlayerStatus(MARIO_STATUS_JUMP_CATCH, 1, false);
	}

	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(rec->unkC, 0, false);

	return 0;
}

BOOL TMario::jumpSlip()
{
	static TMario::JumpSlipRecord param
	    = { 0x10, MARIO_STATUS_JUMP_END, MARIO_STATUS_SECOND_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	jumpSlipCommon(ANIM_JMPED, MARIO_STATUS_LANDING);

	return 0;
}

BOOL TMario::landSlip()
{
	static TMario::JumpSlipRecord param
	    = { 0x10, MARIO_STATUS_LAND_END, MARIO_STATUS_SECOND_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	jumpSlipCommon(ANIM_LAEND, MARIO_STATUS_LANDING);

	return 0;
}

BOOL TMario::secJumpSlip()
{
	static TMario::JumpSlipRecord param
	    = { 0x10, MARIO_STATUS_SEC_JUMP_END, MARIO_STATUS_ULTRA_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	jumpSlipCommon(ANIM_2JMED, MARIO_STATUS_LANDING);

	return 0;
}

BOOL TMario::uTurnJumpSlip()
{
	static TMario::JumpSlipRecord param
	    = { 0x10, MARIO_STATUS_U_TURN_JUMP_END, MARIO_STATUS_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	if (jumpSlipCommon(ANIM_TJMP2, MARIO_STATUS_LANDING) != 2) {
		mFaceAngle.x = 0;
		mModelFaceAngle += 0x8000;
	}

	return 0;
}

BOOL TMario::ultraJumpSlip()
{
	static TMario::JumpSlipRecord param
	    = { 0x04, MARIO_STATUS_ULTRA_JUMP_END, MARIO_STATUS_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	jumpSlipCommon(0xC0, MARIO_STATUS_LANDING);

	return 0;
}

BOOL TMario::broadJumpSlip()
{
	if (!(mInput & INPUT_B_HELD))
		mInput &= ~INPUT_A_PRESSED;

	static TMario::JumpSlipRecord param
	    = { 0x18, MARIO_STATUS_BROAD_JUMP_END, MARIO_STATUS_BROAD_JUMP,
		    MARIO_STATUS_LANDING, MARIO_STATUS_SLIP };

	if (jumpSlipEvents(&param))
		return 1;

	jumpSlipCommon(ANIM_SQWAT, MARIO_STATUS_LANDING);

	return 0;
}

BOOL TMario::moveMain()
{
	BOOL ret = 0;

	checkEnforceJump();
	checkReturn();

	if (checkStatusType(MARIO_STATUS_FLAG_SLIPPING)
	    && !checkStatusType(MARIO_STATUS_OIL_RUN)
	    && !checkStatusType(MARIO_STATUS_OIL_SLIP)) {
		SMSGetMSound()->startSoundActor(MSD_SE_MA_SLIP, &mPosition, 0, nullptr,
		                                0, 4);
	}

	switch (mStatus) {
	case MARIO_STATUS_RUN:
		ret = running();
		break;

	case MARIO_STATUS_ROTATE_L:
	case MARIO_STATUS_ROTATE_R:
		ret = rotating();
		break;

	case MARIO_STATUS_TURN:
		ret = turnning();
		break;

	case MARIO_STATUS_TURN_END:
		ret = turnEnd();
		break;

	case MARIO_STATUS_BRAKE:
		ret = braking();
		break;

	case MARIO_STATUS_SURF:
		ret = surfing();
		break;

	case MARIO_STATUS_TOROCCO:
		ret = toroccoing();
		break;

	case MARIO_STATUS_WALK_END:
		ret = walkEnd();
		break;

	case MARIO_STATUS_SPEED_SLIDING:
		ret = speedSliding();
		break;

	case MARIO_STATUS_FIRE_DASH:
		ret = fireDashing();
		break;

	case MARIO_STATUS_SLIP_FORE:
		ret = slipFore();
		break;

	case MARIO_STATUS_SLIP_BACK:
		ret = slipBack();
		break;

	case MARIO_STATUS_CATCH:
		ret = catching();
		break;

	case MARIO_STATUS_SQUAT_SLIP:
		ret = squatSlipping();
		break;

	case MARIO_STATUS_OIL_RUN:
		ret = oilRun();
		break;

	case MARIO_STATUS_OIL_SLIP:
		ret = oilSlip();
		break;

	case MARIO_STATUS_OIL_SLOPE:
		ret = oilSlope();
		break;

	case MARIO_STATUS_BACK_DOWN:
		ret = backDown();
		break;

	case MARIO_STATUS_FORE_DOWN:
		ret = foreDown();
		break;

	case MARIO_STATUS_SHORT_BACK_DOWN:
		ret = shortBackDown();
		break;

	case MARIO_STATUS_SHORT_FORE_DOWN:
		ret = shortForeDown();
		break;

	case MARIO_STATUS_SAFE_BACK_DOWN:
		ret = safeBackDown();
		break;

	case MARIO_STATUS_SAFE_FORE_DOWN:
		ret = safeForeDown();
		break;

	case MARIO_STATUS_CATCH_DOWN:
		ret = catchDown();
		break;

	case MARIO_STATUS_LOSER_DOWN:
		ret = loserDown();
		break;

	case MARIO_STATUS_JUMP_SLIP:
		ret = jumpSlip();
		break;

	case MARIO_STATUS_LAND_SLIP:
		ret = landSlip();
		break;

	case MARIO_STATUS_SEC_JUMP_SLIP:
		ret = secJumpSlip();
		break;

	case MARIO_STATUS_U_TURN_JUMP_SLIP:
		ret = uTurnJumpSlip();
		break;

	case MARIO_STATUS_ULTRA_JUMP_SLIP:
		ret = ultraJumpSlip();
		break;

	case MARIO_STATUS_BROAD_JUMP_SLIP:
		ret = broadJumpSlip();
		break;
	}

	return ret;
}
