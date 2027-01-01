#include <MoveBG/MapObjItem2.hpp>
#include <M3DUtil/MActor.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Map/MapCollisionManager.hpp>
#include <Map/MapCollisionEntry.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <Player/MarioAccess.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <System/EmitterViewObj.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

TMushroom1up::TMushroom1up(int behavior_type, const char* name)
    : TMapObjBase(name)
    , mHasLanded(FALSE)
    , mBehaviorType(behavior_type)
    , mIsCollected(FALSE)
    , mTimer(0)
{
}

void TMushroom1up::touchPlayer(THitActor* param_1)
{
	if (mIsCollected == TRUE)
		return;

	if (!param_1->receiveMessage(this, HIT_MESSAGE_ATTACK))
		return;

	mTimer       = 0;
	mIsCollected = TRUE;
	SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_1UP, 0, nullptr, 0);
	mGroundPlane = TMap::getIllegalCheckData();
}

void TMushroom1up::makeObjAppeared()
{
	TMapObjBase::makeObjAppeared();
	mStateTimer  = 1200;
	mHasLanded   = FALSE;
	mIsCollected = FALSE;
	if (mBehaviorType != BEHAVIOR_STATIONARY)
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_1UP_APPEAR, 0, nullptr, 0);

	JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	    PARTICLE_MS_ENM_DISAP_A_W, &mPosition, 0, nullptr);
	if (emitter)
		emitter->setGlobalScale(mScaling);

	emitter = gpMarioParticleManager->emit(PARTICLE_MS_ENM_DISAP_B, &mPosition,
	                                       0, nullptr);
	if (emitter)
		emitter->setGlobalScale(mScaling);
}

void TMushroom1up::initMapObj()
{
	TMapObjBase::initMapObj();
	mGravity = 0.35f;
	offLiveFlag(LIVE_FLAG_AIRBORNE | LIVE_FLAG_NO_BIND | LIVE_FLAG_HIDDEN
	            | LIVE_FLAG_DEAD);
	if (mBehaviorType == BEHAVIOR_STATIONARY) {
		onLiveFlag(LIVE_FLAG_NO_BIND);
		makeObjAppeared();
	}
	mScaling.set(1.5f, 1.5f, 1.5f);
}

void TMushroom1up::load(JSUMemoryInputStream& stream)
{
	TMapObjBase::load(stream);
	offLiveFlag(LIVE_FLAG_AIRBORNE | LIVE_FLAG_NO_BIND);
}

void TMushroom1up::control()
{
	TMapObjBase::control();

	if (mIsCollected == TRUE) {
		int t = 180 - mTimer;
		if (t < 0) {
			kill();
			return;
		}

		f32 x                     = 50.0f * MsCos(5.0f * t);
		f32 z                     = 50.0f * MsSin(5.0f * t);
		JGeometry::TVec3<f32> pos = SMS_GetMarioPos();
		pos.y += 200.0f;
		pos.x += 1.5f * x;
		pos.z += 1.5f * z;
		mPosition = pos;

		mScaling.set(1.5f, 1.5f, 1.5f);
		mPositionDelta.zero();
		mVelocity.zero();
		mTimer++;
		return;
	}

	mTimer++;
	if (mBehaviorType == BEHAVIOR_STATIONARY) {
		mPositionDelta.zero();
		mVelocity.zero();
		return;
	}

	if (mHasLanded == FALSE) {
		if (isAirborne())
			return;
		mHasLanded = TRUE;
	}

	JGeometry::TVec3<f32> diff = SMS_GetMarioPos();
	diff -= mPosition;
	diff.y = 0.0f;
	if (diff.isZero())
		diff.x = 1.0f;
	if (mBehaviorType == BEHAVIOR_FLEE_MARIO)
		diff.negate();

	f32 angle = MsGetRotFromZaxisY(diff);

	f32 delta = MsAngleDiff(angle, mRotation.y);
	if (delta > 0.0f)
		delta = MsMin(delta, 1.0f);
	else
		delta = MsMax(delta, -1.0f);

	mRotation.y = MsWrap(mRotation.y + delta, 0.0f, 360.0f);

	VECNormalize(&diff, &diff);
	diff *= 3.8f;
	mPositionDelta += diff;
}

void TMushroom1up::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (mBehaviorType != BEHAVIOR_STATIONARY && getStateTimer() < 240
	    && (cue & CUE_ENTRY) && SMSGetMarDirector()->getMoveTickCount() % 6 > 2)
		cue &= ~CUE_ENTRY;

	if ((cue & CUE_MOVE) && mIsCollected == FALSE
	    && mBehaviorType != BEHAVIOR_STATIONARY && getStateTimer() <= 0)
		kill();

	TMapObjBase::perform(cue, graphics);
}

TJumpBase::TJumpBase(const char* name)
    : TMapObjBase(name)
{
	mSpringState = STATE_EXPANDING;
}

void TJumpBase::initMapObj()
{
	TMapObjBase::initMapObj();
	if (mMapCollisionManager) {
		TMapCollisionBase* base = mMapCollisionManager->getActiveCollision();
		base->setAllBGType(BG_TYPE_BOUNCE_ON_LANDING);
		base->setAllActor(this);
		base->setAllData(0x2710);
	}
	mRideMode = RIDE_MODE_NONE;
}

void TJumpBase::ensureTakeSituation()
{
	if (mHeldObject && mHeldObject->getHolder() != this)
		mHeldObject = nullptr;
	if (mHolder && mHolder->getHeldObject() != this)
		mHolder = nullptr;
}

BOOL TJumpBase::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->isActorType(ACTOR_TYPE_MARIO)) {
		if (message == HIT_MESSAGE_TAKE) {
			if (mSpringState == STATE_SHRUNK) {
				mHolder = (TTakeActor*)sender;
				onHitFilter(HIT_FILTER_NO_COLLISION);
				if (mMapCollisionManager)
					mMapCollisionManager->removeActiveCollision();
				return TRUE;
			}
		} else if (message == HIT_MESSAGE_DETACH) {
			mHolder           = nullptr;
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDING;
			return TRUE;
		} else if (message == HIT_MESSAGE_PUT) {
			mHolder           = nullptr;
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDING;
			return TRUE;
		} else if (message == HIT_MESSAGE_THROWN) {
			mHolder           = nullptr;
			mSpringStateTimer = 0;
			mSpringState      = STATE_THROWN;
			return TRUE;
		} else if (message == HIT_MESSAGE_TRAMPLE) {
			mSpringStateTimer = 0;
			mSpringState      = STATE_BOUNCING;
			return TRUE;
		}
	}

	if (sender->isActorType(ACTOR_TYPE_WATER)
	    && mSpringState == STATE_EXPANDED) {
		mSpringStateTimer = 0;
		mSpringState      = STATE_SHRINKING;
		return TRUE;
	}

	return FALSE;
}

Mtx* TJumpBase::getRootJointMtx() const
{
	return (Mtx*)mMActor->getModel()->getAnmMtx(0);
}

void TJumpBase::calcRootMatrix()
{
	if (getHolder() != nullptr) {
		J3DModel* model = getModel();
		MtxPtr mtx      = getHolder()->getTakingMtx();
		model->setBaseTRMtx(mtx);
		model->setBaseScale(mScaling);
		mPosition.set(mtx[0][3], mtx[1][3], mtx[2][3]);
		return;
	}
	TMapObjBase::calcRootMatrix();
}

void TJumpBase::control()
{
	int prevState = mSpringState;
	if (!isAirborne())
		onLiveFlag(LIVE_FLAG_NO_BIND);

	switch (mSpringState) {
	case STATE_SHRUNK:
		if (mSpringStateTimer == 0) {
			mMActor->setBck("jumpbase_shrink");
			J3DFrameCtrl* ctrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl) {
				ctrl->setFrame((f32)ctrl->getEnd());
				ctrl->setRate(0.0f);
			}
			mScaledBodyRadius = 50.0f;
		}
		break;

	case STATE_EXPANDED:
		if (mSpringStateTimer == 0) {
			offHitFilter(HIT_FILTER_NO_COLLISION);
			if (mMapCollisionManager)
				mMapCollisionManager->getActiveCollision()->setUp();

			mMActor->setBck("jumpbase_set");
			J3DFrameCtrl* ctrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl) {
				ctrl->setFrame((f32)ctrl->getEnd());
				ctrl->setRate(0.0f);
			}
		}
		break;

	case STATE_EXPANDING:
		if (mSpringStateTimer == 0) {
			mMActor->setBck("jumpbase_set");
			J3DFrameCtrl* ctrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl) {
				ctrl->setFrame(0.0f);
				ctrl->setRate(SMSGetAnmFrameRate());
			}
			offLiveFlag(LIVE_FLAG_NO_BIND);
			mScaledBodyRadius = 100.0f;
		}
		if (mMActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDED;
		}
		break;

	case STATE_SHRINKING:
		if (mSpringStateTimer == 0) {
			if (mMapCollisionManager)
				mMapCollisionManager->removeActiveCollision();

			mMActor->setBck("jumpbase_shrink");
			J3DFrameCtrl* ctrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl) {
				ctrl->setFrame(0.0f);
				ctrl->setRate(SMSGetAnmFrameRate());
			}
		}
		if (mMActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mSpringStateTimer = 0;
			mSpringState      = STATE_SHRUNK;
		}
		break;

	case STATE_BOUNCING:
		if (mSpringStateTimer == 0) {
			mMActor->setBck("jumpbase_jump");
			J3DFrameCtrl* ctrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl) {
				ctrl->setFrame(0.0f);
				ctrl->setRate(SMSGetAnmFrameRate());
			}
		}
		if (mMActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDED;
		}
		break;

	case STATE_THROWN:
		if (mSpringStateTimer == 0) {
			onLiveFlag(LIVE_FLAG_AIRBORNE);
			mVelocity
			    = JGeometry::TVec3<f32>(JMASSin(SMS_GetMarioAngleY()), 0.0f,
			                            JMASCos(SMS_GetMarioAngleY()));
			mPosition += getVelocity();
			offLiveFlag(LIVE_FLAG_NO_BIND);
		}
		if (!isAirborne()) {
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDING;
		}
		break;
	}

	if (mSpringState == prevState) {
		mSpringStateTimer++;
		if (mSpringStateTimer == 0)
			mSpringStateTimer = 1;
	}

	TMapObjBase::control();

	if (mGroundPlane) {
		if (mGroundPlane->isIllegalData() || mGroundPlane->isWaterSurface()) {
			makeObjDead();
			makeObjDefault();
			makeObjAppeared();
#ifndef VERSION_GMSJ01
			mSpringStateTimer = 0;
			mSpringState      = STATE_EXPANDING;
#endif
		}
	}

	if (mHolder) {
		mGroundPlane  = SMS_GetMarioGroundPlane();
		mGroundHeight = SMS_GetMarioPos().y;
	}
}
