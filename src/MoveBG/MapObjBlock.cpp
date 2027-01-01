#include <MoveBG/MapObjBlock.hpp>

#include <MarioUtil/RumbleMgr.hpp>
#include <Player/MarioAccess.hpp>
#include <MSound/MSound.hpp>
#include <System/Particles.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <Player/ModelWaterManager.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <M3DUtil/MActor.hpp>
#include <Enemy/SmallEnemy.hpp>
#include <System/MarDirector.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

#include <Map/MapCollisionEntry.hpp>
#include <Map/MapCollisionManager.hpp>
#include <System/FlagManager.hpp>

f32 TSandBlock::mSandScaleUp    = 0.075f;
f32 TSandBlock::mSandScaleDown  = 0.0074999998f;
f32 TSandBlock::mSandScaleMin   = 0.05f;
u32 TSandBlock::mWaitTimeToFall = 0x28;
u32 TSandBlock::mSandWaitTime   = 0x190;

f32 TIceBlock::mMeltSpeedWater = 0.003f;
f32 TIceBlock::mMeltSpeedAuto  = 0.004f;
f32 TIceBlock::mAutoMeltScale  = 0.2f;

void TBreakableBlock::touchPlayer(THitActor* player)
{
	if (marioHipAttack()) {
		SMSRumbleMgr->start(0x15, 0x14, mPosition);
		kill();
	}
}

void TSandBlock::touchPlayer(THitActor* player)
{
	if (marioIsOn() && mState == STATE_NORMAL) {
		startStateTimer(mWaitTimeToFall);
		setState(STATE_TOUCHED);
	}
}

void TSandBlock::control()
{
	TMapObjBase::control();

	switch (mState) {
	case STATE_NORMAL:
		break;
	case STATE_RESTORING:
		mScaling.x += mSandScaleUp;
		mScaling.y += mSandScaleUp;
		mScaling.z += mSandScaleUp;
		if (mScaling.y >= getInitialScaling().x) {
			mScaling.set(mInitialScaling);
			setState(STATE_NORMAL);
		}
		break;
	case STATE_TOUCHED:
		if (!isStateTimerEngaged()) {
			setUpMapCollision(1);
			setState(STATE_FALLING);
		}
		break;
	case STATE_FALLING: {
		mScaling.y -= mSandScaleDown;
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_SANDBLOCK_BREAK, &mPosition,
		                                0, nullptr, 0, 0x4);
		JGeometry::TVec3<f32> particleScale(mScaling.x, mInitialScaling.y,
		                                    mScaling.z);
		emitAndScale(SCENE_MAPOBJ_SANDBLOCKBREAKA, 0x1, &mPosition,
		             particleScale);
		emitAndScale(SCENE_MAPOBJ_SANDBLOCKBREAKB, 0x1, &mPosition,
		             particleScale);
		if (mScaling.y < mSandScaleMin) {
			mScaling.x = mScaling.y;
			mScaling.z = mScaling.y;
			TMapObjBase::sleep();
			startStateTimer(mSandWaitTime);
			setState(STATE_GONE);
		}
	} break;
	case STATE_GONE:
		if (!isStateTimerEngaged()
		    && getDistance(SMS_GetMarioPos()) > mScaling.x * 100.0f) {
			TMapObjBase::awake();
			JGeometry::TVec3<f32> scaleCopy = mScaling;
			mScaling.set(mInitialScaling);
			setUpMapCollision(0);
			mScaling.set(scaleCopy);
			setState(STATE_RESTORING);
		}
		break;
	}
}

void TSandBlock::initMapObj()
{
	TMapObjBase::initMapObj();
	mInitialScaling = mScaling;
	SMS_LoadParticle("/scene/mapObj/SandBlockBreakA.jpa",
	                 SCENE_MAPOBJ_SANDBLOCKBREAKA);
	SMS_LoadParticle("/scene/mapObj/SandBlockBreakB.jpa",
	                 SCENE_MAPOBJ_SANDBLOCKBREAKB);
}

void TLeanBlock::touchPlayer(THitActor* player)
{
	if (marioIsOn()) {
		unk158 += JGeometry::TVec3<f32>(
		    unk140 * ((gpMarioPos->x - mPosition.x) / unk138), 0.0f,
		    unk140 * ((gpMarioPos->z - mPosition.z) / unk13C));
		unk158.y -= unk144;
	}
}

void TLeanBlock::control()
{
	TMapObjBase::control();

	calcLeanMtx(getModel()->getAnmMtx(0));

	unk158.z = 0.0f;
	unk158.y = 0.0f;
	unk158.x = 0.0f;
}

void TLeanBlock::calcLeanMtx(MtxPtr mtx)
{
	if (unk158.isZero()) {
		unk14C.y += unk144;
	} else {
		unk14C += unk158;
	}

	MsVECNormalize(&unk14C, &unk14C);

	if (unk14C.x == 0.0f)
		(void)unk14C.x; // debug assert?

	JGeometry::TVec3<f32> axis(unk14C.x, 0.0f, unk14C.z);
	rotateVecByAxisY(&axis, 1.5707963f); // 90 deg rad

	f32 length   = MsSqrtf(unk14C.x * unk14C.x + unk14C.z * unk14C.z);
	f32 rotation = length * unk148;
	makeObjMtxRotByAxis(axis, rotation, mtx);
	concatOnlyRotFromRight(mtx, mDefaultMtx, mtx);
}

void TLeanBlock::calcDefaultMtx()
{
	MtxPtr rootMtx = getModel()->getAnmMtx(0);
	getDefaultMtx().set(rootMtx);
}

void TLeanBlock::initMapObj()
{
	TMapObjBase::initMapObj();
	unk140 = 0.01f;
	unk144 = 0.005f;
	unk148 = 1.0f;
	unk138 = (mScaling.x * 100.0f) / 2.0f;
	unk13C = (mScaling.z * 100.0f) / 2.0f;
	calcDefaultMtx();
}

TLeanBlock::TLeanBlock(const char* name)
    : TMapObjBase(name)
    , unk138(0.0f)
    , unk13C(0.0f)
    , unk140(0.0f)
    , unk144(0.0f)
    , unk148(0.0f)
    , unk158(0.0f, 0.0f, 0.0f)
{
	unk14C.set(0.0f, 1.0f, 0.0f);

	// TODO: This is a bit forced, but matching
	// Set did not make sense here as is because of order
	mDefaultMtx.ref(2, 3) = 0.0f;
	mDefaultMtx.ref(1, 3) = 0.0f;
	mDefaultMtx.ref(0, 3) = 0.0f;
	mDefaultMtx.ref(1, 2) = 0.0f;
	mDefaultMtx.ref(0, 2) = 0.0f;
	mDefaultMtx.ref(2, 1) = 0.0f;
	mDefaultMtx.ref(0, 1) = 0.0f;
	mDefaultMtx.ref(2, 0) = 0.0f;
	mDefaultMtx.ref(1, 0) = 0.0f;
	mDefaultMtx.ref(2, 2) = 1.0f;
	mDefaultMtx.ref(1, 1) = 1.0f;
	mDefaultMtx.ref(0, 0) = 1.0f;
}

u32 TIceBlock::getSDLModelFlag() const { return 0; }

u32 TIceBlock::touchWater(THitActor* param_1)
{
	const JGeometry::TVec3<f32>& speed = getWaterSpeed(param_1);

	int id = getWaterID(param_1);
	if (gpModelWaterManager->checkFlagBottom4Bits(id, 0x1)) {
		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT,
		                             &param_1->getPosition(), 0, nullptr);
		SMSGetMSound()->startSoundSet(MSD_SE_EN_COMMON_W_HIT_OK, &mPosition, 0,
		                              0.0f, 0, 0, 4);
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_ICE_BLOCK_MELT, &mPosition,
		                                0, nullptr, 0, 4);

		mScaling.x -= mMeltSpeedWater;
		mScaling.y -= mMeltSpeedWater;
		mScaling.z -= mMeltSpeedWater;
		mScaledBodyRadius = mScaling.x * mMapObjData->unk30;
		mScaling.y        = MsClamp(mScaling.y, 0.01f, getInitialScaling().y);
		if (mScaling.x < 0.0f) {
			makeObjDead();
		}
		mColCount = 0;
		return 1;
	}
	return 0;
}

void TIceBlock::control()
{
	JPABaseEmitter* emitter
	    = gpMarioParticleManager->emit(MAPOBJ_ICEBLOCKA, &mPosition, 1, this);
	if (emitter != nullptr) {
		emitter->setGlobalDynamicsScale(mScaling);
	}

	emitter
	    = gpMarioParticleManager->emit(MAPOBJ_ICEBLOCKB, &mPosition, 1, this);
	if (emitter != nullptr) {
		emitter->setGlobalDynamicsScale(mScaling);
	}

	offHitFilter(HIT_FILTER_NO_COLLISION);
	setDamageRadius(mScaling.x * 80.0f);
	setDamageHeight(mScaling.y * 250.0f);

	f32 meltHeight = mAutoMeltScale * getInitialScaling().y;
	if (mScaling.y < meltHeight) {
		mScaling.x -= mMeltSpeedAuto;
		mScaling.y -= mMeltSpeedAuto;
		mScaling.z -= mMeltSpeedAuto;
		mScaling.y = MsClamp(mScaling.y, 0.01f, getInitialScaling().y);

		mScaledBodyRadius = mScaling.x * mMapObjData->unk30;

		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_ICE_BLOCK_MELT, &mPosition,
		                                0, nullptr, 0, 4);

		setObjHitData(0);
		onHitFilter(HIT_FILTER_NO_COLLISION);
		removeMapCollision();

		if (mScaling.x < 0.1f)
			makeObjDead();
	}
}

void TIceBlock::calc()
{
	Mtx44 mtx;
	SMS_GetLightPerspectiveForEffectMtx(mtx);
	getModel()
	    ->getModelData()
	    ->getMaterialNodePointer(0)
	    ->getTexMtx(1)
	    ->setEffectMtx(mtx);
}

void TIceBlock::initMapObj()
{
	TMapObjBase::initMapObj();
	SMS_LoadParticle("/scene/mapObj/IceBlockA.jpa", MAPOBJ_ICEBLOCKA);
	SMS_LoadParticle("/scene/mapObj/IceBlockB.jpa", MAPOBJ_ICEBLOCKB);
}

void TBrickBlock::kill()
{
	makeObjDead();
	emitAndScale(SCENE_MAPOBJ_BRICKBLOCKA, 0, &mPosition);
	emitAndScale(SCENE_MAPOBJ_BRICKBLOCKB, 0, &mPosition);
	emitAndScale(SCENE_MAPOBJ_BRICKBLOCKC, 0, &mPosition);
	SMSGetMSound()->startSoundActor(MSD_SE_OBJ_CLASSIC_BLOCK_B, &mPosition, 0,
	                                nullptr, 0, 4);
	SMSRumbleMgr->start(0x15, 0x14, &mPosition);
	appearObj(100.0f);
}

BOOL TBrickBlock::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->isActorType(ACTOR_TYPE_MARIO) && marioHeadAttack()) {
		kill();
		return TRUE;
	} else if (sender->isActorType(ACTOR_TYPE_BOSS_GESSO)
	           && message == HIT_MESSAGE_ATTACK) {
		kill();
		return TRUE;
	}
	return FALSE;
}

void TBrickBlock::initMapObj()
{
	TMapObjBase::initMapObj();
	SMS_LoadParticle("/scene/mapObj/BrickBlockA.jpa", SCENE_MAPOBJ_BRICKBLOCKA);
	SMS_LoadParticle("/scene/mapObj/BrickBlockB.jpa", SCENE_MAPOBJ_BRICKBLOCKB);
	SMS_LoadParticle("/scene/mapObj/BrickBlockC.jpa", SCENE_MAPOBJ_BRICKBLOCKC);
}

void TJuiceBlock::initMapObj()
{
	TMapObjBase::initMapObj();
	SMS_InitPacket_OneTevColor(mMActor->getModel(), 0, GX_TEVREG0, &unk138);
	unk140.set(1.0f, 1.0f, 1.0f);
}

void TJuiceBlock::moveObject()
{
	TLiveActor::moveObject();
	if (unk14C != 0 && unk14C->checkLiveFlag(LIVE_FLAG_DEAD)) {
		kill();
	}
}

void TJuiceBlock::kill()
{
	unk14C = 0;
	makeObjDead();
}

#if !defined(VERSION_GMSJ01)
void TJuiceBlock::touchActor(THitActor* actor)
{
	if (actor->isHitCategory(HIT_CATEGORY_MAP_OBJECT)
	    && !actor->isActorType(ACTOR_TYPE_JUICE_BLOCK))
		kill();
}
#endif

void TTelesaBlock::initMapObj() { TMapObjBase::initMapObj(); }

void TTelesaBlock::perform(u32 cue, JDrama::TGraphics* graphics)
{
	mLiveFlag &= ~LIVE_FLAG_OUT_OF_AREA;
	if (!SMSGetMarDirector()->isTalkModeNow()) {
		TMapObjBase::perform(cue, graphics);
	} else {
		if (cue & CUE_MOVE) {
			TJuiceBlock::moveObject();
		}
		mMActor->perform(cue, graphics);
	}

	if (cue & CUE_CALC_ANIM) {

		// TODO: Possibly more TRotation3f inlines?
		TRotation3f mtx;
		mtx.ref(0, 3) = 0.0f;
		mtx.ref(1, 3) = 0.0f;
		mtx.ref(2, 3) = 0.0f;
		mtx.setScale(unk140.x, unk140.y, unk140.z);
		PSMTXConcat(getModel()->getAnmMtx(1), mtx, getModel()->getAnmMtx(1));

		mtx.setScale(unk140.y, unk140.y, unk140.z);
		PSMTXConcat(getModel()->getAnmMtx(0), mtx, getModel()->getAnmMtx(0));
	}
}

void TTelesaBlock::setGroundCollision()
{
	if (!mMapCollisionManager)
		return;

	mMapCollisionManager->moveActiveCollisionSRT(mPosition, mRotation, unk140);
}

BOOL TSuperHipDropBlock::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_SUPER_HIP_DROP) {
		kill();
		if (mMonteBlockBroken)
			TFlagManager::getInstance()->setBool(
			    true, MSF_PIANTA_PIPE_SLAB_DESTROYED);

		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_SUPERBLOCK_BREAK, &mPosition,
		                                0, nullptr, 0, 4);
		return TRUE;
	}
	return FALSE;
}

void TSuperHipDropBlock::loadAfter()
{
	TBreakHideObj::loadAfter();

	if (strcmp("モンテゲートブロック", mName) == 0) {
		mMonteBlockBroken = true;
		if (TFlagManager::getInstance()->getBool(
		        MSF_PIANTA_PIPE_SLAB_DESTROYED)) {
			makeObjDead();
		}
		onLiveFlag(LIVE_FLAG_NO_SHADOW);
	}
}
