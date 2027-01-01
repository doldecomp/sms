#include <NPC/NpcBase.hpp>
#include <System/MarDirector.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <M3DUtil/LodAnm.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/MapUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MSound/MSound.hpp>
#include <System/Particles.hpp>
#include <Strategic/Spine.hpp>
#include <NPC/NpcManager.hpp>
#include <NPC/NpcParts.hpp>
#include <NPC/NpcBalloon.hpp>
#include <NPC/NpcTrample.hpp>
#include <NPC/NpcNerve.hpp>
#include <NPC/NpcInbetween.hpp>
#include <NPC/NpcSave.hpp>
#include <NPC/NpcCoin.hpp>
#include <Player/MarioAccess.hpp>
#include <Enemy/Conductor.hpp>
#include <Camera/Camera.hpp>
#include <Camera/cameralib.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

TNpcSaveNormal* TBaseNPC::mPtrSaveNormal = nullptr;
s16 TBaseNPC::mAngleYDiffWhenTaken       = 0;
TBaseNPC* gpCurrentNpc                   = nullptr;

TBaseNPC::TBaseNPC(u32 param_1, const char* name)
    : TSpineEnemy(name)
    , unk150(nullptr)
    , unk154(nullptr)
    , unk158(nullptr)
    , unk15C(nullptr)
    , mMultiMtxEffect(nullptr)
    , mNeckJointIndex(-1)
    , unk168(nullptr)
    , unk16C(0)
    , mActionFlag(0)
    , mPollutionAmount(0.0f)
    , mThrowCtrl(nullptr)
    , mTrampleCtrl(nullptr)
    , mCoinCtrl(nullptr)
    , mBalloonCtrl(nullptr)
    , mInbetweenCtrl(nullptr)
    , mKeepAnmCtrl(nullptr)
    , unk1C4(0.0f)
    , unk1C8(0.0f)
    , unk1CC(0)
    , unk1D0(0.0f)
    , mDummyConnectActor(nullptr)
    , unk1D8(0)
    , unk1D9(0)
    , unk1DA(0)
    , unk1DC(0)
    , mTalkForbidCount(120)
    , mWalkForbidCount(0)
    , mDamageParticleForbidCount(0)
    , mHappyEffectMtxPtr(nullptr)
    , mNoteEffectMtxPtr(nullptr)
    , unk1F0(0.0f, 0.0f, 0.0f)
    , mPollutionEffectMtxPtr(nullptr)
    , unk200(nullptr)
    , unk204(nullptr)
    , mSmokeEffectMtxPtr(nullptr)
    , mFireParticlePos(0.0f, 0.0f, 0.0f)
    , mBurnStrength(1.0f)
    , mWaveParticlePos(0.0f, 0.0f, 0.0f)
    , unk22C(nullptr)
    , unk230(nullptr)
{
	gpCurrentNpc         = nullptr;
	mAngleYDiffWhenTaken = 0;

	unk174.r = 255;
	unk174.g = 255;
	unk174.b = 255;
	unk174.a = 0;

	mActorType = param_1;

	if (param_1 != ACTOR_TYPE_NPC_DUMMY) {
		mKeepAnmCtrl = new TNpcKeepAnm;

		if (isBeTrampledNpc())
			mTrampleCtrl = new TNpcTrample;
	}
}

void TBaseNPC::load(JSUMemoryInputStream& stream)
{
	TSpineEnemy::load(stream);
	unk194        = mPosition;
	unk1A0        = mRotation;
	mInitialScale = mScaling;
	unk1B8        = getFocalPoint();

	if (mActorType >= 0x400001E || mActorType < ACTOR_TYPE_NPC_DUMMY)
		setIndividualDifference_(stream);
}

void TBaseNPC::loadAfter()
{
	TSpineEnemy::loadAfter();
	if (mActorType == ACTOR_TYPE_NPC_PEACH) {
		u8 currentMap = SMSGetMarDirector()->getCurrentStage();
		if (currentMap == 1 && SMSGetMarDirector()->getCurrentScenario() == 1)
			mBalloonCtrl = new TNpcBalloon;
	}
	SMSGetMarDirector()->entryNPC(this);
}

bool TBaseNPC::isNormalMonteM() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_M:
	case ACTOR_TYPE_NPC_MONTE_MA:
	case ACTOR_TYPE_NPC_MONTE_MB:
	case ACTOR_TYPE_NPC_MONTE_MC:
	case ACTOR_TYPE_NPC_MONTE_MD:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isNormalMonteW() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_W:
	case ACTOR_TYPE_NPC_MONTE_WA:
	case ACTOR_TYPE_NPC_MONTE_WB:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isSpecialMonteM() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_ME:
	case ACTOR_TYPE_NPC_MONTE_MF:
	case ACTOR_TYPE_NPC_MONTE_MG:
	case ACTOR_TYPE_NPC_MONTE_MH:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isSpecialMonteW() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_WC:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isNormalMareM() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MARE_M:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isNormalMareW() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MARE_W:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isSpecialMareM() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MARE_MA:
	case ACTOR_TYPE_NPC_MARE_MB:
	case ACTOR_TYPE_NPC_MARE_MC:
	case ACTOR_TYPE_NPC_MARE_MD:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isSpecialMareW() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MARE_WA:
	case ACTOR_TYPE_NPC_MARE_WB:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isJellyFishMare() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MARE_WA:
	case ACTOR_TYPE_NPC_MARE_MA:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isSunflower() const
{
	bool result = false;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_SUNFLOWER_L:
	case ACTOR_TYPE_NPC_SUNFLOWER_S:
		result = true;
		break;
	}
	return result;
}

bool TBaseNPC::isChild() const
{
	bool result = false;
	if (mScaling.x < 0.7f && mScaling.y < 0.7f && mScaling.z < 0.7f)
		result = true;
	return result;
}

bool TBaseNPC::isSmallNpc() const
{
	bool result = false;
	if (isChild() || isMare())
		result = true;
	else
		switch (mActorType) {
		case ACTOR_TYPE_NPC_KINOPIO:
		case ACTOR_TYPE_NPC_KINOJII:
			result = true;
			break;
		}
	return result;
}

bool TBaseNPC::isPollutionNpc() const
{
	bool result = false;

	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_M:
	case ACTOR_TYPE_NPC_MONTE_MA:
	case ACTOR_TYPE_NPC_MONTE_MC:
	case ACTOR_TYPE_NPC_MONTE_W:
	case ACTOR_TYPE_NPC_MONTE_WA:
	case ACTOR_TYPE_NPC_MARE_M:
	case ACTOR_TYPE_NPC_MARE_W:
	case ACTOR_TYPE_NPC_KINOPIO:
		result = true;
		break;
	}

	return result;
}

bool TBaseNPC::isBeTrampledNpc() const
{
	bool result = false;

	if (!isJellyFishMare()) {
		if (isMonte() || isMare()) {
			result = true;
		} else {
			switch (mActorType) {
			case ACTOR_TYPE_NPC_KINOPIO:
			case ACTOR_TYPE_NPC_KINOJII:
				result = true;
				break;
			}
		}
	}

	return result;
}

bool TBaseNPC::isMadNpc() const
{
	bool result = false;
	if (isNormalMonte())
		result = true;
	else {
		switch (mActorType) {
		case ACTOR_TYPE_NPC_MONTE_ME:
		case ACTOR_TYPE_NPC_MONTE_MF:
		case ACTOR_TYPE_NPC_MONTE_WC:
			result = true;
			break;
		}
	}
	return result;
}

bool TBaseNPC::isBehaveToWaterNpc() const
{
	bool result = true;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_MF:
	case ACTOR_TYPE_NPC_MONTE_MG:
	case ACTOR_TYPE_NPC_MARE_MA:
	case ACTOR_TYPE_NPC_MARE_WA:
	case ACTOR_TYPE_NPC_DUMMY:
	case ACTOR_TYPE_NPC_BOARD:
		result = false;
		break;
	}
	return result;
}

bool TBaseNPC::isBehaveToHitNpc() const
{
	bool result = false;

	if (isMadNpc()) {
		result = true;
	} else {
		switch (mActorType) {
		case ACTOR_TYPE_NPC_MARE_M:
		case ACTOR_TYPE_NPC_MARE_MB:
		case ACTOR_TYPE_NPC_MARE_MC:
		case ACTOR_TYPE_NPC_MARE_W:
		case ACTOR_TYPE_NPC_MARE_WB:
		case ACTOR_TYPE_NPC_KINOPIO:
		case ACTOR_TYPE_NPC_KINOJII:
			result = true;
		}
	}

	return result;
}

bool TBaseNPC::isPartsAnmNpc() const
{
	bool result = false;
	if (isJellyFishMare()) {
		result = true;
	} else {
		switch (mActorType) {
		case ACTOR_TYPE_NPC_MARE_MB:
		case ACTOR_TYPE_NPC_MARE_WB:
		case ACTOR_TYPE_NPC_PEACH:
			result = true;
			break;
		}
	}
	return result;
}

bool TBaseNPC::isNeedNeckStraight() const
{
	bool result = false;
	int anmKind = mLodAnm->getCurrentAnmKind();
	if ((mHolder != nullptr && mHolder == gpMarioAddress) || !isClean()
	    || getActorType() == ACTOR_TYPE_NPC_MARE_MD
	    || (getActorType() == ACTOR_TYPE_NPC_RACCOON_DOG
	        && anmKind == NPC_ANM_KIND_UNK5)
	    || (isMare() && anmKind == NPC_ANM_KIND_UNKC)
	    || ((getActorType() == ACTOR_TYPE_NPC_PEACH)
	        & (checkUnk1D8(UNK1D8_FLAG_UNK2)
	           || anmKind == NPC_ANM_KIND_UNK5))) {
		result = true;
	}
	return result;
}

bool TBaseNPC::isInBodyTurnSearchRange() const
{
	bool result = false;
	if (abs(SMS_GetMarioPos().y - mPosition.y)
	        < mIndividualParams->mBodyTurnSearchHeight.get()
	    && isInSight(SMS_GetMarioPos(),
	                 mIndividualParams->mBodyTurnSearchDist.get(),
	                 mIndividualParams->mBodyTurnSearchDegree.get(),
	                 mIndividualParams->mBodyTurnSearchAware.get()))
		result = true;
	return result;
}

bool TBaseNPC::isInMadSearchRange() const
{
	bool result = false;
	if (abs(SMS_GetMarioPos().y - mPosition.y)
	        < mIndividualParams->mMadSearchHeight.get()
	    && isInSight(SMS_GetMarioPos(), mIndividualParams->mMadSearchDist.get(),
	                 mIndividualParams->mMadSearchDegree.get(),
	                 mIndividualParams->mMadSearchAware.get()))
		result = true;
	return result;
}

JGeometry::TVec3<f32> TBaseNPC::getCursorPos() const
{
	return JGeometry::TVec3<f32>(
	    mPosition.x,
	    mPosition.y + mInitialScale.y * mIndividualParams->mSLBodyHeight.get()
	        + mIndividualParams->mSLCursorHeight.get(),
	    mPosition.z);
}

JGeometry::TVec3<f32> TBaseNPC::getFocalPoint() const
{
	return JGeometry::TVec3<f32>(
	    mPosition.x,
	    mPosition.y
	        + mInitialScale.y
	              * (mIndividualParams->mSLBodyHeight.get()
	                 - mIndividualParams->mSLLookatHeight.get()),
	    mPosition.z);
}

BOOL TBaseNPC::receiveMessage(THitActor* sender, u32 message)
{
	bool result = false;

	switch (mActorType) {
	case ACTOR_TYPE_NPC_DUMMY:
		break;

	default:
		if (message == HIT_MESSAGE_TAKE
		    && checkLiveFlag(TBaseNPC::LIVE_FLAG_CAN_BE_TAKEN)
		    && mHolder == nullptr) {
			behaveToBeTaken_(sender);
			result = true;
		} else if (message == HIT_MESSAGE_TRAMPLE) {
			behaveToBeTrampled_();
			result = true;
		} else if (message == HIT_MESSAGE_SPRAYED_BY_WATER) {
			if (isBehaveToWaterNpc())
				behaveToHitObject_(sender, HIT_NPC_OBJECT_KIND_WATER_SPRAY);
			result = true;
		} else if (message == HIT_MESSAGE_UNK10
		           || (message == HIT_MESSAGE_ATTACK
		               && sender->getActorType() == ACTOR_TYPE_WOOD_BARREL)) {
			if (mDamageParticleForbidCount == 0) {
				SMS_EasyEmitParticle(PARTICLE_MS_DMG_A, &sender->mPosition,
				                     nullptr,
				                     JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
				SMS_EasyEmitParticle(PARTICLE_MS_DMG_B, &sender->mPosition,
				                     nullptr,
				                     JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
				SMS_EasyEmitParticle(PARTICLE_MS_DMG_C, &sender->mPosition,
				                     nullptr,
				                     JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
				mDamageParticleForbidCount = 16;
			}

			if (isBehaveToHitNpc()) {
				EnumHitNpcObjectKind kind = HIT_NPC_OBJECT_KIND_UNK2;
				if (message == HIT_MESSAGE_UNK10)
					kind = HIT_NPC_OBJECT_KIND_UNK1;
				behaveToHitObject_(sender, kind);
			}

			result = true;
		}
		break;
	}

	return result;
}

void TBaseNPC::moveObject()
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	ensureTakeSituation();
	if (unk158 != nullptr && unk158->getHeldObject() != this)
		releaseTaken_();

	if (mTrampleCtrl != nullptr
	    && mTrampleCtrl->updateTrample(mInitialScale.y, &mScaling.y)
	    && isNerveCanGoToMad() && isStateGoToMad_()) {
		changeNerveToMad_();
	}

	mInbetweenCtrl->applyPos(mPosition);

	if (mCoinCtrl != nullptr)
		mCoinCtrl->updateCoin();

	if (mBalloonCtrl != nullptr) {
		int prev = mBalloonCtrl->getMessageID();
		if (!SMSGetMarDirector()->isTalkOrDemoModeNow()
		    && mBalloonCtrl->updateBalloon()) {
			if (mHolder != nullptr) {
				switch (prev) {
				case 0xE004F:
					mBalloonCtrl->setNextMessage(0xE0051, 0x1C20);
					break;
				case 0xE0050:
					break;
				case 0xE0051:
					mBalloonCtrl->setNextMessage(0xE004F, 0x1C20);
					break;
				}
			} else {
				switch (prev) {
				case 0xE0050:
					mBalloonCtrl->setNextMessage(0xE0050, 0x1C20);
					break;
				}
			}
		}
	}

	updateForbidCount_();

	updateSquareToMario();
	mPositionDelta.zero();
	mRotationDelta.zero();
	const TLiveActor* groundActor
	    = SMS_GetGroundActor(mGroundPlane, ACTOR_TYPE_SAND_BOMB_BASE00);
	if (groundActor) {
		mHeadHeight = mPtrSaveNormal->mSLHeadHeightSandBomb.get();
		behaveToSandBomb_(groundActor);
	} else {
		mHeadHeight = mPtrSaveNormal->mSLHeadHeightNormal.get();
		unk1C8      = 0.0f;
	}

	control();

	if (!checkLiveFlag(LIVE_FLAG_SINKING))
		calcRideMomentum();

	if (checkLiveFlag(LIVE_FLAG_SINKING)
	    && !checkLiveFlag(LIVE_FLAG_RENDER_ENTRY_SKIPPED))
		emitSinkEffect_();

	if (mSpine->getLatestNerve()
	    != &TNerveNPCSetPosAfterSinkBottom::theNerve()) {
		execNpcObjCollision_();

		if (!checkLiveFlag(LIVE_FLAG_NO_BIND))
			bind();

		if (mHolder != nullptr) {
			MtxPtr mtx = mHolder->getTakingMtx();
			mPosition.set(mtx[0][3], mtx[1][3], mtx[2][3]);
			if (unk150 == nullptr) {
				s16 holderYaw = CLBDegToShortAngle(mHolder->getRotation().y);
				mRotation.y
				    = CLBShortAngleToDeg(holderYaw - mAngleYDiffWhenTaken);
			}
		} else {
			if (!checkLiveFlag(LIVE_FLAG_NO_BIND) && isNerveWalk()
			    && !belongToGround() && mPositionDelta.y > 5.0f) {
				mPositionDelta.y = 5.0f;
			}
			mPosition += mPositionDelta;
			mRotation += mRotationDelta;
		}
		calcRidePos();
	}
}

void TBaseNPC::execMotionBlend_()
{
	BOOL isMotionBlending = mInbetweenCtrl->isMotionBlending();
	if (!isMotionBlending)
		setKeepAnm_();

	MActor* mactor = getMActor();
	mInbetweenCtrl->execMotionBlend(mactor);

	BOOL isForcedBlendRatio = mInbetweenCtrl->isForcedBlendRatio();
	if (isForcedBlendRatio)
		mKeepAnmCtrl->reset();
}

void TBaseNPC::calcRootMatrix()
{
	if (mActorType == ACTOR_TYPE_NPC_BOARD) {
		TLiveActor::calcRootMatrix();
		return;
	}

	execMotionBlend_();

	if (mHolder != nullptr && unk150 != nullptr) {
		unk150->setBaseTRMtx(mHolder->getTakingMtx());
		unk150->calc();
		getModel()->setBaseTRMtx(unk154);
		return;
	}

	TLiveActor::calcRootMatrix();
}

void TBaseNPC::movementOnlyTalk_(const JDrama::TGraphics* param_1)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	updateForbidCount_();
	updateSquareToMario();
	control();
	if (param_1->unk0 & 0x2)
		changeNerveProc_();
}

void TBaseNPC::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (mActorType == ACTOR_TYPE_NPC_DUMMY) {
		if (!(cue & CUE_MOVE))
			return;

		if (mDummyConnectActor != nullptr) {
			mPosition = mDummyConnectActor->getPosition();
			mRotation = mDummyConnectActor->getRotation();
		}

		movementOnlyTalk_(graphics);
		return;
	}

	if (mActorType == ACTOR_TYPE_NPC_BOARD) {
		if (checkLiveFlag(LIVE_FLAG_OUT_OF_AREA | LIVE_FLAG_DEAD))
			return;

		if (cue & CUE_MOVE)
			movementOnlyTalk_(graphics);

		TLiveActor::performOnlyDraw(cue, graphics);
		return;
	}

	bool bVar5 = true;
	if (checkLiveFlag(LIVE_FLAG_DEAD)) {
		bVar5 = false;
	} else if (checkLiveFlag(LIVE_FLAG_OUT_OF_AREA)) {
		bVar5 = false;
	} else if ((cue & (CUE_CALC_VIEW | CUE_ENTRY))
	           && checkLiveFlag(LIVE_FLAG_CLIPPED_OUT | LIVE_FLAG_HIDDEN)) {
		bVar5 = false;
	} else if ((cue & CUE_MOVE) && mHolder == nullptr && !isAirborne()
	           && !belongToGround() && mSpine->getTime() != 0
	           && mActorType != ACTOR_TYPE_NPC_PEACH
	           && isNerveMaybeDontMovement()
	           && !checkLiveFlag(TBaseNPC::LIVE_FLAG_SINK_BOTTOM)) {
		TNPCManager* manager = (TNPCManager*)getManager();
		f32 farClip          = gpConductor->getCondParams().getEnemyFarClip();
		if (manager != nullptr)
			farClip = *manager->unk58;

		f32 cameraYaw = CLBShortAngleToDeg(
		    CLBCalcYaw(gpCamera->getUnk124(), gpCamera->getUnk148()));
		const Vec& eye = gpCamera->getUnk124();
		if (!MsIsInSight(eye, cameraYaw, mPosition, farClip + 500.0f, 120.0f,
		                 800.0f)) {
			updateSquareToMario();
			bVar5 = false;
		}
	}

	if (!bVar5) {
		offLiveFlag(TBaseNPC::LIVE_FLAG_TALKABLE | LIVE_FLAG_TALK_REQUESTED);
		return;
	}

	gpCurrentNpc = this;
	if (cue & CUE_MOVE) {
		movement_(graphics);

		cue &= ~CUE_MOVE;
	}

	if (cue & CUE_CALC_ANIM) {
		if (checkActionFlag(NPC_ACTION_BURNING)) {
			if (SMSGetMSound()->gateCheck(MSD_SE_NPC_BURNING))
				MSoundSESystem::MSoundSE::startSoundNpcActor(
				    MSD_SE_NPC_BURNING, &mPosition, 0, nullptr, 0, 4);
		}

		if (!checkLiveFlag(LIVE_FLAG_RENDER_ENTRY_SKIPPED | LIVE_FLAG_HIDDEN
		                   | LIVE_FLAG_CLIPPED_OUT))
			emitParticle_();

		bool skipAnimation = checkAnmOff_();
		if (skipAnimation)
			cue &= ~CUE_CALC_ANIM;
	}

	if ((cue & CUE_CALC_ANIM) && mMultiMtxEffect != nullptr) {
		mMultiMtxEffect->setUserArea();
		if (mActorType == ACTOR_TYPE_NPC_PEACH && mHolder != nullptr) {
			mMultiMtxEffect->flagOn(0x2);
		}
	}

	if (cue & CUE_ENTRY) {
		offLiveFlag(LIVE_FLAG_RENDER_ENTRY_SKIPPED);
		f32 cameraDist = mPosition.squared(gpCamera->getUnk124());
		f32 lockDist   = mIndividualParams->mAllDLLockDist.get();
		if (cameraDist > CLBSquared(lockDist) && !isSunflower()) {
			getModel()->lock();
		} else {
			mMActor->unlockDLIfNeed();
		}
	}

	TSpineEnemy::perform(cue, graphics);
	if (unk168 != nullptr)
		unk168->partsPerform(cue, graphics);
}

void TBaseNPC::setDummyConnectActor(const JDrama::TActor* param_1)
{
	if (mActorType != ACTOR_TYPE_NPC_DUMMY)
		return;

	mDummyConnectActor = param_1;
	mPosition          = mDummyConnectActor->mPosition;
	mRotation          = mDummyConnectActor->mRotation;
}

void TBaseNPC::setBalloonMessage(u32 param_1, s32 param_2)
{
	mBalloonCtrl->setNextMessage(param_1, param_2);
}

const GXColor* TBaseNPC::getPtrInitPollutionColor() const
{
	const GXColor* result = nullptr;

	if (isPollutionNpc()) {
		result = &unk174;
	} else if (getActorType() != ACTOR_TYPE_NPC_MONTE_ME
	           && (isSpecialMonte() || isSpecialMare())) {
		result = &unk174;
	}

	return result;
}
