#include <MoveBG/Item.hpp>
#include <MoveBG/ItemManager.hpp>
#include <Map/MapMirror.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <System/Application.hpp>
#include <System/StageUtil.hpp>
#include <System/FlagManager.hpp>
#include <System/MarDirector.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <Strategic/MirrorActor.hpp>
#include <Strategic/question.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/WaterGun.hpp>
#include <Player/Yoshi.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/MActorUtil.hpp>
#include <Strategic/ObjModel.hpp>
#include <Camera/Camera.hpp>
#include <Camera/CameraMapTool.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <GC2D/GCConsole2.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoaderFlags.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

f32 TItem::mAppearedScaleSpeed = 0.01f;

void TItem::appeared()
{
	if (checkMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING) && !isStateTimerEngaged()) {
		if (mContainer != nullptr)
			mContainer->receiveMessage(this, HIT_MESSAGE_ATTACH);

		if (isActorType(ACTOR_TYPE_COIN_RED)
		    || isActorType(ACTOR_TYPE_COIN_BLUE)) {
			SMSGetMSound()->startSoundActor(MSD_SE_SY_COIN_DISAPPEAR,
			                                &mPosition, 0, nullptr, 0, 4);
		}
	}

	TMapObjGeneral::appeared();
}

void TItem::taken(THitActor* param_1)
{
	param_1->receiveMessage(this, HIT_MESSAGE_ATTACK);
	kill();
	if (checkMapObjFlag(MAP_OBJ_FLAG_RESPAWNING)) {
		makeObjDefault();
		appear();
	}
}

void TItem::touchPlayer(THitActor* param_1)
{
	if ((param_1->isActorType(ACTOR_TYPE_MARIO)
	     || param_1->isActorType(ACTOR_TYPE_YOSHI_TONGUE))
	    && !checkHitFilter(HIT_FILTER_NO_COLLISION))
		taken(param_1);
}

BOOL TItem::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_SPRAYED_BY_WATER)
		return false;

	if (message == HIT_MESSAGE_UNKB) {
		taken(sender);
		return true;
	}

	return TMapObjGeneral::receiveMessage(sender, message);
}

void TItem::calcRootMatrix()
{
	if (!checkMapObjFlag(MAP_OBJ_FLAG_UNK8000000))
		TMapObjGeneral::calcRootMatrix();
}

void TItem::calc()
{
	if (!checkMapObjFlag(MAP_OBJ_FLAG_UNK4000000) && !isState(STATE_HOLDING)) {
		const TMtx34f& src = gpItemManager->unk40;
		MtxPtr mtx         = checkMapObjFlag(MAP_OBJ_FLAG_NO_ANIMATIONS)
		                         ? getModel()->getAnmMtx(0)
		                         : getModel()->getBaseTRMtx();

		mtx[0][0] = src[0][0];
		mtx[0][1] = src[0][1];
		mtx[0][2] = src[0][2];
		mtx[0][3] = mPosition.x;

		mtx[1][0] = src[1][0];
		mtx[1][1] = src[1][1];
		mtx[1][2] = src[1][2];
		mtx[1][3] = mPosition.y;

		mtx[2][0] = src[2][0];
		mtx[2][1] = src[2][1];
		mtx[2][2] = src[2][2];
		mtx[2][3] = mPosition.z;
	}

#if defined(VERSION_GMSJ01)
	if (isState(STATE_HOLDING) && checkMapObjFlag(MAP_OBJ_FLAG_NO_ANIMATIONS))
		TMapObjGeneral::calcRootMatrix();
#else
	if (isState(STATE_HOLDING) && checkMapObjFlag(MAP_OBJ_FLAG_NO_ANIMATIONS)) {
		if (isActorType(ACTOR_TYPE_ROCKET_NOZZLE_ITEM)
		    || isActorType(ACTOR_TYPE_BACK_NOZZLE_ITEM))
			calcRootMatrix();
		else
			TMapObjGeneral::calcRootMatrix();
	}
#endif
}

void TItem::appearing()
{
	if (checkMapObjFlag(MAP_OBJ_FLAG_UNK2000000)) {
		if (mScaling.x < 2.0f) {
			mScaling.add((Vec) { mAppearedScaleSpeed * 2.0f,
			                     mAppearedScaleSpeed * 2.0f,
			                     mAppearedScaleSpeed * 2.0f });
		} else {
			makeObjAppeared();
			onHitFilter(HIT_FILTER_NO_COLLISION);
			offMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
		}
	} else {
		TMapObjGeneral::appearing();
	}
}

void TItem::killByTimer(int param_1)
{
	mDisappearAfterFrames = param_1;
	mStateTimer           = mUntouchableFrames;

	offMapObjFlag(MAP_OBJ_FLAG_UNK10000000);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	offMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
}

void TItem::appear()
{
	TMapObjGeneral::appear();
	onHitFilter(HIT_FILTER_NO_COLLISION);
	startStateTimer(mUntouchableFrames);
	offMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
}

void TItem::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	if ((cue & CUE_MOVE) && checkHitFilter(HIT_FILTER_NO_COLLISION)
	    && !isStateTimerEngaged()) {
		offHitFilter(HIT_FILTER_NO_COLLISION);
		if (!checkMapObjFlag(MAP_OBJ_FLAG_UNK10000000)) {
			onMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
			startStateTimer(mDisappearAfterFrames);
		}
	}

	TMapObjGeneral::perform(cue, graphics);
}

void TItem::initMapObj()
{
	TMapObjGeneral::initMapObj();
	mDisappearAfterFrames = 480;
	mUntouchableFrames    = 120;
}

void TItem::load(JSUMemoryInputStream& stream)
{
	TMapObjGeneral::load(stream);
	onMapObjFlag(MAP_OBJ_FLAG_UNK10000000);
}

TItem::TItem(const char* name)
    : TMapObjGeneral(name)
    , mContainer(nullptr)
    , mDisappearAfterFrames(0)
    , mUntouchableFrames(0)
{
}

void TCoin::taken(THitActor* param_1)
{
	TFlagManager::getInstance()->incGoldCoinFlag(
	    SMS_getShineStage(SMSGetApplication()->getCurrArea().getStage()), 1);

	SMSGetMSound()->startSoundActor(MSD_SE_SY_COIN, &mPosition, 0, nullptr, 0,
	                                4);

	if (mContainer)
		mContainer->receiveMessage(this, HIT_MESSAGE_DETACH);

	if (TFlagManager::getInstance()->getFlag(MSF_GOLD_COIN_COUNT) == 100) {
		TShine* shine = static_cast<TShine*>(
		    JDrama::TNameRefGen::search("シャイン（１００枚コイン用）"));

		gpItemManager->makeShineAppearWithDemo(
		    "シャイン（１００枚コイン用）",
		    "シャイン（１００枚コイン用）カメラ", mPosition.x, mPosition.y,
		    mPosition.z);
	}

	TItem::taken(param_1);
}

void TCoin::makeObjDead()
{
	TItem::makeObjDead();
	if (mMirrorActor)
		mMirrorActor->onFlag(TMirrorActor::MIRROR_ACTOR_FLAG_HIDDEN);
}

void TCoin::appearWithoutSound()
{
	TItem::appear();
	gpMarioParticleManager->emitAndBindToMtxPtr(
	    MAPOBJ_MS_WATCOIN_KIRA, getModel()->getAnmMtx(0), 0, this);

	bool canDisappear = isActorType(ACTOR_TYPE_COIN);
	if (canDisappear)
		offMapObjFlag(MAP_OBJ_FLAG_UNK10000000);
}

void TCoin::appear()
{
	if (isActorType(ACTOR_TYPE_COIN_BLUE)) {
		if (!SMS_isGetBlueCoin(getEventId()))
			SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_TIMECOIN_APPEAR, 0,
			                                   nullptr, 0);
	} else {
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_COIN_APPEAR, 0, nullptr,
		                                   0);
	}

	appearWithoutSound();
}

void TCoin::makeObjAppeared()
{
	TItem::makeObjAppeared();
	if (mMirrorActor)
		mMirrorActor->offFlag(TMirrorActor::MIRROR_ACTOR_FLAG_HIDDEN);
}

void TCoin::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	if ((cue & CUE_MOVE) && checkLiveFlag(LIVE_FLAG_NO_BIND)) {

		if (SMSGetMarDirector()->isTalkModeNow()
		    && !SMSGetMarDirector()->isDemoModeNow())
			return;

		if (isStateTimerEngaged()) {
			--mStateTimer;
		} else {
			if (checkHitFilter(HIT_FILTER_NO_COLLISION)) {
				offHitFilter(HIT_FILTER_NO_COLLISION);
				if (!checkMapObjFlag(MAP_OBJ_FLAG_UNK10000000)) {
					onMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
					startStateTimer(mDisappearAfterFrames);
				}
			} else {
				if (!checkMapObjFlag(MAP_OBJ_FLAG_UNK10000000)) {
					if (mContainer != nullptr)
						mContainer->receiveMessage(this, HIT_MESSAGE_ATTACH);
					makeObjDead();
				}
			}
		}

		if (mColCount)
			for (int i = 0; i < mColCount; ++i)
				touchActor(mCollisions[i]);

	} else {
		if ((cue & CUE_CALC_VIEW) && getMActor() == nullptr) {
			gpQuestionManager->request(mPosition, 60.0f);
		}

		TItem::perform(cue, graphics);
	}
}

void TCoin::loadAfter()
{
	TItem::loadAfter();
	if (!gpMirrorModelManager->isInMirror(mPosition))
		return;

	if (SMSGetMarDirector()->getCurrentStage() == 2) {
		const TBGCheckData* check;
		gpMap->checkGround(mPosition, &check);
		if (!check->isWaterSurface())
			return;
	}

	mMirrorActor = new TMirrorActor("コインin鏡");
	mMirrorActor->init(getModel(), TMirrorActor::MIRROR_ACTOR_FLAG_SDL_MODEL
	                                   | TMirrorActor::MIRROR_ACTOR_FLAG_UNK10);
}

void TCoin::initMapObj()
{
	TItem::initMapObj();
	SMS_LoadParticle("/scene/mapObj/ms_watcoin_kira.jpa",
	                 MAPOBJ_MS_WATCOIN_KIRA);
}

TCoin::TCoin(const char* name)
    : TItem(name)
    , mMirrorActor(0)
{
}

void TFlowerCoin::load(JSUMemoryInputStream& stream)
{
	TCoin::load(stream);
	stream >> mCoinUnitIndex;
}

void TCoinEmpty::warning() { }

void TCoinEmpty::appear() { }

void TCoinEmpty::makeObjAppeared() { }

void TCoinEmpty::kill() { }

TCoinEmpty::TCoinEmpty(const char* name)
    : TCoin(name)
{
}

void TCoinRed::taken(THitActor* param_1)
{
	TFlagManager::getInstance()->incFlag(MSF_RED_COIN_COUNT, 1);

	SMSGetMSound()->startSoundActor(MSD_SE_SY_RED_COIN_GET, &mPosition, 0,
	                                nullptr, 0, 4);

	if (mContainer)
		mContainer->receiveMessage(this, HIT_MESSAGE_DETACH);

	TItem::taken(param_1);
}

TCoinRed::TCoinRed(const char* name)
    : TCoin(name)
{
	unk158.zero();
}

void TCoinBlue::makeObjAppeared()
{
	if (SMS_isGetBlueCoin(mEventId))
		return;

	TCoin::makeObjAppeared();
}

void TCoinBlue::taken(THitActor* param_1)
{
	SMSGetMarDirector()->fireGetBlueCoin(this);

	if (mContainer)
		mContainer->receiveMessage(this, HIT_MESSAGE_DETACH);

	TItem::taken(param_1);
}

void TCoinBlue::loadBeforeInit(JSUMemoryInputStream& stream)
{
	s32 eventId;
	stream >> eventId;
	if (eventId == -1)
		eventId = 0;
	setEventId(eventId);
}

void TCoinBlue::load(JSUMemoryInputStream& stream)
{
	TCoin::load(stream);
	if (SMS_isGetBlueCoin(mEventId))
		makeObjDead();
}

TCoinBlue::TCoinBlue(const char* name)
    : TCoin(name)
{
}

int TShine::mPromiLife[4]  = { 30, 15, 0, 0 };
f32 TShine::mSenkoRate[4]  = { 0.15f, 0.1f, 0.05f, 0.025f };
f32 TShine::mKiraRate[4]   = { 1.0f, 0.6f, 0.3f, 0.1f };
f32 TShine::mBowRate[4]    = { 1.0f, 1.0f, 0.0f, 0.0f };
f32 TShine::mCircleRateY   = 0.5f;
f32 TShine::mUpSpeed       = 1.0f;
f32 TShine::mSpeedDownRate = 0.99f;

void TShine::calc()
{
	MtxPtr mtxPos = getMActor()->getModel()->getAnmMtx(2);

	if (checkLiveFlag(LIVE_FLAG_OUT_OF_AREA | LIVE_FLAG_CLIPPED_OUT
	                  | LIVE_FLAG_DEAD))
		return;

	mSenkoEmitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	    PARTICLE_MS_SHINE_SENKO, mtxPos, 1, this);
	mKiraEmitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	    PARTICLE_MS_SHINE_KIRA, mtxPos, 1, this);
	if (mIsEmpty == 0) {
		mPromiEmitter = gpMarioParticleManager->emitAndBindToMtxPtr(
		    PARTICLE_MS_SHINE_PROMI, mtxPos, 1, this);
		mBowEmitter = gpMarioParticleManager->emitAndBindToMtxPtr(
		    PARTICLE_MS_SHINE_BOW, mtxPos, 1, this);
	}

	f32 dx = gpCamera->getUnk124().x - mPosition.x;
	f32 dy = gpCamera->getUnk124().y - mPosition.y;
	f32 dz = gpCamera->getUnk124().z - mPosition.z;
	JGeometry::TVec3<f32> diff(dx, dy, dz);
	f32 dist = diff.length();

	s16 promiLife;
	f32 senkoRate, kiraRate, bowRate;
	if (dist < 2000.0f) {
		promiLife = mPromiLife[0];
		kiraRate  = mKiraRate[0];
		bowRate   = mBowRate[0];
		senkoRate = mSenkoRate[0];
	} else if (dist < 4000.0f) {
		promiLife = mPromiLife[1];
		kiraRate  = mKiraRate[1];
		bowRate   = mBowRate[1];
		senkoRate = mSenkoRate[1];
	} else if (dist < 6000.0f) {
		promiLife = mPromiLife[2];
		kiraRate  = mKiraRate[2];
		bowRate   = mBowRate[2];
		senkoRate = mSenkoRate[2];
	} else {
		promiLife = mPromiLife[3];
		kiraRate  = mKiraRate[3];
		bowRate   = mBowRate[3];
		senkoRate = mSenkoRate[3];
	}

	if (mPromiEmitter) {
		mPromiEmitter->setLifeTime(promiLife);
		mPromiEmitter->setGlobalScale(mEffectScale);
	}
	if (mSenkoEmitter) {
		mSenkoEmitter->setRate(senkoRate);
		mSenkoEmitter->setGlobalScale(mEffectScale);
	}
	if (mKiraEmitter) {
		mKiraEmitter->setRate(kiraRate);
		mKiraEmitter->setGlobalScale(mEffectScale);
	}
	if (mBowEmitter) {
		mBowEmitter->setRate(bowRate);
		mBowEmitter->setGlobalScale(mEffectScale);
	}
	mEffectEmitted = 1;
}

void TShine::movingCircle()
{
	f32 prevY = mPosition.y;
	mCircleAngle += 180.0f / (f32)mCircleTime;

	f32 progress = (f32)(mCircleTime - getStateTimer()) / (f32)mCircleTime;

	mPosition.x += mCircleStep.x;

	f32 yDelta  = getInitialPosition().y - mCircleStartY;
	f32 baseY   = progress * yDelta + mCircleStartY;
	f32 wave    = MsSin(mCircleAngle);
	mPosition.y = mCircleHeight * wave + baseY;
	mVelocityY  = mPosition.y - prevY;

	mPosition.z += mCircleStep.z;
	mRotation.y += 7.0f;
	MsWrap(mRotation.y, 0.0f, 360.0f);

	if (!isStateTimerEngaged()) {
		mRotateSpeed = 7.0f;
		mStateTimer  = mFloatTime;
		mState       = STATE_FLOAT;
	}
}

void TShine::movingUp()
{
	mPosition.y += mUpSpeed;
#if !defined(VERSION_GMSJ01)
	if (mAppearType == APPEAR_TYPE_SIMPLE) {
		mRotation.y += 7.0f;
		MsWrap(mRotation.y, 0.0f, 360.0f);
	}
#endif
	if (isStateTimerEngaged())
		return;

	if (mAppearType == APPEAR_TYPE_SIMPLE) {
		mStateTimer = mMoveUpTime;
		mState      = STATE_MOVING_DOWN;
	} else {
		mCircleStartY = mPosition.y;
		mStateTimer   = mCircleTime;
		mState        = STATE_MOVING_CIRCLE;
	}
}

void TShine::movingDown()
{
	mPosition.y -= mUpSpeed;
#if !defined(VERSION_GMSJ01)
	mRotation.y += 7.0f;
	MsWrap(mRotation.y, 0.0f, 360.0f);
#endif
	if (isStateTimerEngaged())
		return;
	mRotateSpeed = 7.0f;
	mStateTimer  = mFloatTime;
	mState       = STATE_FLOAT;
}

void TShine::control()
{
	if (!isState(STATE_GOT))
		TMapObjGeneral::control();

	if (isState(STATE_GOT)) {
		mPosition.set(SMS_GetMarioPos());
		return;
	}

	switch (mState) {
	case STATE_NORMAL: {
		mRotation.y += mRotateSpeed;
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);

		MtxPtr mtx           = getMActor()->getModel()->getAnmMtx(2);
		const GXColor& color = (GXColor) { 0xff, 0xff, 0xff, 0xff };
		JGeometry::TVec3<f32> trans;
		trans.x = mtx[0][3];
		trans.y = mtx[1][3];
		trans.z = mtx[2][3];
		gpLightManager->setEffectLightColor(color);
		gpLightManager->setEffectLightPos(trans);
	} break;

	case STATE_APPEAR_WAIT:
		if (isStateTimerEngaged())
			break;
		offMapObjFlag(MAP_OBJ_FLAG_UNK8000000 | MAP_OBJ_FLAG_NO_ANIMATIONS);
		mStateTimer = mMoveUpTime;
		mState      = STATE_MOVING_UP;
		break;

	case STATE_MOVING_UP:
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);
		movingUp();
		break;

	case STATE_MOVING_DOWN:
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);
		movingDown();
		break;

	case STATE_MOVING_CIRCLE:
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);
		movingCircle();
		break;

	case STATE_FLOAT: {
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);
		if (mPosition.y > getInitialPosition().y) {
			mPosition.y += mVelocityY;
			mVelocityY *= mSpeedDownRate;
		} else {
			mPosition.y = getInitialPosition().y;
		}
		if (mRotateSpeed > 2.0f)
			mRotateSpeed -= 0.1f;
		else
			mRotateSpeed = 2.0f;
		mRotation.y += mRotateSpeed;
		// Huh? Result discarded?
		MsWrap(mRotation.y, 0.0f, 360.0f);

		if (isStateTimerEngaged())
			break;
		if (checkMapObjFlag(MAP_OBJ_FLAG_UNK20000000))
			MSBgm::setTrackVolume(0, 1.0f, 10, 0);
		offHitFilter(HIT_FILTER_NO_COLLISION);
		mState = STATE_WAIT;
	} break;

	case STATE_WAIT:
		mRotation.y += mRotateSpeed;
		// Huh? Result discarded?
		MsWrap(mRotation.y, 0.0f, 360.0f);
		SMSGetMSound()->startSoundActor(MSD_SE_SHINE_EXIST, &mPosition, 0,
		                                nullptr, 0, 4);
		break;

	case STATE_QUICKLY_WAIT: {
		if (gpCamera->isDemoCamera())
			break;
		if (isStateTimerEngaged())
			break;
		appearWithDemo("シャイン（いきなり出現）カメラ");
		mState = STATE_WAIT;
	} break;
	}
}

void TShine::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if ((cue & CUE_CALC_ANIM) && !checkLiveFlag(LIVE_FLAG_DEAD)) {
		if (!isState(STATE_NORMAL))
			offLiveFlag(LIVE_FLAG_OUT_OF_AREA);
	}
	TMapObjGeneral::perform(cue, graphics);
}

BOOL TShine::receiveMessage(THitActor* sender, u32 message)
{
	offMapObjFlag(MAP_OBJ_FLAG_UNK8000000);
	mPosition.set(SMS_GetMarioPos());
	mRotation.y = 180.0f * (f32)SMS_GetMarioAngleY() / 32768.0f;

	MsMtxSetXYZRPH(getModel()->getBaseTRMtx(), mPosition.x,
	               mPosition.y - mCollisionHeightOffset, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);

	if (SMS_IsMarioOnYoshi()) {
		if (mIsEmpty)
			getMActor()->setBck("shine_empty_demo_shine_get_yo");
		else
			getMActor()->setBck("shine_demo_shine_get_yo");
	} else {
		if (mIsEmpty)
			getMActor()->setBck("shine_empty_demo_shine_get");
		else
			getMActor()->setBck("shine_demo_shine_get");
	}

	mEffectScale.set(0.5f, 0.5f, 0.5f);
	mState = STATE_GOT;
	return TRUE;
}

void TShine::touchPlayer(THitActor* actor)
{
	actor->receiveMessage(this, HIT_MESSAGE_ATTACK);
	gpLightManager->setEffectLightPos2(200000.0f, 500000.0f, 200000.0f);
	SMSGetMSound()->startSoundActor(MSD_SE_SY_GET_SHINE, &mPosition, 0, nullptr,
	                                0, 4);
	getMActor()->setBck("shine_float");
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TShine::appearWithTime(int time, int appear_wait_time, int move_up_time,
                            int float_time)
{
	TItem::appear();
	TFlagManager::getInstance()->setBool(true, MSF_SHINE_SPAWNED);

	if (appear_wait_time >= 0)
		mAppearWaitTime = appear_wait_time;
	if (move_up_time >= 0)
		mMoveUpTime = move_up_time;
	if (float_time >= 0)
		mFloatTime = float_time;

	mCircleTime  = time - (mAppearWaitTime + mMoveUpTime + mFloatTime);
	mCircleAngle = 0.0f;

	f32 yDelta
	    = getInitialPosition().y - (mUpSpeed * (f32)mMoveUpTime + mPosition.y);

	f32 xDelta    = getInitialPosition().x - mPosition.x;
	mCircleStep.x = xDelta / (f32)mCircleTime;
	mCircleStep.y = yDelta / (f32)mCircleTime;
	f32 zDelta    = getInitialPosition().z - mPosition.z;
	mCircleStep.z = zDelta / (f32)mCircleTime;

	mCircleRadius = getDistanceXZ(getInitialPosition());
	if (mCircleRadius == 0.0f)
		mCircleRadius = 1000.0f;
	if (yDelta > 0.0f)
		mCircleRadius += fabsf(yDelta);
	mCircleHeight = mCircleRadius * mCircleRateY;

	SMSGetMSound()->startSoundActor(MSD_SE_SHINE_APPEAR, &mPosition, 0, nullptr,
	                                0, 4);
#if !defined(VERSION_GMSJ01)
	MSBgm::startBGM(MSD_BGM_SHINE_APPEAR);
#endif

	mStateTimer = mAppearWaitTime;
	mState      = STATE_APPEAR_WAIT;
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

s32 TShine::appearWithTimeCallback(uintptr_t param_1, u32 param_2)
{
	TShine* shine = (TShine*)param_1;
	if (param_2 == 0) {
		shine->appearWithTime(shine->mDemoLength, -1, -1, -1);
		SMSGetMarDirector()->onDemoFlag(
		    TMarDirector::DEMO_FLAG_SHINE_GET_STOP_THE_WORLD);
	} else if (param_2 == 1) {
		SMSGetMarDirector()->offDemoFlag(
		    TMarDirector::DEMO_FLAG_SHINE_GET_STOP_THE_WORLD);
	}
	return 0;
}

void TShine::appearSimple(int param_1)
{
	TItem::appear();
	TFlagManager::getInstance()->setBool(true, MSF_SHINE_SPAWNED);

	mAppearWaitTime = 60;
	mMoveUpTime     = param_1;
	mFloatTime      = 60;
	mAppearType     = APPEAR_TYPE_SIMPLE;
	mCircleAngle    = 0.0f;
	mCircleRadius   = 0.0f;
	mCircleHeight   = 0.0f;
	mUpSpeed        = 2.0f;

	mInitialPosition = mPosition;

	SMSGetMSound()->startSoundActor(MSD_SE_SHINE_APPEAR, &mPosition, 0, nullptr,
	                                0, 4);
#if !defined(VERSION_GMSJ01)
	MSBgm::startBGM(MSD_BGM_SHINE_APPEAR);
#endif

	mStateTimer = mAppearWaitTime;
	mState      = STATE_APPEAR_WAIT;
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TShine::appearWithDemo(const char* param_1)
{
	mDemoLength
	    = static_cast<TCameraMapTool*>(JDrama::TNameRefGen::search(param_1))
	          ->mDemoLengthFrames;
	SMSGetMarDirector()->fireStartDemoCamera(
	    param_1, &mPosition, -1, 0.0f, true, appearWithTimeCallback,
	    (uintptr_t)this, nullptr, JDrama::TFlagT<u16>());
}

void TShine::kill()
{
	TMapObjGeneral::kill();
	mAppearType = APPEAR_TYPE_DEAD;
}

void TShine::makeMActors()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	getActorKeeper()->setModelLoaderFlags(J3DMLF_MaterialPEFull
	                                      | J3DMLF_UseUniqueMaterials
	                                      | (2 << J3DMLF_TevStageNumShift));
	MActor* result;
	if (TFlagManager::getInstance()->getShineFlag(mEventId)
	    && strcmp("シャイン（マニ屋用）", getName()) != 0) {
		result   = initMActor("shine_empty.bmd", nullptr, getSDLModelFlag());
		mIsEmpty = 1;
	} else {
		result = initMActor("shine.bmd", nullptr, getSDLModelFlag());
	}
	mMActor = result;
}

void TShine::initMapObj()
{
	TItem::initMapObj();
	mEffectEmitted = 0;
	mEffectScale.set(1.0f, 1.0f, 1.0f);
	mMoveUpTime     = 240;
	mAppearWaitTime = 0;
	mFloatTime      = 240;
}

void TShine::loadAfter()
{
	TMapObjGeneral::loadAfter();
	if (mAppearType == APPEAR_TYPE_QUICKLY) {
		mStateTimer = 240;
		mState      = STATE_QUICKLY_WAIT;
	} else if (mAppearType == APPEAR_TYPE_DEAD) {
		makeObjDead();
	}
}

void TShine::loadBeforeInit(JSUMemoryInputStream& stream)
{
	char name[0x20];
	stream.readString(name, sizeof(name));
	if (strcmp("normal", name) == 0)
		mAppearType = APPEAR_TYPE_NORMAL;
	else if (strcmp("quickly", name) == 0)
		mAppearType = APPEAR_TYPE_QUICKLY;
	else
		mAppearType = APPEAR_TYPE_DEAD;

	s32 eventId;
	stream >> eventId;
	if (eventId == -1)
		eventId = 120;
	setEventId(eventId);

	eventId = stream.readS32();
	if (eventId + 1 >= 2)
		eventId = -1;
	mIsInside = eventId + 1;
}

TShine::TShine(const char* name)
    : TItem(name)
    , mAppearType(APPEAR_TYPE_NORMAL)
    , mCircleAngle(0.0f)
    , mCircleRadius(0.0f)
    , mCircleHeight(0.0f)
    , mCircleStartY(0.0f)
    , mCircleTime(0)
    , mRotateSpeed(2.0f)
    , mVelocityY(0.0f)
    , mDemoLength(0)
    , mIsInside(0)
    , mPromiEmitter(0)
    , mSenkoEmitter(0)
    , mKiraEmitter(0)
    , mBowEmitter(0)
    , mIsEmpty(0)
{
	mCircleStep.zero();
	mEffectScale.zero();
}

void TEggYoshi::decideRandomLoveFruit()
{
	if (SMSGetMarDirector()->getCurrentStage() == 7
	    && SMSGetMarDirector()->getCurrentScenario() == 1) {
		unk14C = ACTOR_TYPE_FRUIT_PINE;
		return;
	}

	if (SMSGetMarDirector()->getCurrentStage() == 3) {
		unk14C = ACTOR_TYPE_FRUIT_DURIAN;
		return;
	}

	if (SMSGetMarDirector()->getCurrentStage() == 1
	    && strcmp(getName(), "ヨッシーの卵（影マリオ用）") == 0) {
		unk14C = ACTOR_TYPE_FRUIT_BANANA;
		return;
	}

	int r = 4 * MsRandF();
	switch (r) {
	case 0:
		unk14C = ACTOR_TYPE_FRUIT_BANANA;
		break;
	case 1:
		unk14C = ACTOR_TYPE_FRUIT_PAPAYA;
		break;
	case 2:
		unk14C = ACTOR_TYPE_FRUIT_PINE;
		break;
	default:
		unk14C = ACTOR_TYPE_FRUIT_COCONUT;
		break;
	}
}

void TEggYoshi::startBalloonAnim()
{
	switch (unk14C) {
	case ACTOR_TYPE_FRUIT_BANANA:
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(1.0f);
		break;
	case ACTOR_TYPE_FRUIT_DURIAN:
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(3.0f);
		break;
	case ACTOR_TYPE_FRUIT_PAPAYA:
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(5.0f);
		break;
	case ACTOR_TYPE_FRUIT_PINE:
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(7.0f);
		break;
	case ACTOR_TYPE_FRUIT_COCONUT:
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(9.0f);
		break;
	}
}

void TEggYoshi::touchFruit(THitActor* fruit)
{
	if (isState(0xE) || isState(STATE_HOLDING))
		return;

	if (unk14C == fruit->getActorType()) {
		startAnim(1);
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(11.0f);
		JGeometry::TVec3<f32> diff;
		diff.sub(fruit->mPosition, mPosition);
		s16 angle   = matan(diff.z, diff.x);
		mRotation.y = SHORTANGLE2DEG(angle);
		mState      = 0xB;
		unk150      = fruit;
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_COLLECT_PRETTY, 0, nullptr,
		                                   0);
	} else if (animIsFinished()) {
		startAnim(2);
		unk148->getFrameCtrl(ANM_TYPE_BTP)->setFrame(12.0f);
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_NOT_COLLECT_YOSHI, 0,
		                                   nullptr, 0);
		mState = 0xD;
	}
}

void TEggYoshi::touchActor(THitActor* other)
{
	if (!isState(STATE_NORMAL) && !isState(0xD))
		return;

	if (other->isActorType(ACTOR_TYPE_MARIO)) {
		TTakeActor* casted = static_cast<TTakeActor*>(other);
		if (casted->getHeldObject() != nullptr) {
			if (TMapObjBase::isFruit(casted->getHeldObject()))
				touchFruit(casted->getHeldObject());
		}
	}

	if (TMapObjBase::isFruit(other))
		touchFruit(other);
}

void TEggYoshi::control()
{
	TMapObjBase::control();

	switch (mState) {
	case 0xD:
		if (animIsFinished()) {
			startAnim(0);
			startBalloonAnim();
			mState = STATE_NORMAL;
		}
		break;
	case 0xB:
		if (animIsFinished()) {
			startAnim(3);
			TYoshi* yoshi = SMS_GetYoshi();
			if (!yoshi->isHatched()) {
				JGeometry::TVec3<f32> pos = mPosition;
				yoshi->appearFromEgg(pos, mRotation.y, this);
				yoshi->setEggYoshiPtr(this);
			}
			mState = 0xC;
		}
		break;
	case 0xC:
		if (animIsFinished()) {
			makeObjDead();
			mState = STATE_DEAD;
		}
		break;
	case 0xF: {
		JGeometry::TVec3<f32> v = getVelocity();
		if (v.y == 0.0f)
			mState = 0x10;
		break;
	}
	case 0x0:
	case 0x1:
	case 0x2:
	case 0x3:
	case 0x4:
	case 0x5:
	case 0x6:
	case 0x7:
	case 0x8:
	case 0x9:
	case 0xA:
	case 0xE:
	case 0x10:
		break;
	}
}

void TEggYoshi::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TMapObjGeneral::perform(cue, graphics);

	if (isState(0xC) == false && isState(STATE_DEAD) == false
	    && isState(STATE_HOLDING) == false && isState(STATE_APPEARING) == false
	    && isState(0xE) == false && isState(0xF) == false
	    && isState(0x10) == false) {
		if (cue & CUE_CALC_ANIM) {
			MtxPtr eggRoot     = getModel()->getAnmMtx(0);
			MtxPtr balloonBase = unk148->getModel()->getBaseTRMtx();
			MTXCopy(eggRoot, balloonBase);
		}

		unk148->perform(cue, graphics);
	}
}

void TEggYoshi::startFruit()
{
	receiveMessage(nullptr, HIT_MESSAGE_UNK10);
	if (isState(0) || isState(0xE) || isState(0xF) || isState(0x10))
		receiveMessage(nullptr, HIT_MESSAGE_UNK10);
}

BOOL TEggYoshi::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_TAKE) {
		hold((TTakeActor*)sender);
		return TRUE;
	}

	if (message == HIT_MESSAGE_THROWN || message == HIT_MESSAGE_DETACH) {
		mVelocity.y = 10.0f;
		offLiveFlag(LIVE_FLAG_NO_BIND);
		mState = 0xF;
		return TRUE;
	}

	if (message == HIT_MESSAGE_UNK10) {
		f32 speedY = getVelocity().y;
		makeObjAppeared();
		mVelocity.y = speedY;
		offLiveFlag(LIVE_FLAG_NO_BIND);
		decideRandomLoveFruit();
		startBalloonAnim();
		mState = STATE_NORMAL;
		return TRUE;
	}

	if (message == HIT_MESSAGE_PUT) {
		makeObjAppeared();
		decideRandomLoveFruit();
		startBalloonAnim();
	}

	return FALSE;
}

void TEggYoshi::load(JSUMemoryInputStream& stream)
{
	TMapObjBase::load(stream);

	if (strcmp(mIndividualName, "eggYoshiEvent") == 0) {
		if (TFlagManager::getInstance()->getFlag(MSF_SHADOW_MARIO_EVENT) == 1) {
			mState = 0xE;
		} else {
			makeObjDead();
			return;
		}
	} else if (SMSGetMarDirector()->getCurrentStage() == 1) {
		if (!TFlagManager::getInstance()->getBool(MSF_YOSHI_UNLOCKED)) {
			makeObjDead();
			return;
		}
	} else if (!TFlagManager::getInstance()->getShineFlag(0x21)) {
		makeObjDead();
		return;
	}

	unk148 = SMS_MakeMActorWithAnmData(
	    "/scene/mapObj/eggYoshi_fukidashi.bmd", mManager->getMActorAnmData(), 3,
	    J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
	        | (1 << J3DMLF_TevStageNumShift));
	MtxPtr src = getModel()->getAnmMtx(0);
	PSMTXCopy(src, unk148->getModel()->getBaseTRMtx());
	unk148->setBck("eggyoshi_fukidashi_wait");
	unk148->setBtp("eggyoshi_fukidashi");
	unk148->getFrameCtrl(ANM_TYPE_BTP)->setRate(0.0f);

	decideRandomLoveFruit();

	bool isEventEgg = isState(0xE);
	if (!isEventEgg)
		startBalloonAnim();
}

TEggYoshi::TEggYoshi(const char* name)
    : TMapObjGeneral(name)
    , unk148(nullptr)
    , unk14C(0)
    , unk150(nullptr)
{
}

void TItemNozzle::touchPlayer(THitActor* param_1)
{
	if (isState(STATE_HOLDING))
		return;

	if (SMS_IsMarioOnYoshi())
		return;

	if ((param_1->isActorType(ACTOR_TYPE_MARIO)
	     || param_1->isActorType(ACTOR_TYPE_YOSHI_TONGUE))
	    && !checkHitFilter(HIT_FILTER_NO_COLLISION))
		taken(param_1);

	int boxKind;
	if (isActorType(ACTOR_TYPE_WATERGUN_ITEM))
		boxKind = 4;
	else if (isActorType(ACTOR_TYPE_ROCKET_NOZZLE_ITEM))
		boxKind = 1;
	else if (isActorType(ACTOR_TYPE_BACK_NOZZLE_ITEM))
		boxKind = 5;
	else
		boxKind = 4;

	SMSGetMSound()->startSoundActor(MSD_SE_SY_GET_NOZZLE, &mPosition, 0,
	                                nullptr, 0, 4);
	gpItemManager->resetNozzleBoxesModel(boxKind);
	SMSGetMarDirector()->fireGetNozzle(this);
}

void TItemNozzle::put()
{
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mState = STATE_NORMAL;
}

BOOL TItemNozzle::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_TAKE) {
		hold((TTakeActor*)sender);
		return TRUE;
	}

	if (message == HIT_MESSAGE_THROWN) {
		mVelocity.set(0.0f, 20.0f, 0.0f);
		offLiveFlag(LIVE_FLAG_NO_BIND);
		onHitFilter(HIT_FILTER_NO_COLLISION);
		mState = 0xB;
		return TRUE;
	}

	return TItem::receiveMessage(sender, message);
}

void TItemNozzle::appearing()
{
	if (!checkLiveFlag(LIVE_FLAG_NO_BIND))
		return;

	mState = STATE_NORMAL;
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

void TItemNozzle::control() { TMapObjGeneral::control(); }

void TItemNozzle::initMapObj()
{
	TItem::initMapObj();
	mDisappearAfterFrames = 7200;
}

void TItemNozzle::load(JSUMemoryInputStream& stream)
{
	TMapObjBase::load(stream);
	onMapObjFlag(MAP_OBJ_FLAG_UNK10000000);
	if (strcmp(mIndividualName, "rocket_nozzle_item") == 0) {
		if (TFlagManager::getInstance()->getFlag(MSF_SHADOW_MARIO_EVENT) != 3)
			makeObjDead();
	} else if (strcmp(mIndividualName, "back_nozzle_item") == 0) {
		if (TFlagManager::getInstance()->getFlag(MSF_SHADOW_MARIO_EVENT) != 2)
			makeObjDead();
	}
}

void TNozzleBox::makeModelValid()
{
	if (!mContainedNozzleItem->checkLiveFlag(LIVE_FLAG_DEAD)) {
		mContainedNozzleItem->kill();
		appear();
	}
	makeObjAppeared();
	offHitFilter(HIT_FILTER_NO_DAMAGE);
	SMS_ShowAllShapePacket(getModel());
	mIsValid = true;
}

void TNozzleBox::makeModelInvalid()
{
	if (!mContainedNozzleItem->checkLiveFlag(LIVE_FLAG_DEAD)) {
		mContainedNozzleItem->kill();
		appear();
	}
	onHitFilter(HIT_FILTER_NO_DAMAGE);
	startAnim(3);
	mIsValid = false;
}

void TNozzleBox::breaking()
{
	if (animIsFinished())
		makeObjDead();
}

BOOL TNozzleBox::receiveMessage(THitActor* sender, u32 message)
{
	if (mIsValid && sender->isActorType(ACTOR_TYPE_MARIO)
	    && message == HIT_MESSAGE_TRAMPLE && !SMS_IsMarioHeadSlideAttack()) {
		sender->receiveMessage(this, HIT_MESSAGE_ATTACK);
		throwObjToFront(mContainedNozzleItem, 50.0f, mDropSpeed, mDropYSpeed);
		SMSGetMSound()->startSoundSystemSE(MSD_SE_IT_EGG_APPEAR, 0, nullptr, 0);
		kill();
		return TRUE;
	}

	if (message == HIT_MESSAGE_ATTACH)
		makeModelValid();

	return FALSE;
}

void TNozzleBox::touchPlayer(THitActor*)
{
	if (mContainedNozzleType == TWaterGun::Hover
	    && !TFlagManager::getInstance()->getNozzleRight(
	        SMSGetMarDirector()->getCurrentStage(), 0)
	    && !TFlagManager::getInstance()->getNozzleRight(
	        SMSGetMarDirector()->getCurrentStage(), 1)
	    && !mBalloonShown) {
		SMSGetMarDirector()->getConsole()->startAppearBalloon(0xE0057, true);
		mBalloonShown = true;
	}
	if (!mIsValid && !mBalloonShown) {
		SMSGetMarDirector()->getConsole()->startAppearBalloon(0xE0056, true);
		mBalloonShown = true;
	}
}

void TNozzleBox::control()
{
	TMapObjGeneral::control();
	if (mContainedNozzleType != TWaterGun::Hover && mBalloonShown
	    && mColCount == 0)
		mBalloonShown = false;
}

void TNozzleBox::loadAfter()
{
	TMapObjGeneral::loadAfter();
	mContainedNozzleItem = (TItemNozzle*)TMapObjBaseManager::newAndRegisterObj(
	    mContainedNozzleName);
	mContainedNozzleItem->setContainer(this);
	switch (mContainedNozzleType) {
	case TWaterGun::Hover:
		makeModelValid();
		break;
	case TWaterGun::Rocket:
	case TWaterGun::Turbo:
		if (mIsValid) {
			makeModelValid();
		} else {
			makeModelInvalid();
		}
		break;
	}
}

void TNozzleBox::load(JSUMemoryInputStream& stream)
{
	TMapObjBase::load(stream);
	char strBuf[0x20];
	mContainedNozzleName = stream.readString();
	stream.readString(strBuf, 0x20);
	if (strcmp(strBuf, "valid") == 0)
		mIsValid = true;
	else
		mIsValid = false;

	if (strcmp(mContainedNozzleName, "normal_nozzle_item") == 0) {
		mContainedNozzleType = TWaterGun::Hover;
		mBoxColor.r          = 0;
		mBoxColor.g          = 0;
		mBoxColor.b          = 0xFF;
	} else if (strcmp(mContainedNozzleName, "rocket_nozzle_item") == 0) {
		mContainedNozzleType = TWaterGun::Rocket;
		mBoxColor.r          = 0xFF;
		mBoxColor.g          = 0;
		mBoxColor.b          = 0;
		if (TFlagManager::getInstance()->getNozzleRight(
		        SMSGetMarDirector()->getCurrentStage(), 0)) {
			mIsValid      = true;
			mBalloonShown = true;
		}
	} else if (strcmp(mContainedNozzleName, "back_nozzle_item") == 0) {
		mContainedNozzleType = TWaterGun::Turbo;
		mBoxColor.r          = 0x5A;
		mBoxColor.g          = 0x5A;
		mBoxColor.b          = 0x78;
		if (TFlagManager::getInstance()->getNozzleRight(
		        SMSGetMarDirector()->getCurrentStage(), 1)) {
			mIsValid      = true;
			mBalloonShown = true;
		}
	}

	stream >> mDropSpeed;
	mDropSpeed *= 0.02f;
	stream >> mDropYSpeed;
	if (mDropYSpeed < 0.0f)
		mDropYSpeed = 20.0f;

	initPacketMatColor(getModel(), GX_TEVREG1, &mBoxColor);
	startAnim(3);
	initPacketMatColor(getModel(), GX_TEVREG1, &mBoxColor);
	startAnim(2);
	initPacketMatColor(getModel(), GX_TEVREG1, &mBoxColor);
	startAnim(0);
}

TNozzleBox::TNozzleBox(const char* name)
    : TMapObjGeneral(name)
    , mContainedNozzleType(0)
    , mContainedNozzleItem(nullptr)
    , mDropSpeed(0.0f)
    , mDropYSpeed(0.0f)
    , mContainedNozzleName(nullptr)
    , mIsValid(true)
    , mBalloonShown(false)
{
	mBoxColor.r = 0xFF;
	mBoxColor.g = 0xFF;
	mBoxColor.b = 0xFF;
	mBoxColor.a = 0x64;
}
