#include <Enemy/NameKuri.hpp>
#include <Enemy/Walker.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/Spider.hpp>
#include <Enemy/Conductor.hpp>
#include <Player/MarioAccess.hpp>
#include <MoveBG/MapObjManager.hpp>
#include <MoveBG/ItemManager.hpp>
#include <Map/MapData.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MarioUtil/ScreenUtil.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <Strategic/SharedParts.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/ObjModel.hpp>
#include <System/Particles.hpp>
#include <System/EmitterViewObj.hpp>
#include <Player/WaterGun.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <JSystem/JMath.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DNode.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DJoint.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

f32 TNameKuriManager::mExplosionSpeed    = 1.2f;
int TNameKuriManager::mStopMinScaleFrame = 8;

static TNameKuri* gpCurNameKuri;

const char* namekuri2_bastable[] = {
	nullptr, nullptr, nullptr, "/scene/namekuri2/bas/name_jump_start.bas",
	nullptr, nullptr, nullptr, nullptr,
};

void TNameKuriLauncher::stateLaunch()
{
	if (mTicksSpentInCurState == 0) {
		TSpineEnemy* enemy = getProperEnemy("ナメクリマネージャー");
		if (enemy) {
			JGeometry::TVec3<f32> local_14;
			JGeometry::TVec3<f32> local_20;

			Mtx mtx;
			MsMtxSetRotRPH(mtx, mRotation.x, mRotation.y, mRotation.z);

			local_20.set(0.0f, 4.0f, 0.0f);
			local_14.set(0.0f, 0.0f, 0.0f);
			MTXMultVec(mtx, &local_20, &local_20);

			enemy->resetSRTV(mPosition, local_14, enemy->mScaling, local_20);
		}
	}

	if (getMActor()->curAnmEndsNext()) {
		resetLaunchTimer();
		changeState(STATE_NORMAL);
	}
}

TNameKuriSaveLoadParams::TNameKuriSaveLoadParams(const char* path)
    : TWalkerEnemyParams(path)
    , PARAM_INIT(mSLAliveTime, 2000)
    , PARAM_INIT(mSLLandHeight, 500.0f)
    , PARAM_INIT(mSLJumpAttackGravity, 0.1f)
    , PARAM_INIT(mSLJumpAttackSp, 20.0f)
    , PARAM_INIT(mSLJumpAttackTurnSp, 2.0f)
    , PARAM_INIT(mSLJumpPrepareFrame, 100)
    , PARAM_INIT(mSLJumpMaxFrame, 30.0f)
    , PARAM_INIT(mSLJumpMaxAngle, 30.0f)
    , PARAM_INIT(mSLJumpMaxScale, 0.2f)
    , PARAM_INIT(mSLColorChangeRate, 25)
    , PARAM_INIT(mSLJumpAttackRadius, 400.0f)
    , PARAM_INIT(mSLJumpAttackAngle, 180.0f)
{
	TParams::load(mPrmPath);
}

TNameKuriManager::TNameKuriManager(const char* name)
    : TSmallEnemyManager(name)
    , unk60(0)
{
	mDeadWaitTime = 0;
	gpCurNameKuri = nullptr;
}

void TNameKuriManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TNameKuriSaveLoadParams("/enemy/namekuri.prm");
	TSmallEnemyManager::load(stream);
}

void TNameKuriManager::loadAfter()
{
	TSmallEnemyManager::loadAfter();
	TMapObjBaseManager::newAndRegisterObj("bottle_short");
}

static const GXColorS10 nameKuriTevColorData[7] = {
	{ 0x64, 0x0, 0xA, 0xA9 },  { 0x0, 0x0, 0x64, 0xA9 },
	{ 0x5D, 0x54, 0x0, 0xA9 }, { 0x0, 0x4C, 0x10, 0xA9 },
	{ 0x63, 0x4, 0x60, 0xA9 }, { 0x0, 0x44, 0x75, 0xA9 },
	{ 0x64, 0x28, 0x0, 0xA9 },
};

void TNameKuriManager::initSetEnemies()
{
	void* brainBmd           = JKRGetResource("/scene/namekuri2/brain.bmd");
	SDLModelData* brainModel = new SDLModelData(J3DModelLoaderDataBase::load(
	    brainBmd, J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
	                  | (1 << J3DMLF_TevStageNumShift)));

	if (TSpineEnemy* first = getObj(0)) {
		s32 idx
		    = first->getModel()->getModelData()->getMaterialName()->getIndex(
		        "_mat_body");

		const ResTIMG* pollutionMark = (const ResTIMG*)JKRGetResource(
		    "/scene/map/pollution/H_ma_rak.bti");

		int colorIdx = 0;
		for (int i = 0; i < getObjNum(); ++i) {
			TNameKuri* nameKuri = (TNameKuri*)getObj(i);

			nameKuri->unk1C4 = nameKuriTevColorData[colorIdx];

			SMS_InitPacket_TwoTevColor(getObj(i)->getMActor()->getModel(), idx,
			                           GX_TEVREG0, &nameKuri->unk1C4,
			                           GX_TEVREG1, &nameKuri->unk1BC);

			nameKuri->unk1CC = new TSharedParts(nameKuri, 2, brainModel, 3);

			nameKuri->unk1CC->getConnectedMtx();
			if (pollutionMark)
				SMS_ChangeTextureAll(
				    nameKuri->unk1CC->getMActor()->getModel()->getModelData(),
				    "K_name_dummy", *pollutionMark);

			++colorIdx;
			if (colorIdx >= 7)
				colorIdx = 0;
		}
	}
}

TSmallEnemy* TNameKuriManager::createEnemyInstance() { return new TNameKuri; }

void TNameKuriManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "name.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialTexGenFull
		      | J3DMLF_MaterialUseIndirect | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

void TNameKuriManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TEnemyManager::perform(cue, graphics);
}

TNameIndParCallback::TNameIndParCallback(TNameKuri* owner)
    : mOwner(owner)
{
}

void TNameIndParCallback::execute(JPABaseEmitter* emitter,
                                  JPABaseParticle* param_2)
{
	if (!(mOwner->mLiveFlag & LIVE_FLAG_CLIPPED_OUT)) {
		MtxPtr jointMtx = mOwner->getMActor()->getModel()->getAnmMtx(4);
		MtxPtr rootMtx  = mOwner->getMActor()->getModel()->getAnmMtx(0);

		f32 jumpAngle = mOwner->unk1AC;
		TRotation3f rotation;
		MsMtxSetRotX(rotation, jumpAngle);

		MTXConcat(jointMtx, rotation, jointMtx);

		JGeometry::TVec3<f32> axis[3];
		JGeometry::TVec3<f32> scale;

		// The joint's X, Y and Z axes map to the emitter's Y, Z and X.
		axis[0].x = jointMtx[0][0];
		axis[0].y = jointMtx[1][0];
		axis[0].z = jointMtx[2][0];
		scale.y   = axis[0].length();
		axis[1].x = jointMtx[0][1];
		axis[1].y = jointMtx[1][1];
		axis[1].z = jointMtx[2][1];
		scale.z   = axis[1].length();
		axis[2].x = jointMtx[0][2];
		axis[2].y = jointMtx[1][2];
		axis[2].z = jointMtx[2][2];
		scale.x   = axis[2].length();

		emitter->setGlobalRTMatrix(rootMtx);

		if (mOwner->unk1A8) {
			emitter->setGlobalScale(mOwner->getScaling());
		} else {
			if (mOwner->isAttackJump())
				emitter->setGlobalScale(scale * 0.5f);
			else
				emitter->setGlobalScale(scale);
		}
	}
}

void TNameIndParCallback::draw(JPABaseEmitter*, JPABaseParticle*) { }

BOOL NameKuriAttackCallback(J3DNode* param_1, int param_2)
{
	if (param_2 == 0) {
		if (gpCurNameKuri == nullptr || !gpCurNameKuri->isAttackJump())
			return true;

		MtxPtr mA = gpCurNameKuri->getMActor()->getModel()->getAnmMtx(
		    ((J3DJoint*)param_1)->getJntNo());

		f32 jumpAngle = gpCurNameKuri->unk1AC;
		TRotation3f rotation;
		MsMtxSetRotX(rotation, jumpAngle);

		MTXConcat(mA, rotation, mA);
		MTXConcat(J3DSys::mCurrentMtx, rotation, J3DSys::mCurrentMtx);
	}

	return true;
}

BOOL NameKuriScaleCallback(J3DNode* param_1, int param_2)
{
	if (param_2 == 0) {
		if (gpCurNameKuri == nullptr || !gpCurNameKuri->isHitWaterJump())
			return true;

		u16 jntNo = ((J3DJoint*)param_1)->getJntNo();
		MtxPtr mA = gpCurNameKuri->getMActor()->getModel()->getAnmMtx(jntNo);

		TPosition3f scale;
		scale.setTrans(0.0f, 0.0f, 0.0f);
		scale.setScale(0.4f, 4.0f, 0.4f);

		MTXConcat(mA, scale, mA);
		MTXConcat(J3DSys::mCurrentMtx, scale, J3DSys::mCurrentMtx);
	}

	return true;
}

TNameKuri::TNameKuri(const char* name)
    : TWalkerEnemy(name)
    , unk194(0)
    , unk198(0)
    , unk19C(this)
    , unk1A4(0)
    , unk1CC(nullptr)
{
}

void TNameKuri::init(TLiveManager* manager)
{
	JKRHeap::getCurrentHeap()->getTotalFreeSize();

	TWalkerEnemy::init(manager);
	onHitFilter(HIT_CATEGORY_MAP_OBJECT);
	mActorType = ACTOR_TYPE_NAME_KURI;
	unk150     = 0x3A;
	getWalker()->setMode(1);
	mSurfaceAlignmentMode = SURFACE_ALIGNMENT_GROUND_AND_WALL;
	unk1A4                = (TNameKuriSaveLoadParams*)getSaveParam();

	if (mInstanceIndex == 0) {
		for (u8 i = 0;
		     i < getMActor()->getModel()->getModelData()->getJointNum(); ++i) {
			;
		}
	}

	getMActor()->setJointCallback(1, &NameKuriAttackCallback);
	getMActor()->setJointCallback(1, &NameKuriScaleCallback);
	getMActor()->resetDL();
	getMActor()->setLightType(LIGHT_TYPE_INDIRECT);

	TScreenTexture* tex = static_cast<TScreenTexture*>(
	    JDrama::TNameRefGen::search("スクリーンテクスチャ"));
	const ResTIMG* img      = tex->getTexture()->getTexInfo();
	J3DModelData* modelData = getMActor()->getModel()->getModelData();
	SMS_ChangeTextureAll(modelData, "H_ma_rak_dummy", *img);

	unk1BC.b = 0;
	unk1BC.g = 0;
	unk1BC.r = 0;
	unk1BC.a = 168;

	if (getTracer()->getGraph() == nullptr
	    || getTracer()->getGraph()->isDummy()) {
		getTracer()->setGraph(gpConductor->getGraphByName("main"));
	}
}

void TNameKuri::calcRootMatrix()
{
	gpCurNameKuri = this;

	if (isEaten())
		return;

	getModel()->setBaseScale(mScaling);

	MtxPtr anmMtx = getModel()->getBaseTRMtx();

	unk1A8 = false;

	if (getWalker()->getSpider()->getWallAttachRate() > 0.0f
	    && unk138 != nullptr) {
		unk1A8 = true;
		JGeometry::TVec3<f32> local_30(0.0f, 1.0f, 0.0f);

		JGeometry::TVec3<f32> normal = unk138->getNormal();

		JGeometry::TVec3<f32> local_a0;
		local_a0.cross2(normal, local_30);
		MsVECNormalize(&local_a0, &local_a0);

		local_30.cross2(local_a0, normal);
		MsVECNormalize(&local_30, &local_30);

		anmMtx[0][0] = local_a0.x;
		anmMtx[1][0] = local_a0.y;
		anmMtx[2][0] = local_a0.z;

		anmMtx[0][1] = normal.x;
		anmMtx[1][1] = normal.y;
		anmMtx[2][1] = normal.z;

		anmMtx[0][2] = local_30.x;
		anmMtx[1][2] = local_30.y;
		anmMtx[2][2] = local_30.z;

		anmMtx[0][3] = 0;
		anmMtx[1][3] = 0;
		anmMtx[2][3] = 0;

		f32 angle
		    = (1.0f - getWalker()->getSpider()->getWallAttachRate()) * 90.0f;

		Mtx local_7c;
		MsMtxSetRotX(local_7c, angle);

		MTXConcat(anmMtx, local_7c, anmMtx);
	} else {
		JGeometry::TVec3<f32> local_88(MsSin(mRotation.y), 0.0f,
		                               MsCos(mRotation.y));

		JGeometry::TVec3<f32> normal = mGroundPlane->getNormal();

		JGeometry::TVec3<f32> local_a0;
		local_a0.cross2(normal, local_88);
		MsVECNormalize(&local_a0, &local_a0);

		local_88.cross2(local_a0, normal);
		MsVECNormalize(&local_88, &local_88);

		anmMtx[0][0] = local_a0.x;
		anmMtx[1][0] = local_a0.y;
		anmMtx[2][0] = local_a0.z;

		anmMtx[0][1] = normal.x;
		anmMtx[1][1] = normal.y;
		anmMtx[2][1] = normal.z;

		anmMtx[0][2] = local_88.x;
		anmMtx[1][2] = local_88.y;
		anmMtx[2][2] = local_88.z;
	}

	anmMtx[0][3] = mPosition.x;
	anmMtx[1][3] = mPosition.y;
	anmMtx[2][3] = mPosition.z;
}

void TNameKuri::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TWalkerEnemy::perform(cue, graphics);
	unk1CC->perform(cue, graphics);
	if (cue & CUE_CALC_ANIM) {
		Mtx44 afStack_50;
		SMS_GetLightPerspectiveForEffectMtx(afStack_50);

		// TODO: need one more inline here somewhere?
		mMActor->getModel()
		    ->getModelData()
		    ->getMaterialNodePointer(0)
		    ->getTexGenBlock()
		    ->getTexMtx(2)
		    ->setEffectMtx(afStack_50);
	}
}

void TNameKuri::moveObject()
{
	TWalkerEnemy::moveObject();

	if (getVelocity().y < 0.0f
	    && (mSpine->getCurrentNerve() == &TNerveWalkerGraphWander::theNerve()
	        || mSpine->getCurrentNerve() == &TNerveWalkerEscape::theNerve())
	    && mPosition.y - mGroundHeight > unk1A4->mSLLandHeight.get()) {
		mSpine->pushNerve(&TNerveNameKuriLand::theNerve());
	}

	if (!isAirborne() && isBckAnm(7))
		SMSGetMSound()->startSoundActor(MSD_SE_EN_NAMEKURI_WALK, &mPosition, 0,
		                                nullptr, 0, 4);

	if (!checkLiveFlag(LIVE_FLAG_HIDDEN)) {
		++unk194;
		int aliveTime = unk1A4->mSLAliveTime.get();
		if (unk194 + 100 > aliveTime && mScaling.x < mBodyScale * 2.0f) {
			mScaling.x = mScaling.y = mScaling.z *= 1.01f;
		}

		if (unk194 > aliveTime)
			kill();
	}
}

void TNameKuri::setBehavior() { }

void TNameKuri::behaveToWater(THitActor* param_1)
{
	if (mSpine->getCurrentNerve() != &TNerveSmallEnemyHitWaterJump::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveSmallEnemyDie::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveNameKuriExplosion::theNerve()) {

		mSpine->pushNerve(&TNerveSmallEnemyDie::theNerve());

		if (!isAirborne())
			onLiveFlag(LIVE_FLAG_MELT_ON_DEATH);

		onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
	}
}

f32 TNameKuri::getGravityY() const
{
	if (checkLiveFlag(LIVE_FLAG_MELT_ON_DEATH))
		return 0.01f;

	if (mSpine->getCurrentNerve() == &TNerveNameKuriJumpAttack::theNerve())
		return unk1A4->mSLJumpAttackGravity.get();
	else
		return mGravity;
}

void TNameKuri::setBckAnm(int param_1) { TWalkerEnemy::setBckAnm(param_1); }

void TNameKuri::setGenerateAnm()
{
	setBckAnm(5);
	setVelocity(JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f));
}

void TNameKuri::setWalkAnm() { setBckAnm(7); }

void TNameKuri::setDeadAnm()
{
	setBckAnm(0);

	SMSGetMSound()->startSoundActor(MSD_SE_EN_NAMEKURI_DOWN, &mPosition, 0,
	                                nullptr, 0, 4);

	MtxPtr mtx = getMActor()->getModel()->getAnmMtx(2);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	        PARTICLE_MS_DEADNAMEKLI_O, mtx, 0, nullptr)) {

		emitter->setGlobalScale(mScaling);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	        PARTICLE_MS_DEADNAMEKLI_N, mtx, 0, nullptr)) {

		emitter->setGlobalScale(mScaling);
	}

	setVelocity(JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f));
	onLiveFlag(LIVE_FLAG_NO_BIND);
}

void TNameKuri::setAfterDeadEffect()
{
	if (unk198) {
		if (SMS_GetMarioWaterGun()->getCurrentWater() * 2
		    < SMS_GetMarioWaterGun()->getMaxWater())
			gpItemManager->makeObjAppear(mPosition.x, mPosition.y, mPosition.z,
			                             ACTOR_TYPE_BOTTLE_SHORT, true);
	}
}

void TNameKuri::setWaitAnm() { setBckAnm(6); }

void TNameKuri::setMeltAnm()
{
	setBckAnm(1);

	MtxPtr mtx = getMActor()->getModel()->getAnmMtx(2);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	        PARTICLE_MS_DEADNAMEKLI_O, mtx, 0, nullptr)) {

		emitter->setGlobalScale(mScaling);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	        PARTICLE_MS_DEADNAMEKLI_N, mtx, 0, nullptr)) {

		emitter->setGlobalScale(mScaling);
	}

	setVelocity(JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f));
	onLiveFlag(LIVE_FLAG_NO_BIND);

	SMSGetMSound()->startSoundActor(MSD_SE_EN_NAMEKURI_DOWN_WT, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TNameKuri::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActor("name.bmd", 0);
}

void TNameKuri::reset()
{
	gpCurNameKuri = this;
	TWalkerEnemy::reset();
	unk1B0 = 1.0f;
	unk1B4 = TMsRange<f32>(0.0f, 360.0f).rand();
	unk194 = 0;
	unk198 = 0;
	setVelocity(JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f));
	mScaling.set(mBodyScale, mBodyScale, mBodyScale);

	unk1BC.a = 0;
	unk1BC.b = 0;
	unk1BC.g = 0;
	unk1BC.r = 0;

	unk1C4 = nameKuriTevColorData[((TNameKuriManager*)mManager)
	                                  ->getNextColorIdx()];

	offLiveFlag(LIVE_FLAG_NO_BIND);
}

void TNameKuri::attackToMario()
{
	SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
	if (mSpine->getCurrentNerve() == &TNerveNameKuriJumpAttack::theNerve()) {
		setVelocity(JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f));
		onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
		kill();
	}
}

void TNameKuri::behaveToFindMario()
{
	mSpine->pushAfterCurrent(&TNerveWalkerGraphWander::theNerve());
	mSpine->pushAfterCurrent(&TNerveNKFollowMario::theNerve());
}

void TNameKuri::endHitWaterJump()
{
	mScaling.set(mBodyScale, mBodyScale, mBodyScale);
}

bool TNameKuri::isAttackJump() const
{
	if (mSpine->getCurrentNerve() == &TNerveNameKuriJumpAttack::theNerve()
	    && mPosition.y > mGroundHeight + 5.0f && !unk1A8)
		return true;
	else
		return false;
}

bool TNameKuri::isHitWaterJump() const
{
	if (mSpine->getCurrentNerve() == &TNerveSmallEnemyHitWaterJump::theNerve())
		return true;
	else
		return false;
}

BOOL TNameKuri::canJumpAttack() const
{
	TNameKuriSaveLoadParams* params
	    = ((TNameKuriSaveLoadParams*)getSaveParam());
	f32 jumpAttackRadius = params->mSLJumpAttackRadius.get();
	f32 jumpAttackAngle  = params->mSLJumpAttackAngle.get();
	return isInSight(SMS_GetMarioPos(), jumpAttackRadius, jumpAttackAngle,
	                 0.0f);
}

bool TNameKuri::isHitValid(u32 param_1)
{
	unk198 = 1;
	if (param_1 == HIT_MESSAGE_SPRAYED_BY_WATER)
		unk198 = 0;

	if (checkLiveFlag(2))
		return false;
	else
		return true;
}

bool TNameKuri::isCollidMove(THitActor* param_1)
{
	if (param_1->getHitCategory() == HIT_CATEGORY_MAP_OBJECT) {
		if (mSpine->getCurrentNerve() == &TNerveNameKuriJumpAttack::theNerve())
			kill();
		return true;
	}

	if (!((TLiveActor*)param_1)->isAirborne() && !isAirborne())
		return true;

	return false;
}

const char** TNameKuri::getBasNameTable() const { return namekuri2_bastable; }

void TDiffusionNameKuriManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TNameKuriSaveLoadParams("/enemy/diffusionnamekuri.prm");
	TSmallEnemyManager::load(stream);
}

TSmallEnemy* TDiffusionNameKuriManager::createEnemyInstance()
{
	return new TDiffusionNameKuri;
}

DEFINE_NERVE(TNerveNameKuriLand, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();

	if (self->isBckAnm(4)) {
		if (self->checkCurAnmEnd(ANM_TYPE_BCK))
			return true;
	} else if (!self->isAirborne()) {
		self->setBckAnm(4);
	}

	return false;
}

DEFINE_NERVE(TNerveNameKuriJumpAttack, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();

	if (spine->getTime() <= 1) {
		self->setGoal(SMS_GetMarioHitActor());

		self->unk1B0 = self->mScaling.y;
		self->unk1AC = 0.0f;
		self->unk1B8 = 0.0f;
	} else {
		const TNameKuriSaveLoadParams* params = self->getSaveParams();
		if (self->isBckAnm(6)) {
			if (spine->getTime() > 0) {
				self->setBckAnm(3);
			} else {
				f32 marchSpeed       = 0.0f;
				f32 jumpAttackTurnSp = params->mSLJumpAttackTurnSp.get();
				self->walkToCurPathNode(marchSpeed, jumpAttackTurnSp, 0.0f);
			}
		} else if (self->isBckAnm(3)) {
			if (self->getMActor()
			        ->getFrameCtrl(ANM_TYPE_BCK)
			        ->checkPass(62.0f)) {
				JGeometry::TVec3<f32> local_44 = SMS_GetMarioPos();
				f32 jumpAttackSp = self->getSaveParams()->mSLJumpAttackSp.get();
				JGeometry::TVec3<f32> local_6c = self->calcVelocityToJumpToY(
				    local_44, jumpAttackSp, self->getGravityY());
				self->mPosition.y += 2.0f;
				self->setVelocity(local_6c);
				self->onLiveFlag(LIVE_FLAG_AIRBORNE);
				self->unk1AC = 0.0f;
				self->unk1B8 = 0.0f;

				self->setGoal(SMS_GetMarioPos());
			}

			self->walkToCurPathNode(0.0f, 6.0f, 0.0f);
			int colorChangeRate
			    = self->getSaveParams()->mSLColorChangeRate.get();
			if (self->getCurAnmFrameNo(ANM_TYPE_BCK) > 62.0f) {
				self->unk1B8 += 1.0f;
				s16 sVar5
				    = MsClamp<s16>(self->unk1BC.r - colorChangeRate, 0, 255);
				self->unk1BC.r = self->unk1BC.g = self->unk1BC.b = sVar5;
			} else {
				self->unk1BC.r = self->unk1BC.g = self->unk1BC.b
				    = abs(MsSin(colorChangeRate * spine->getTime())) * 255.0f;
			}

			if (self->isAirborne())
				self->mScaling.x = self->unk1B0;

			if (!self->isAirborne() && self->checkCurAnmEnd(ANM_TYPE_BCK))
				self->setBckAnm(2);
		} else if (self->isBckAnm(2)) {
			if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
				self->switchNextGoalPathNode();
				self->onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
				spine->pushAfterCurrent(&TNerveSmallEnemyDie::theNerve());
				return true;
			}
			f32 jumpMaxAngle = self->getSaveParams()->mSLJumpMaxAngle.get();
			self->unk1AC = MsClamp(self->unk1AC * 0.9f, -jumpMaxAngle, 0.0f);
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNameKuriJumpAttackPrepare, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();
	if (spine->getTime() == 1) {
		self->setGoal(SMS_GetMarioHitActor());
		self->setBckAnm(6);
	} else if (self->isBckAnm(6)) {
		if (self->isInSight(SMS_GetMarioPos(), 100000.0f, 30.0f, 0.0f)
		    && !self->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
			if (!self->isAirborne() && !self->unk1A8) {
				spine->pushAfterCurrent(&TNerveNameKuriJumpAttack::theNerve());
				return true;
			}
		} else {
			self->walkToCurPathNode(
			    0.0f, self->getSaveParams()->mSLJumpAttackTurnSp.get(), 0.0f);
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNameKuriExplosion, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();
	if (spine->getTime() < TNameKuriManager::mStopMinScaleFrame) {
		self->mScaling.x = self->mScaling.y = self->mScaling.z
		    = self->mBodyScale * 0.5f;
	} else {
		if (self->mScaling.x < self->mBodyScale * 2.0f)
			self->mScaling.x = self->mScaling.y = self->mScaling.z
			    = self->mScaling.z * TNameKuriManager::mExplosionSpeed;
		else
			return true;
	}

	return false;
}

DEFINE_NERVE(TNerveNameKuriDiffuse, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();
	if (!self->isAirborne())
		return true;

	return false;
}

DEFINE_NERVE(TNerveNameKuriDrawPollute, TLiveActor) { return true; }

DEFINE_NERVE(TNerveNKFollowMario, TLiveActor)
{
	TNameKuri* self = (TNameKuri*)spine->getBody();

	if (spine->getTime() == 0)
		self->setGoal(SMS_GetMarioHitActor());

	self->walkToCurPathNode(self->getMarchSpeed(), 3.0f, 0.0f);

	if (self->canJumpAttack()) {
		spine->pushAfterCurrent(&TNerveNameKuriJumpAttackPrepare::theNerve());
		return true;
	}

	return false;
}
