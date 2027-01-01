#include <Player/Mario.hpp>
#include <Player/Yoshi.hpp>
#include <System/MarioGamePad.hpp>
#include <JSystem/JMath.hpp>
#include <Strategic/LiveActor.hpp>
#include <System/MarDirector.hpp>
#include <System/StageUtil.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/EffectUtil.hpp>
#include <M3DUtil/M3UModelMario.hpp>
#include <MSound/MSound.hpp>
#include <MoveBG/Pool.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Map/MapCollisionData.hpp>
#include <Map/PollutionManager.hpp>
#include <Camera/CubeManagerBase.hpp>
#include <Player/MarioCap.hpp>
#include <Player/NozzleTurbo.hpp>
#include <macros.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <M3DUtil/MActorAnm.hpp>

f32 TMario::getJumpAccelControl() const
{
	if (isStatus(MARIO_STATUS_WIRE_JUMP))
		return mWireParams.mWireJumpAccelControl.get();

	return mJumpParams.mJumpAccelControl.get();
}

f32 TMario::getJumpSlideControl() const
{
	if (isStatus(MARIO_STATUS_WIRE_JUMP))
		return mWireParams.mWireJumpSlideControl.get();

	if (onYoshi() && mYoshi->isFlutterState(TYoshi::FLUTTER_STATE_ACTIVE))
		return mYoshiParams.mHoldOutSldCtrl.get();

	return mJumpParams.mJumpSlideControl.get();
}

bool TMario::canSquat() const
{
	BOOL hasFludd = checkFlag(MARIO_FLAG_HAS_FLUDD);
	if (hasFludd && mWaterGun) {
		BOOL rocket
		    = mWaterGun->checkCurrentNozzleRocketType(TWaterGun::Rocket);
		if (!rocket) {
			int nozzleType = mWaterGun->getCurrentNozzleType();
			if (nozzleType != TWaterGun::Turbo) {
				BOOL squatInput = !!(mInput & INPUT_R_OR_L_HELD);
				if (squatInput)
					return true;
			}
		}
	}
	return false;
}

bool TMario::isUnderWater() const
{
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER)
	    && mHeadPos.y < mWaterHeight - mSwimParams.mCanBreathDepth.get())
		return true;
	else
		return false;
}

bool TMario::isInvincible() const
{
	if (mInvincibilityFrames > 0)
		return true;

	BOOL talking = checkFlag(MARIO_FLAG_NPC_TALKING);
	if (talking)
		return true;

	if (mStatus == MARIO_STATUS_YOSHI_EJECT)
		return true;

	if (SMSGetMarDirector()->isInnerDemoModeNow()
	    || SMSGetMarDirector()->isTalkingDemoModeNow()
	    || SMSGetMarDirector()->isTalkModeNow()
	    || checkStatusType(MARIO_STATUS_FLAG_DEMO))
		return true;

	return false;
}

bool TMario::isWallInFront() const
{
	if (mWallPlane != nullptr) {
		s16 wallAngle = getWallAngle();
		s16 diff      = wallAngle - mFaceAngle.y;
		if (diff < -0x71C7 || diff > 0x71C7)
			return true;
	}
	return false;
}

void TMario::getRidingMtx(Mtx mtx)
{
	if (!unk2C0->getRootJointMtx())
		SMS_GetActorMtx(*unk2C0, mtx);
	else
		MTXCopy(*unk2C0->getRootJointMtx(), mtx);
}

bool TMario::isForceSlip()
{
	if (mGroundPlane->isUnk1())
		return true;

	if (mPollutionTypeStandingOn == POLLUTION_TYPE_SLIP) {
		if (checkFlag(MARIO_FLAG_DIRTY)) {
			if (mGroundPlane->getNormal().y < mDirtyParams.mSlopeAngle.get())
				return true;
		}
	}

	if (mGroundPlane->getNormal().y < mDeParams.mForceSlipAngle.get())
		return true;

	return false;
}

BOOL TMario::moveRequest(const JGeometry::TVec3<f32>& pos)
{
	JGeometry::TVec3<f32> offset = pos - mPosition;
	changePos(pos);

	unk160 += offset;
	mPrevPosition += offset;
	mWireStartPos += offset;
	mWireEndPos += offset;
	unk2A8 += offset;
	unk2BC += offset.y;
	mHeadMtx[0][3] += offset.x;
	mHeadMtx[1][3] += offset.y;
	mHeadMtx[2][3] += offset.z;
	unk1F0.mMtx[0][3] += offset.x;
	unk1F0.mMtx[1][3] += offset.y;
	unk1F0.mMtx[2][3] += offset.z;
	unk220[0][3] += offset.x;
	unk220[1][3] += offset.y;
	unk220[2][3] += offset.z;
	unk318[0][3] += offset.x;
	unk318[1][3] += offset.y;
	unk318[2][3] += offset.z;

	checkRideReCalc();

	return TRUE;
}

void TMario::warpRequest(const JGeometry::TVec3<f32>& pos, f32 angle)
{
	JGeometry::TVec3<f32> offset = pos - mPosition;
	moveRequest(pos);
	mFaceAngle.y    = (s16)DEG2SHORTANGLE(angle);
	mModelFaceAngle = mFaceAngle.y;
	gpCamera->addMoveCameraAndMario(offset);
	if (SMSGetMarDirector()->getCurrentStage() != 7)
		mGamePad->onNeutralMarioKey();
	changePlayerStatus(MARIO_STATUS_WAIT, 0, 1);
}

void TMario::flowMove(const JGeometry::TVec3<f32>& flow)
{
	if (checkStatusType(MARIO_STATUS_FLAG_SWIMMING) == true) {
		mPosition.x += flow.x;
		mPosition.y += flow.y;
		mPosition.z += flow.z;
	}
}

void TMario::windMove(const JGeometry::TVec3<f32>& wind)
{
	mPosition.x += wind.x;
	mPosition.y += wind.y;
	mPosition.z += wind.z;
}

f32 TMario::getGroundJumpPower() const
{
	return mGroundPlane ? 0.01f * mGroundPlane->getActiveJumpPower() : 0.0f;
}

BOOL TMario::onYoshi() const { return mYoshi != nullptr && mYoshi->onYoshi(); }

void TMario::addVelocity(f32 param_1)
{
	mForwardVel += param_1;
	if (mForwardVel > 99.0f)
		mForwardVel = 99.0f;
}

BOOL TMario::considerRotateJumpStart()
{
	int spC;

	if (checkStickRotate(&spC)) {
		switch (spC) {
		case 2:
			changePlayerStatus(MARIO_STATUS_RIGHT_ROTATE_JUMP, 0, 0);
			break;
		case 3:
			changePlayerStatus(MARIO_STATUS_LEFT_ROTATE_JUMP, 0, 0);
			break;
		}
		return 1;
	}

	return 0;
}

BOOL TMario::canBendBody()
{
	u32 act = mStatus & MARIO_STATUS_TYPE_AND_ID_MASK;
	if (act >= (MARIO_STATUS_HANGING & MARIO_STATUS_TYPE_AND_ID_MASK)
	    && act <= (MARIO_STATUS_HANG_JUMPING & MARIO_STATUS_TYPE_AND_ID_MASK))
		return FALSE;
	if (act >= (MARIO_STATUS_BAR_WAIT & MARIO_STATUS_TYPE_AND_ID_MASK)
	    && act <= (MARIO_STATUS_BAR_CLIMB & MARIO_STATUS_TYPE_AND_ID_MASK))
		return FALSE;
	return TRUE;
}

void TMario::isSpeedZero() { }

void TMario::changePos(const Vec& pos) { mPosition = pos; }

void TMario::setNormalAttackArea()
{
	setAttackRadius(mDeParams.mHoldRadius.get());
	setAttackHeight(mDeParams.mAttackHeight.get());
}

void TMario::setPlayerVelocity(f32 velocity)
{
	mForwardVel = velocity;
	mSlideVelX  = mForwardVel * JMASSin(mFaceAngle.y);
	mSlideVelZ  = mForwardVel * JMASCos(mFaceAngle.y);
	mVel.x      = mSlideVelX;
	mVel.z      = mSlideVelZ;
}

TBGCheckData* TMario::checkWallPlane(Vec* pos, f32 yOff, f32 radius)
{
	TBGCheckData* result = nullptr;
	f32 bestDist         = radius;

	TBGWallCheckRecord record(pos->x, pos->y + yOff, pos->z, radius, 4, 0);

	if (gpMap->isTouchedWallsAndMoveXZ(&record) == true) {
		for (int i = 0; i < record.getResultWallsNum(); i++) {
			TBGCheckData* wall = record.getResultWall(i);
			if (wall->getActor() == unk2C0) {
				result = wall;
				break;
			}

			const JGeometry::TVec3<f32>& normal = wall->getNormal();
			f32 dist = normal.x * pos->x + normal.y * pos->y + normal.z * pos->z
			           + wall->getPlaneDistance();
			if (dist < 0.0f)
				dist = -dist;
			if (dist < bestDist) {
				result   = wall;
				bestDist = dist;
			}
		}
	}

	pos->x = record.getCenter().x;
	pos->z = record.getCenter().z;
	return result;
}

f32 TMario::checkRoofPlane(const Vec& point, f32 yOff,
                           const TBGCheckData** outRoof)
{
	return gpMap->checkRoof(point.x, 80.0f + yOff, point.z, outRoof);
}

BOOL TMario::isFrontSlip(int param_1)
{
	int angle = mFaceAngle.y;
	if (param_1 != 0 && mForwardVel < 0.0f)
		angle += 0x8000;
	s16 diff = mSlopeAngle - angle;
	return diff > -0x4000 && diff < 0x4000;
}

BOOL TMario::isSlipStart()
{
	if (isForceSlip())
		return true;

	if (mGroundPlane->isSlider())
		return true;

	if (mGroundPlane->isUnk2() && mGroundPlane->getNormal().y < 0.8660254f)
		return true;

	if (mGroundPlane->isUnk3())
		return false;

	if (mGroundPlane->getNormal().y < mDeParams.mSlipStart.get())
		return true;

	return false;
}

BOOL TMario::canSlipJump()
{
	if (isForceSlip())
		return mSlipParamsAll.mJumpEnable.get();

	if (mGroundPlane->isSlider())
		return mSlipParamsAllSlider.mJumpEnable.get();

	if (mGroundPlane->isUnk2())
		return mSlipParams45.mJumpEnable.get();

	if (mGroundPlane->isWetGround()) {
		if (mGroundPlane->getNormal().y > 0.99f)
			return mSlipParamsWaterGround.mJumpEnable.get();
		else
			return mSlipParamsWaterSlope.mJumpEnable.get();
	}

	if (mGroundPlane->isUnk3())
		return true;

	return true;
}

f32 TMario::getSlideStopNormal()
{
	if (isForceSlip())
		return mSlipParamsAll.mSlideStopNormal.get();

	if (mGroundPlane->isSlider())
		return mSlipParamsAllSlider.mSlideStopNormal.get();

	if (mGroundPlane->isUnk2() && mGroundPlane->getNormal().y < 0.8660254f)
		return mSlipParams45.mSlideStopNormal.get();

	if (mGroundPlane->isWetGround() && mGroundPlane->getNormal().y > 0.99f)
		return mSlipParamsWaterGround.mSlideStopNormal.get();
	else
		return mSlipParamsWaterSlope.mSlideStopNormal.get();
}

f32 TMario::getSlideStopCatch()
{
	if (isForceSlip())
		return mSlipParamsAll.mSlideStopCatch.get();

	if (mGroundPlane->isSlider())
		return mSlipParamsAllSlider.mSlideStopCatch.get();

	if (mGroundPlane->isUnk2() && mGroundPlane->getNormal().y < 0.8660254f)
		return mSlipParams45.mSlideStopCatch.get();

	if (mGroundPlane->isWetGround()) {
		if (mGroundPlane->getNormal().y > 0.99f)
			return mSlipParamsWaterGround.mSlideStopCatch.get();
		else
			return mSlipParamsWaterSlope.mSlideStopCatch.get();
	}

	return mSlipParamsNormal.mSlideStopCatch.get();
}

void TMario::isSlipLimit() { }

BOOL TMario::isJumpMiss()
{
	if (isForceSlip())
		return mSlipParamsAll.mMissJump.get();

	if (mGroundPlane->isSlider())
		return mSlipParamsAllSlider.mMissJump.get();

	if (mGroundPlane->isUnk2() && mGroundPlane->getNormal().y < 0.8660254f)
		return mSlipParams45.mMissJump.get();

	if (mGroundPlane->isWetGround()) {
		if (mGroundPlane->getNormal().y > 0.99f)
			return mSlipParamsWaterGround.mMissJump.get();
		else
			return mSlipParamsWaterSlope.mMissJump.get();
	}

	return mSlipParamsNormal.mMissJump.get();
}

f32 TMario::checkPlayerAround(int angleOffset, f32 distance)
{
	const TBGCheckData* outPlane;

	f32 ox = distance * JMASSin(mFaceAngle.y + angleOffset);
	f32 oy = distance * JMASCos(mFaceAngle.y + angleOffset);

	return gpMap->checkGround(mPosition.x + ox, 100.0f + mPosition.y,
	                          mPosition.z + oy, &outPlane);
}

void TMario::isTurnStart() { }

void TMario::isTurnning() { }

void TMario::setMissJumping()
{
	mFaceAngle.x    = 0;
	mModelFaceAngle = mFaceAngle.y;
	if (mForwardVel > 0.0f) {
		s16 slopeAngle = mSlopeAngle + 0x8000;
		s16 angle      = mFaceAngle.y - slopeAngle;
		f32 x          = mForwardVel * JMASSin(angle);
		f32 z          = mForwardVel * JMASCos(angle) * 0.75f;
		setPlayerVelocity(MsSqrtf(x * x + z * z));
		mFaceAngle.y = slopeAngle + matan(z, x);
	}
	dropObject();
	changePlayerStatus(MARIO_STATUS_MISS_JUMP, 0, false);
}

void TMario::setPlayerJumpSpeed(f32 speed_mult, f32 force)
{
	mVel.y = (mForwardVel * speed_mult) + force;
}

u32 TMario::setStatusToJumping(u32 status, u32 arg)
{
	u32 nextStatus = status;
	f32 jumpMult   = 1.0f;

	unk2BC = mPosition.y;
	if (mFootPrintTimer > mDeParams.mFootPrintTimerMax.get() / 2)
		gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z,
		                     mDirtyParams.mPolSizeJump.get());

	switch (status) {
	case MARIO_STATUS_JUMP:
	case MARIO_STATUS_YOSHI_EJECT:
		setPlayerJumpSpeed(0.25f, 42.0f);
		mForwardVel *= 0.8f;

		if (!mGroundPlane->isIllegalData()) {
			if (mGroundPlane->isThing2()) {
				mVel.y     = 0.01f * mGroundPlane->getActiveJumpPower();
				nextStatus = MARIO_STATUS_FORCE_JUMP;
				break;
			} else if (mGroundPlane->isThing3()) {
				mVel.y += -unkBC + getGroundJumpPower();

				if (mGroundPlane->mActor != nullptr)
					((TLiveActor*)mGroundPlane->mActor)
					    ->receiveMessage(this, HIT_MESSAGE_TRAMPLE);

				startVoice(MSD_SE_MV24_JUMP_SPECIAL_01);
				nextStatus = MARIO_STATUS_FORCE_JUMP;
				break;
			}
		}

		if (isFeelDeep())
			startVoice(MSD_SE_MV19_JMP_PT_01);
		else
			startVoice(MSD_SE_MV21_JUMP_SMALL_01);
		break;

	case MARIO_STATUS_SECOND_JUMP:
		setPlayerJumpSpeed(mJumpParams.mSecJumpSpeedMult.get(),
		                   mJumpParams.mSecJumpForce.get());
		mForwardVel *= mJumpParams.mSecJumpXZMult.get();
		startVoice(MSD_SE_MV22_JUMP_MID_01);
		break;

	case MARIO_STATUS_ULTRA_JUMP:
		setPlayerJumpSpeed(mJumpParams.mUltraJumpSpeedMult.get(),
		                   mJumpParams.mUltraJumpForce.get());
		mForwardVel *= mJumpParams.mUltraJumpXZMult.get();
		startVoice(MSD_SE_MV23_JUMP_LARGE_01);
		break;

	case MARIO_STATUS_FORCE_JUMP:
		mVel.y = getGroundJumpPower();
		startVoice(MSD_SE_MV22_JUMP_MID_01);
		break;

	case MARIO_STATUS_LEFT_ROTATE_JUMP:
	case MARIO_STATUS_RIGHT_ROTATE_JUMP:
		setPlayerJumpSpeed(0.25f, mJumpParams.mRotateJumpForceY.get());
		mForwardVel *= 0.8f;
		startVoice(MSD_SE_MV23_JUMP_LARGE_01);
		break;

	case MARIO_STATUS_FIRE_JUMP:
		mVel.y      = 31.5f;
		mForwardVel = 8.0f;
		break;

	case MARIO_STATUS_SURF_JUMP: {
		startVoice(MSD_SE_MV21_JUMP_SMALL_01);

		const TBGCheckData* landingPlane;
		gpMap->checkGround(mPosition.x, mPosition.y, mPosition.z,
		                   &landingPlane);
		if (landingPlane->isWaterSurface()) {
			setPlayerJumpSpeed(mSurfingParamsWaterRed.mJumpXZRatio.get(),
			                   mSurfingParamsWaterRed.mJumpPow.get());
		} else {
			setPlayerJumpSpeed(mSurfingParamsGroundRed.mJumpXZRatio.get(),
			                   mSurfingParamsGroundRed.mJumpPow.get());
		}
		break;
	}

	case MARIO_STATUS_BACK_JUMP:
		mForwardVel = mJumpParams.mBackJumpForce.get();
		setPlayerJumpSpeed(0.0f, mJumpParams.mBackJumpForceY.get());
		startVoice(MSD_SE_MV23_JUMP_LARGE_01);
		break;

	case MARIO_STATUS_WALL_JUMP:
		setPlayerJumpSpeed(0.0f, 62.0f);
		mForwardVel = 24.0f;
		startVoice(MSD_SE_MV22_JUMP_MID_01);
		break;

	case MARIO_STATUS_U_TURN_JUMP:
		setPlayerJumpSpeed(0.0f, mJumpParams.mTurnJumpForce.get());
		mForwardVel  = 8.0f;
		mFaceAngle.y = mIntendedYaw;
		startVoice(MSD_SE_MV23_JUMP_LARGE_01);
		break;

	case MARIO_STATUS_MISS_JUMP:
		startVoice(MSD_SE_MV21_JUMP_SMALL_01);
		setPlayerJumpSpeed(0.25f, 42.0f);
		break;

	case MARIO_STATUS_THROWN_DOWN:
		break;

	case MARIO_STATUS_FIRE_DOWN:
		if (mStatusArg != 2) {
			mVel.y = mJumpParams.mFireDownForce.get();
			if (mStatusArg == 0)
				mForwardVel = -mJumpParams.mFireBackVelocity.get();
		}
		break;

	case MARIO_STATUS_JUMP_CATCH: {
		startVoice(MSD_SE_MV13_ACTION_SMALL_01);

		f32 jumpSpeed = 15.0f + mForwardVel;
		if (jumpSpeed > 48.0f)
			jumpSpeed = 48.0f;

		mForwardVel = jumpSpeed;
		mSlideVelX  = mForwardVel * JMASSin(mFaceAngle.y);
		mSlideVelZ  = mForwardVel * JMASCos(mFaceAngle.y);
		mVel.x      = mSlideVelX;
		mVel.z      = mSlideVelZ;
		break;
	}

	case MARIO_STATUS_BROAD_JUMP:
		startVoice(MSD_SE_MV22_JUMP_MID_01);
		mForwardVel = mJumpParams.mBroadJumpForce.get();
		mVel.y      = mJumpParams.mBroadJumpForceY.get();
		break;

	case MARIO_STATUS_ROTATE_BROAD_JUMP:
		startVoice(MSD_SE_MV22_JUMP_MID_01);
		mForwardVel = mJumpParams.mRotBroadJumpForce.get();
		mVel.y      = mJumpParams.mRotBroadJumpForceY.get();
		break;

	case MARIO_STATUS_ROCKET: {
		if (mWaterGun != nullptr) {
			if (mWaterGun->getCurrentNozzleType() == TWaterGun::Rocket) {
				startVoice(MSD_SE_MV24_JUMP_SPECIAL_01);
				rocketEffectStart();
			}
			if (mWaterGun->getCurrentNozzleType() == TWaterGun::Turbo)
				startVoice(MSD_SE_MV15_EXERT_INST_01);
			if (mWaterGun->getCurrentNozzleType() == TWaterGun::Hover)
				startVoice(MSD_SE_MV21_JUMP_SMALL_01);
			setPlayerJumpSpeed(0.0f, 10.0f);
		}
		break;
	}

	case MARIO_STATUS_TRAMPLE:
		switch (mAnimationId) {
		case ANIM_STEP1:
		default:
			startVoice(MSD_SE_MV21_JUMP_SMALL_01);
			setPlayerJumpSpeed(0.25f, mDeParams.mTramplePowStep1.get());
			break;
		case ANIM_STEP2:
			startVoice(MSD_SE_MV22_JUMP_MID_01);
			setPlayerJumpSpeed(0.25f, mDeParams.mTramplePowStep2.get());
			break;
		case ANIM_STEP3:
			startVoice(MSD_SE_MV23_JUMP_LARGE_01);
			setPlayerJumpSpeed(0.25f, mDeParams.mTramplePowStep3.get());
			break;
		}
		mForwardVel *= 0.8f;
		break;

	case MARIO_STATUS_WIRE_JUMP:
		setPlayerJumpSpeed(0.25f, 42.0f);

		mForwardVel = 0.0f;
		mSlideVelX  = mForwardVel * JMASSin(mFaceAngle.y);
		mSlideVelZ  = mForwardVel * JMASCos(mFaceAngle.y);
		mVel.x      = mSlideVelX;
		mVel.z      = mSlideVelZ;

		startVoice(MSD_SE_MV23_JUMP_LARGE_01);
		break;

	case MARIO_STATUS_WIRE_ROLL_JUMP: {
		if (arg == 0) {
			f32 jumpPower = (f32)unkF6 * mWireParams.mJumpRate.get();
			mVel.y        = jumpPower * jumpMult * JMASSin(0xE000);
			mForwardVel   = jumpPower * jumpMult * -JMASCos(0xE000);
			setPlayerVelocity(mForwardVel);
		} else {
			f32 jumpPower = (f32)unkF6 * mWireParams.mJumpRate.get();
			mVel.y        = jumpPower * jumpMult * JMASSin(0x6000);
			mForwardVel   = jumpPower * jumpMult * -JMASCos(0x6000);
			setPlayerVelocity(mForwardVel);
		}
		startVoice(MSD_SE_MV24_JUMP_SPECIAL_01);
		break;
	}

	case MARIO_STATUS_PULL_JUMP:
		setPlayerJumpSpeed(0.0f, 42.0f);

		mForwardVel = 0.0f;
		mSlideVelX  = mForwardVel * JMASSin(mFaceAngle.y);
		mSlideVelZ  = mForwardVel * JMASCos(mFaceAngle.y);
		mVel.x      = mSlideVelX;
		mVel.z      = mSlideVelZ;

		startVoice(MSD_SE_MV21_JUMP_SMALL_01);
		break;
	}

	if (isSinking()) {
		f32 width = mGraffitoParams.mSinkJumpRateMax.get()
		            - mGraffitoParams.mSinkJumpRateMin.get();
		f32 scale
		    = width * getSinkRate() + mGraffitoParams.mSinkJumpRateMin.get();

		mVel.y *= scale;
		mForwardVel *= scale;
		mSinkTimer -= getSinkRate()
		              * (mGraffitoParams.mSinkTime.get()
		                 * mGraffitoParams.mSinkRecover.get());

		if (mSinkTimer < 0.0f)
			mSinkTimer = 0.0f;
	}

	if (onYoshi()) {
		mVel.y *= mYoshiParams.mJumpYoshiMult.get();
		mYoshi->readyFlutter();
	}

	unk104 = mPosition.y;
	if (nextStatus & MARIO_STATUS_FLAG_CONTROL_JUMP_HEIGHT)
		unk78 |= 0x100;
	else
		unk78 &= ~0x100;

	return nextStatus;
}

u32 TMario::setStatusToRunning(u32 status, u32)
{
	f32 mag = mIntendedMag <= 8.0f ? mIntendedMag : 8.0f;

	switch (status) {
	case MARIO_STATUS_RUN:
		if (0.0f <= mForwardVel && mForwardVel < mag)
			mForwardVel = mag;
		break;

	case MARIO_STATUS_SLIP:
		if (isFrontSlip(0))
			status = MARIO_STATUS_SLIP_FORE;
		else
			status = MARIO_STATUS_SLIP_BACK;
		startVoice(MSD_SE_MV27_SPRISE_01);
		break;
	}

	return status;
}

void TMario::throwMario(const JGeometry::TVec3<f32>& param_1, f32 param_2)
{
	JGeometry::TVec3<f32> tmp = param_1;
	if (tmp.squared() <= JGeometry::TUtil<f32>::epsilon())
		tmp.y = 1.0f;
	tmp.normalize();

	// TODO: fakematch, probably an inline?
	f32 z           = tmp.z;
	mFaceAngle.y    = matan(z, tmp.x) + 0x8000;
	mModelFaceAngle = mFaceAngle.y;
	mForwardVel     = param_2 * -std::sqrtf(tmp.x * tmp.x + z * z);
	mVel.y          = tmp.y * param_2;
}

int TMario::changePlayerStatus(u32 status, u32 arg, bool force)
{
	if (!force) {
		if (status == mStatus)
			return 0;
		if (checkStatusType(MARIO_STATUS_FLAG_DEMO))
			return 0;
	}

	if (mStatus == MARIO_STATUS_LOSER_DOWN)
		return 0;

	if (SMS_isDivingMap()) {
		if (status != MARIO_STATUS_TAKEN && status != MARIO_STATUS_DIVE
		    && status != MARIO_STATUS_WIN_DEMO)
			return 0;
	}

	switch (status & MARIO_STATUS_TYPE_MASK) {
	case MARIO_STATUS_TYPE_RUNNING:
		status = setStatusToRunning(status, arg);
		break;
	case MARIO_STATUS_TYPE_JUMPING:
		status = setStatusToJumping(status, arg);
		break;
	}

	mPrevStatus  = mStatus;
	mStatus      = status;
	mStatusArg   = arg;
	mStatusState = 0;
	mStatusTimer = 0;
	return 1;
}

BOOL TMario::changePlayerTriJump()
{
	if (isJumpMiss()) {
		setMissJumping();
	} else {
		if (considerRotateJumpStart())
			return 1;

		changePlayerStatus(MARIO_STATUS_JUMP, 0, false);
	}

	return 1;
}

int TMario::changePlayerJumping(u32 param_1, u32 param_2)
{
	if (isJumpMiss()) {
		setMissJumping();
	} else {
		if (considerRotateJumpStart())
			return 1;

		changePlayerStatus(param_1, param_2, false);
	}

	return 1;
}

int TMario::changePlayerDropping(u32 status, u32 arg)
{
	dropObject();
	return changePlayerStatus(status, arg, 0);
}

int TMario::checkAllMotions()
{
	if (mInput & INPUT_A_PRESSED) {
		if (considerRotateJumpStart())
			return 1;
		return changePlayerStatus(MARIO_STATUS_JUMP, 0, 0);
	}

	if (mInput & INPUT_OFF_GROUND)
		return changePlayerStatus(MARIO_STATUS_LANDING, 0, 0);

	if (mInput & INPUT_STICK_ACTIVE)
		return changePlayerStatus(MARIO_STATUS_RUN, 0, 0);

	if (mInput & INPUT_SLIP)
		return changePlayerStatus(MARIO_STATUS_SLIP, 0, 0);

	return 0;
}

void TMario::makeGraffitoDamage(const TMario::TEParams& params)
{
	mFloorHitActor.mPosition.x = mPosition.x + JMASSin(mFaceAngle.y);
	mFloorHitActor.mPosition.z = mPosition.z + JMASCos(mFaceAngle.y);

	damageExec(&mFloorHitActor, params.mDamage.get(), params.mDownType.get(),
	           params.mWaterEmit.get(), params.mMinSpeed.get(),
	           params.mMotor.get(), params.mDirty.get(),
	           params.mInvincibleTime.get());
}

void TMario::checkGraffitoDamage() { }

void TMario::checkGraffitoFire()
{
	if (isInvincible())
		return;

	if (checkFlag(MARIO_FLAG_GAME_OVER))
		return;

	f32 fireHeight = mGraffitoParams.mFireHeight.get();
	bool aboveFire = mPosition.y - mGroundHeight > fireHeight;
	if (aboveFire)
		return;

	if (mStatus == MARIO_STATUS_FIRE_DOWN
	    || mStatus == MARIO_STATUS_FIRE_JUMP_END)
		mFaceAngle.y += 0x8000;

	f32 fVar2 = mForwardVel;
	f32 fVar3 = mVel.y;

	makeGraffitoDamage(mDmgParamsGraffitoFire);

	if (unk55C > 0.0f) {
		mVel.y      = -fVar3;
		mForwardVel = fVar2;
	}

	mInvincibilityFrames = mGraffitoParams.mFireInvincibleTime.get();
	dropObject();
	changePlayerStatus(MARIO_STATUS_FIRE_DOWN, 1, false);
	gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_FIREDMG_A,
	                                            &mPosition, 0, nullptr);
	SMSGetMSound()->startSoundActor(MSD_SE_MA_DAMAGE_FIRE, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TMario::checkGraffitoLava() { }

void TMario::checkGraffitoSlip()
{
	if (isTouchGround4cm()) {
		mFootPrintTimer = mDeParams.mFootPrintTimerMax.get();

		if (mStatus == MARIO_STATUS_OIL_SLIP
		    || mStatus == MARIO_STATUS_OIL_SLOPE) {
			mOilBrake   = mDirtyParams.mBrakeStartValSlip.get();
			mDirtyTimer = mDirtyParams.mDirtyTimeSlip.get();
		}

		if (mStatus == MARIO_STATUS_OIL_RUN
		    || mStatus == MARIO_STATUS_OIL_PULLING) {
			mOilBrake   = mDirtyParams.mBrakeStartValRun.get();
			mDirtyTimer = mDirtyParams.mDirtyTimeRun.get();
		}

		if (mGroundPlane->getNormal().y <= mDirtyParams.mSlopeAngle.get()) {
			mOilBrake   = mDirtyParams.mBrakeStartValSlip.get();
			mDirtyTimer = mDirtyParams.mDirtyTimeSlip.get();

			changePlayerStatus(MARIO_STATUS_OIL_SLOPE, 0, false);
			startVoice(MSD_SE_MV28_SPRISE_SMALL_01);
		} else if (mStatus == MARIO_STATUS_JUMP_CATCH
		           || mStatus == MARIO_STATUS_CATCH
		           || mStatus == MARIO_STATUS_OIL_SLIP
		           || mStatus == MARIO_STATUS_OIL_SLOPE) {
			mOilBrake   = mDirtyParams.mBrakeStartValSlip.get();
			mDirtyTimer = mDirtyParams.mDirtyTimeSlip.get();

			changePlayerStatus(MARIO_STATUS_OIL_SLIP, 0, false);
			if (mPrevStatus != MARIO_STATUS_OIL_SLIP)
				startVoice(MSD_SE_MV28_SPRISE_SMALL_01);
		} else if (mStatus != MARIO_STATUS_CATCH_LOST) {
			mOilBrake   = mDirtyParams.mBrakeStartValRun.get();
			mDirtyTimer = mDirtyParams.mDirtyTimeRun.get();

			if (mStatus == MARIO_STATUS_PULLING)
				changePlayerStatus(MARIO_STATUS_OIL_PULLING, 0, false);
			else
				changePlayerStatus(MARIO_STATUS_OIL_RUN, 0, false);
		}

		if (!checkFlag(MARIO_FLAG_DIRTY)) {
			int fogCycleTime = mDirtyParams.mFogTimeYellow.get()
			                   + mDirtyParams.mFogTimeRed.get();
			mStandingOnGraffitoTimer = fogCycleTime;
		}

		mStandingOnGraffitoTimer -= 1;
		if (mStandingOnGraffitoTimer != 0) {
			if (mStandingOnGraffitoTimer == mDirtyParams.mFogTimeRed.get())
				floorDamageExec(1, 3, 0, mMotorParams.mMotorReturn.get());
		} else {
			int fogCycleTime = mDirtyParams.mFogTimeYellow.get()
			                   + mDirtyParams.mFogTimeRed.get();
			mStandingOnGraffitoTimer = fogCycleTime;
		}
	} else if (mStatus == MARIO_STATUS_OIL_SLIP
	           || mStatus == MARIO_STATUS_OIL_SLOPE) {
		mOilBrake   = mDirtyParams.mBrakeSlipNoPollute.get();
		mDirtyTimer = mDirtyParams.mDirtyTimeSlip.get();
	}
}

void TMario::checkGraffitoElec()
{
	BOOL wasDirty = checkFlag(MARIO_FLAG_DIRTY);
	if (!wasDirty)
		mStandingOnGraffitoTimer = mDeParams.mGraffitoNoDmgTime.get();

	if (mStandingOnGraffitoTimer != 0) {
		mStandingOnGraffitoTimer -= 1;
		return;
	}

	if (isInvincible())
		return;

	u32 statusType = mStatus & MARIO_STATUS_TYPE_MASK;
	if (statusType != MARIO_STATUS_TYPE_WAITING
	    && statusType != MARIO_STATUS_TYPE_RUNNING)
		return;

	if (mFootPrintTimer > 0)
		return;

	changePlayerStatus(MARIO_STATUS_ELECTRIC_DAMAGE, 0, false);
	SMSGetMSound()->startSoundActor(MSD_SE_MA_DAMAGE_ELEC, &mPosition, 0,
	                                nullptr, 0, 4);
	SMSGetMSound()->startSoundActor(MSD_SE_EF_LIGHTNING, &mPosition, 0, nullptr,
	                                0, 4);
}

void TMario::checkGraffito()
{
	if (mGroundPlane->isIllegalData())
		return;

	if (onYoshi())
		return;

	if (mPlayerType == PLAYER_TYPE_SHADOW_MARIO)
		return;
	if (mPlayerType == PLAYER_TYPE_MONTE_MAN)
		return;

	JGeometry::TVec3<f32> pos;
	int isDirty = 0;
	mPollutionTypeStandingOn
	    = gpPollution->getPollutionType(mPosition.x, mPosition.y, mPosition.z);

	switch (mPollutionTypeStandingOn) {
	case POLLUTION_TYPE_SLIP:
	case POLLUTION_TYPE_INSTAKILL:
	case POLLUTION_TYPE_SAFE: {
		pos = mPosition;
		pos.x -= 32.0f;
		pos.z -= 32.0f;
		isDirty = 1;

		if (!gpPollution->isPolluted(pos.x, pos.y, pos.z))
			isDirty = 0;
		pos.x += 32.0f;
		if (!gpPollution->isPolluted(pos.x, pos.y, pos.z))
			isDirty = 0;
		pos.x += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.z += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.x -= 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.x -= 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.z += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.x += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		pos.x += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;
		break;
	}

	case POLLUTION_TYPE_SINK:
	case POLLUTION_TYPE_FIRE:
	case POLLUTION_TYPE_GLASS_WALL:
	case POLLUTION_TYPE_UNK7: {
		pos.x = mPosition.x;
		pos.y = mGroundHeight;
		pos.z = mPosition.z;

		isDirty = 1;

		pos.z -= 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;

		pos.x += 32.0f;
		pos.z += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;

		pos.x -= 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;

		pos.x -= 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;

		pos.z += 32.0f;
		pos.x += 32.0f;
		if (!gpPollution->isPolluted(pos))
			isDirty = 0;

		break;
	}

	case POLLUTION_TYPE_ELECTRIC: {
		pos.x = mPosition.x;
		pos.y = mGroundHeight;
		pos.z = mPosition.z;
		if (gpPollution->isPolluted(pos))
			isDirty = 1;
		else
			isDirty = 0;
		break;
	}

	case POLLUTION_TYPE_UNK8:
	case POLLUTION_TYPE_UNK10:
		isDirty = 0;
		break;
	}

	BOOL ridingYoshi = onYoshi();
	if (ridingYoshi && isDirty == 1)
		getOffYoshi(true);

	switch (mPollutionTypeStandingOn) {
	case POLLUTION_TYPE_ELECTRIC:
		if (isDirty == 1)
			checkGraffitoElec();
		break;
	case POLLUTION_TYPE_FIRE:
	case POLLUTION_TYPE_UNK7:
		if (isDirty == 1)
			checkGraffitoFire();
		break;
	case POLLUTION_TYPE_SLIP:
		if (isDirty == 1)
			checkGraffitoSlip();
		break;
	case POLLUTION_TYPE_GLASS_WALL:
		if (isDirty == 1) {
			mPosition.x = mPrevPosition.x;
			mPosition.z = mPrevPosition.z;
		}
		break;

	case POLLUTION_TYPE_SINK:
	case POLLUTION_TYPE_INSTAKILL:
	case POLLUTION_TYPE_SAFE:
	case 8:
		break;
	}

	if (isDirty == 1)
		onFlag(MARIO_FLAG_DIRTY);
	else
		offFlag(MARIO_FLAG_DIRTY);

	BOOL grounded = isTouchGround4cm();
	if (grounded) {
		if (isDirty == 1)
			SMS_EmitSinkInPollutionEffect(mPosition, mGroundPlane->getNormal(),
			                              false);

		if (mFootPrintTimer <= 0)
			return;
		mFootPrintTimer -= 1;
		if (mFootPrintTimer <= mDeParams.mFootPrintTimerMax.get() / 2)
			return;

		BOOL validGround = mGroundPlane->isLegal();
		if (!validGround)
			return;

		BOOL inWater = checkFlag(MARIO_FLAG_IN_ANY_WATER);
		if (inWater)
			return;

		emitDirtyFootPrint();
	}
}

void TMario::dirtyLimitCheck()
{
	if (mDirty < 0.0f)
		mDirty = 0.0f;

	if (mDirtyParams.mDirtyMax.get() < mDirty)
		mDirty = mDirtyParams.mDirtyMax.get();
}

void TMario::thinkDirty()
{
	if (checkFlag(MARIO_FLAG_DIRTY)) {
		if (mStatus == MARIO_STATUS_RUN || mStatus == MARIO_STATUS_OIL_RUN)
			mDirty += mDirtyParams.mIncRunning.get();
		if (mStatus == MARIO_STATUS_CATCH || mStatus == MARIO_STATUS_OIL_SLIP
		    || mStatus == MARIO_STATUS_OIL_SLOPE)
			mDirty += mDirtyParams.mIncCatching.get();
		if (mStatus == MARIO_STATUS_SLIP)
			mDirty += mDirtyParams.mIncSlipping.get();
	}

	if (checkFlag(MARIO_FLAG_IN_ANY_WATER)) {
		if (mPosition.y > mWaterHeight - 200.0f)
			meltInWaterEffect();
		mFootPrintTimer = 0;
		mDirty -= mDirtyParams.mDecSwimming.get();
	}

	if (mStatus == MARIO_STATUS_LEFT_ROTATE_JUMP
	    || mStatus == MARIO_STATUS_RIGHT_ROTATE_JUMP) {
		mDirty -= mDirtyParams.mDecRotJump.get();
		mFootPrintTimer = 0;
	}

	bool nearGroundWaterParticle = checkFlag(MARIO_FLAG_RECENTLY_LEFT_WATER);
	if (nearGroundWaterParticle) {
		mDirty -= mDirtyParams.mDecWaterHit.get();
		mFootPrintTimer = 0;
	}

	dirtyLimitCheck();
}

void TMario::thinkHeight()
{
	if (checkStatusType(MARIO_STATUS_FLAG_JUMPING)) {
		f32 height = mPosition.y - mGroundHeight;
		if (unk36C < height)
			unk36C = height;
	} else {
		unk36C = 0.0f;
	}

	JGeometry::TVec3<f32> point;
	point.x = mPosition.x + unk15C * JMASSin(mFaceAngle.y);
	point.y = mPosition.y;
	point.z = mPosition.z + unk15C * JMASCos(mFaceAngle.y);

	if (!checkWallPlane(&point, 80.0f, unk15C))
		unk370 = mPosition.y - checkPlayerAround(0, 100.0f);
	else
		unk370 = 0.0f;
}

void TMario::checkSink()
{
	if (isInvincible())
		return;

	if (mGroundPlane->isIllegalData())
		return;

	f32 escapeHeight = mGroundHeight + 100.0f;
	if (escapeHeight < mPosition.y) {
		mSinkTimer = 0.0f;
		return;
	}

	if (mPollutionTypeStandingOn == POLLUTION_TYPE_SINK) {
		BOOL dirty = checkFlag(MARIO_FLAG_DIRTY);
		if (dirty) {
			mSinkTimer += 1.0f;
			mFootPrintTimer = mDeParams.mFootPrintTimerMax.get();
			if (mHealth > 0) {
				f32 sinkLimit = mGraffitoParams.mSinkTime.get()
				                * mGraffitoParams.mSinkDmgDepth.get();
				if (mSinkTimer > sinkLimit)
					mSinkTimer = sinkLimit;
			}

			if (SMSGetMarDirector()->getMoveTickCount()
			        % mGraffitoParams.mSinkDmgTime.get()
			    == 0) {
				floorDamageExec(1, 3, 0, mMotorParams.mMotorReturn.get());
			}

			SMSGetMSound()->startSoundActor(MSD_SE_MA_SINK_IN_MUD, &mPosition,
			                                0, nullptr, 0, 4);

			if (mSinkTimer > mGraffitoParams.mSinkTime.get()) {
				loserExec();
				changePlayerStatus(MARIO_STATUS_SINK_LOSER, 0, false);
			}
			SMS_EmitSinkInPollutionEffect(mPosition, mGroundPlane->getNormal(),
			                              true);
			startVoice(MSD_SE_MV10A_CRY_SHORT_01);
			return;
		}
	}

	if (mPollutionTypeStandingOn == POLLUTION_TYPE_INSTAKILL) {
		BOOL dirty = checkFlag(MARIO_FLAG_DIRTY);
		if (dirty) {
			unk374 -= mJumpParams.mGravity.get();
			unk378 += unk374;
			mVel.set(0.0f, 0.0f, 0.0f);
			mForwardVel = 0.0f;
			mSlideVelX  = 0.0f;
			mSlideVelZ  = 0.0f;
			loserExec();
			changePlayerStatus(MARIO_STATUS_SINK_LOSER, 0, false);
			return;
		}
	}

	unk374     = 0.0f;
	unk378     = 0.0f;
	mSinkTimer = 0.0f;
}

// TODO: fake!! use a real inline!
static void startForceJumpSound2(Vec* param_1, u32 param_2, f32 param_3,
                                 u32 param_4)
{
	SMSGetMSound()->startForceJumpSound(param_1, param_2, param_3, param_4);
}

void TMario::checkEnforceJump()
{
	if (!mGroundPlane->isLegal())
		return;
	if (!mGroundPlane->isBounceOnLanding())
		return;
	if (!isTouchGround4cm())
		return;

	bool wasJumping = (mPrevStatus & MARIO_STATUS_FLAG_JUMPING) != 0;
	if (wasJumping) {
		startForceJumpSound2(&mPosition, mSoundFlags, 0.0f,
		                     mGroundPlane->getData());
		startVoice(MSD_SE_MV24_JUMP_SPECIAL_01);
		changePlayerStatus(MARIO_STATUS_FORCE_JUMP, 0, 0);
		rumbleStart(0x15, mMotorParams.mMotorWall.get());
		if (mGroundPlane->getActor() != nullptr)
			((TLiveActor*)mGroundPlane->getActor())
			    ->receiveMessage(this, HIT_MESSAGE_TRAMPLE);
	}
}

void TMario::doReturn() { }

void TMario::checkReturn()
{
	if (isInvincible())
		return;

	if (!mGroundPlane->isLegal())
		return;

	unk2A8 = mPosition;
	unk2B4 = mFaceAngle;
}

void TMario::checkThrowObject()
{
	if (mModel->getFrameCtrl(0).checkPass(4.0f)) {
		startVoice(MSD_SE_MV15_EXERT_INST_01);
		dropObject();
	}
}

int TMario::getDizzyAngle()
{
	f32 angle = JMASSin(mDizzyTimer * mGraffitoParams.mDizzyAngleRate.get())
	            * mGraffitoParams.mDizzyAngleY.get();
	return angle * mDizzyTimer / mGraffitoParams.mDizzyWalkCtMax.get();
}

f32 TMario::getDizzyPower()
{
	return JMASCos(mDizzyTimer * mGraffitoParams.mDizzyPowerRate.get())
	       * mGraffitoParams.mDizzyPower.get();
}

f32 TMario::getLRLevel(u8 level)
{
	u8 zero    = mControllerParams.mAnalogLRToZeroVal.get();
	u8 middle  = mControllerParams.mAnalogLRToMiddleVal.get();
	u8 max     = mControllerParams.mAnalogLRToMaxVal.get();
	f32 midLvl = mControllerParams.mAnalogLRMiddleLevel.get();

	if (level < zero)
		return 0.0f;

	if (level < middle)
		return midLvl * (f32)(level - zero) / (f32)(middle - zero);

	if (level < max)
		return midLvl
		       + (1.0f - midLvl) * (f32)(level - middle) / (f32)(max - middle);

	return 1.0f;
}

void TMario::checkController(JDrama::TGraphics*)
{
	unk108->mStickHS16 = (s16)(128.0f * mGamePad->mCompSPos[0]);
	unk108->mStickVS16 = (s16)(128.0f * mGamePad->mCompSPos[1]);

	if (isSinking()) {
		f32 range = mGraffitoParams.mSinkMoveMax.get()
		            - mGraffitoParams.mSinkMoveMin.get();
		f32 sinkScale
		    = range
		          * (1.0f - (mSinkTimer / (f32)mGraffitoParams.mSinkTime.get()))
		      + mGraffitoParams.mSinkMoveMin.get();
		unk108->mStickHS16 *= sinkScale;
		unk108->mStickVS16 *= sinkScale;
	}

	unk108->mInput      = TMarioControllerWork::NONE;
	unk108->mFrameInput = TMarioControllerWork::NONE;

	if (mGamePad->checkMeaning(TMarioGamePad::MEANING_A))
		unk108->mInput |= TMarioControllerWork::A;

	if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_A))
		unk108->mFrameInput |= TMarioControllerWork::A;

	if (mGamePad->checkMeaning(TMarioGamePad::MEANING_B))
		unk108->mInput |= TMarioControllerWork::B;

	if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_B))
		unk108->mFrameInput |= TMarioControllerWork::B;

	if (mGamePad->checkMeaning(TMarioGamePad::MEANING_R))
		unk108->mInput |= TMarioControllerWork::R;

	if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_R))
		unk108->mFrameInput |= TMarioControllerWork::R;

	if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_Z))
		unk108->mFrameInput |= TMarioControllerWork::UNK10;

	unk108->mAnalogRU8 = mGamePad->mCompSPos[3];
	unk108->mAnalogLU8 = mGamePad->mCompSPos[2];

	u8 analogR       = mGamePad->mCompSPos[3];
	u8 analogL       = mGamePad->mCompSPos[2];
	unk108->mAnalogR = getLRLevel(analogR);
	unk108->mAnalogL = getLRLevel(analogL);
	unk10C           = getLRLevel(analogL);
	unk110           = getLRLevel(analogR);

	// Stick deadzone: subtract 6 if outside +/- 7
	unk108->mStickH = 0.0f;
	unk108->mStickV = 0.0f;
	if (unk108->mStickHS16 < -7)
		unk108->mStickH = (f32)(unk108->mStickHS16 + 6);
	if (unk108->mStickHS16 > 7)
		unk108->mStickH = (f32)(unk108->mStickHS16 - 6);
	if (unk108->mStickVS16 < -7)
		unk108->mStickV = (f32)(unk108->mStickVS16 + 6);
	if (unk108->mStickVS16 > 7)
		unk108->mStickV = (f32)(unk108->mStickVS16 - 6);

	// Stick distance, then mLengthMult^mLengthMultTimes (unrolled in 8s)
	f32 dist = MsSqrtf(unk108->mStickH * unk108->mStickH
	                   + unk108->mStickV * unk108->mStickV);

	for (int i = 0; i < mControllerParams.mLengthMultTimes.get(); ++i)
		dist *= mControllerParams.mLengthMult.get();

	unk108->mStickDist = dist;

	if (unk108->mStickDist > 64.0f) {
		unk108->mStickH *= 64.0f / unk108->mStickDist;
		unk108->mStickV *= 64.0f / unk108->mStickDist;
		unk108->mStickDist = 64.0f;
	}

	mIntendedMag = 32.0f
	               * ((0.015625f * unk108->mStickDist)
	                  * (0.015625f * unk108->mStickDist));

	if (mDizzyTimer > 0)
		mDizzyTimer -= 1;

	s32 yawJitter = 0;
	if (mDizzyTimer > 0) {
		yawJitter = getDizzyAngle();
		mIntendedMag += getDizzyPower();
		if (mIntendedMag < 0.0f)
			mIntendedMag = 0.0f;
	}

	if (mIntendedMag > 0.0f) {
		s16 stickYaw = matan(-unk108->mStickV, unk108->mStickH);
		s16 baseYaw  = gpCamera->unk258;
		baseYaw += yawJitter;
		mIntendedYaw = stickYaw + baseYaw;
	} else {
		mIntendedYaw = mFaceAngle.y;
	}

	// Rocket-nozzle pump rotation latch
	if (mWaterGun != nullptr) {
		if (mWaterGun->getCurrentNozzleType() == TWaterGun::Turbo
		    && isUpperState(UPPER_STATE_PUMPING)
		    && mGamePad->mCompSPos[3] > 0.0f
		    && (f32)mWaterGun->getCurrentWater() > 0.0f) {
			if (mIntendedMag == 0.0f)
				mIntendedYaw = mFaceAngle.y;

			mDashSpeed += mDeParams.mDashAcc.get();
			if (mDashSpeed > 32.0f) {
				mDashSpeed = 32.0f;
				mDashTimer += 1;
				if ((f32)mDashTimer > (f32)mDeParams.mDashStartTime.get()) {
					mDashTimer = mDeParams.mDashStartTime.get();
					if (!checkFlag(MARIO_FLAG_FLUDD_EMITTING)
					    && ((TNozzleTrigger*)mWaterGun->getCurrentNozzle())
					               ->getSprayState()
					           == TNozzleTrigger::SPRAY_STATE_ACTIVE) {
						onFlag(MARIO_FLAG_FLUDD_EMITTING);
#if !defined(VERSION_GMSP01)
						startSoundActor(MSD_SE_PO_SNIPER_TRIGGER);
#endif
						if (checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
							changePlayerStatus(MARIO_STATUS_SWIM_PADDLE, 0,
							                   false);
					}
				}
				if (mStatus != MARIO_STATUS_RUN
				    && mStatus != MARIO_STATUS_SWIM_PADDLE) {
					mDashTimer = 0;
					offFlag(MARIO_FLAG_FLUDD_EMITTING);
				}
			} else {
				mDashTimer = 0;
				offFlag(MARIO_FLAG_FLUDD_EMITTING);
			}
			mIntendedMag = mDashSpeed;
			mWaterGun->rotateProp(mDashSpeed);
		} else {
			if (mDashSpeed > 0.1f) {
				if (mIntendedMag == 0.0f)
					mIntendedYaw = mFaceAngle.y;
				mDashSpeed *= mDeParams.mDashBrake.get();
				mIntendedMag = mDashSpeed;
			} else {
				mDashSpeed = 0.0f;
			}
			mDashTimer = 0;
			offFlag(MARIO_FLAG_FLUDD_EMITTING);
		}

		if (mWaterGun->getCurrentNozzleType() == TWaterGun::Turbo
		    && (mStatus == MARIO_STATUS_WAIT || mStatus == MARIO_STATUS_RUN)) {
			f32 propRot = mIntendedMag / 32.0f;

			((TNozzleTurbo*)mWaterGun->getCurrentNozzle())->unk714 = propRot;
		}
	}

	// mInput bit synthesis
	if (mIntendedMag > 0.0f)
		mInput |= INPUT_STICK_ACTIVE;

	if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_A))
		mInput |= INPUT_A_PRESSED;

	if (mGamePad->checkMeaning(TMarioGamePad::MEANING_A))
		mInput |= INPUT_A_HELD;

	if (unk108->mInput & TMarioControllerWork::B)
		mInput |= INPUT_B_HELD;

	if (!onYoshi() && (unk108->mFrameInput & TMarioControllerWork::B)) {
		mInput |= INPUT_ACTION_PRESSED;
		mInput |= INPUT_B_PRESSED;
	}

	if ((mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_L))
	    || (unk108->mFrameInput & TMarioControllerWork::UNK40)) {
		if (checkStatusType(MARIO_STATUS_FLAG_JUMPING) == true)
			mInput |= INPUT_ACTION_PRESSED;
	}

	if (checkFlag(MARIO_FLAG_HAS_FLUDD)) {
		if (!checkFlag(MARIO_FLAG_FLUDD_EMITTING)) {
			if ((mGamePad->checkMeaning(TMarioGamePad::MEANING_R))
			    || (mGamePad->checkMeaning(TMarioGamePad::MEANING_L)))
				mInput |= INPUT_R_OR_L_HELD;
			if (mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_R))
				mInput |= INPUT_R_PRESSED;
		}
	}
}

int TMario::checkStickRotate(int* outDir)
{
	int incCount = 0;
	int decCount = 0;

	// TODO: it's uninitialized, so a bug, it seems?
	BOOL q[4];

	for (int i = 0; i < unk534 - 1; i++) {
		f32 angle = (f32)unk530[i];

		if (angle < -24576.0f || angle > 24576.0f)
			q[0] = 1;
		if (-24576.0f <= angle && angle <= -8192.0f)
			q[1] = 1;
		if (-8192.0f < angle && angle < 8192.0f)
			q[2] = 1;
		if (8192.0f <= angle && angle <= 24576.0f)
			q[3] = 1;

		if (angle < (f32)unk530[i + 1])
			incCount++;
		else
			decCount++;
	}

	int sum = 0;
	for (int i = 0; i < ARRAY_COUNT(q); i++) {
		if (q[i] == 1)
			sum++;
	}

	if (sum >= 4) {
		if (incCount > decCount)
			*outDir = 2;
		else
			*outDir = 3;
		return 1;
	}

	*outDir = 4;
	return 0;
}

void TMario::checkStickSmash() { }

void TMario::makeHistory()
{
	if (mIntendedMag > 0.0f) {
		if (unk534 == 0)
			unk536 = mFaceAngle.y;

		unk530[unk534] = mIntendedYaw;
		unk534 += 1;

		if (unk534 >= mControllerParams.mStickRotateTime.get()) {
			for (int i = 0; i < mControllerParams.mStickRotateTime.get(); i++)
				unk530[i] = unk530[i + 1];
			unk534 = mControllerParams.mStickRotateTime.get() - 1;
		}

		s16 diff = mIntendedYaw - mFaceAngle.y;
		if (diff >= -0x2000 && diff <= 0x2000) {
			unk538 += 1;
			if (unk538 > 0x78) {
				unk53B = 6;
				unk538 = 0x78;
			}
		} else {
			unk538 = 0;
		}
	} else {
		unk534 = 0;
		unk538 = 0;
	}

	if (unk53B != 0) {
		unk53A = 1;
		unk53B -= 1;
	} else {
		unk53A = 0;
		unk53B = 0;
	}
}

BOOL TMario::checkGroundPlane(f32 x, f32 y, f32 z, f32* outHeight,
                              const TBGCheckData** outPlane)
{
	*outHeight = gpMap->checkGround(x, y, z, outPlane);

	if ((*outPlane)->isMarioThrough()) {
		*outHeight = gpMap->checkGround(x, *outHeight - 1.0f, z, outPlane);
	}

	return (*outPlane)->isLegal() ? TRUE : FALSE;
}

void TMario::checkCurrentPlane()
{
	if (checkStatusType(MARIO_STATUS_FLAG_DEMO))
		return;

	if (onYoshi())
		unk15C = 80.0f;
	else
		unk15C = 50.0f;

	TBGWallCheckRecord record(mPosition.x, mPosition.y + 60.0f, mPosition.z,
	                          unk15C, 2, 0);

	gpMap->isTouchedWallsAndMoveXZ(&record);
	if (!isInvincible()) {
		for (int i = 0; i < record.getResultWallsNum(); ++i)
			if (record.getResultWall(i)->isThing5())
				damageExec(&mFloorHitActor, record.getResultWall(i)->getData());

		if (record.getResultWallsNum() == 2
		    && record.getResultWall(0)->getNormal().dot(
		           record.getResultWall(1)->getNormal())
		           < -0.9f) {

			f32 dist1 = record.getResultWall(0)->getDistance(
			    JGeometry::TVec3<f32>(mPosition));
			f32 dist2 = record.getResultWall(1)->getDistance(
			    JGeometry::TVec3<f32>(mPosition));

			if ((record.getResultWall(0)->getActor() != nullptr
			     && record.getResultWall(0)->getActor()->getActorType()
			            == ACTOR_TYPE_MOVE_BLOCK)
			    || (record.getResultWall(1)->getActor() != nullptr
			        && record.getResultWall(1)->getActor()->getActorType()
			               == ACTOR_TYPE_MOVE_BLOCK)) {

				if (dist1 < 10.0f || dist2 < 10.0f) {
					int hp = mDeParams.mHPMax.get();
					floorDamageExec(hp, 3, 0, mMotorParams.mMotorReturn.get());
				}
			}
		}
	}

	record.set(mPosition.x, mPosition.y + 30.0f, mPosition.z, unk15C * 0.5f, 1,
	           0);
	gpMap->isTouchedWallsAndMoveXZ(&record);
	if (!isInvincible()) {
		for (int i = 0; i < record.getResultWallsNum(); ++i)
			if (record.getResultWall(i)->isThing5())
				damageExec(&mFloorHitActor, record.getResultWall(i)->getData());
	}

	checkGroundPlane(mPosition.x, mPosition.y + 25.0f, mPosition.z,
	                 &mGroundHeight, &mGroundPlane);

	mRoofHeight = gpMap->checkRoof(mPosition.x, mPosition.y + 80.0f,
	                               mPosition.z, &mRoofPlane);
	if (!isInvincible()) {
		if ((isTouchGround4cm()) && mGroundPlane->isThing5()
		    && !checkStatusType(MARIO_STATUS_FLAG_SURFING)) {

			damageExec(&mFloorHitActor, mGroundPlane->getData());
		}

		if (mPosition.y + 160.0f > mRoofHeight && mRoofPlane->isThing5()) {
			damageExec(&mFloorHitActor, mRoofPlane->getData());
		}
	}

	if (mGroundPlane->isLegal()) {
		mSlopeAngle
		    = matan(mGroundPlane->getNormal().z, mGroundPlane->getNormal().x);

		if (isSlipStart() || checkFlag(MARIO_FLAG_GROUND_POUND_SIT_UP))
			mInput |= INPUT_SLIP;

		if (mPosition.y > mGroundHeight + 100.0f)
			mInput |= INPUT_OFF_GROUND;
	}
	offFlag(MARIO_FLAG_GROUND_POUND_SIT_UP);
}

void TMario::getActorMtx(const THitActor&, Mtx) { }

void TMario::checkRideMovement()
{
	const TLiveActor* actor = nullptr;

	JGeometry::TVec3<f32> pos = mPosition;

	pos.x += 0.8f * (50.0f * JMASSin(mFaceAngle.y));
	pos.z += 0.8f * (50.0f * JMASCos(mFaceAngle.y));

	TBGCheckData* wall = checkWallPlane(&pos, 50.0f, unk15C);

	if (mGroundPlane->getActor() != nullptr
	    && !checkStatusType(MARIO_STATUS_FLAG_JUMPING) && isTouchGround4cm())
		actor = mGroundPlane->getActor();

	if (mGroundPlane->getActor() != nullptr && mStatus == MARIO_STATUS_HIP_DROP
	    && (mStatusState == 2 || mStatusState == 3))
		actor = mGroundPlane->getActor();

	if (checkStatusType(MARIO_STATUS_FLAG_UNK20000000) && wall != nullptr
	    && wall->getActor() != nullptr)
		actor = wall->getActor();

	if (actor != nullptr) {
		if (unk2C0 == nullptr || unk2C0 != actor) {
			unk2C0 = actor;
			unk30C = unk2C0->mRotation.y;
			checkRideReCalc();
		} else {
			Mtx ridingMtx;
			getRidingMtx(ridingMtx);
			MTXMultVec(ridingMtx, &unk2F4, &mPosition);

			mFaceAngle.y
			    += (s16)((unk2C0->mRotation.y - unk30C) * 32768.0f / 180.0f);
			unk30C = unk2C0->mRotation.y;
		}
	} else {
		unk2C0 = nullptr;
	}
}

void TMario::checkRideReCalc()
{
	if (unk2C0 == nullptr)
		return;

	Mtx ridingMtx;
	getRidingMtx(ridingMtx);
	MTXInverse(ridingMtx, ridingMtx);
	unk300 = unk2F4;
	MTXMultVec(ridingMtx, &mPosition, &unk2F4);
}

void TMario::checkPlayerAction(JDrama::TGraphics* graphics)
{
	mInput = INPUT_NONE;
	checkController(graphics);
	makeHistory();
	checkCurrentPlane();
	checkRideMovement();
	if (!(mInput & (INPUT_STICK_ACTIVE | INPUT_A_PRESSED)))
		mInput |= INPUT_IDLE;
}

void TMario::stateMachine()
{
#if !defined(VERSION_GMSJ01)
	int count = 0;
#endif
	int result = 1;
	while (result != 0) {
		switch (mStatus & MARIO_STATUS_TYPE_MASK) {
		case MARIO_STATUS_TYPE_WAITING:
			result = waitMain();
			break;
		case MARIO_STATUS_TYPE_RUNNING:
			result = moveMain();
			break;
		case MARIO_STATUS_TYPE_JUMPING:
			result = jumpMain();
			break;
		case MARIO_STATUS_TYPE_SWIMMING:
			result = swimMain();
			break;
		case MARIO_STATUS_TYPE_DEMO:
			result = demoMain();
			break;
		case MARIO_STATUS_TYPE_SPECIAL:
			result = specMain();
			break;
		case MARIO_STATUS_TYPE_ACTION:
			result = actnMain();
			break;
		}
#if !defined(VERSION_GMSJ01)
		if (++count > 10)
			break;
#endif
	}
}

void TMario::canReadBillboard(int) { }

BOOL TMario::talkMove()
{
	if (SMSGetMarDirector()->isTalkStartModeNow()
	    && !isStatus(MARIO_STATUS_READ_BILLBOARD)) {
		changePlayerStatus(MARIO_STATUS_READ_BILLBOARD, 0, false);
		return TRUE;
	}
	return FALSE;
}

BOOL TMario::view1stMove()
{
	BOOL ret = FALSE;
	if (gpMarioOriginal == this) {
		if (gpCamera->isLButtonCamera()
		    && !((mStatus & MARIO_STATUS_TYPE_AND_ID_MASK)
		             >= (MARIO_STATUS_HANGING & MARIO_STATUS_TYPE_AND_ID_MASK)
		         && (MARIO_STATUS_HANG_JUMPING & MARIO_STATUS_TYPE_AND_ID_MASK)
		                >= (mStatus & MARIO_STATUS_TYPE_AND_ID_MASK))
		    && !SMSGetMarDirector()->isTalkStartModeNow()) {
			ret          = TRUE;
			mFaceAngle.y = (gpCamera->getUnk258() + 0x8000)
			               - gpCamera->getOffsetAngleY();
		}
	}
	return ret;
}

void TMario::calcGroundMtx(const JGeometry::TVec3<f32>& param_1)
{

	JGeometry::TVec3<f32> local_14 = param_1;
	const TBGCheckData* ground;
	local_14.y = gpMap->checkGround(local_14, &ground);

	JGeometry::TVec3<f32> local_24;
	local_24.x = local_14.x + JMASCos(mFaceAngle.y);
	local_24.y = local_14.y + 30.0f;
	local_24.z = local_14.z - JMASSin(mFaceAngle.y);
	local_24.y = gpMap->checkGround(local_24, &ground);

	JGeometry::TVec3<f32> local_30;
	local_30.x = local_14.x + JMASSin(mFaceAngle.y);
	local_30.y = local_14.y + 30.0f;
	local_30.z = local_14.z + JMASCos(mFaceAngle.y);
	local_30.y = gpMap->checkGround(local_30, &ground);

	unk250[0][0] = local_24.x - local_14.x;
	unk250[1][0] = local_24.y - local_14.y;
	unk250[2][0] = local_24.z - local_14.z;

	unk250[0][1] = 0.0f;
	unk250[1][1] = 1.0f;
	unk250[2][1] = 0.0f;

	unk250[0][2] = local_30.x - local_14.x;
	unk250[1][2] = local_30.y - local_14.y;
	unk250[2][2] = local_30.z - local_14.z;

	unk250[0][3] = local_14.x;
	unk250[1][3] = local_14.y + 18.0f;
	unk250[2][3] = local_14.z;
}

void TMario::thinkSituation()
{
	mPrevFlag = mFlag;
	if (unkBC < 0.0f)
		unkBC += mJumpParams.mTrampolineDec.get();
	else
		unkBC = 0.0f;

	if (mHolder && mHolder->getTakingMtx()) {
		mPosition.x = mHolder->getTakingMtx()[0][3];
		mPosition.y = mHolder->getTakingMtx()[1][3];
		mPosition.z = mHolder->getTakingMtx()[2][3];
	}

	offFlag(MARIO_FLAG_VISIBLE);
	offFlag(MARIO_FLAG_UNK_20);

	if (mGroundPlane->isUnderground())
		onFlag(MARIO_FLAG_VISIBLE);

	if (isMario() && isTouchGround4cm() && mStatus != MARIO_STATUS_DISAPPEAR
	    && (mGroundPlane->isIllegalData() || mGroundPlane->isOob())) {
		mOobKillTimer += mDeParams.mIllegalPlaneCtInc.get();
		if (mOobKillTimer > mDeParams.mIllegalPlaneTime.get())
			decHP(mDeParams.mHPMax.get());
	} else {
		mOobKillTimer -= 1;
		if (mOobKillTimer < 0)
			mOobKillTimer = 0;
	}

	if (isMario()) {
		if (checkFlag(MARIO_FLAG_VISIBLE) == true
		    && checkPrevFlag(MARIO_FLAG_VISIBLE) == false)
			MSBgm::startBGM(MSD_BGM_UNDERGROUND);

		if (checkFlag(MARIO_FLAG_VISIBLE) == false
		    && checkPrevFlag(MARIO_FLAG_VISIBLE) == true)
			MSBgm::stopBGM(MSD_BGM_UNDERGROUND, 10);
	}

	const TBGCheckData* ground;
	f32 dVar7 = gpMap->checkGround(mPosition.x, mPosition.y - mVel.y,
	                               mPosition.z, &ground);

	if (ground->isDeathPlane() && dVar7 > mPosition.y) {
		onFlag(MARIO_FLAG_GAME_OVER);
		mHealth = 0;
		mAnmSound->stop();
		if (mYoshi)
			mYoshi->kill();
		changePlayerStatus(MARIO_STATUS_FALL_DEAD, 0, true);
		if (mAnimationId != ANIM_THROWN)
#if defined(VERSION_GMSJ01)
			startSoundActor(MSD_SE_MV10B_CRY_JUMP_01);
#else
			startVoice(MSD_SE_MV10B_CRY_JUMP_01);
#endif
		gpCamera->unk64 |= CPolarSubCamera::CAMERA_FLAG_HELL_DEAD_DEMO;
		SMSGetMarDirector()->onDemoFlag(TMarDirector::DEMO_FLAG_HELL_DEAD);
		return;
	}

	J3DGetTranslateRotateMtx(0, mModelFaceAngle, 0, mPosition.x, mPosition.y,
	                         mPosition.z, unk1F0);

	mLightID = 0;
	if (mGroundPlane->isShadow() && mGroundHeight + 200.0f > mPosition.y) {
		mLightID = mGroundPlane->getData();
		if (mLightID == 1)
			onFlag(MARIO_FLAG_UNK_20);
	}

	if (gpCubeShadow != nullptr && gpCubeShadow->getInCubeNo(mPosition) != -1)
		mLightID = 1;

	offFlag(MARIO_FLAG_RECENTLY_LEFT_WATER);

	if (isMario()) {
		if (isTouchGround4cm()) {
			if (gpModelWaterManager->askHitWaterParticleOnGround(mPosition))
				onFlag(MARIO_FLAG_RECENTLY_LEFT_WATER);
		}
	}

	if (mGroundPlane->isUnk300()) {
		if (onYoshi())
			getOffYoshi(false);
		SMSGetMarDirector()->setNextStage(mGroundPlane->getData(), nullptr);
		offUnk114(UNK114_FLAG_VISIBLE);
		offUnk114(UNK114_FLAG_DO_OCCLUSION_PROBE);
	}

	if (SMS_isOptionMap()) {
		mPosition.z = mOptionParams.mZ.get();
		if (mPosition.x < mOptionParams.mXMin.get())
			mPosition.x = mOptionParams.mXMin.get();
		if (mPosition.x > mOptionParams.mXMax.get())
			mPosition.x = mOptionParams.mXMax.get();
	}

	if (!checkStatusType(MARIO_STATUS_FLAG_JUMPING))
		unk2BC = mPosition.y;

	calcGroundMtx(mPosition);

	if (SMSGetMarDirector()->isInnerDemoModeNow()
	    || SMSGetMarDirector()->isTalkingDemoModeNow()
	    || SMSGetMarDirector()->isTalkModeNow()
	    || checkStatusType(MARIO_STATUS_FLAG_DEMO))
		onFlag(MARIO_FLAG_NPC_TALKING);
	else
		offFlag(MARIO_FLAG_NPC_TALKING);
}

void TMario::thinkWaterSurface()
{
	if (checkStatusType(MARIO_STATUS_FLAG_SURFING))
		return;

	BOOL wasInWater = checkFlag(MARIO_FLAG_IN_ANY_WATER);
	BOOL isInWater  = FALSE;
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER) == true)
		isInWater = true;
	else
		mWaterHeight = mPosition.y;

	offFlag(MARIO_FLAG_IN_SHALLOW_WATER);
	offFlag(MARIO_FLAG_IN_WATER);

	if (mGroundPlane->isPool()) {
		mWaterHeight = gpPoolManager->getWaterLevel(mGroundPlane);
		if (mWaterHeight > mPosition.y) {
			isInWater = true;
			onFlag(MARIO_FLAG_IN_SHALLOW_WATER);
		}
	}

	f32 dy = mPosition.y - mPrevPosition.y;
	if (dy > 0.0f)
		dy = 0.0f;

	f32 waterFloorY = gpMap->checkGround(
	    mPosition.x,
	    mWaterHeight - dy + mSwimParams.mWaterLevelCheckHeight.get(),
	    mPosition.z, &mWaterFloor);

	if (mWaterFloor->isWaterSurface()) {
		mWaterHeight = waterFloorY;
		if (mWaterHeight >= mPosition.y) {
			isInWater = true;
			onFlag(MARIO_FLAG_IN_WATER);
		}
	} else {
		const TBGCheckData* localBg;
		gpMap->checkGround(mPosition.x, mPosition.y, mPosition.z, &localBg);
		if (localBg->isCamNoclipUnk10B()) {
			isInWater = true;
			onFlag(MARIO_FLAG_IN_WATER);
		}
	}

	if (isInWater && mPosition.y < mWaterHeight) {
		if (mWaterHeight > mPosition.y + mRunParams.mSwimDepth.get()) {
			// deep water: Mario plunges in
			if (onYoshi()) {
				mYoshi->disappear();
				if (mWaterGun != nullptr) {
					mWaterGun->changeNozzle(TWaterGun::Hover, true);
					normalizeNozzle();
				}
			}

			if (mPosition.y + 160.0f > mWaterHeight)
				rippleEffect();
			swimmingBubbleEffect();

			u32 statusId  = mStatus & MARIO_STATUS_TYPE_AND_ID_MASK;
			bool canEnter = true;
			if (checkStatusType(MARIO_STATUS_FLAG_SWIMMING))
				canEnter = false;
			if (isFencing())
				canEnter = false;
			if (statusId >= 0x145 && statusId <= 0x14A)
				canEnter = false;
			if (statusId >= 0x140 && statusId <= 0x143)
				canEnter = false;
			if (isTaken())
				canEnter = false;

			if (canEnter == true) {
				mForwardVel *= mSwimParams.mStartVMult.get();
				mVel.y *= mSwimParams.mStartVYMult.get();

				if (checkStatusType(MARIO_FLAG_IN_WATER)) {
					changePlayerStatus(MARIO_STATUS_SWIM_P_DAMAGE, 0, true);
				} else if (checkFlag(MARIO_FLAG_FLUDD_EMITTING)) {
					changePlayerStatus(MARIO_STATUS_SWIM_PADDLE, 0, true);
					mVel.y      = 0.0f;
					mPosition.y = mWaterHeight;
					startSoundActor(MSD_SE_MA_SURF_JUMP);
				} else {
					changePlayerStatus(MARIO_STATUS_SWIM_START, 0, true);
				}
			}
		} else if (mWaterHeight
		           < mPosition.y
		                 + mWaterEffectParams.mRunningRippleDepth.get()) {
			if (mStatus == MARIO_STATUS_RUN) {
				if (getMotionFrameCtrl().checkPass(38.0f)
				    || getMotionFrameCtrl().checkPass(8.0f))
					runningRippleEffect();
			}
		} else {
			rippleEffect();
		}
	}

	if (mGroundPlane->isWetGround() && mStatus == MARIO_STATUS_RUN) {
		if (getMotionFrameCtrl().checkPass(38.0f)
		    || getMotionFrameCtrl().checkPass(8.0f))
			runningRippleEffect();
	}

	BOOL nowInWater = checkFlag(MARIO_FLAG_IN_ANY_WATER);

	J3DGetTranslateRotateMtx(0, mModelFaceAngle, 0, mPosition.x, mWaterHeight,
	                         mPosition.z, unk220);

	mWaterRipplePos.x = mPosition.x;
	mWaterRipplePos.y = mWaterHeight;
	mWaterRipplePos.z = mPosition.z;
	MTXCopy(mModel->getModel()->getAnmMtx(mJointIdHead), mHeadMtx);

	if (nowInWater != wasInWater) {
		inOutWaterEffect(mWaterHeight);
		f32 depth = mWaterHeight - mGroundHeight;
		if (wasInWater == true && nowInWater == false) {
			// exited water
			mWetWaterParticleTimer = 120;
			if (depth < 32.0f) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_JUMP_FR_WATER_VSL,
				                                &mPosition, 0, nullptr, 0, 4);
			} else if (depth < 80.0f) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_JUMP_FR_WATER_SLW,
				                                &mPosition, 0, nullptr, 0, 4);
			} else {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_JUMP_FR_WATER_DEP,
				                                &mPosition, 0, nullptr, 0, 4);
			}
		} else {
			// entered water
			if (depth < 32.0f) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_FALL_IN_WATER_VSL,
				                                &mPosition, 0, nullptr, 0, 4);
			} else if (depth < 80.0f) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_FALL_IN_WATER_SLW,
				                                &mPosition, 0, nullptr, 0, 4);
			} else {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_FALL_IN_WATER_DEP,
				                                &mPosition, 0, nullptr, 0, 4);
			}
		}
	}

	if (isUnderWater() || checkFlag(MARIO_FLAG_HELMET_FLW_CAMERA)) {
		f32 prevAir = mAir;
		if (isWearingHelm()) {
			if (mStatus != MARIO_STATUS_TAKEN) {
				mAir -= mSwimParams.mAirDecDive.get();
			}
		} else {
			mAir -= mSwimParams.mAirDec.get();
		}

		if ((s32)prevAir != (s32)mAir) {
			rumbleStart(0x14, mMotorParams.mMotorWall.get());
			mInvincibilityFrames = (s16)unk55C;
		}

		if (mAir < 1.0f) {
			mAir = 0.0f;
			loserExec();
			changePlayerStatus(MARIO_STATUS_SWIM_DOWN, 0, false);
		}
	} else {
		mAir += mSwimParams.mAirInc.get();
		if (mAir >= mMaxAir)
			mAir = mMaxAir;
	}
}

void TMario::thinkSand()
{
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER) == false
	    && mGroundPlane->isSand() == true) {
		onFlag(MARIO_FLAG_ON_SAND);
		emitSandEffect();
	} else {
		offFlag(MARIO_FLAG_ON_SAND);
	}
}

void TMario::thinkParams()
{
	mRotation.y = SHORTANGLE2DEG(mFaceAngle.y);
	if (mInvincibilityFrames > 0)
		mInvincibilityFrames -= 1;

	BOOL gameOver = checkFlag(MARIO_FLAG_GAME_OVER);
	if (!gameOver) {
		BOOL inWater = checkFlag(MARIO_FLAG_IN_ANY_WATER);
		if (inWater) {
			BOOL underWater = isUnderWater();
			if (!underWater) {
				if (mWaterFloor->isThing5() && mWaterFloor->isThing5()
				    && !checkStatusType(MARIO_STATUS_FLAG_SURFING)) {
					floorDamageExec(getDmgMapCode(mWaterFloor->getData()));
				}
			}

			mHotTimer    = 0;
			mHotTimerMax = mDeParams.mHotTimer.get();
		} else {
			if (mCap) {
				if (!mCap->isModelActive(TMarioCap::E_CAP_MODEL_HAT)) {
					mHotTimer += 1;
					if (mHotTimer > mHotTimerMax) {
						decHP(1);
						SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_HP_DOWN, 0,
						                                   nullptr, 0);
						mHotTimerMax = mDeParams.mHotTimer.get();
						mHotTimer    = 0;
						rumbleStart(0x14, mMotorParams.mMotorWall.get());
						mInvincibilityFrames = unk55C;
					}
				}
			}

			unk122 = 0;
		}

		if (mGroundPlane != nullptr && mGroundPlane->getActor() != nullptr
		    && mGroundPlane->getActor()->getActorType() == ACTOR_TYPE_CLOUD) {
			emitFootPrintWithEffect(-1, PARTICLE_MS_M_WALKCLOUD);
		}
	}
}

void TMario::getOffYoshi(bool fly)
{
	mInput &= ~INPUT_ACTION_PRESSED;

	if (fly) {
		changePlayerStatus(MARIO_STATUS_YOSHI_EJECT, 0, 0);
		mYoshi->getOff(true);
	} else {
		changePlayerStatus(MARIO_STATUS_BACK_JUMP, 0, 0);
		mVel.y = mJumpParams.mGetOffYoshiY.get();
		mYoshi->getOff(false);
	}

	setAnimation(ANIM_JUMP, 1.0f);
	unk78 &= ~0x100;
#if defined(VERSION_GMSJ01)
	mPosition.y += 100.0f;
#endif
	mForwardVel = -8.0f;

	mWaterGun->changeNozzle(TWaterGun::Hover, true);
	normalizeNozzle();
	mWaterGun->resetWaterToFull();
}

void TMario::checkYoshiGetOff()
{
	if (onYoshi() && mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_X))
		getOffYoshi(false);
}

void TMario::thinkYoshiHeadCollision()
{
	if (!onYoshi())
		return;

	JGeometry::TVec3<f32> headPos = mPosition;

	headPos.x += JMASSin(mFaceAngle.y) * mYoshiParams.mHeadFront.get();
	headPos.z += JMASCos(mFaceAngle.y) * mYoshiParams.mHeadFront.get();

	TBGWallCheckRecord record(headPos.x, headPos.y + 100.0f, headPos.z,
	                          mYoshiParams.mHeadRadius.get(), 4, 0);

	if (gpMap->isTouchedWallsAndMoveXZ(&record) == true) {
		f32 dx = record.getCenter().x - headPos.x;
		f32 dz = record.getCenter().z - headPos.z;
		f32 f4 = std::sqrtf(dx * dx + dz * dz);

		f32 f2 = f4;
		if (f4 > 0.0f) {
			dx *= 1.0f / f4;
			dz *= 1.0f / f4;

			if (50.0f < f4)
				f2 = 50.0f;

			dx *= f2;
			dz *= f2;

			mPosition.x += dx;
			mPosition.z += dz;
		}
	}
}

void TMario::thinkDiving() { }

void TMario::thinkTorocco()
{
	mToroccoAngle += unk108->mStickHS16 * mDeParams.mToroccoRotSp.get();
}

void TMario::thinkSound()
{
	if (mStatus != MARIO_STATUS_THROWN_DOWN && mSound != nullptr)
		mSound->stop(1);
}

void TMario::checkWet()
{
	TWaterEmitInfo* emitInfo;
	const TBGCheckData* floor;
	f32 tmp;

	if (isMario() == 0)
		return;

	if (onYoshi())
		return;

	if (mWetWaterParticleTimer <= 0)
		return;

	mWetWaterParticleTimer -= 1;

	checkGroundPlane(mPosition.x, mPosition.y + 320.0f, mPosition.z, &tmp,
	                 &floor);

	if (floor->isWaterSurface())
		return;

	if (mWaterHeight > mPosition.y)
		return;

	if (checkStatusType(MARIO_STATUS_FLAG_UNK200))
		return;

	if (mWetWaterParticleTimer & 7)
		return;

	emitInfo             = unk158;
	emitInfo->mPos.get() = mPosition;
	unk158->mPos.get().y += 5.0f;
	unk158->mV.get() = (Vec) { mVel.x * 0.3f, mVel.y * 0.3f, mVel.z * 0.3f };
	gpModelWaterManager->emitRequest(*unk158);
}

void TMario::gunExec()
{
	// Another inline?
	bool ridingYoshi = false;
	if (onYoshi())
		ridingYoshi = true;
	if (!ridingYoshi)
		gpModelWaterManager->setWaterType(
		    TModelWaterManager::WATER_TYPE_NORMAL);

	if (!checkFlag(MARIO_FLAG_HAS_FLUDD) && !onYoshi())
		return;

	mWaterGun->updateUnk1C88(0);
	mWaterGun->triggerPressureMovement(*unk108);

	offFlag(MARIO_FLAG_UNK_80);
	if (checkFlag(MARIO_FLAG_IN_ANY_WATER)) {
		if (!onYoshi() && mWaterGun->suck() == true) {
			onFlag(MARIO_FLAG_UNK_80);
			if (checkFlag(MARIO_FLAG_IN_SHALLOW_WATER)
			    && mGroundPlane->isPool())
				gpPoolManager->subWaterLevel(mGroundPlane);
		}

		if (mWaterGun->getCurrentWater() == mWaterGun->getMaxWater()
		    && mUpperState == UPPER_STATE_PUMPING) {
			mWaterGun->emit();
			mWaterGun->resetWaterToFull();
		}
	} else if (mUpperState == UPPER_STATE_PUMPING) {
		mWaterGun->emit();
	}

	if (onYoshi() && unk108->mAnalogR > 0.0f)
		mWaterGun->emit();

	if (checkUnk114(UNK114_FLAG_UNK80))
		mWaterGun->resetWaterToFull();

	if (!isStatus(MARIO_STATUS_BACK_JUMP) && !isStatus(MARIO_STATUS_THROWN_DOWN)
	    && mGamePad->checkFrameMeaning(TMarioGamePad::MEANING_X) && !onYoshi()
	    && !isStatus(MARIO_STATUS_TOROCCO)) {
		mWaterGun->changeBackup();
	}

	if (mWaterGun->getCurrentNozzleType() == TWaterGun::Spray
	    && mWaterGun->getEmittedWaterCount() != 0) {
		JGeometry::TVec3<f32> local_34;
		local_34.x = JMASSin(mFaceAngle.y);
		local_34.y = 0.0f;
		local_34.z = JMASCos(mFaceAngle.y);

		for (int i = 0; i < mGraffitoParams.mFootEraseTimes.get(); ++i) {
			gpPollution->clean(
			    mPosition + local_34 * mGraffitoParams.mFootEraseFront.get(),
			    mGraffitoParams.mFootEraseSize.get());
		}
	}
}

void TMario::playerControl(JDrama::TGraphics* param_1)
{
	unk9C         = mFaceAngle.y;
	mPrevPosition = mPosition;
	offUnk114(UNK114_FLAG_ALIGN_TO_GROUND);

	talkMove();

	view1stMove();

	checkPlayerAction(param_1);
	checkCollision();
	considerTake();
	checkYoshiGetOff();
	thinkYoshiHeadCollision();
	thinkTorocco();
	stateMachine();
	stateMachineUpper();
	thinkSituation();
	thinkWaterSurface();
	thinkSand();
	thinkHeight();
	thinkParams();
	checkRideReCalc();
	checkWet();
	checkGraffito();
	thinkDirty();
	checkSink();
	gunExec();
	thinkSound();
}
