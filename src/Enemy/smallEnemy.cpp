#include <Enemy/SmallEnemy.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/EffectObj.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/ObjModel.hpp>
#include <System/MarDirector.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Application.hpp>
#include <System/Particles.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/ModelWaterManager.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Map/PollutionManager.hpp>
#include <Map/MapCollisionManager.hpp>
#include <Map/MapCollisionData.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <M3DUtil/MActor.hpp>
#include <MoveBG/ItemManager.hpp>
#include <MoveBG/Item.hpp>
#include <MoveBG/MapObjBlock.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <JSystem/JMath.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoaderFlags.hpp>
#include <stdlib.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

// TODO: this definitely means that the no memory msg & zeros are from a
// different header than mtx calc types

// NOTE: has to be here for proper rodata order
#include <Map/MapCollisionEntry.hpp>

int TSmallEnemyManager::mBlockWaitTime   = 400;
f32 TSmallEnemyManager::mBlockMoveSpeed  = 2.0f;
f32 TSmallEnemyManager::mBlockWaitMoveY  = 200.0f;
u32 TSmallEnemyManager::mChangeBlockTime = 2500;
f32 TSmallEnemyManager::mBlockXZScale    = 1.5f;
f32 TSmallEnemyManager::mBlockYScale     = 0.6f;
u8 TSmallEnemyManager::mTestJuiceType = TModelWaterManager::WATER_TYPE_NORMAL;

bool TSmallEnemy::mIsPolluter    = true;
bool TSmallEnemy::mIsAmpPolluter = true;

TSmallEnemyParams::TSmallEnemyParams(const char* name)
    : TSpineEnemyParams(name)
    , PARAM_INIT(mSLJumpForce, 10.0f)
    , PARAM_INIT(mSLSearchLength, 800.0f)
    , PARAM_INIT(mSLSearchHeight, 600.0f)
    , PARAM_INIT(mSLSearchAware, 400.0f)
    , PARAM_INIT(mSLSearchAngle, 90.0f)
    , PARAM_INIT(mSLGiveUpLength, 2000.0f)
    , PARAM_INIT(mSLGiveUpHeight, 650.0f)
    , PARAM_INIT(mSLAttackWait, 120)
    , PARAM_INIT(mSLFreezeWait, 300)
    , PARAM_INIT(mSLDamageRadius, 80)
    , PARAM_INIT(mSLDamageHeight, 60)
    , PARAM_INIT(mSLAttackRadius, 80)
    , PARAM_INIT(mSLAttackHeight, 60)
    , PARAM_INIT(mSLTurnSpeedLow, 3.0f)
    , PARAM_INIT(mSLTurnSpeedHigh, 5.0f)
    , PARAM_INIT(mSLBodyScaleLow, 0.108f)
    , PARAM_INIT(mSLBodyScaleHigh, 0.11f)
    , PARAM_INIT(mSLGenItemRate, 50.0f)
    , PARAM_INIT(mSLGenEggRate, 10.0f)
    , PARAM_INIT(mSLPolluteRange, 5)
    , PARAM_INIT(mSLWaitTime, 100)
    , PARAM_INIT(mSLPolluteRMin, 1)
    , PARAM_INIT(mSLPolluteRMax, 3)
    , PARAM_INIT(mSLPolluteCycle, 300)
    , PARAM_INIT(mSLStampRange, 5)
    , PARAM_INIT(mSLPolluteInterval, 60)
    , PARAM_INIT(mSLGenerateOnlyDead, 0)
    , mTurnSpeedRange(0.0f, 1.0f)
    , mBodyScaleRange(0.0f, 1.0f)
{
	TParams::load(mPrmPath);

	mTurnSpeedRange.mMin = mSLTurnSpeedLow.get();
	mTurnSpeedRange.mMax = mSLTurnSpeedHigh.get();
	mBodyScaleRange.mMin = mSLBodyScaleLow.get();
	mBodyScaleRange.mMax = mSLBodyScaleHigh.get();
}

TSmallEnemyManager::TSmallEnemyManager(const char* name)
    : TEnemyManager(name)
    , mPollutionStampId(0)
    , mDeadWaitTime(60)
{
}

void TSmallEnemyManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "default.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

void TSmallEnemyManager::load(JSUMemoryInputStream& stream)
{
	TEnemyManager::load(stream);
}

void TSmallEnemyManager::loadAfter()
{
	TEnemyManager::loadAfter();
	ResTIMG* img = (ResTIMG*)JKRGetResource("/common/timg/down_osen.bti");
	mPollutionStampId
	    = gpPollution->getCounterLayer().registerTexStamp(1, mCapacity, img);
}

void TSmallEnemyManager::createEnemies(int param_1)
{
	TEnemyManager::createEnemies(param_1);
	initSetEnemies();
}

TSmallEnemy* TSmallEnemyManager::getHolder(int param_1)
{
	for (int i = 0; i < getActiveObjNum(); ++i)
		if (i != param_1 && getObj(i)->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT))
			return (TSmallEnemy*)getObj(i);
	return nullptr;
}

TSmallEnemy::TSmallEnemy(const char* name)
    : TSpineEnemy(name)
    , unk150(0)
    , unk154(1.0f)
    , unk158(1.0f)
    , mCurrentBckAnm(-1)
    , mSprayedByWaterCooldown(0)
    , mCanBePickedUp(false)
    , unk165(0)
    , unk174(0)
    , mJuiceBlock(0)
    , mCoinId(-1)
    , mEventCoin(nullptr)
    , mIsAttacker(false)
    , unk185(TModelWaterManager::WATER_TYPE_NORMAL)
    , unk188(1.0f)
    , mDroppedCoinCount(0)
{
}

void TSmallEnemy::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActorFromNthData(0, 0);
}

void TSmallEnemy::init(TLiveManager* manager)
{
	mManager = manager;
	manager->manageActor(this);

	setMActorAndKeeper();

	onLiveFlag(LIVE_FLAG_DEAD);
	if (SMSGetMarDirector()->getCurrentStage() == 2
	    && SMSGetMarDirector()->getCurrentScenario() == 0)
		onLiveFlag(LIVE_FLAG_ENABLE_FAST_CUBE_CULLING);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	unk158 = 1.0f;

	mTurnSpeed = getSaveParams()->mTurnSpeedRange.rand();
	mBodyScale = getSaveParams()->mBodyScaleRange.rand();

	unk154            = mBodyScale;
	mBodyRadius       = getSaveParams()->mSLBodyRadius.get();
	mWallRadius       = getSaveParams()->mSLWallRadius.get();
	mHeadHeight       = getSaveParams()->mSLHeadHeight.get();
	mScaledBodyRadius = getBodyRadius() * 15.0f;

	f32 attackRadius = getSaveParams()->mSLAttackRadius.get();
	f32 attackHeight = getSaveParams()->mSLAttackHeight.get();
	f32 damageRadius = getSaveParams()->mSLDamageRadius.get();
	f32 damageHeight = getSaveParams()->mSLDamageHeight.get();

	initHitActor(0, 5,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_ENEMY | HIT_CATEGORY_BOSS,
	             attackRadius * mBodyScale, attackHeight * mBodyScale,
	             damageRadius * mBodyScale, damageHeight * mBodyScale);

	mGroundPlane = TMap::getIllegalCheckData();
	if (!unk124->getGraph() || unk124->getGraph()->isDummy())
		unk124->init(gpConductor->getGraphByName("main"));

	setGoal((THitActor*)gpMarioAddress);
	initAnmSound();
}

void TSmallEnemy::load(JSUMemoryInputStream& stream)
{
	TSpineEnemy::load(stream);
	stream >> mCoinId;
	if (mCoinId != 0x65)
		mDroppedCoinCount = 1;
	reset();
}

void TSmallEnemy::loadAfter()
{
	mEventCoin = TItemManager::newAndRegisterCoin(mCoinId);
}

void TSmallEnemy::behaveToWater(THitActor* param_1)
{
	if (mSpine->getCurrentNerve() != &TNerveSmallEnemyFreeze::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveSmallEnemyDie::theNerve()) {
		mSpine->pushNerve(&TNerveSmallEnemyFreeze::theNerve());
	}
}

void TSmallEnemy::sendAttackMsgToMario()
{
	SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
}

void TSmallEnemy::attackToMario()
{
	sendAttackMsgToMario();

	JGeometry::TVec3<f32> posDelta(0, 0, 0);

	JGeometry::TVec3<f32> toMario(mPosition.x - SMS_GetMarioPos().x,
	                              mPosition.y - SMS_GetMarioPos().y,
	                              mPosition.z - SMS_GetMarioPos().z);
	MsVECNormalize(&toMario, &toMario);
	mVelocity.x = toMario.x;
	mVelocity.z = toMario.z;
	toMario *= getBodyRadius();
	posDelta += toMario;
	mPositionDelta = posDelta;
}

void TSmallEnemy::reset()
{
	TSpineEnemy::reset();
	unk158 = 1.0f;

	mTurnSpeed = getSaveParams()->mTurnSpeedRange.rand();
	mBodyScale = getSaveParams()->mBodyScaleRange.rand();

	unk190 = unk154 = mBodyScale;

	mBodyRadius       = getSaveParams()->mSLBodyRadius.get();
	mWallRadius       = getSaveParams()->mSLWallRadius.get();
	mHeadHeight       = getSaveParams()->mSLHeadHeight.get();
	mScaledBodyRadius = getBodyRadius() * 15.0f;

	resetHitPoints();

	offLiveFlag(LIVE_FLAG_DEAD);
	offLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
	offLiveFlag(LIVE_FLAG_MELT_ON_DEATH);
	offLiveFlag(LIVE_FLAG_HIDDEN);

	if (getSaveParams()->mSLGenerateOnlyDead.get())
		offLiveFlag(LIVE_FLAG_RECYCLABLE);
	else
		onLiveFlag(LIVE_FLAG_RECYCLABLE);

	unk124->mPrevIdx = -1;
	goToShortestNextGraphNode();
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mSpine->reset();
	mSpine->pushAfterCurrent(mSpine->getDefault());
	mScaling.set(mBodyScale, mBodyScale, mBodyScale);

	mSprayedByWaterCooldown = 0;
	unk165                  = 0;
	mIsAttacker             = false;

	f32 attackRadius = getSaveParams()->getSLAttackRadius();
	f32 attackHeight = getSaveParams()->getSLAttackHeight();
	f32 damageRadius = getSaveParams()->getSLDamageRadius();
	f32 damageHeight = getSaveParams()->getSLDamageHeight();

	attackRadius *= mBodyScale;
	attackHeight *= mBodyScale;
	damageRadius *= mBodyScale;
	damageHeight *= mBodyScale;

	setHitParams(attackRadius, attackHeight, damageRadius, damageHeight);

	mCanBePickedUp = false;

	MsMtxSetXYZRPH(getModel()->getBaseTRMtx(), mPosition.x, mPosition.y,
	               mPosition.z, mRotation.x, mRotation.y, mRotation.z);
	getMActor()->calc();
}

void TSmallEnemy::forceKill()
{
	if (!(mGroundPlane->isIllegalData()
	      || (!mGroundPlane->isDeathPlane() && !mGroundPlane->isPool()
	          && !mGroundPlane->isWaterSurface())
	      || isAirborne() || checkLiveFlag(LIVE_FLAG_NO_BIND))
	    || !gpMap->isInArea(mPosition.x, mPosition.z)) {

		if (mSpine->getCurrentNerve() != &TNerveSmallEnemyDie::theNerve()) {
			mSpine->reset();
			mSpine->setNext(&TNerveSmallEnemyDie::theNerve());
			mSpine->pushAfterCurrent(mSpine->getDefault());

			onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
			mHitPoints = 1;
		}
	}
}

void TSmallEnemy::genRandomItem()
{
	if (!getSaveParams())
		return;

	setAfterDeadEffect();
	genEventCoin();
	if (!checkLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS | LIVE_FLAG_DEAD))
		generateItem();
}

void TSmallEnemy::genEventCoin()
{
	if (checkLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS))
		return;

	if (mEventCoin) {
		TCoin* coin;
		if (mEventCoin->isActorType(ACTOR_TYPE_COIN)) {
			coin = (TCoin*)gpItemManager->makeObjAppear(ACTOR_TYPE_COIN);
		} else {
			coin = mEventCoin;
			coin->appear();
		}

		if (coin) {
			coin->mPosition = mPosition;
			coin->mVelocity.set(0, 20, 0);
			coin->offLiveFlag(LIVE_FLAG_NO_BIND);
			--mDroppedCoinCount;
		}
	}

	if (mDroppedCoinCount > 0) {
		for (int i = 0; i < mDroppedCoinCount; ++i) {
			Mtx rotMtx;

			MsMtxSetRotY(rotMtx, 360.0f / mDroppedCoinCount * i + mRotation.y);

			Vec offset;
			offset.x = 0.0f;
			offset.y = 0.0f;
			offset.z = 100.0f;
			if (mDroppedCoinCount == 1)
				offset.z = 1.0f;

			MTXMultVec(rotMtx, &offset, &offset);

			TCoin* coin = (TCoin*)gpItemManager->makeObjAppear(
			    mPosition.x + offset.x, mPosition.y, mPosition.z + offset.z,
			    ACTOR_TYPE_COIN, false);
			if (coin) {
				coin->mPosition.y = mPosition.y;
				MsVECNormalize(&offset, &offset);
				coin->mVelocity.set(offset.x * 4,
				                    TMsRange<f32>(8.0f, 16.0f).rand(),
				                    offset.z * 4);
				coin->offLiveFlag(LIVE_FLAG_NO_BIND);
			}
		}
	}
}

void TSmallEnemy::setAfterDeadEffect()
{
	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_ENM_DISAP_A, &mPosition, 0, nullptr))
		emitter->setGlobalScale(mScaling);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_ENM_DISAP_B, &mPosition, 0, nullptr))
		emitter->setGlobalScale(mScaling);

	SMSGetMSound()->startSoundActor(MSD_SE_EN_COMMON_SMOKE, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TSmallEnemy::generateItem()
{
	f32 rand     = TMsRange<f32>(0.0f, 100.0f).rand();
	f32 eggRate  = getSaveParams()->mSLGenEggRate.get();
	f32 itemRate = getSaveParams()->mSLGenItemRate.get();
	if (rand < eggRate + itemRate && !mGroundPlane->isIllegalData())
		gpMapObjManager->makeObjAppear(mPosition.x, mGroundHeight, mPosition.z,
		                               ACTOR_TYPE_ITEM_UNK8, true);
}

bool TSmallEnemy::isCollidMove(THitActor* param_1)
{
	if (param_1->getHitCategory() == HIT_CATEGORY_MAP_OBJECT)
		return false;

	if (!((TLiveActor*)param_1)->isAirborne() && !isAirborne())
		return true;

	return false;
}

void TSmallEnemy::moveObject()
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	f32 attackRadius = getSaveParams()->getSLAttackRadius();
	f32 attackHeight = getSaveParams()->getSLAttackHeight();
	f32 damageRadius = getSaveParams()->getSLDamageRadius();
	f32 damageHeight = getSaveParams()->getSLDamageHeight();

	f32 scale = mBodyScale;

	mAttackRadius = attackRadius * scale;
	mAttackHeight = attackHeight * scale;
	mDamageRadius = damageRadius * scale;
	mDamageHeight = damageHeight * scale;

	calcEntryRadius();
	ensureTakeSituation();
	mPositionDelta.zero();
	mRotationDelta.zero();
	control();

	if (!isInhibitedForceMove())
		calcRideMomentum();

	for (int i = 0; i < getColNum(); ++i) {
		THitActor* col = getCollision(i);
		if (col->isActorType(ACTOR_TYPE_MARIO)) {
			attackToMario();
			continue;
		}

		if (!isCollidMove(col))
			continue;

		JGeometry::TVec3<f32> posDelta;
		posDelta.zero();

		JGeometry::TVec3<f32> toCol(mPosition.x - col->mPosition.x,
		                            mPosition.y - col->mPosition.y,
		                            mPosition.z - col->mPosition.z);
		if (toCol.x == 0.0f && toCol.y == 0.0f && toCol.z == 0.0f)
			toCol.x += 1;

		MsVECNormalize(&toCol, &toCol);
		toCol *= mMarchSpeed * 3.0f * unk158;

		posDelta += toCol;
		mPositionDelta = posDelta;
	}

	bind();
	forceKill();
	setBehavior();

	mPosition += mPositionDelta;
	mRotation += mRotationDelta;

	if (mSprayedByWaterCooldown > 0)
		++mSprayedByWaterCooldown;

	if (mSprayedByWaterCooldown > 30)
		mSprayedByWaterCooldown = 0;

	if (mMapCollisionManager)
		mMapCollisionManager->moveActiveCollisionSRT(mPosition, mRotation,
		                                             mScaling);

	if (!isInhibitedForceMove())
		calcRidePos();
}

void TSmallEnemy::updateAnmSound() { TSpineEnemy::updateAnmSound(); }

BOOL TSmallEnemy::receiveMessage(THitActor* sender, u32 message)
{
	if (isEatenByYosshi() && message == HIT_MESSAGE_TAKE && !mHolder) {
		onHitFilter(HIT_FILTER_NO_COLLISION);
		mHolder = (TTakeActor*)sender;
		behaveToTaken(sender);
		return true;
	}

	if ((message == HIT_MESSAGE_PUT || message == HIT_MESSAGE_THROWN)
	    && mHolder == sender) {
		mHolder = nullptr;
		behaveToRelease();
		offHitFilter(HIT_FILTER_NO_COLLISION);
		return true;
	}

	if (message == HIT_MESSAGE_TRAMPLE || message == HIT_MESSAGE_HIP_DROP
	    || message == HIT_MESSAGE_SUPER_HIP_DROP || message == HIT_MESSAGE_UNKB
	    || (mActorType == ACTOR_TYPE_AMI_NOKO
	        && message == HIT_MESSAGE_PUNCH)) {
		if (isHitValid(message)) {
			mIsAttacker = false;
			kill();
		}
		return true;
	}

	if (message == HIT_MESSAGE_UNKD) {
		mHitPoints = 0;
		onLiveFlag(LIVE_FLAG_DEAD);
		onHitFilter(HIT_FILTER_NO_COLLISION);
	}

	if (message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT, &sender->mPosition,
		                             0, nullptr);
		SMSGetMSound()->startSoundSet(MSD_SE_EN_COMMON_W_HIT_OK, &mPosition, 0,
		                              0.0f, 0, 0, 4);
		if (mSprayedByWaterCooldown == 0) {
			mSprayedByWaterCooldown = 1;
			if (!changeByJuice()) {
				decHpByWater(sender);
				behaveToWater(sender);
			}
		}

		return true;
	}

	return false;
}

bool TSmallEnemy::changeByJuice()
{
	if (gpModelWaterManager->isWaterType(
	        TModelWaterManager::WATER_TYPE_ORANGE_JUICE)
	    || gpModelWaterManager->isWaterType(
	        TModelWaterManager::WATER_TYPE_PURPLE_JUICE)
	    || gpModelWaterManager->isWaterType(
	        TModelWaterManager::WATER_TYPE_PINK_JUICE)
	    || TSmallEnemyManager::mTestJuiceType
	           != TModelWaterManager::WATER_TYPE_NORMAL) {

		if (mJuiceBlock)
			return true;

		TJuiceBlock* block = (TJuiceBlock*)gpMapObjManager->makeObjAppear(
		    mPosition.x, mPosition.y, mPosition.z, ACTOR_TYPE_JUICE_BLOCK,
		    true);
		mJuiceBlock = block;

		if (!mJuiceBlock)
			return false;

		mJuiceBlock->mScaling.set(0.1f, 0.1f, 0.1f);
		mJuiceBlock->unk140.set(0.0f, 0.0f, 0.0f);
		mJuiceBlock->mRotation.set(0.0f, mRotation.y, 0.0f);

		mJuiceBlock->unk14C = this;
		mJuiceBlock->offLiveFlag(LIVE_FLAG_HIDDEN);
		onHitFilter(HIT_FILTER_NO_COLLISION);
		onLiveFlag(LIVE_FLAG_HIDDEN);
		onLiveFlag(LIVE_FLAG_NO_BIND);

		mSpine->pushNerve(&TNerveSmallEnemyChange::theNerve());

		unk185 = gpModelWaterManager->getWaterType();
		if (TSmallEnemyManager::mTestJuiceType
		    != TModelWaterManager::WATER_TYPE_NORMAL)
			unk185 = TSmallEnemyManager::mTestJuiceType;

		switch (unk185) {
		case TModelWaterManager::WATER_TYPE_ORANGE_JUICE:
			block->unk138.r = 0x1C2;
			block->unk138.g = 0xDC;
			block->unk138.b = 0x50;
			break;
		case TModelWaterManager::WATER_TYPE_PURPLE_JUICE:
			block->unk138.r = 0x118;
			block->unk138.g = 0x6E;
			block->unk138.b = 0x154;
			break;
		case TModelWaterManager::WATER_TYPE_PINK_JUICE:
			block->unk138.r = 0x1E0;
			block->unk138.g = 0xFA;
			block->unk138.b = 0x154;
			break;
		}

		offLiveFlag(LIVE_FLAG_RECYCLABLE);
		return true;
	}

	return false;
}

int TSmallEnemy::getChangeBlockTime()
{
	return TSmallEnemyManager::mChangeBlockTime;
}

bool TSmallEnemy::changeMove()
{
	if (mSpine->getTime() <= TSmallEnemyManager::mBlockWaitTime * 0.2f) {
		f32 time = TSmallEnemyManager::mBlockWaitTime * 0.2f;

		mJuiceBlock->mPosition.y
		    = mPosition.y
		      + TSmallEnemyManager::mBlockWaitMoveY * 2.0f
		            * MsSin(mSpine->getTime() * 130.0f / time) * unk188;

		mJuiceBlock->mRotation.y
		    = mRotation.y + mSpine->getTime() * 1080.0f / time;
	} else {
		if (mSpine->getTime() > TSmallEnemyManager::mBlockWaitTime) {
			if (mSpine->getTime() > getChangeBlockTime() - 200) {
				if (mSpine->getTime() % 20 < 10) {
					mJuiceBlock->onLiveFlag(LIVE_FLAG_HIDDEN);
				} else {
					mJuiceBlock->offLiveFlag(LIVE_FLAG_HIDDEN);
				}
			}

			switch (unk185) {
			case TModelWaterManager::WATER_TYPE_ORANGE_JUICE:
				return false;
			case TModelWaterManager::WATER_TYPE_PURPLE_JUICE: {
				JGeometry::TVec3<f32> local_38(0.0f, 0.0f, 1.0f);
				Mtx afStack_68;
				MsMtxSetRotRPH(afStack_68, 0.0f, mRotation.y, 0.0f);
				MTXMultVec(afStack_68, &local_38, &local_38);
				mJuiceBlock->mPosition.x
				    += local_38.x * TSmallEnemyManager::mBlockMoveSpeed;
				mJuiceBlock->mPosition.z
				    += local_38.z * TSmallEnemyManager::mBlockMoveSpeed;

				if (gpMap->isTouchedOneWallAndMoveXZ(
				        &mJuiceBlock->mPosition.x, mJuiceBlock->mPosition.y,
				        &mJuiceBlock->mPosition.z, mBodyRadius * 20.0f))
					return true;

				JGeometry::TVec3<f32> local_74 = mJuiceBlock->mPosition;
				local_74.x += local_38.x * 300.0f;
				local_74.z += local_38.z * 300.0f;

				const TBGCheckData* local_2C;
				f32 d = gpMap->checkGround(local_74.x, local_74.y + mHeadHeight,
				                           local_74.z, &local_2C);
				if (d > mJuiceBlock->mPosition.y)
					return true;
				break;
			}

			case TModelWaterManager::WATER_TYPE_PINK_JUICE: {
				mJuiceBlock->mPosition.y += TSmallEnemyManager::mBlockMoveSpeed;
				const TBGCheckData* local_2C;
				f32 d = gpMap->checkRoof(mJuiceBlock->mPosition.x,
				                         mJuiceBlock->mPosition.y + mHeadHeight,
				                         mJuiceBlock->mPosition.z, &local_2C);
				if (local_2C && mJuiceBlock->mPosition.y + mHeadHeight > d
				    && local_2C->mActor != mJuiceBlock)
					return true;
				break;
			}

			default:
				return false;
			}

			Vec local_80;
			local_80.x = 0.2f;
			local_80.y = 0.0f;
			local_80.z = 0.0f;
			Mtx rotMtx;
			MsMtxSetRotRPH(rotMtx, 0.0f, mRotation.y, 0.0f);
			MTXMultVec(rotMtx, &local_80, &local_80);
			if (mSpine->getTime() % 30 > 15) {
				mJuiceBlock->mPosition.y += 0.5f;
				mJuiceBlock->mPosition.x += local_80.x;
				mJuiceBlock->mPosition.z += local_80.z;
			} else {
				mJuiceBlock->mPosition.y -= 0.5f;
				mJuiceBlock->mPosition.x -= local_80.x;
				mJuiceBlock->mPosition.z -= local_80.z;
			}
		}
	}

	return false;
}

void TSmallEnemy::scalingChangeActor()
{
	f32 xzScale = MsClamp(mJuiceBlock->unk140.x + 0.02f, 0.0f,
	                      TSmallEnemyManager::mBlockXZScale);

	mJuiceBlock->unk140.x = mJuiceBlock->unk140.z = xzScale;
	mJuiceBlock->mScaling.x = mJuiceBlock->mScaling.z = xzScale;

	f32 yScale              = MsClamp(mJuiceBlock->unk140.y + 0.01f, 0.0f,
	                                  TSmallEnemyManager::mBlockYScale);
	mJuiceBlock->unk140.y   = yScale;
	mJuiceBlock->mScaling.y = yScale;
}

void TSmallEnemy::changeOut()
{
	SMSGetMSound()->startSoundActor(MSD_SE_EN_TELSA_RECOVER, &mPosition, 0,
	                                nullptr, 0, 4);

	kill();
	mPosition = mJuiceBlock->mPosition;

	gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_TLS_CHANGE,
	                                            &mPosition, 0, nullptr);
	getMActor()->setFrameRate(SMSGetAnmFrameRate(), ANM_TYPE_BCK);
	mJuiceBlock->kill();
	mJuiceBlock = nullptr;
}

void TSmallEnemy::decHpByWater(THitActor* param_1)
{
	// TODO: not actually a TWaterHItActor, IDK what it is
	s16 uVar2
	    = gpModelWaterManager->getParticleAttack((TWaterHitActor*)param_1);
	if (uVar2 < 1)
		uVar2 = 1;

	u8 hitPoints = mHitPoints;
	if (hitPoints < uVar2) {
		mHitPoints = 0;
		return;
	}

	mHitPoints = hitPoints - uVar2;
}

void TSmallEnemy::kill()
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	mHitPoints = 1;
	if (mSpine->getCurrentNerve() != &TNerveSmallEnemyDie::theNerve()) {
		mSpine->reset();
		mSpine->setNext(&TNerveSmallEnemyDie::theNerve());
		mSpine->pushAfterCurrent(&TNerveSmallEnemyDie::theNerve());
	}

	onLiveFlag(LIVE_FLAG_UNK40);
}

bool TSmallEnemy::isFindMario(float param_1)
{
	if (SMSGetMarDirector()->isDemoModeNow())
		return false;

	if (isAirborne())
		return false;

	return !isMarioInWater() && isFindMarioFromParam(param_1);
}

bool TSmallEnemy::isMarioInWater() const
{
	return (SMS_CheckMarioFlag(MARIO_FLAG_VISIBLE)
	        || SMS_CheckMarioFlag(MARIO_FLAG_IN_SHALLOW_WATER))
	       || SMS_GetMarioGroundPlane()->isWaterSurface()
	       || SMS_CheckMarioFlag(MARIO_FLAG_IN_WATER);
}

#pragma dont_inline on
bool TSmallEnemy::isFindMarioFromParam(float param_1) const
{
	TSmallEnemyParams* prms = getSaveParams();

	f32 searchHeight = prms->mSLSearchHeight.get();

	if (abs(SMS_GetMarioPos().y - mPosition.y) < searchHeight) {

		JGeometry::TVec3<f32> marioPos = SMS_GetMarioPos();

		f32 searchLength = prms->mSLSearchLength.get();
		f32 searchAngle  = prms->mSLSearchAngle.get();
		f32 searchAware  = prms->mSLSearchAware.get();

		searchLength *= param_1;
		searchAngle *= param_1;
		searchAware *= param_1;
		if (isInSight(marioPos, searchLength, searchAngle, searchAware))
			return true;
		else
			return false;
	}

	return false;
}
#pragma dont_inline off

void TSmallEnemy::generateEffectColumWater()
{
	if (checkLiveFlag(LIVE_FLAG_CLIPPED_OUT))
		return;

	TEffectColumWater* enemy
	    = (TEffectColumWater*)gpConductor->makeOneEnemyAppear(
	        mPosition, "エフェクト水柱マネージャー", 0);

	if (!enemy)
		return;

	enemy->generate(mPosition, mScaling);

	SMSGetMSound()->startSoundActor(MSD_SE_EN_TOBIPUKU_TOWATER, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TSmallEnemy::setBckAnm(int index)
{
	mCurrentBckAnm = index;
	mMActor->setBckFromIndex(index);
	setAnmSound(getBas(index));
}

void TSmallEnemy::expandCollision()
{
	f32 attackRadius = getSaveParams()->getSLAttackRadius();
	f32 attackHeight = getSaveParams()->getSLAttackHeight();
	f32 damageRadius = getSaveParams()->getSLDamageRadius();
	f32 damageHeight = getSaveParams()->getSLDamageHeight();

	f32 scale = unk190 / unk154;
	setHitParams(attackRadius * scale, attackHeight * scale,
	             damageRadius * scale, damageHeight * scale);
}

bool TSmallEnemy::isEaten()
{
	if (mHolder && mHolder->getHeldObject() == this) {
		MtxPtr mtx = mHolder->getTakingMtx();
		if (mtx) {
			getModel()->setBaseTRMtx(mtx);
			mPosition.set(mtx[0][3], mtx[1][3], mtx[2][3]);

			return true;
		}
	}
	return false;
}

bool TSmallEnemy::isHitWallInBound()
{
	mWallRadius = 25.0f;
	TBGWallCheckRecord local_3C(mPosition.x, mPosition.y + mHeadHeight,
	                            mPosition.z, mWallRadius * mBodyScale * 1.1f, 1,
	                            0);

	if (gpMap->isTouchedWallsAndMoveXZ(&local_3C)) {
		f32 sVar2 = matan(local_3C.mResultWalls[0]->mNormal.z,
		                  local_3C.mResultWalls[0]->mNormal.x)
		            * (360.0f / 65536.0f);

		JGeometry::TVec3<f32> v(mVelocity.x, 0.0f, mVelocity.z);
		if (v.dot(local_3C.mResultWalls[0]->getNormal()) > 0.0f)
			return false;

		mPosition.x = local_3C.mCenter.x;
		mPosition.z = local_3C.mCenter.z;
		mRotation.y = sVar2;

		onLiveFlag(LIVE_FLAG_NO_BIND);
		onHitFilter(HIT_FILTER_NO_COLLISION);

		return true;
	}

	return false;
}

void TSmallEnemy::behaveToHitOthers(THitActor* param_1)
{
	if (!isCollidMove(param_1))
		return;

	JGeometry::TVec3<f32> result(0.0f, 0.0f, 0.0f);

	JGeometry::TVec3<f32> local_14(mPosition.x - param_1->mPosition.x,
	                               mPosition.y - param_1->mPosition.y,
	                               mPosition.z - param_1->mPosition.z);

	if (local_14.x == 0.0f && local_14.y == 0.0f && local_14.z == 0.0f)
		local_14.x += 1.0f;

	MsVECNormalize(&local_14, &local_14);

	local_14.scale(mMarchSpeed * 3.0f * unk158);

	result += local_14;
	mPositionDelta = result;
}

void TSmallEnemy::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (!SMSGetMarDirector()->isDemoModeNow()
	    && SMSGetMarDirector()->isTalkModeNow()) {
		performOnlyDraw(cue, graphics);
		return;
	}

	TSpineEnemy::perform(cue, graphics);
}

DEFINE_NERVE(TNerveSmallEnemyDie, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();
	if (spine->getTime() == 0) {
		self->decHitPoints();

		if (self->getHitPoints() == 0) {
			self->onHitFilter(HIT_FILTER_NO_COLLISION);
			if (self->getGroundPlane()->isWaterSurface() && !self->isAirborne())
				self->generateEffectColumWater();
		}

		if (self->checkLiveFlag(TSmallEnemy::LIVE_FLAG_MELT_ON_DEATH)) {
			self->setMeltAnm();
		} else {
			if (self->checkUnk150(0x20)) {
				TSmallEnemyManager* man
				    = (TSmallEnemyManager*)self->getManager();
				gpPollution->stamp(man->getPollutionStampId(),
				                   self->getPosition().x, self->getPosition().y,
				                   self->getPosition().z,
				                   man->getSaveParam2()->getSLStampRange()
				                       * 32.0f * self->getUnk158());
			}
			if (self->getHitPoints() == 0) {
				self->onLiveFlag(LIVE_FLAG_NO_SHADOW);
				self->setDeadAnm();
				self->setDeadEffect();
			} else {
				return true;
			}
		}
	}

	int uVar8 = ((TSmallEnemyManager*)self->getManager())->mDeadWaitTime;
	if (self->getGroundPlane()->isWaterSurface())
		uVar8 = 0;

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)
	        && spine->getTime() > uVar8
	                                  + self->getMActor()
	                                        ->getFrameCtrl(ANM_TYPE_BCK)
	                                        ->getEnd()
	    || spine->getTime() > 360 || self->isAttacker() != false) {
		self->genRandomItem();
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		self->onLiveFlag(LIVE_FLAG_DEAD);
		self->onLiveFlag(LIVE_FLAG_NO_SHADOW);
		self->offLiveFlag(LIVE_FLAG_HIDDEN);
		self->offLiveFlag(TSmallEnemy::LIVE_FLAG_MELT_ON_DEATH);
		self->mHolder = nullptr;
		self->stopAnmSound();

		spine->reset();
		spine->setNext(&TNerveSmallEnemyDie::theNerve());
		spine->pushAfterCurrent(spine->getDefault());

		return true;
	} else {
		return false;
	}
}

DEFINE_NERVE(TNerveSmallEnemyFreeze, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();

	int freezeTime = self->getSaveParams()->getSLFreezeWait();

	if (spine->getTime() == 0)
		self->setFreezeAnm();
	if (self->checkCurAnmEnd(ANM_TYPE_BCK) && spine->getTime() >= freezeTime)
		return true;
	else
		return false;
}

DEFINE_NERVE(TNerveSmallEnemyJump, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();

	if (spine->getTime() == 0) {
		if (self->isJumping()
		    || self->checkLiveFlag(TSmallEnemy::LIVE_FLAG_UNK40000))
			return true;

		self->jumpBehavior();

		JGeometry::TVec3<f32> v = self->getVelocity();
		v.y = self->getSaveParams()->getSLJumpForce() * self->getBodyScale();
		self->setVelocity(v);

		self->onLiveFlag(TSpineEnemy::LIVE_FLAG_JUMPING);
		self->onLiveFlag(LIVE_FLAG_AIRBORNE);
	}

	if (!self->isAirborne())
		return true;
	else
		return false;
}

DEFINE_NERVE(TNerveSmallEnemyHitWaterJump, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();

	if (spine->getTime() == 0) {
		if (self->isJumping()
		    || self->checkLiveFlag(TSmallEnemy::LIVE_FLAG_UNK40000))
			return true;

		self->setWaitAnm();
		self->jumpBehavior();

		JGeometry::TVec3<f32> v = self->mVelocity;
		v.y                     = self->getSaveParams()->mSLJumpForce.get();
		self->mVelocity         = v;

		self->onLiveFlag(TSpineEnemy::LIVE_FLAG_JUMPING);
		self->onLiveFlag(LIVE_FLAG_AIRBORNE);

		self->mRotation.y += TMsRange<f32>(30.0f, 100.0f).rand();
	}

	self->mRotation.y += TMsRange<f32>(4.0f, 10.0f).rand();

	if (!self->isAirborne() || spine->getTime() > 360) {
		self->endHitWaterJump();
		return true;
	} else {
		return false;
	}
}

DEFINE_NERVE(TNerveSmallEnemyWait, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();

	if (spine->getTime() == 0)
		self->setWaitAnm();

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)
	    && spine->getTime() > self->getSaveParams()->getSLWaitTime())
		return true;
	else
		return false;
}

DEFINE_NERVE(TNerveSmallEnemyChange, TLiveActor)
{
	TSmallEnemy* self = (TSmallEnemy*)spine->getBody();

	int changeTime = self->getChangeBlockTime();

	if (spine->getTime() == 0) {
		self->getMActor()->setFrameRate(0.0f, ANM_TYPE_BCK);
		gpMarioParticleManager->emitAndBindToPosPtr(0xCD, &self->getPosition(),
		                                            0, nullptr);
	}
#if !defined(VERSION_GMSJ01)
	self->getMActor()->setFrameRate(0.0f, ANM_TYPE_BCK);
#endif
	self->scalingChangeActor();
	if (self->changeMove() || spine->getTime() > changeTime) {
		self->changeOut();
		return true;
	} else {
		return false;
	}
}
