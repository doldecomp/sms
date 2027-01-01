#include <MoveBG/MapObjEx.hpp>
#include <MoveBG/ItemManager.hpp>
#include <MoveBG/Item.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/MActorUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <System/Application.hpp>
#include <System/Particles.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoaderFlags.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

f32 TMapObjNail::mDownHeight = 50.0f;

BOOL TMapObjNail::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_HIP_DROP && !isStateTimerEngaged()
	    && mTimesHit < 3) {
		mPosition.y -= mDownHeight;
		removeMapCollision();
		setUpCurrentMapCollision();

		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_KUGI_IMPACT, &mPosition, 0,
		                                nullptr, 0, 4);

		mStateTimer = 120;
		++mTimesHit;
		if (mTimesHit == 3 && mHiddenObj != nullptr) {
			TMapObjBase* obj = mHiddenObj;
			if (obj->isActorType(ACTOR_TYPE_COIN))
				obj = gpItemManager->makeObjAppear(ACTOR_TYPE_COIN);
			if (obj)
				throwObjToFront(obj, 200.0f, mAppearSpeed, mAppearYSpeed);
		}
		return true;
	}

	return false;
}

TMapObjNail::TMapObjNail(const char* name)
    : THideObjBase(name)
    , mTimesHit(0)
{
}

void TJointCoin::control()
{
	mRailMActor->frameUpdate();
	mRailMActor->calc();
	MtxPtr mtx = mRailMActor->getModel()->getAnmMtx(0);
	mPosition.set(mtx[0][3], mtx[1][3], mtx[2][3]);
	getModel()->setBaseTRMtx(mtx);
	mMActor->frameUpdate();
	mMActor->calc();

	for (int i = 0; i < mCoinCount; ++i) {
		TMapObjBase* coin = mCoins[i];
		u16 jointIdx      = mCoinJointIdxs[i];

		MtxPtr mtx = getModel()->getAnmMtx(jointIdx);
		if (coin->getMActor())
			MTXCopy(mtx, coin->getModel()->getAnmMtx(0));

		coin->mPosition.set(mtx[0][3],
		                    mtx[1][3] + coin->getObjCollisionHeightOffset(),
		                    mtx[2][3]);
	}

	TMapObjBase::control();
}

TMapObjBase* TJointCoin::makeObj(const char* obj_name, u16 joint_idx)
{
	TMapObjBase* coin;

	if (strcmp(obj_name, "coin") == 0)
		coin = gpItemManager->newAndRegisterCoinReal();
	else
		coin = TMapObjBaseManager::newAndRegisterObj(obj_name);

	mCoins[mCoinCount] = coin;

	if (coin->isActorType(ACTOR_TYPE_COIN)) {
		coin->offMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
		coin->onMapObjFlag(MAP_OBJ_FLAG_UNK10000000);
	}

	mCoins[mCoinCount]->TMapObjBase::appear();
	mCoins[mCoinCount]->onMapObjFlag(MAP_OBJ_FLAG_NO_ANIMATIONS);
	mCoins[mCoinCount]->offMapObjFlag(MAP_OBJ_FLAG_DISAPPEARING);
	mCoins[mCoinCount]->offLiveFlag(LIVE_FLAG_ENABLE_CLIPPING);
	mCoins[mCoinCount]->offHitFilter(HIT_FILTER_NO_COLLISION);
	mCoinJointIdxs[mCoinCount] = joint_idx;
	++mCoinCount;
	return coin;
}

TMapObjBase* TJointCoin::makeObjFromJointName(const char* joint_name,
                                              u16 joint_idx)
{
	if (strstr(joint_name, "redcoin"))
		return makeObj("coin_red", joint_idx);
	else if (strstr(joint_name, "bluecoin"))
		return makeObj("coin_blue", joint_idx);
	else if (strstr(joint_name, "coin"))
		return makeObj("coin", joint_idx);
	else if (strstr(joint_name, "dust"))
		return makeObj("no_data", joint_idx);
	else
		return nullptr;
}

void TJointCoin::loadAfter()
{
	TMapObjBase::loadAfter();
	mCoinCount = 0;

	for (u16 i = 0; i < getModel()->getModelData()->getJointNum() - 1; ++i) {
		const char* name
		    = getModel()->getModelData()->getJointName()->getName(i);
		makeObjFromJointName(name, i);
	}

	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setRate(SMSGetAnmFrameRate() * 0.25f);
	mRailMActor->getFrameCtrl(ANM_TYPE_BCK)
	    ->setRate(SMSGetAnmFrameRate() * 0.25f);
}

bool TJointCoin::nameIsObj(const char* name)
{
	return strstr(name, "coin") != 0 ? true : false;
}

void TJointCoin::initMapObj()
{
	TMapObjBase::initMapObj();

	for (u16 i = 0; i < getModel()->getModelData()->getJointNum(); ++i)
		if (nameIsObj(getModel()->getModelData()->getJointName()->getName(i)))
			++mCoinCount;

	mCoins         = new TMapObjBase*[mCoinCount];
	mCoinJointIdxs = new u16[mCoinCount];

	if (isActorType(ACTOR_TYPE_COIN_FISH)) {
		mRailMActor = SMS_MakeMActorWithAnmData(
		    "/scene/mapObj/CoinFishRail.bmd", mManager->getMActorAnmData(), 3,
		    J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		        | (1 << J3DMLF_TevStageNumShift));
		mRailMActor->setBck("coinfishrail");
	} else if (isActorType(ACTOR_TYPE_SAND_BIRD)) {
		mRailMActor = SMS_MakeMActorWithAnmData(
		    "/scene/mapObj/SandBirdRail.bmd", mManager->getMActorAnmData(), 3,
		    J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		        | (1 << J3DMLF_TevStageNumShift));
		mRailMActor->setBck("sandbirdrail");
	}

	MsMtxSetXYZRPH(mRailMActor->getModel()->getBaseTRMtx(), mPosition.x,
	               mPosition.y, mPosition.z, mRotation.x, mRotation.y,
	               mRotation.z);
}

TJointCoin::TJointCoin(const char* name)
    : TMapObjBase(name)
    , mRailMActor(nullptr)
    , mCoinCount(0)
    , mCoins(nullptr)
    , mCoinJointIdxs(nullptr)
{
}

void TMapObjSteam::control()
{
	emitAndRotateScale(SCENE_MAPOBJ_MS_FUNSUI_YUGE, 1, &mPosition);
}

void TMapObjSteam::load(JSUMemoryInputStream& stream)
{
	THideObjBase::load(stream);
	SMS_LoadParticle("/scene/mapObj/ms_funsui_yuge.jpa",
	                 SCENE_MAPOBJ_MS_FUNSUI_YUGE);
}
