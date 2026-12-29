#include <MoveBG/MapObjTrap.hpp>
#include <Map/MapData.hpp>
#include <M3DUtil/MActor.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <Player/MarioAccess.hpp>
#include <System/Application.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <Strategic/Strategy.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <Map/MapCollisionEntry.hpp>

TLampTrapSpikeHit::TLampTrapSpikeHit(TLampTrapSpike* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
{
	initHitActor(ACTOR_TYPE_LAMPTRAPSPIKE, 3, HIT_CATEGORY_PLAYER, 500.0f,
	             300.0f, 500.0f, 300.0f);
	TIdxGroupObj* group = static_cast<TIdxGroupObj*>(
	    JDrama::TNameRefGen::search("アイテムグループ"));
	group->getChildren().push_back(this);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TLampTrapSpikeHit::receiveMessage(THitActor* sender, u32 message)
{
	return mOwner->receiveMessage(sender, message);
}

void TLampTrapSpikeHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);
	if (cue & CUE_MOVE) {
		mPosition = mOwner->mPosition;
		mPosition.y += 2300.0f;
		if (mOwner->getSpikeState() == TLampTrapSpike::STATE_RAISED
		    || mOwner->getSpikeState() == TLampTrapSpike::STATE_RAISING
		    || mOwner->getSpikeState() == TLampTrapSpike::STATE_LOWERING) {
			for (int i = 0; i < mColCount; ++i)
				if (mCollisions[i]->isActorType(ACTOR_TYPE_MARIO))
					SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
		}
	}
}

TLampTrapSpike::TLampTrapSpike(const char* name)
    : TMapObjBase(name)
    , mSpikeState(STATE_LOWERED)
    , mSpikeStateTimer(0)
    , mHitObj(nullptr)
{
}

void TLampTrapSpike::initMapObj()
{
	TMapObjBase::initMapObj();
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TLampTrapSpike::loadAfter()
{
	TMapObjBase::loadAfter();
	mHitObj = new TLampTrapSpikeHit(this, "トゲあたり");
}

BOOL TLampTrapSpike::receiveMessage(THitActor* sender, u32 message)
{
	return TMapObjBase::receiveMessage(sender, message);
}

void TLampTrapSpike::control()
{
	BOOL canBurnMario = false;
	int previousState = mSpikeState;

	switch (mSpikeState) {
	case STATE_RAISING: {
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_up");
			ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
			ctrl->setFrame(6.0f);
			ctrl->setRate(SMSGetAnmFrameRate());
		}
		if (getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_RAISED;
		}
		if (ctrl->getFrame() > ctrl->getEnd() * 0.5f)
			canBurnMario = true;
	} break;

	case STATE_LOWERING: {
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_down");
			ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
			ctrl->setFrame(0.0f);
			ctrl->setRate(SMSGetAnmFrameRate() * 0.8f);
		}
		if (getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_LOWERED;
		}
		if (ctrl->getFrame() > ctrl->getEnd() * 0.5f)
			canBurnMario = true;
	} break;

	case STATE_RAISED:
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_up");
			J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
			ctrl->setFrame(ctrl->getEnd());
			ctrl->setRate(0.0f);
			SMSGetMSound()->startSoundActor(MSD_SE_OBJ_MVING_FENCT_SET,
			                                &mPosition, 0, nullptr, 0, 4);
		}
		if (mSpikeStateTimer >= 360) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_LOWERING;
		}
		canBurnMario = true;
		break;

	case STATE_LOWERED:
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_down");
			if (J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK)) {
				ctrl->setFrame(ctrl->getEnd());
				ctrl->setRate(0.0f);
			}
		}
		if (mSpikeStateTimer >= 120) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_PREPARING_TO_RAISE;
		}
		canBurnMario = false;
		break;

	case STATE_PREPARING_TO_RAISE: {
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_up");
			ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
			ctrl->setFrame(0.0f);
			ctrl->setRate(SMSGetAnmFrameRate() * 0.1f);
		}
		if (ctrl->checkPass(6.0f))
			ctrl->setRate(0.0f);
		if (mSpikeStateTimer >= 240) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_RAISING;
		}
	} break;

	default:
	case STATE_REVERSING_PREPARATION:
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		if (mSpikeStateTimer == 0) {
			getMActor()->setBck("lamptrapspike_up");
			ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
			ctrl->setFrame(6.0f);
			ctrl->setRate(-SMSGetAnmFrameRate());
		}
		if (ctrl->checkPass(0.0f)) {
			mSpikeStateTimer = 0;
			mSpikeState      = STATE_RAISING;
		}
		break;
	}

	if (mSpikeState == previousState) {
		++mSpikeStateTimer;
		if (mSpikeStateTimer == 0)
			mSpikeStateTimer = 1;
	}

	TMapObjBase::control();
	const TBGCheckData* plane = SMS_GetMarioGrPlane();
	if (canBurnMario && plane && plane->getActor() == this
	    && SMS_IsMarioTouchGround4cm())
		SMS_SendMessageToMario(this, HIT_MESSAGE_BURN);
}

void TLampTrapSpike::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TMapObjBase::perform(cue, graphics);
	mHitObj->perform(cue, graphics);
}

TLampTrapIronHit::TLampTrapIronHit(TLampTrapIron* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
{
	initHitActor(ACTOR_TYPE_LAMPTRAPIRON, 3, HIT_CATEGORY_PLAYER, 500.0f,
	             300.0f, 500.0f, 300.0f);
	TIdxGroupObj* group = static_cast<TIdxGroupObj*>(
	    JDrama::TNameRefGen::search("アイテムグループ"));
	group->getChildren().push_back(this);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TLampTrapIronHit::receiveMessage(THitActor* sender, u32 message)
{
	return mOwner->receiveMessage(sender, message);
}

void TLampTrapIronHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);
	if (cue & CUE_MOVE) {
		mPosition = mOwner->mPosition;
		mPosition.y += 2300.0f;
		if (mOwner->getHitPoints() > 0)
			for (int i = 0; i < mColCount; ++i)
				if (mCollisions[i]->isActorType(ACTOR_TYPE_MARIO))
					SMS_SendMessageToMario(this, HIT_MESSAGE_BURN);
	}
}

u32 TLampTrapIron::mHitPointMax  = 60;
u32 TLampTrapIron::mFireTimerMax = 1200;

TLampTrapIron::TLampTrapIron(const char* name)
    : TMapObjBase(name)
    , mHitObj(nullptr)
    , mHitPoints(0)
    , mCooldownTimer(0)
{
}

void TLampTrapIron::initMapObj()
{
	TMapObjBase::initMapObj();
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mCooldownTimer = 0;
	mHitPoints     = mHitPointMax;
}

void TLampTrapIron::loadAfter()
{
	TMapObjBase::loadAfter();
	mHitObj = new TLampTrapIronHit(this, "鉄板あたり");
}

BOOL TLampTrapIron::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->isActorType(ACTOR_TYPE_WATER)) {
		if (mHitPoints > 0) {
			--mHitPoints;
			if (mHitPoints == 0) {
				mCooldownTimer = mFireTimerMax;
				gpMarioParticleManager->emitAndBindToMtxPtr(
				    PARTICLE_MS_TEPPANFIRE_J, getModel()->getBaseTRMtx(), 0,
				    this);
			}
		}
		return true;
	}

	return TMapObjBase::receiveMessage(sender, message);
}

void TLampTrapIron::control()
{
	TMapObjBase::control();
	if (mCooldownTimer <= 0) {
		const TBGCheckData* plane = SMS_GetMarioGrPlane();
		if (plane && plane->getActor() == this && SMS_IsMarioTouchGround4cm())
			SMS_SendMessageToMario(this, HIT_MESSAGE_BURN);
	} else {
		--mCooldownTimer;
		if (mCooldownTimer == 0)
			mHitPoints = mHitPointMax;
	}
}

void TLampTrapIron::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TMapObjBase::perform(cue, graphics);
	mHitObj->perform(cue, graphics);
	if ((cue & CUE_CALC_ANIM) && mHitPoints > 0) {
		gpMarioParticleManager->emit(PARTICLE_MS_TEPPANFIRE_B, &mPosition, 3,
		                             this);
		gpMarioParticleManager->emit(PARTICLE_MS_TEPPANFIRE_A, &mPosition, 1,
		                             this);
	}
}
