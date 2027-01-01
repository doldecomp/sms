#include <Enemy/Conductor.hpp>
#include <Enemy/Enemy.hpp>
#include <Enemy/EnemyManager.hpp>
#include <Enemy/HanaSambo.hpp>
#include <Enemy/SmallEnemy.hpp>
#include <Enemy/WalkerEnemy.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DJoint.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/JDrama/JDRActor.hpp>
#include <JSystem/JDrama/JDRNameRef.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JDrama/JDRViewObj.hpp>
#include <JSystem/JGadget/std-list.hpp>
#include <JSystem/JGeometry/JGVec3.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JStage/JSGActor.hpp>
#include <JSystem/JStage/JSGObject.hpp>
#include <JSystem/JSupport/JSUInputStream.hpp>
#include <JSystem/JSupport/JSUList.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <Map/Map.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <MoveBG/Item.hpp>
#include <MoveBG/ItemManager.hpp>
#include <MoveBG/MapObjManager.hpp>
#include <Player/MarioAccess.hpp>
#include <Strategic/HitActor.hpp>
#include <Strategic/LiveActor.hpp>
#include <Strategic/LiveManager.hpp>
#include <Strategic/Nerve.hpp>
#include <Strategic/ObjManager.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Strategy.hpp>
#include <Strategic/TakeActor.hpp>
#include <System/Application.hpp>
#include <System/BaseParam.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/ParamInst.hpp>
#include <System/Particles.hpp>
#include <System/Params.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

u8 TSamboHead::mBodyJntIndex;

static TSamboHead* gpCurSamboHead;

static const char* sambo_bastable[] = {
	"/scene/sambo/bas/sambo_down.bas",
	0,
	0,
	0,
	"/scene/sambo/bas/sambo_Fhide.bas",
	0,
	"/scene/sambo/bas/sambo_Fset.bas",
	"/scene/sambo/bas/sambo_Fwait.bas",
	"/scene/sambo/bas/sambo_hit.bas",
	0,
	"/scene/sambo/bas/sambo_Ydown.bas",
};

static const char* sambohead_bastable[] = {
	"/scene/sambohead/bas/flower_shoot.bas",
	"/scene/sambohead/bas/samboHead_crash.bas",
	"/scene/sambohead/bas/samboHead_dance.bas",
	"/scene/sambohead/bas/samboHead_down.bas",
	"/scene/sambohead/bas/samboHead_Fhide.bas",
	"/scene/sambohead/bas/samboHead_hit.bas",
	"/scene/sambohead/bas/samboHead_hit_end.bas",
	"/scene/sambohead/bas/samboHead_jump_end.bas",
	"/scene/sambohead/bas/samboHead_jump_start.bas",
	0,
	"/scene/sambohead/bas/samboHead_set.bas",
	"/scene/sambohead/bas/samboHead_turn.bas",
	0,
};

TSamboFlowerCoinUnit::TSamboFlowerCoinUnit(int param_1)
    : unk0(nullptr)
    , unk10(0)
    , unk14(param_1)
    , unk18(nullptr)
    , unk1C(param_1)
{
	unk0 = new TSamboFlower*[param_1];
}

void TSamboFlowerCoinUnit::add(TSamboFlower* param_1)
{
	if (unk10 < unk14) {
		unk0[unk10]     = param_1;
		param_1->unk164 = &unk1C;
		unk10++;
	}
}

void TSamboFlowerCoinUnit::checkGenCoin()
{
	if (!unk18)
		return;

	bool bloomed = true;
	for (int i = 0; i < unk10; ++i) {
		TSamboFlower* flower = unk0[i];
		bool bloomEnd        = flower->isBloomEnd();
		if (!bloomEnd)
			bloomed = false;
	}

	if (!bloomed)
		return;

	int total = 0;
	for (int i = 0; i < unk10; ++i) {
		TSamboFlower* flower = unk0[i];
		if (flower->unk168)
			total++;

		flower->unk160 = false;
	}

	if (total > 0) {
		int spawned = 0;
		for (int i = 0; i < unk10; ++i) {
			TSamboFlower* flower = unk0[i];
			if (!flower->unk168)
				continue;

			TRotation3f mtx;
			JGeometry::TVec3<f32> offset(0.0f, 0.0f,
			                             flower->unk16C->mSLCoinCircleR.get());
			f32 rate = (f32)spawned / (f32)total;

			MsMtxSetRotY(mtx, 360.0f * rate);
			MTXMultVec(mtx, &offset, &offset);

			TMapObjBase* coin = unk0[i]->unk168;
			bool isNormalCoin = coin->isActorType(ACTOR_TYPE_COIN);
			if (isNormalCoin)
				coin = gpItemManager->makeObjAppear(ACTOR_TYPE_COIN);

			if (coin) {
				coin->appear();

				coin->mPosition = unk4 + offset;

				MsVECNormalize(&offset, &offset);

				f32 velY  = unk0[i]->unk16C->mSLCoinVelocityY.get();
				f32 velXZ = unk0[i]->unk16C->mSLCoinVelocityXZ.get();
				coin->mVelocity.set(offset.x * velXZ, 8.0f * rate + velY,
				                    offset.z * velXZ);
				coin->offLiveFlag(LIVE_FLAG_NO_BIND);
				spawned++;
			}
		}

		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_COIN_APPEAR, spawned,
		                                   nullptr, 0);
	}

	unk18 = nullptr;
}

TSamboLeaf::TSamboLeaf(TSamboFlowerManager* param_1, SDLModelData* param_2,
                       const char* param_3)
    : JDrama::TViewObj(param_3)
    , unk10(nullptr)
    , unk44(0)
    , unk48(param_1)
{
	unk10 = new SDLModel(param_2, 3, 1);
}

void TSamboLeaf::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (!unk44)
		return;

	if (cue & CUE_MOVE) {
		unk14 += unk38;

		if (unk38.y > -20.0f) {
			TSamboFlowerSaveLoadParams* prm
			    = (TSamboFlowerSaveLoadParams*)unk48->getSaveParam();
			unk38.y -= prm->mSLLeafGravity.get();
		}

		const TBGCheckData* ground;
		if (unk14.y
		    < gpMap->checkGround(unk14.x, 20.0f + unk14.y, unk14.z, &ground))
			unk44 = false;
	}

	if (cue & CUE_CALC_ANIM) {
		TPosition3f mtx;
		MsMtxSetXYZRPH(mtx, unk14.x, unk14.y, unk14.z, 0.0f, unk20.y, 0.0f);

		TRotation3f rotMtx;
		MsMtxSetRotZ(rotMtx, -MsGetRotFromZaxis(unk38).x);
		MTXConcat(mtx, rotMtx, mtx);

		unk10->setBaseTRMtx(mtx);
		unk10->setBaseScale(unk2C);
		unk10->calc();
	}

	if (cue & CUE_CALC_VIEW)
		unk10->viewCalc();

	if (cue & CUE_ENTRY)
		unk10->entry();
}

void TSamboLeaf::generate(JGeometry::TVec3<f32>& param_1)
{
	unk14 = param_1;
	unk14.y += 10.0f;
	unk44 = true;
}

TSamboFlowerSaveLoadParams::TSamboFlowerSaveLoadParams(const char* param_1)
    : TSpineEnemyParams(param_1)
    , PARAM_INIT(mSLLeafVelocityXZ, 4.0f)
    , PARAM_INIT(mSLLeafVelocityY, 6.0f)
    , PARAM_INIT(mSLLeafGravity, 0.2f)
    , PARAM_INIT(mSLBudDist, 2000.0f)
    , PARAM_INIT(mSLBloomTimer, 300)
    , PARAM_INIT(mSLCoinCircleR, 100.0f)
    , PARAM_INIT(mSLCoinVelocityXZ, 12.0f)
    , PARAM_INIT(mSLCoinVelocityY, 10.0f)
    , PARAM_INIT(mSLSeedShootRange, 500.0f)
    , PARAM_INIT(mSLSeedShootInterval, 200)
    , PARAM_INIT(mSLSeedGravity, 0.1f)
    , PARAM_INIT(mSLSeedSpeedXZ, 10.0f)
    , PARAM_INIT(mSLSeedSpeedY, 10.0f)
{
	TParams::load(mPrmPath);
}

void TSamboFlowerManager::load(JSUMemoryInputStream& param_1)
{
	TEnemyManager::load(param_1);
	mParams = new TSamboFlowerSaveLoadParams("/enemy/samboflower.prm");
	unk64   = J3DModelLoaderDataBase::loadMaterialTable(
        JKRFileLoader::getGlbResource("/scene/samboflower/flower_orange.bmt"));
}

void TSamboFlowerManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "flower.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TSpineEnemy* TSamboFlowerManager::createEnemyInstance()
{
	return new TSamboFlower;
}

void TSamboFlowerManager::loadAfter()
{
	void* leafRes
	    = JKRFileLoader::getGlbResource("/scene/samboflower/leaf.bmd");
	SDLModelData* leafData
	    = new SDLModelData(J3DModelLoaderDataBase::load(leafRes, 0x10210000));

	unk60 = new TSamboLeaf*[0x12];
	for (int i = 0; i < 0x12; i++) {
		TSamboLeaf* leaf = new TSamboLeaf(this, leafData);
		unk60[i]         = leaf;
	}

	unk58 = 0;
	for (int i = 0; i < gpItemManager->getObjNum(); i++) {
		const char* name = gpItemManager->getObj(i)->getName();
		if (strstr(name, "コイン（フラワー用）"))
			unk58++;
	}

	unk54 = new TSamboFlowerCoinUnit*[unk58];

	int* counts = new int[unk58];
	for (int i = 0; i < unk58; i++)
		counts[i] = 0;

	for (int i = 0; i < mObjNum; i++) {
		const char* name = getObj(i)->getName();
		if (strstr(name, "フラワー（コイン用）")) {
			TSamboFlower* flower = (TSamboFlower*)getObj(i);
			if (flower->mCoinUnitIndex < unk58)
				counts[flower->mCoinUnitIndex]++;
		}
	}

	for (int i = 0; i < unk58; i++) {
		TSamboFlowerCoinUnit* unit = new TSamboFlowerCoinUnit(counts[i]);
		unk54[i]                   = unit;
	}

	for (int i = 0; i < gpItemManager->getObjNum(); i++) {
		const char* name = gpItemManager->getObj(i)->getName();
		if (strstr(name, "コイン（フラワー用）")) {
			TFlowerCoin* coin = (TFlowerCoin*)gpItemManager->getObj(i);
			int idx           = coin->mCoinUnitIndex;
			if (idx < unk58) {
				unk54[idx]->unk18 = coin;
				unk54[idx]->unk4  = coin->mPosition;
				coin->kill();
			}
		}
	}

	for (int i = 0; i < mObjNum; i++) {
		const char* name = getObj(i)->getName();
		if (strstr(name, "フラワー（コイン用）")) {
			TSamboFlower* flower = (TSamboFlower*)getObj(i);
			if (flower->mCoinUnitIndex < unk58)
				unk54[flower->mCoinUnitIndex]->add(flower);
		}
	}

	JDrama::TNameRef::loadAfter();
}

void TSamboFlowerManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk58 > 0 && cue & CUE_CALC_ANIM) {
		for (int i = 0; i < unk58; i++)
			unk54[i]->checkGenCoin();
	}

	TEnemyManager::perform(cue, graphics);

	for (int i = 0; i < 0x12; ++i)
		unk60[i]->perform(cue, graphics);
}

void TSamboFlowerManager::dropLeaf(JGeometry::TVec3<f32>& param_1,
                                   JGeometry::TVec3<f32>& param_2)
{
	f32 rotY[] = { 0.0f, 120.0f, 240.0f };

	int dropped = 0;
	for (int i = 0; i < 0x12; i++) {
		if (!unk60[i]->unk44) {
			unk60[i]->generate(param_1);

			TSamboFlowerSaveLoadParams* prm
			    = (TSamboFlowerSaveLoadParams*)getSaveParam();
			f32 velXZ = prm->mSLLeafVelocityXZ.get();
			f32 velY  = prm->mSLLeafVelocityY.get();
			TMsRange<f32> speedXZ(velXZ, 1.2f * velXZ);
			TMsRange<f32> speedY(velY, 1.2f * velY);

			JGeometry::TVec3<f32> velocity(0.0f, speedY.rand(), speedXZ.rand());

			Mtx mtx;
			MsMtxSetRotRPH(mtx, 0.0f, rotY[i], 0.0f);
			MTXMultVec(mtx, &velocity, &velocity);

			unk60[i]->unk20.set(0.0f, rotY[i] - 90.0f, 0.0f);
			unk60[i]->unk38 = velocity;
			unk60[i]->unk2C = param_2;
			dropped++;
		}

		if (dropped >= 3)
			break;
	}
}

void TSamboFlower::load(JSUMemoryInputStream& param_1)
{
	TSpineEnemy::load(param_1);
	param_1 >> unk15C;
	param_1 >> mCoinUnitIndex;
	unk160 = true;
	reset();
	offLiveFlag(LIVE_FLAG_RECYCLABLE);
}

void TSamboFlower::loadAfter()
{
	JDrama::TNameRef::loadAfter();
	if (unk15C < 0)
		return;

	TMapObjBase* obj = TMapObjBaseManager::newAndRegisterObj("coin");
	if (obj)
		unk168 = obj;
}

void TSamboFlower::init(TLiveManager* manager)
{
	mManager = manager;
	manager->manageActor(this);
	setMActorAndKeeper();
	mSurfaceAlignmentMode = SURFACE_ALIGNMENT_GROUND;
	unk16C                = (TSamboFlowerSaveLoadParams*)getSaveParam();
	if (unk16C) {
		mBodyRadius       = unk16C->mSLBodyRadius.get();
		mWallRadius       = unk16C->mSLWallRadius.get();
		mHeadHeight       = unk16C->mSLHeadHeight.get();
		mScaledBodyRadius = mBodyScale * mBodyRadius;
	}

	initHitActor(ACTOR_TYPE_SAMBO_FLOWER, 1, HIT_CATEGORY_PLAYER, mBodyRadius,
	             mHeadHeight, mBodyRadius, mHeadHeight);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	offLiveFlag(LIVE_FLAG_FORCE_SHADOW);
	initAnmSound();
	mActorType = ACTOR_TYPE_SAMBO_FLOWER;
	unk150     = false;
	onLiveFlag(LIVE_FLAG_DEAD);
}

void TSamboFlower::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActor("flower.bmd", 3);

	MActor* actor            = mMActor;
	J3DMaterialTable* table  = ((TSamboFlowerManager*)mManager)->unk64;
	J3DModelData* model_data = actor->getModel()->getModelData();
	model_data->setMaterialTable(table, J3DMatCopyFlag_All);
	actor->initDL();
	actor->getModel()->lock();
}

BOOL TSamboFlower::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		if (!unk150)
			bloom();
		return 1;
	}

	return 0;
}

void TSamboFlower::reset()
{
	TSpineEnemy::reset();
	mMActor->setBck("flower_wait");
	offHitFilter(HIT_FILTER_NO_COLLISION);
	offLiveFlag(LIVE_FLAG_RECYCLABLE);
	offLiveFlag(LIVE_FLAG_DEAD);
	offLiveFlag(LIVE_FLAG_NO_BIND);
}

void TSamboFlower::moveObject()
{
	if (unk150) {
		if (checkCurAnmEnd(ANM_TYPE_BCK)
		    && getMActor()->checkCurAnm("flower_hit", 0))
			getMActor()->setBck("flower_fwait");

		if (unk160) {
			unk154++;
			s32 bloomTimer = unk16C->mSLBloomTimer.get();
			if (unk154 > bloomTimer) {
				if (getMActor()->checkCurAnm("flower_fwait", 0)) {
					unk150 = false;
					if (unk164)
						*unk164 += 1;

					getMActor()->setBck("flower_hit");
					getMActor()
					    ->getFrameCtrl(ANM_TYPE_BCK)
					    ->setFrame(
					        getMActor()->getFrameCtrl(ANM_TYPE_BCK)->getEnd());
					getMActor()->setFrameRate(-SMSGetAnmFrameRate(),
					                          ANM_TYPE_BCK);
				} else if (getMActor()->getFrameCtrl(ANM_TYPE_BCK)->getFrame()
				           < 1.0f) {
					unk154 = 0;
					getMActor()->setBck("flower_wait");
				}
			}
		}
	}

	if (!checkLiveFlag(LIVE_FLAG_NO_BIND))
		mPosition.y = gpMap->checkGround(mPosition.x, mPosition.y + 100.0f,
		                                 mPosition.z, &mGroundPlane);
}

void TSamboFlower::drawObject(JDrama::TGraphics* param_1)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	TCircleShadowRequest request;
	request.mPosition = mPosition;
	request.mRadiusX = request.mRadiusZ = 120.0f;
	gpBindShadowManager->request(request, getActorType() & HIT_CATEGORY_MASK);
	mMActor->setLightData(mGroundPlane, mPosition);
	mMActor->entry();
}

void TSamboFlower::bloom()
{
	unk150 = true;
	unk154 = 0;
	gpMarioParticleManager->emit(PARTICLE_MS_SMB_KAFUN_OW, &mPosition, 0,
	                             nullptr);
	mMActor->setBck("flower_hit");
	if (unk160 && unk164) {
		*unk164 -= 1;
		u32 id = MSD_SE_OBJ_FLOWER_OPEN_0 + *unk164;
		SMSGetMSound()->startSoundActor(id, &mPosition, 0, nullptr, 0, 4);
	}
}

bool TSamboFlower::isBloomEnd()
{
	if (getMActor()->checkCurAnm("flower_fwait", 0))
		return true;

	return false;
}

void TSamboFlower::hide()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mMActor->setBck("flower_fwait");
	onLiveFlag(LIVE_FLAG_DEAD);
}

THanaSamboSaveLoadParams::THanaSamboSaveLoadParams(const char* param_1)
    : TSmallEnemyParams(param_1)
    , PARAM_INIT(mSLAttackDist, 200.0f)
    , PARAM_INIT(mSLAttackInterval, 200)
    , PARAM_INIT(mSLAppearDist, 800.0f)
    , PARAM_INIT(mSLHideDist, 1000.0f)
    , PARAM_INIT(mSLAttackingTime, 30)
    , PARAM_INIT(mSLHeadAttackRadius, 60.0f)
    , PARAM_INIT(mSLHeadAttackHeight, 20.0f)
    , PARAM_INIT(mSLHeadDamageRadius, 80.0f)
    , PARAM_INIT(mSLHeadDamageHeight, 40.0f)
{
	TParams::load(mPrmPath);
}

THanaSamboManager::THanaSamboManager(const char* param_1)
    : TSmallEnemyManager(param_1)
{
}

void THanaSamboManager::load(JSUMemoryInputStream& param_1)
{
	TSmallEnemyManager::load(param_1);
	mParams = new THanaSamboSaveLoadParams("/enemy/hanasambo.prm");
}

TSpineEnemy* THanaSamboManager::createEnemyInstance() { return new THanaSambo; }

void THanaSamboManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "sambo.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ "samboD.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

BOOL THanaSamboHead::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_TRAMPLE || message == HIT_MESSAGE_HIP_DROP) {
		unk68->kill();
		return TRUE;
	}

	if (message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		unk68->waterDamage();
		return TRUE;
	}

	return FALSE;
}

void THanaSamboHead::checkHit()
{
	for (int i = 0; i < mColCount; ++i) {
		if (mCollisions[i]->isActorType(ACTOR_TYPE_MARIO))
			SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
	}
}

void THanaSamboHead::kill() { onHitFilter(HIT_FILTER_NO_COLLISION); }

THanaSambo::THanaSambo(const char* param_1)
    : TSmallEnemy(param_1)
    , unk194(nullptr)
    , unk198(0)
    , unk1A8(nullptr)
    , unk1AC(0)
{
}

void THanaSambo::load(JSUMemoryInputStream& param_1)
{
	TSmallEnemy::load(param_1);
	reset();
	setGoal((THitActor*)gpMarioAddress);
}

void THanaSambo::init(TLiveManager* manager)
{
	TSmallEnemy::init(manager);
	mActorType = ACTOR_TYPE_HANA_SAMBO;
	unk150     = 0x11;
	unk198     = (THanaSamboSaveLoadParams*)getSaveParam();
	mSpine->initWith(&TNerveHanaSamboHide::theNerve());
	unk1AC = new TMBindShadowBody(this, getModel(), 1.5f);
	setGoal((THitActor*)gpMarioAddress);

	if (mInstanceIndex == 0) {
		// TODO: what this loop did is unknown
		for (u8 i = 0; i < getActorKeeper()
		                       ->getMActor("samboD.bmd")
		                       ->getModel()
		                       ->getModelData()
		                       ->getJointNum();
		     ++i) { }
	}

	unk194 = new THanaSamboHead;
	((TIdxGroupObj*)JDrama::TNameRefGen::search("敵グループ"))
	    ->getChildren()
	    .push_back(unk194);

	f32 attackRadius = unk198->mSLHeadAttackRadius.get();
	f32 attackHeight = unk198->mSLHeadAttackHeight.get();
	f32 damageRadius = unk198->mSLHeadDamageRadius.get();
	f32 damageHeight = unk198->mSLHeadDamageHeight.get();

	unk194->initHitActor(ACTOR_TYPE_SAMBO_HEAD, 2, HIT_CATEGORY_PLAYER,
	                     attackRadius * mBodyScale, attackHeight * mBodyScale,
	                     damageRadius * mBodyScale, damageHeight * mBodyScale);
	unk194->unk68 = this;
}

void THanaSambo::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 2);
	mMActor       = mMActorKeeper->createMActor("sambo.bmd", 3);
	mMActorKeeper->createMActor("samboD.bmd", 3);
}

u8 THanaSambo::mHeadJntIndex   = 3;
u8 THanaSambo::mPollenJntIndex = 6;

void THanaSambo::moveObject()
{
	TSmallEnemy::moveObject();

	if (checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
		unk194->mPosition = mPosition;
	} else {
		MtxPtr mtx          = getModel()->getAnmMtx(mHeadJntIndex);
		unk194->mPosition.x = mtx[0][3];
		unk194->mPosition.y = mtx[1][3];
		unk194->mPosition.z = mtx[2][3];
	}

	unk194->checkHit();

#if defined(VERSION_GMSJ01)
	mPosition.x = unk19C.x;
	mPosition.z = unk19C.z;
#else
	if (!checkLiveFlag(LIVE_FLAG_HIDDEN)
	    || mSpine->getCurrentNerve() == &TNerveHanaSamboHide::theNerve()) {
		mPosition.x = unk19C.x;
		mPosition.z = unk19C.z;
	}
#endif
}

void THanaSambo::drawObject(JDrama::TGraphics* param_1)
{
	TLiveActor::drawObject(param_1);
	if (!checkLiveFlag(LIVE_FLAG_DEAD | LIVE_FLAG_HIDDEN | LIVE_FLAG_NO_SHADOW))
		unk1AC->entryDrawShadow();
}

void THanaSambo::kill()
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	mHitPoints = 1;
	if (isBckAnm(7))
		mDroppedCoinCount = 3;

	if (mSpine->getCurrentNerve() != &TNerveHanaSamboDie::theNerve()) {
		mSpine->reset();
		mSpine->setNext(&TNerveHanaSamboDie::theNerve());
		mSpine->pushAfterCurrent(&TNerveHanaSamboDie::theNerve());
	}

	unk194->kill();
	onLiveFlag(LIVE_FLAG_UNK40);
}

void THanaSambo::reset()
{
	TSmallEnemy::reset();
	unk165 = false;
	unk19C = mPosition;
}

void THanaSambo::setWaitAnm()
{
	setBckAnm(7);
	unk1B0 = 0;
}

void THanaSambo::setDeadAnm()
{
	mMActor = getActorKeeper()->getMActor("samboD.bmd");
	if (unk1B0)
		setBckAnm(10);
	else
		setBckAnm(0);

	unk194->kill();
	unk1B0 = 0;
	onLiveFlag(LIVE_FLAG_NO_SHADOW);
}

void THanaSambo::setAttackAnm()
{
	setBckAnm(3);
	unk1B0 = 1;
}

void THanaSambo::waterDamage()
{
	unk165 = true;

	if (changeByJuice())
		return;

	if (mSpine->getCurrentNerve() != &TNerveHanaSamboWait::theNerve())
		return;

	mSpine->pushNerve(&TNerveHanaSamboFreeze::theNerve());
}

const char** THanaSambo::getBasNameTable() const { return sambo_bastable; }

void THanaSambo::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TSmallEnemy::perform(cue, graphics);
	if (!checkLiveFlag(LIVE_FLAG_DEAD | LIVE_FLAG_HIDDEN
	                   | LIVE_FLAG_CLIPPED_OUT))
		unk194->THitActor::perform(cue, graphics);
}

void THanaSambo::createPollen()
{
	MtxPtr jointMtx = getMActor()->getModel()->getAnmMtx(mPollenJntIndex);
	JGeometry::TVec3<f32> pos;
	pos.x = jointMtx[0][3];
	pos.y = jointMtx[1][3];
	pos.z = jointMtx[2][3];

	Mtx mtx;
	MsMtxSetRotRPH(mtx, 0.0f, 0.0f, -90.0f);
	MTXConcat(jointMtx, mtx, mtx);

	JPABaseEmitter* emitter;
	if (mSpine->getCurrentNerve() == &TNerveHanaSamboWait::theNerve()) {
		emitter = gpMarioParticleManager->emit(PARTICLE_MS_SMB_KAFUN_OW, &pos,
		                                       0, nullptr);
		mtx[1][3] += 200.0f;
	} else {
		emitter = gpMarioParticleManager->emit(PARTICLE_MS_SMB_KAFUN_OA, &pos,
		                                       0, nullptr);

		JGeometry::TVec3<f32> offset(0.0f, 0.0f, 200.0f);
		Mtx rot;
		MsMtxSetRotRPH(rot, mRotation.x, mRotation.y, mRotation.z);
		MTXMultVec(rot, &offset, &offset);
		mtx[0][3] += offset.x;
		mtx[1][3] += offset.y;
		mtx[2][3] += offset.z;
	}

	if (emitter)
		emitter->setGlobalSRTMatrix(mtx);
}

void THanaSambo::initFlower()
{
	if (!unk1A8) {
		unk1A8 = (TSamboFlower*)gpConductor->makeOneEnemyAppear(
		    mPosition, "サンボフラワーマネージャー",
		    TConductor::RECYCLE_OFFSCREEN);
		unk1A8->reset();
	}

	unk1A8->onLiveFlag(LIVE_FLAG_NO_BIND);
	unk1A8->offLiveFlag(LIVE_FLAG_DEAD);
	unk1A8->mPosition   = mPosition;
	unk1A8->mPosition.y = mGroundHeight;
}

DEFINE_NERVE(TNerveHanaSamboAppear, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0) {
		self->offLiveFlag(LIVE_FLAG_HIDDEN);
		self->offHitFilter(HIT_FILTER_NO_COLLISION);
		self->setBckAnm(6);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_AP_ROCK, &self->mPosition,
		                             0, nullptr);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_AP_SMOKE, &self->mPosition,
		                             0, nullptr);
		self->unk1A8->hide();
	}

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		spine->pushAfterCurrent(&TNerveHanaSamboWait::theNerve());
		self->setWaitAnm();
		f32 attackHeight = 100.0f + self->mPosition.y;
		if (SMS_GetMarioY() < attackHeight) {
			self->updateSquareToMario();
			f32 distSq     = self->getDistToMarioSquared();
			f32 attackDist = self->unk198->mSLAttackDist.get();
			attackDist *= attackDist;
			if (distSq < attackDist)
				spine->pushAfterCurrent(&TNerveHanaSamboAttack::theNerve());
		}
		return true;
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed() * 3.0f, 0.0f);
	return false;
}

DEFINE_NERVE(TNerveHanaSamboWait, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0)
		self->setWaitAnm();

	if (!self->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)
	    && self->getMActor()->getFrameCtrl(ANM_TYPE_BCK)->checkPass(16.0f))
		self->createPollen();

	s32 waitTime       = spine->getTime();
	s32 attackInterval = self->unk198->mSLAttackInterval.get();
	if (waitTime > attackInterval) {
		f32 marioY       = SMS_GetMarioY();
		f32 attackHeight = 100.0f + self->mPosition.y;
		if (marioY < attackHeight) {
			self->updateSquareToMario();
			f32 distSq     = self->getDistToMarioSquared();
			f32 attackDist = self->unk198->mSLAttackDist.get();
			attackDist *= attackDist;
			if (distSq < attackDist) {
				spine->pushAfterCurrent(&TNerveHanaSamboAttack::theNerve());
				return true;
			}
		}
	}

	self->updateSquareToMario();
	f32 distSq   = self->getDistToMarioSquared();
	f32 hideDist = self->unk198->mSLHideDist.get();
	hideDist *= hideDist;
	if (distSq > hideDist) {
		spine->pushAfterCurrent(&TNerveHanaSamboHide::theNerve());
		return true;
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed(), 0.0f);
	return false;
}

DEFINE_NERVE(TNerveHanaSamboAttack, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setAttackAnm();
	} else if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		if (self->isBckAnm(3)) {
			self->createPollen();
			SMSGetMSound()->startSoundActor(MSD_SE_EN_SAMBO_ATTACK,
			                                &self->mPosition, 0, nullptr, 0, 4);

			self->setBckAnm(1);
		} else if (self->isBckAnm(1)) {
			s32 attackingTime = self->unk198->mSLAttackingTime.get();
			if (spine->getTime() > attackingTime && !self->unsetUnk165())
				self->setBckAnm(2);
			else
				self->setBckAnm(1);
		} else {
			spine->pushAfterCurrent(&TNerveHanaSamboWait::theNerve());
			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveHanaSamboHide, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setBckAnm(4);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_HD_ROCK, &self->mPosition,
		                             0, nullptr);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_HD_SMOKE, &self->mPosition,
		                             0, nullptr);
	}

	if (spine->getTime() == 75)
		self->initFlower();

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		self->initFlower();
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		self->setBckAnm(6);
		MActor* actor = self->getMActor();
		actor->setFrameRate(0.0f, ANM_TYPE_BCK);
		self->onLiveFlag(LIVE_FLAG_HIDDEN);
	}

	self->updateSquareToMario();
	f32 distSq     = self->getDistToMarioSquared();
	f32 appearDist = self->unk198->mSLAppearDist.get();
	appearDist *= appearDist;
	if (distSq < appearDist) {
		spine->pushAfterCurrent(&TNerveHanaSamboAppear::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveHanaSamboDie, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0) {
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		self->setDeadAnm();
	} else if (self->checkCurAnmEnd(ANM_TYPE_BCK) || spine->getTime() > 300) {
		static int jIndexTable[] = { 1, 3, 4, 5 };

		for (int i = 0; i < 4; ++i) {
			MtxPtr mtx
			    = self->getMActor()->getModel()->getAnmMtx(jIndexTable[i]);
			self->unk1B4[i].set(mtx[0][3], mtx[1][3], mtx[2][3]);

			if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
			        PARTICLE_MS_ENM_DISAP_A, &self->unk1B4[i], 0, nullptr))
				emitter->setGlobalScale(self->mScaling);

			if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
			        PARTICLE_MS_ENM_DISAP_B, &self->unk1B4[i], 0, nullptr))
				emitter->setGlobalScale(self->mScaling);
		}

		self->onLiveFlag(LIVE_FLAG_DEAD);
		self->onLiveFlag(LIVE_FLAG_NO_SHADOW);
		self->offLiveFlag(LIVE_FLAG_HIDDEN);
		self->offLiveFlag(TSmallEnemy::LIVE_FLAG_MELT_ON_DEATH);
		self->mHolder = nullptr;
		self->stopAnmSound();
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		spine->reset();
		spine->setNext(&TNerveSmallEnemyDie::theNerve());
		spine->pushAfterCurrent(spine->getDefault());
		self->genRandomItem();
	}

	return false;
}

DEFINE_NERVE(TNerveHanaSamboFreeze, TLiveActor)
{
	THanaSambo* self = (THanaSambo*)spine->getBody();

	if (spine->getTime() == 0)
		self->setBckAnm(5);

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		if (self->isBckAnm(5)) {
			if (self->unsetUnk165())
				self->setBckAnm(8);
		} else if (self->unsetUnk165()) {
			self->setBckAnm(8);
		} else {
			return true;
		}
	}

	return false;
}

static int SamboHeadRollCallback(J3DNode* param_1, int param_2)
{
	if (param_2 == 0) {
		if (gpCurSamboHead == nullptr || !gpCurSamboHead->isUseCallBack())
			return true;

		J3DJoint* joint = (J3DJoint*)param_1;
		int jntNo       = joint->getJntNo();
		J3DModel* model = gpCurSamboHead->getModel();
		MtxPtr anmMtx   = model->getAnmMtx(jntNo);

		Mtx rotMtx;

		JGeometry::TVec3<f32> velocity = gpCurSamboHead->mVelocity;
		if (0.0f == velocity.x && 0.0f == velocity.z)
			velocity.x = 0.001f;

		JGeometry::TVec3<f32> side;
		JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
		VECCrossProduct(&up, &velocity, &side);

		f32 angle         = gpCurSamboHead->unk1AC;
		TPosition3f* body = (TPosition3f*)anmMtx;
		JGeometry::TVec3<f32> xAxis;
		xAxis.x = body->ref(0, 0);
		xAxis.y = body->ref(1, 0);
		xAxis.z = body->ref(2, 0);
		JGeometry::TVec3<f32> yAxis;
		yAxis.x = body->ref(0, 1);
		yAxis.y = body->ref(1, 1);
		yAxis.z = body->ref(2, 1);
		JGeometry::TVec3<f32> zAxis;
		zAxis.x = body->ref(0, 2);
		zAxis.y = body->ref(1, 2);
		zAxis.z = body->ref(2, 2);

		JGeometry::TVec3<f32> axis(
		    xAxis.squared() == 0.0f ? 0.0f : side.dot(xAxis) / xAxis.squared(),
		    yAxis.squared() == 0.0f ? 0.0f : side.dot(yAxis) / yAxis.squared(),
		    zAxis.squared() == 0.0f ? 0.0f : side.dot(zAxis) / zAxis.squared());

		MTXRotAxisRad(rotMtx, &axis, DEG_TO_RAD(angle));
		MTXConcat(anmMtx, rotMtx, anmMtx);
		MTXConcat(J3DSys::mCurrentMtx, rotMtx, J3DSys::mCurrentMtx);
	}
	return true;
}

TSamboHeadSaveLoadParams::TSamboHeadSaveLoadParams(const char* param_1)
    : TWalkerEnemyParams(param_1)
    , PARAM_INIT(mSLAppearDist, 800.0f)
    , PARAM_INIT(mSLHideDist, 1000.0f)
    , PARAM_INIT(mSLMoveDist, 100.0f)
    , PARAM_INIT(mSLMoveGravity, 0.1f)
    , PARAM_INIT(mSLJumpSp, 10.0f)
    , PARAM_INIT(mSLJumpPrepareTime, 20)
    , PARAM_INIT(mSLHitJumpSpXZ, 12.0f)
    , PARAM_INIT(mSLHitJumpSpY, 10.0f)
    , PARAM_INIT(mSLHitJumpGravity, 1.0f)
    , PARAM_INIT(mSLHitJumpSpRateXZ, 0.3f)
    , PARAM_INIT(mSLHitJumpSpRateY, 0.3f)
    , PARAM_INIT(mSLJumpAngY, 30.0f)
{
	TParams::load(mPrmPath);
}

TSamboHeadManager::TSamboHeadManager(const char* param_1)
    : TSmallEnemyManager(param_1)
{
	gpCurSamboHead = nullptr;
}

void TSamboHeadManager::load(JSUMemoryInputStream& param_1)
{
	TSmallEnemyManager::load(param_1);
	mParams = new TSamboHeadSaveLoadParams("/enemy/sambohead.prm");
}

void TSamboHeadManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "samboHead.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TSpineEnemy* TSamboHeadManager::createEnemyInstance() { return new TSamboHead; }

TSamboHead::TSamboHead(const char* param_1)
    : TWalkerEnemy(param_1)
    , unk194(nullptr)
    , unk198(nullptr)
    , unk19C(0)
    , unk1AC(0.0f)
    , unk1B0(0)
{
}

void TSamboHead::load(JSUMemoryInputStream& param_1)
{
	TSmallEnemy::load(param_1);
	reset();
	setGoal((THitActor*)gpMarioAddress);
}

void TSamboHead::init(TLiveManager* manager)
{
	TWalkerEnemy::init(manager);
	mActorType = ACTOR_TYPE_SAMBO_HEAD;
	unk150     = 0x11;
	unk194     = (TSamboHeadSaveLoadParams*)getSaveParam();
	mSpine->initWith(&TNerveSamboHeadHide::theNerve());
	setGoal((THitActor*)gpMarioAddress);
	mMActor->setJointCallback(mBodyJntIndex, SamboHeadRollCallback);
}

void TSamboHead::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActor("samboHead.bmd", 3);
}

void TSamboHead::reset()
{
	gpCurSamboHead = this;
	TWalkerEnemy::reset();
	unk165 = false;
	unk1B0 = 0;
	unk19C = 0;
	unk1AC = 0.0f;
	offLiveFlag(LIVE_FLAG_NO_SHADOW);
}

void TSamboHead::kill()
{
	mHitPoints = 1;
	if (mSpine->getCurrentNerve() != &TNerveSmallEnemyDie::theNerve()) {
		mSpine->reset();
		mSpine->setNext(&TNerveSmallEnemyDie::theNerve());
		mSpine->pushAfterCurrent(&TNerveSmallEnemyDie::theNerve());
	}
	onLiveFlag(LIVE_FLAG_UNK40);
}

void TSamboHead::behaveToWater(THitActor* param_1)
{
	if (mSpine->getCurrentNerve() == &TNerveSamboHeadHide::theNerve())
		return;

	if (mSpine->getCurrentNerve() == &TNerveSamboHeadAppear::theNerve())
		return;

	if (mSpine->getCurrentNerve() == &TNerveSamboHeadHitWall::theNerve()
	    || mSpine->getCurrentNerve() == &TNerveSmallEnemyDie::theNerve())
		return;

	JGeometry::TVec3<f32> velocity = getVelocity();
	velocity.y                     = 0.0f;

	JGeometry::TVec3<f32> jump(mPosition.x - SMS_GetMarioPos().x, 0.0f,
	                           mPosition.z - SMS_GetMarioPos().z);
	MsVECNormalize(&jump, &jump);
	jump.scale(unk194->mSLHitJumpSpXZ.get());
	jump.y = unk194->mSLHitJumpSpY.get();

	bool repeatHit
	    = mSpine->getCurrentNerve() == &TNerveSamboHeadHitWater::theNerve();
	if (!repeatHit)
		mSpine->pushNerve(&TNerveSamboHeadHitWater::theNerve());
	else
		jump.add(velocity);

	setVelocity(jump);
	mPosition.y += 2.0f;
	onLiveFlag(LIVE_FLAG_AIRBORNE);
}

void TSamboHead::attackToMario()
{
	sendAttackMsgToMario();

	if (isAirborne()) {
		JGeometry::TVec3<f32> marioPos;
		marioPos.set(SMS_GetMarioPos());
		JGeometry::TVec3<f32> velocity(mPosition.x - marioPos.x, 10.0f,
		                               mPosition.z - marioPos.z);
		MsVECNormalize(&velocity, &velocity);
		velocity.scale(8.0f);
		setVelocity(velocity);
	} else if (mSpine->getCurrentNerve()
	           == &TNerveSamboHeadAttack::theNerve()) {
		mSpine->pushNerve(&TNerveSmallEnemyFreeze::theNerve());
	}
}

f32 TSamboHead::getGravityY() const
{
	f32 gravity = mGravity;

	if (mSpine->getCurrentNerve() == &TNerveSamboHeadAttack::theNerve())
		gravity = unk194->mSLMoveGravity.get();

	if (mSpine->getCurrentNerve() == &TNerveSamboHeadHitWater::theNerve())
		gravity = unk194->mSLHitJumpGravity.get();

	return gravity;
}

void TSamboHead::initFlower()
{
	if (!unk198) {
		unk198 = (TSamboFlower*)gpConductor->makeOneEnemyAppear(
		    mPosition, "サンボフラワーマネージャー",
		    TConductor::RECYCLE_OFFSCREEN);
		unk198->reset();
	}

	unk198->offHitFilter(HIT_FILTER_NO_COLLISION);
	unk198->onLiveFlag(LIVE_FLAG_NO_BIND);
	unk198->offLiveFlag(LIVE_FLAG_DEAD);
	unk198->mPosition.y = mGroundHeight;
	unk198->mPosition   = mPosition;
}

void TSamboHead::setDeadAnm() { setBckAnm(3); }

void TSamboHead::setAfterDeadEffect()
{
	JGeometry::TVec3<f32> scale(1.5f);

	if (isBckAnm(1)) {
		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_ENM_DISAP_A_W, &mPosition, 0, nullptr))
			emitter->setGlobalScale(scale);
	} else {
		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_ENM_DISAP_A, &mPosition, 0, nullptr))
			emitter->setGlobalScale(scale);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_ENM_DISAP_B, &mPosition, 0, nullptr))
		emitter->setGlobalScale(scale);

	SMSGetMSound()->startSoundActor(MSD_SE_EN_COMMON_SMOKE, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TSamboHead::setCrashAnm()
{
	setBckAnm(1);

	JGeometry::TVec3<f32> scale(1.5f);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitWithRotate(
	        PARTICLE_MS_ENM_WALLHIT, &mPosition, 0, DEG2SHORTANGLE(mRotation.y),
	        0, 0, nullptr))
		emitter->setGlobalScale(scale);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitWithRotate(
	        PARTICLE_MS_ENM_WALLHIT_O, &mPosition, 0,
	        DEG2SHORTANGLE(mRotation.y), 0, 0, nullptr)) {
		emitter->setGlobalScale(scale);
		SMSSetEmitterPolColor(emitter, 6);
	}
}

void TSamboHead::calcRootMatrix()
{
	gpCurSamboHead = this;
	TSpineEnemy::calcRootMatrix();
}

void TSamboHead::genEventCoin()
{
	if (isBckAnm(1)) {
		Mtx mtx;
		MtxPtr matrix = mtx;
		for (int i = 0; i < 3; ++i) {
			MsMtxSetRotY(matrix, mRotation.y - 60.0f + 60.0f * i);
			JGeometry::TVec3<f32> offset(0.0f, 0.0f, 100.0f);
			MTXMultVec(matrix, &offset, &offset);

			TMapObjBase* coin;
			if (i == 1 && mEventCoin) {
				coin = mEventCoin;
				if (coin->isActorType(ACTOR_TYPE_COIN))
					coin = gpItemManager->makeObjAppear(ACTOR_TYPE_COIN);

				if (coin) {
					coin->appear();
					coin->mPosition = mPosition;
				}
			} else {
				coin = gpItemManager->makeObjAppear(
				    mPosition.x + offset.x, mPosition.y, mPosition.z + offset.z,
				    ACTOR_TYPE_COIN, true);
			}

			if (coin) {
				coin->mPosition.y = mPosition.y;
				MsVECNormalize(&offset, &offset);
				coin->mVelocity.set(offset.x * 4.0f,
				                    TMsRange<f32>(8.0f, 16.0f).rand(),
				                    offset.z * 4.0f);
				coin->offLiveFlag(LIVE_FLAG_NO_BIND);
			}
		}
	} else {
		TSmallEnemy::genEventCoin();
	}
}

bool TSamboHead::isUseCallBack()
{
	if (mSpine->getCurrentNerve() == &TNerveSamboHeadAttack::theNerve()
	    || mSpine->getCurrentNerve() == &TNerveSamboHeadHitWater::theNerve()
	    || mSpine->getCurrentNerve()
	           == &TNerveSamboHeadRecoverWater::theNerve())
		return true;

	return false;
}

const char** TSamboHead::getBasNameTable() const { return sambohead_bastable; }

DEFINE_NERVE(TNerveSamboHeadAppear, TLiveActor)
{
	TSamboHead* self = (TSamboHead*)spine->getBody();

	if (spine->getTime() == 0) {
		self->offLiveFlag(LIVE_FLAG_HIDDEN);
		self->offHitFilter(HIT_FILTER_NO_COLLISION);
		if (self->unk198->unk150) {
			self->unk198->bloom();
			self->setBckAnm(10);
		} else {
			self->setBckAnm(10);
		}
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_AP_ROCK, &self->mPosition,
		                             0, nullptr);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_AP_SMOKE, &self->mPosition,
		                             0, nullptr);
		self->unk198->hide();
	}

	if (spine->getTime() == 20)
		((TSamboFlowerManager*)self->unk198->mManager)
		    ->dropLeaf(self->mPosition, self->mScaling);

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		self->setBckAnm(12);
		spine->pushAfterCurrent(&TNerveSamboHeadAttack::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveSamboHeadAttack, TLiveActor)
{
	TSamboHead* self = (TSamboHead*)spine->getBody();

	if (!self->isAirborne()) {
		if (self->unk19C > self->unk194->mSLJumpPrepareTime.get()
		    && self->checkCurAnmEnd(ANM_TYPE_BCK)) {
			self->unk19C = 0;
			self->updateSquareToMario();

			JGeometry::TVec3<f32> goal = self->getGoal().getPoint();
			goal.set(SMS_GetMarioPos().x - self->mPosition.x, 0.0f,
			         SMS_GetMarioPos().z - self->mPosition.z);
			if (goal.x == 0.0f && goal.y == 0.0f && goal.z == 0.0f)
				goal.x += 1.0f;

			MsVECNormalize(&goal, &goal);

			f32 moveDist = self->unk194->mSLMoveDist.get();
			goal.x       = goal.x * moveDist + self->mPosition.x;
			goal.z       = goal.z * moveDist + self->mPosition.z;
			goal.y       = self->mPosition.y;

			f32 jumpSp = self->unk194->mSLJumpSp.get();
			self->setVelocity(
			    self->calcVelocityToJumpToY(goal, jumpSp, self->getGravityY()));
			self->mPosition.y += 2.0f;
			self->onLiveFlag(LIVE_FLAG_AIRBORNE);
			self->setBckAnm(8);
		} else {
			self->unk19C++;
		}

		if (self->checkCurAnmEnd(ANM_TYPE_BCK) && self->isBckAnm(7))
			self->setBckAnm(12);

		self->getMActor()->setFrameRate(SMSGetAnmFrameRate(), ANM_TYPE_BCK);
	} else {
		JGeometry::TVec3<f32> velocity = self->mVelocity;
		if (velocity.y < 0.0f && self->isBckAnm(8)) {
			self->setBckAnm(7);
			self->getMActor()->setFrameRate(0.0f, ANM_TYPE_BCK);
		}
	}

	if (self->mPosition.y > 30.0f + self->getGroundHeight()) {
		f32 limit = self->unk194->mSLJumpAngY.get();
		self->unk1AC
		    = MsClamp(MsGetRotFromZaxis(self->getVelocity()).x, -limit, limit);
	} else {
		self->unk1AC *= 0.8f;
	}

	f32 turnSpeed = self->getTurnSpeed();
	if (self->isAirborne())
		turnSpeed = 5.0f;

	self->walkToCurPathNode(0.0f, turnSpeed, 0.0f);
	return false;
}

DEFINE_NERVE(TNerveSamboHeadHide, TLiveActor)
{
	TSamboHead* self = (TSamboHead*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setBckAnm(4);
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_HD_ROCK, &self->mPosition,
		                             0, nullptr);
		gpMarioParticleManager->emit(PARTICLE_MS_SMB_HD_SMOKE, &self->mPosition,
		                             0, nullptr);
	} else if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		self->onLiveFlag(LIVE_FLAG_HIDDEN);
		self->setBckAnm(12);
		self->initFlower();
	} else if (self->isFindMario(1.0f)) {
		self->updateSquareToMario();
		f32 distSq       = self->getDistToMarioSquared();
		f32 appearDistSq = self->unk194->mSLAppearDist.get();
		appearDistSq *= appearDistSq;
		if (distSq < appearDistSq) {
			spine->pushAfterCurrent(&TNerveSamboHeadAppear::theNerve());
			return true;
		}
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed(), 0.0f);
	return false;
}

DEFINE_NERVE(TNerveSamboHeadHitWater, TLiveActor)
{
	TSamboHead* self = (TSamboHead*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setBckAnm(5);
		self->unk1A0 = self->mVelocity;
	}

	if (self->isHitWallInBound()) {
		self->unk1AC = 0.0f;
		if (self->unk1B0)
			self->mRotation.y += 180.0f;

		spine->reset();
		spine->setNext(&TNerveSamboHeadHitWall::theNerve());
		spine->pushAfterCurrent(&TNerveSamboHeadHitWall::theNerve());
		return true;
	}

	f32 limit = self->unk194->mSLJumpAngY.get();
	if (self->isBckAnm(6)) {
		if (spine->getTime() < 100)
			self->unk1AC = MsClamp(self->unk1AC - 3.0f, -limit, limit);
		else
			self->unk1AC = MsClamp(3.0f + self->unk1AC, -limit, 0.0f);
	} else {
		self->unk1AC = MsClamp(3.0f + self->unk1AC, -limit, limit);
	}

	if (self->isBckAnm(5) && !self->isAirborne())
		self->setBckAnm(7);

	if (self->isBckAnm(6)) {
		self->onLiveFlag(LIVE_FLAG_AIRBORNE);
		self->mPosition.y = 1.0f + self->getGroundHeight();
		self->setVelocity(self->unk1A0);
	}

	if (!self->isAirborne())
		self->setBckAnm(6);

	if (self->checkCurAnmEnd(ANM_TYPE_BCK) && self->isBckAnm(6)) {
		f32 rateX = self->unk194->mSLHitJumpSpRateXZ.get();
		f32 rateZ = self->unk194->mSLHitJumpSpRateXZ.get();
		self->setBckAnm(6);
		self->unk1A0.x *= rateX;
		self->unk1A0.z *= rateZ;
		self->unk1A0.y = 0.0f;
		self->setVelocity(self->unk1A0);
		self->mPosition.y = self->getGroundHeight();
		self->offLiveFlag(LIVE_FLAG_AIRBORNE);
		self->setBckAnm(12);
		spine->setNext(&TNerveSamboHeadAttack::theNerve());
		spine->pushAfterCurrent(&TNerveSamboHeadRecoverWater::theNerve());
		return true;
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed(), 0.0f);
	return false;
}

DEFINE_NERVE(TNerveSamboHeadRecoverWater, TLiveActor)
{
	TSamboHead* self = static_cast<TSamboHead*>(spine->getBody());
	if (spine->getTime() == 0)
		self->setBckAnm(12);

	self->unk1AC *= 0.99f;
	if (self->checkCurAnmEnd(ANM_TYPE_BCK) && self->unk1AC < 1.0f)
		return true;
	return false;
}

DEFINE_NERVE(TNerveSamboHeadHitWall, TLiveActor)
{
	TSamboHead* self = (TSamboHead*)spine->getBody();

	if (spine->getTime() == 0)
		self->setCrashAnm();

	int waitTime = ((TSmallEnemyManager*)self->getManager())->mDeadWaitTime;
	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		s16 endFrame = self->getMActor()->getFrameCtrl(ANM_TYPE_BCK)->getEnd();
		int duration = waitTime + endFrame;
		if (spine->getTime() > duration) {
			self->onLiveFlag(LIVE_FLAG_DEAD);
			self->onLiveFlag(LIVE_FLAG_NO_SHADOW);
			self->onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
			self->offLiveFlag(TSmallEnemy::LIVE_FLAG_MELT_ON_DEATH);
			self->mHolder = nullptr;
			self->stopAnmSound();
			spine->reset();
			spine->setNext(&TNerveSmallEnemyDie::theNerve());
			spine->pushAfterCurrent(&TNerveSmallEnemyDie::theNerve());
			self->genRandomItem();
			return true;
		}
	}

	return false;
}
