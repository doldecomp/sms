#include <Player/Mario.hpp>
#include <Player/Yoshi.hpp>
#include <M3DUtil/MActor.hpp>
#include <Player/WaterGun.hpp>
#include <System/MarDirector.hpp>
#include <System/MarioGamePad.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <M3DUtil/M3UModelMario.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

BOOL TMario::startTalking()
{
	if (mGroundPlane->isLegal()) {
		mPosition.y = 1.0f + mGroundHeight;
		changePlayerStatus(MARIO_STATUS_READ_BILLBOARD, 0, true);
		return 1;
	}
	return 0;
}

bool TMario::canSleep()
{
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER) != false)
		return false;

	f32 dist   = mDeParams.mSleepingCheckDist.get();
	f32 height = mDeParams.mSleepingCheckHeight.get();
	f32 groundY;
	const TBGCheckData* gnd;

	groundY = gpMap->checkGround(mPosition.x - dist, mPosition.y + 30.0f,
	                             mPosition.z, &gnd);
	if (groundY < mGroundHeight - height || mGroundHeight + height < groundY)
		return false;

	groundY = gpMap->checkGround(mPosition.x + dist, mPosition.y + 30.0f,
	                             mPosition.z, &gnd);
	if (groundY < mGroundHeight - height || mGroundHeight + height < groundY)
		return false;

	groundY = gpMap->checkGround(mPosition.x, mPosition.y + 30.0f,
	                             mPosition.z - dist, &gnd);
	if (groundY < mGroundHeight - height || mGroundHeight + height < groundY)
		return false;

	groundY = gpMap->checkGround(mPosition.x, mPosition.y + 30.0f,
	                             mPosition.z + dist, &gnd);
	if (groundY < mGroundHeight - height || mGroundHeight + height < groundY)
		return false;

	if (gpMap->isTouchedOneWall(mPosition.x, mPosition.y + 30.0f, mPosition.z,
	                            80.0f))
		return false;

	return true;
}

BOOL TMario::canPut()
{
	if (gpMap->isTouchedOneWall(mPosition.x + 100.0f * JMASSin(mFaceAngle.y),
	                            10.0f + mPosition.y,
	                            mPosition.z + 100.0f * JMASCos(mFaceAngle.y),
	                            mHeldObject->getDamageRadius()))
		return 0;

	if (gpMap->isTouchedOneWall(mPosition.x, 10.0f + mPosition.y, mPosition.z,
	                            mHeldObject->getDamageRadius()))
		return 0;
	return 1;
}

void TMario::checkPutStart()
{
	if (THitActor* held = getHeldObject()) {
		if (mInput & INPUT_B_PRESSED ? true : false) {
			switch (held->getActorType()) {
			case ACTOR_TYPE_MARIO:
				changePlayerStatus(MARIO_STATUS_PITCHING, 0, false);
				break;

			default:
				if (canPut())
					changePlayerStatus(MARIO_STATUS_PUTTING, 0, false);
				break;
			}
		}
	}
}

BOOL TMario::waitingCommonEvents()
{
	if (mInput & INPUT_A_PRESSED) {
		if (considerRotateJumpStart())
			return 1;
		return changePlayerJumping(MARIO_STATUS_JUMP, 0);
	}

	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);
	if (mInput & INPUT_UNK10)
		return changePlayerStatus(MARIO_STATUS_UNKC000227, 0, false);

	if (mInput & INPUT_STICK_ACTIVE) {
		s16 diff     = mIntendedYaw - mFaceAngle.y;
		s16 rotSp    = mDeParams.mWaitingRotSp.get();
		mFaceAngle.y = mIntendedYaw - IConverge(diff, 0, rotSp, rotSp);
		if (mIntendedMag > mControllerParams.mStartToWalkLevel.get()) {
			emitSmoke(mFaceAngle.y);
			return changePlayerStatus(MARIO_STATUS_RUN, 0, false);
		}
	}

	if (checkFlag(MARIO_FLAG_FLUDD_EMITTING))
		return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	if (canSquat()) {
		mForwardVel = 0.0f;
		return changePlayerStatus(MARIO_STATUS_SQUAT, 0, false);
	}

	if (mInput & INPUT_ACTION_PRESSED)
		return changePlayerStatus(MARIO_STATUS_TAKE_POSE, 0, false);

	if (rocketCheck()) {
		unk314 = mGroundHeight + mWaterGun->getParams()->mHHoverHeight.get();
		return changePlayerStatus(MARIO_STATUS_ROCKET, 0, false);
	}

	if (considerRotateStart())
		return 1;
	return 0;
}

void TMario::stopCommon(int anim_id, int status_on_end)
{
	waitProcess();
	setAnimation(anim_id, 1.0f);
	if (onYoshi() && mYoshi->getMActor()->curAnmEndsNext()) {
		changePlayerStatus(status_on_end, 0, false);
	} else if (isLast1AnimeFrame()) {
		changePlayerStatus(status_on_end, 0, false);
	}
}

void TMario::changeMontemanWaitingAnim()
{
	if (mStatus != MARIO_STATUS_WAIT)
		return;
	mStatusState |= 0x2;
}

BOOL TMario::waiting()
{
	if (waitingCommonEvents())
		return 1;

	if (isMario() && isUpperState(UPPER_STATE_IDLE) != false && canSleep()
	    && mAnimationId == ANIM_WAIT && isAnimeLoopOrStop()
	    && mGroundPlane != nullptr && mGroundPlane->getNormal().y > 0.99f) {
		mStatusTimer += 1;
		if (mStatusTimer >= 10)
			return changePlayerStatus(MARIO_STATUS_SLEEPY, 0, false);
	}

	if (mStatusState & 0x2) {
		setAnimation(ANIM_MONTEMAN_WAIT, 1.0f);
	} else if (SMSGetMarDirector()->isInnerDemoModeNow()) {
		setAnimation(ANIM_T_WAIT, 1.0f);
	} else if (isSinking()) {
		setAnimation(ANIM_SINKING, 1.0f);
	} else if (mUpperState == UPPER_STATE_IDLE
	           && (mPrevStatus == MARIO_STATUS_BRAKE_END
	               || checkFlag(MARIO_FLAG_UNK_20) != false)
	           && !(mStatusState & 0x1)) {
		setAnimation(ANIM_HOT_WAIT, 1.0f);
		if (mModel->getFrameCtrl(0).checkPass(138.0f))
			emitSweat(mFaceAngle.y - 0x4000);
		if (isLast1AnimeFrame())
			mStatusState |= 0x1;
	} else if (mHealth <= 3) {
		if (mAnimationId != ANIM_DAMAGE_WAIT
		    && mAnimationId != ANIM_DAMAGE_WAIT_START) {
			setAnimation(ANIM_DAMAGE_WAIT_START, 1.0f);
		} else {
			if (mAnimationId == ANIM_DAMAGE_WAIT_START && isLast1AnimeFrame())
				setAnimation(ANIM_DAMAGE_WAIT, 1.0f);
		}
	} else if (mIntendedMag == 0.0f) {
		setAnimation(ANIM_WAIT, 1.0f);
	} else {
		setAnimation(ANIM_PIVOT, 1.0f);
	}

	waitProcess();
	return 0;
}

BOOL TMario::sleepily()
{
	if (waitingCommonEvents())
		return 1;

	if (unk108->mAnalogR > 0.0f || unk108->mAnalogL > 0.0f)
		changePlayerStatus(MARIO_STATUS_WAIT, 0, false);

	if (mStatusState == 3)
		return changePlayerStatus(MARIO_STATUS_SLEEP, 0, false);

	switch (mStatusState) {
	case 0:
		setAnimation(ANIM_BELT_UP, 1.0f);
		break;
	case 1:
		setAnimation(ANIM_YAWN, 1.0f);
		break;
	case 2:
		setAnimation(ANIM_SIT, 1.0f);
		break;
	}

	if (isLast1AnimeFrame())
		mStatusState += 1;

	waitProcess();
	return 0;
}

BOOL TMario::sleeping()
{
	if ((mInput
	     & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED | INPUT_OFF_GROUND | INPUT_SLIP
	        | INPUT_UNK10 | INPUT_UNK400 | INPUT_B_PRESSED
	        | INPUT_ACTION_PRESSED))
	    || unk108->mAnalogR > 0.0f || unk108->mAnalogL > 0.0f) {
#ifdef VERSION_GMSP01
		if (mStatusState == 0)
			startVoice(MSD_SE_MV12_REACT_03);
		else
			startVoice(MSD_SE_MV17_EXERT_REACT_02);
#else
		if (mStatusState == 0)
			startSoundActor(MSD_SE_MV12_REACT_03);
		else
			startSoundActor(MSD_SE_MV17_EXERT_REACT_02);
#endif
		return changePlayerStatus(MARIO_STATUS_WAKEUP, mStatusState, false);
	}

	waitProcess();
	if (checkUnk114(UNK114_FLAG_VISIBLE)) {
		unk1B4 = mPosition;
		sleepingEffect();
	}

	switch (mStatusState) {
	case 0:
		setAnimation(ANIM_SIT_WAIT, 1.0f);
		if (isLast1AnimeFrame()) {
			if (++mStatusTimer > 0x28)
				mStatusState += 1;
		}
		break;
	case 1:
		setAnimation(ANIM_SLEEP, 1.0f);
		if (isLast1AnimeFrame())
			mStatusState += 1;
		break;
	case 2:
		setAnimation(ANIM_SLEEP_WAIT, 1.0f);
		break;
	}
	return 0;
}

BOOL TMario::wakeup()
{
	if (mInput & INPUT_OFF_GROUND) {
		sleepingEffectKill();
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
	}

	if (mInput & INPUT_SLIP) {
		sleepingEffectKill();
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);
	}

	if (waitingCommonEvents()) {
		sleepingEffectKill();
		return 1;
	}

	waitProcess();
	setAnimation(mStatusArg == 0 ? ANIM_SIT_END : ANIM_SLEEP_END, 1.0f);

	if (isLast1AnimeFrame()) {
		sleepingEffectKill();
		return changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	}
	return 0;
}

void TMario::getSideWalkValues(E_SIDEWALK_TYPE* type, f32* val1, f32* val2)
{
	s16 diff = mIntendedYaw - mFaceAngle.y;
	f32 side = mIntendedMag * JMASSin(diff) * mRunParams.mPumpingSlideSp.get();

	if (side == 0.0f) {
		*type = SIDEWALK_TYPE_UNK0;
		*val1 = getMotionFrameCtrl().getRate();
	} else {
		f32 anmRate = side * mRunParams.mPumpingSlideAnmSp.get();
		if (anmRate < 0.0f)
			anmRate = -anmRate;
		*val1 = anmRate;
		if (diff > 0)
			*type = SIDEWALK_TYPE_UNK1;
		else
			*type = SIDEWALK_TYPE_UNK2;
	}
	*val2 = side;
}

BOOL TMario::squating()
{
	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

	if (mInput & INPUT_UNK10)
		return changePlayerStatus(MARIO_STATUS_SQUAT_STANDUP, 0, false);

	if (!(mInput & INPUT_B_HELD) && !(mInput & INPUT_R_OR_L_HELD))
		return changePlayerStatus(MARIO_STATUS_SQUAT_STANDUP, 0, false);

	if (mWaterGun == nullptr || !checkFlag(MARIO_FLAG_HAS_FLUDD))
		return changePlayerStatus(MARIO_STATUS_SQUAT_STANDUP, 0, false);

	if (mInput & INPUT_A_PRESSED) {
		if ((mGamePad->checkMeaning(TMarioGamePad::MEANING_R))
		    && mWaterGun != nullptr
		    && mWaterGun->getCurrentNozzleType() == TWaterGun::Spray) {
			rumbleStart(0x15, mMotorParams.mMotorHipDrop.get());
			return changePlayerStatus(MARIO_STATUS_BACK_JUMP, 0, false);
		}
	}

	TNozzleBase* currentNozzle = mWaterGun->getCurrentNozzle();
	if (currentNozzle->mRocketType.get() == 1 && mWaterGun->isEmitting()) {
		unk314 = mGroundHeight + mWaterGun->getParams()->mHHoverHeight.get();
		return changePlayerStatus(MARIO_STATUS_ROCKET, 0, false);
	}

	if (mGamePad->checkMeaning(TMarioGamePad::MEANING_L)) {
		E_SIDEWALK_TYPE type;
		f32 v1, v2;
		getSideWalkValues(&type, &v1, &v2);
		switch ((int)type) {
		case 0:
			setAnimation(ANIM_SQWAT, 1.0f);
			break;
		case 1:
			setAnimation(ANIM_SWLKL, v1);
			break;
		case 2:
			setAnimation(ANIM_SWLKR, v1);
			break;
		}

		mPosition.x += v2 * JMASCos(mFaceAngle.y);
		mPosition.z -= v2 * JMASSin(mFaceAngle.y);
	} else if (mGamePad->checkMeaning(TMarioGamePad::MEANING_R)) {
		f32 absH      = fabsf(mGamePad->getCompSPos(0, 0));
		bool positive = true;
		if (mGamePad->getCompSPos(0, 0) < 0.0f)
			positive = false;

		f32 mid    = mControllerParams.mSquatRotMidAnalog.get();
		f32 midVal = mControllerParams.mSquatRotMidValue.get();
		f32 rotAmt;
		if (absH < mid) {
			rotAmt = midVal * (absH / mid);
		} else {
			rotAmt = midVal + (1.0f - midVal) * ((absH - mid) / (1.0f - mid));
		}
		if (!positive)
			rotAmt = -rotAmt;
		mFaceAngle.y += (s16)(rotAmt * (f32)(-mDeParams.mWaitingRotSp.get()));
		setAnimation(ANIM_SQWAT, 1.0f);
	}

	waitProcess();
	return 0;
}

BOOL TMario::squatStart() { return 0; }

BOOL TMario::squatStandup()
{
	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);
	if (mInput & INPUT_A_PRESSED)
		return changePlayerStatus(MARIO_STATUS_JUMP, 0, false);
	if (mInput & INPUT_STICK_ACTIVE)
		return changePlayerStatus(MARIO_STATUS_RUN, 0, false);

	waitProcess();

	if (mStatus == MARIO_STATUS_THROWN_END)
		setAnimation(ANIM_THROWN_END, 1.0f);
	else
		setAnimation(ANIM_SQEND, 1.0f);

	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	return 0;
}

BOOL TMario::pullEnd()
{
	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, false);

	waitProcess();
	setAnimation(ANIM_HOLD_RETURN, 1.0f);
	if (isLast1AnimeFrame())
		changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	return 0;
}

BOOL TMario::jumpEndCommon(int anim, int status)
{
	waitProcess();
	setAnimation(anim, 1.0f);
	if (isLast1AnimeFrame())
		return changePlayerStatus(status, 0, false);
	return 0;
}

BOOL TMario::jumpEndEvents(u32 param_1)
{
	if (mInput & INPUT_UNK10)
		return changePlayerStatus(MARIO_STATUS_WAIT, 0, false);

	if (mInput & INPUT_A_PRESSED) {
		if (param_1 == 0)
			return changePlayerTriJump();
		return changePlayerJumping(param_1, 0);
	}
	if (mInput
	    & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED | INPUT_OFF_GROUND
	       | INPUT_SLIP))
		return checkAllMotions();
	return 0;
}

BOOL TMario::jumpEnd()
{
	if (jumpEndEvents(0))
		return 1;

	jumpEndCommon(ANIM_JMPED, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::secJumpEnd()
{
	if (jumpEndEvents(0))
		return 1;

	jumpEndCommon(ANIM_2JMED, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::landEnd()
{
	if (jumpEndEvents(0))
		return 1;

	jumpEndCommon(ANIM_LAEND, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::ultraJumpEnd()
{
	if (jumpEndEvents(MARIO_STATUS_JUMP))
		return 1;

	jumpEndCommon(ANIM_LAEND, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::uTurnJumpEnd()
{
	if (jumpEndEvents(0))
		return 1;

	jumpEndCommon(ANIM_TJMP2, MARIO_STATUS_WAIT);

	mFaceAngle.x = 0;
	mModelFaceAngle += 0x8000;
	return 0;
}

BOOL TMario::jumpThrowEnd()
{
	checkThrowObject();
	jumpEndCommon(ANIM_THROW, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::fireJumpEnd()
{
	mInput &= ~(INPUT_UNK10 | INPUT_B_PRESSED);
	if (jumpEndEvents(0))
		return 1;

	jumpEndCommon(ANIM_FJPEND, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::broadJumpEnd()
{
	mInput &= ~INPUT_B_PRESSED;
	if (jumpEndEvents(MARIO_STATUS_JUMP)) {
		if (mStatus == MARIO_STATUS_RUN)
			return changePlayerStatus(MARIO_STATUS_SQUAT_STANDUP, 0, false);
		else
			return 1;
	} else {
		jumpEndCommon(ANIM_SQWAT, MARIO_STATUS_SQUAT_STANDUP);
	}
	return 0;
}

BOOL TMario::hipAttackEnd()
{
	mStatusState = 1;
	if (mInput & INPUT_OFF_GROUND) {
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, false);
	} else if (mInput & INPUT_SLIP) {
		return changePlayerStatus(MARIO_STATUS_SLIP_FORE, 0, false);
	} else {
		jumpEndCommon(ANIM_HIPED, MARIO_STATUS_SLIP_END);
	}
	return 0;
}

BOOL TMario::brakeEnd()
{
	if ((mInput & INPUT_UNK10) == 0
	    && (mInput
	        & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED | INPUT_OFF_GROUND
	           | INPUT_SLIP)))
		return checkAllMotions();

	stopCommon(0x10, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::slipEnd()
{
	if (mInput
	    & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED | INPUT_OFF_GROUND
	       | INPUT_SLIP))
		return checkAllMotions();

	stopCommon(ANIM_SLPED, MARIO_STATUS_WAIT);
	return 0;
}

BOOL TMario::waitMain()
{
	int result = 0;

	checkEnforceJump();
	checkReturn();
	setNormalAttackArea();

	checkPutStart();

	switch (mStatus) {
	case MARIO_STATUS_WAIT:
		result = waiting();
		break;

	case MARIO_STATUS_SLEEPY:
		result = sleepily();
		break;

	case MARIO_STATUS_SLEEP:
		result = sleeping();
		break;

	case MARIO_STATUS_WAKEUP:
		result = wakeup();
		break;

	case MARIO_STATUS_SQUAT:
		result = squating();
		break;

	case MARIO_STATUS_SQUAT_START:
		result = squatStart();
		break;

	case MARIO_STATUS_THROWN_END:
	case MARIO_STATUS_SQUAT_STANDUP:
		result = squatStandup();
		break;

	case MARIO_STATUS_PULL_END:
		result = pullEnd();
		break;

	case MARIO_STATUS_JUMP_END:
		result = jumpEnd();
		break;

	case MARIO_STATUS_SEC_JUMP_END:
		result = secJumpEnd();
		break;

	case MARIO_STATUS_LAND_END:
		result = landEnd();
		break;

	case MARIO_STATUS_U_TURN_JUMP_END:
		result = uTurnJumpEnd();
		break;

	case MARIO_STATUS_JUMP_THROW_END:
		result = jumpThrowEnd();
		break;

	case MARIO_STATUS_FIRE_JUMP_END:
		result = fireJumpEnd();
		break;

	case MARIO_STATUS_ULTRA_JUMP_END:
		result = ultraJumpEnd();
		break;

	case MARIO_STATUS_BROAD_JUMP_END:
		result = broadJumpEnd();
		break;

	case MARIO_STATUS_HIP_ATTACK_END:
		result = hipAttackEnd();
		break;

	case MARIO_STATUS_BRAKE_END:
		result = brakeEnd();
		break;

	case MARIO_STATUS_SLIP_END:
		result = slipEnd();
		break;
	}

	return result;
}
