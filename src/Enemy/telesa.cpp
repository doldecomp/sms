#include <Enemy/Telesa.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DCluster.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JMath.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/Particles.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/SharedParts.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <MarioUtil/ScreenUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <MoveBG/MapObjManager.hpp>
#include <MoveBG/MapObjBlock.hpp>
#include <MoveBG/ItemManager.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/Conductor.hpp>
#include <Camera/CubeManagerBase.hpp>
#include <Player/MarioAccess.hpp>
#include <Map/MapData.hpp>
#include <Map/Map.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

static const char* telesa_bastable[] = {
	nullptr,
	"/scene/telesa/bas/telesa_clush.bas",
	"/scene/telesa/bas/telesa_down.bas",
	nullptr,
	nullptr,
	nullptr,
	"/scene/telesa/bas/telesa_wait.bas",
};

static const GXColorS10 cTelesaColor[2] = {
	{ 350, 350, 350, 255 }, // white and boring
	{ 600, 270, 220, 255 }, // pink and cute
};

static const GXColor cTelesaColorStart = { 0, 0, 0, 0 };
static const GXColor cTelesaColorEnd   = { 255, 255, 255, 255 };

TTelesaSaveLoadParams::TTelesaSaveLoadParams(const char* path)
    : TWalkerEnemyParams(path)
    , PARAM_INIT(mSLFadeInTime, 60)
    , PARAM_INIT(mSLAppearTime, 60)
    , PARAM_INIT(mSLFadeOutTime, 60)
    , PARAM_INIT(mSLFlyHeightMax, 200.0f)
    , PARAM_INIT(mSLFlyHeightMin, 100.0f)
    , PARAM_INIT(mSLFlyAmplitudeMax, 100.0f)
    , PARAM_INIT(mSLFlyAmplitudeMin, 100.0f)
    , PARAM_INIT(mSLFlyFrequencyMax, 200.0f)
    , PARAM_INIT(mSLFlyFrequencyMin, 100.0f)
    , PARAM_INIT(mSLTelesaGravityY, 0.1f)
    , PARAM_INIT(mSLGenAttackerTime, 500)
    , PARAM_INIT(mSLTelesaAttackGravityY, 0.01f)
    , PARAM_INIT(mSLTelesaPowerByWater, 40.0f)
    , PARAM_INIT(mSLLoopAppearTime, 100)
    , PARAM_INIT(mSLLoopHideTime, 100)
    , unk458(0.0f, 1.0f)
    , unk460(0.0f, 1.0f)
    , unk468(0.0f, 1.0f)
{
	TParams::load(mPrmPath);
	unk458.mMin = mSLFlyHeightMin.get();
	unk458.mMax = mSLFlyHeightMax.get();
	unk460.mMin = mSLFlyAmplitudeMin.get();
	unk460.mMax = mSLFlyAmplitudeMax.get();
	unk468.mMin = mSLFlyFrequencyMin.get();
	unk468.mMax = mSLFlyFrequencyMax.get();
}

TTelesaManager::TTelesaManager(const char* name)
    : TSmallEnemyManager(name)
    , unk60(0)
    , unk61(0)
    , mModokiTelesaModel(nullptr)
{
}

void TTelesaManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TTelesaSaveLoadParams("/enemy/telesa.prm");

	void* data         = JKRGetResource("/scene/telesa/modoki.bmd");
	mModokiTelesaModel = new SDLModelData(J3DModelLoaderDataBase::load(
	    data, J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
	              | (2 << J3DMLF_TevStageNumShift)));

	TSmallEnemyManager::load(stream);
}

TSmallEnemy* TTelesaManager::createEnemyInstance() { return new TTelesa; }

void TTelesaManager::createEnemies(int param_1)
{
	TEnemyManager::createEnemies(param_1);
	int bodyMatIdx = getObj(0)
	                     ->getMActor()
	                     ->getModel()
	                     ->getModelData()
	                     ->getMaterialName()
	                     ->getIndex("_mat_body");

	for (int i = 0; i < mObjNum; ++i) {
		TTelesa* telesa          = (TTelesa*)getObj(i);
		telesa->mTelesaFadeColor = cTelesaColorStart;
		for (u16 i = 0; i < 4; ++i) {
			if (i != bodyMatIdx)
				SMS_InitPacket_OneTevKColor(telesa->getMActor()->getModel(), i,
				                            GX_KCOLOR0,
				                            &telesa->mTelesaFadeColor);
			else
				SMS_InitPacket_OneTevColorAndOneTevKColor(
				    telesa->getMActor()->getModel(), i, GX_TEVREG0,
				    &telesa->mTelesaBaseColor, &telesa->mTelesaFadeColor);
		}
	}
}

void TTelesaManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "telesa.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialTexGenFull
		      | J3DMLF_MaterialUseIndirect | J3DMLF_UseUniqueMaterials
		      | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

void TTelesaManager::telesaForceKill()
{
	bool anyKilled = false;
	for (int i = 0; i < mObjNum; ++i) {
		TSpineEnemy* telesa = getObj(i);
		if (!telesa->checkLiveFlag(LIVE_FLAG_DEAD)) {
			telesa->kill();
			anyKilled = true;
		}
	}
	if (anyKilled) {
		SMSGetMSound()->startSoundActor(MSD_SE_EN_TELESA_DISAPPEAR,
		                                &getObj(0)->getPosition(), 0, nullptr,
		                                0, 4);
	}
}

void TTelesaManager::generatePetBottle(TTelesa* telesa)
{
	unk61 += 1;

	if (unk61 >= 5) {
		unk61 = 0;
		gpItemManager->makeObjAppear(
		    telesa->mPosition.x, telesa->mPosition.y + 20.0f,
		    telesa->mPosition.z, ACTOR_TYPE_BOTTLE_LARGE, true);
	}
}

void TTelesaManager::setFlagOutOfCube()
{
	for (int i = 0; i < getObjNum(); ++i) {
		TTelesa* telesa = (TTelesa*)unk18[i];

		if (telesa->checkUnk150(0x40))
			continue;

		JGeometry::TVec3<f32> pos = telesa->getPosition();
		pos.y += 75.0f;
		if (gpCubeArea->isInAreaCube(pos))
			telesa->offLiveFlag(LIVE_FLAG_OUT_OF_AREA);
		else
			telesa->onLiveFlag(LIVE_FLAG_OUT_OF_AREA);
	}
}

f32 TTelesa::mFlyAngMax = 35.0f;

TTelesa::TTelesa(const char* name)
    : TWalkerEnemy(name)
    , mCurrentFlyHeight(0.0f)
    , mTargetFlyHeight(0.0f)
    , mFlyBobOffsetY(50.0f)
    , mFlyBobAmplitude(50.0f)
    , mFlyBobPhase(0.0f)
    , mFlyBobFrequency(0.0f)
    , mDampenedGroundHeight(0.0f)
    , mGroundHeightDampeningSpeed(0.0f)
    , unk1B8(0)
    , mTelesaType(TELESA_TYPE_NORMAL)
    , mFadeLoopTimer(0)
    , mImitatedBmd(nullptr)
    , unk1C8(0)
    , mFadeTimer(0)
    , mFadeState(FADE_STATE_INVISIBLE)
{
	setTypeNormal();
}

void TTelesa::load(JSUMemoryInputStream& stream)
{
	TSmallEnemy::load(stream);
	reset();
	mDampenedGroundHeight = getPosition().y;
	setTypeNormal();
}

void TTelesa::init(TLiveManager* manager)
{
	TWalkerEnemy::init(manager);
	mActorType = ACTOR_TYPE_TELESA;
	unk150     = 18;
	offHitFilter(HIT_CATEGORY_ENEMY);
	onHitFilter(HIT_CATEGORY_BOSS);
	unk194 = (TTelesaSaveLoadParams*)getSaveParam();
	getSpine()->initWith(&TNerveWalkerGraphWander::theNerve());
	onLiveFlag(LIVE_FLAG_NO_SHADOW);

	setFlyParam(1.0f);

	TScreenTexture* tex = static_cast<TScreenTexture*>(
	    JDrama::TNameRefGen::search("スクリーンテクスチャ"));
	const ResTIMG* img    = tex->getTexture()->getTexInfo();
	J3DSkinDeform* deform = new J3DSkinDeform;
	getMActor()->getModel()->setSkinDeform(deform,
	                                       J3D_DEFORM_ATTACH_FLAG_UNK_1);
	getMActor()->resetDL();
	SMS_ChangeTextureAll(getMActor()->getModel()->getModelData(),
	                     "H_ma_rak_dummy", *img);
	getMActor()->setLightType(LIGHT_TYPE_INDIRECT);
	if (mInstanceIndex == 0) {
		for (u8 i = 0; i < getModel()->getModelData()->getJointNum(); ++i)
			;
	}

	unk188 = 0.0f;
}

void TTelesa::setMActorAndKeeper()
{
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActor("telesa.bmd", 3);
}

void TTelesa::reset()
{
	TWalkerEnemy::reset();

	onLiveFlag(LIVE_FLAG_NO_SHADOW);
	onLiveFlag(LIVE_FLAG_HIDDEN);

	setFlyParam(1.0f);

	unk1B8      = 0;
	mHeadHeight = 100.0f;
	offHitFilter(HIT_CATEGORY_ENEMY | HIT_CATEGORY_BOSS);
	if (checkUnk150(0x1))
		mSpine->initWith(&TNerveTelesaAttackMario::theNerve());
	else
		mSpine->initWith(&TNerveWalkerGraphWander::theNerve());

	if (mImitatedBmd)
		mSpine->initWith(&TNerveTelesaImitate::theNerve());

	mTelesaBaseColor = cTelesaColor[0];
}

void TTelesa::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TSmallEnemy::perform(cue, graphics);
	if (!checkLiveFlag(LIVE_FLAG_OUT_OF_AREA | LIVE_FLAG_DEAD)) {
		if (mImitatedBmd) {
			if (cue & CUE_CALC_ANIM) {
				TPosition3f mtx;
				const TBGCheckData* groundPlane;
				f32 ground = gpMap->checkGround(mPosition.x, mPosition.y,
				                                mPosition.z, &groundPlane);
				MsMtxSetXYZRPH(mtx, mPosition.x, ground, mPosition.z,
				               mRotation.x, mRotation.y, mRotation.z);
				mImitatedBmd->getMActor()->getModel()->setBaseTRMtx(mtx);
				mImitatedBmd->getMActor()->getModel()->setBaseScale(
				    JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
			}

			if (cue & CUE_ENTRY)
				mImitatedBmd->getMActor()->setLightData(mGroundPlane,
				                                        mPosition);

			mImitatedBmd->getMActor()->perform(cue, graphics);
		}
	}
}

void TTelesa::drawObject(JDrama::TGraphics* param_1)
{
	if (mImitatedBmd == nullptr)
		TLiveActor::drawObject(param_1);
}

// TODO: wild guess
void TTelesa::setFlyParam(f32 param_1)
{
	mTargetFlyHeight = unk194->unk458.rand();
	mTargetFlyHeight *= param_1;
	mCurrentFlyHeight = 0.0f;

	mFlyBobAmplitude = unk194->unk460.rand();
	mFlyBobAmplitude *= param_1;
	mFlyBobPhase = 0.0f;

	mFlyBobFrequency = unk194->unk468.rand();
}

void TTelesa::setBehavior()
{
	if (mSpine->getCurrentNerve() != &TNerveWalkerGraphWander::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveSmallEnemyWait::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveTelesaAttackMario::theNerve())
		return;

	mFlyBobPhase += 1.0f;

	if (mFlyBobPhase > mFlyBobFrequency)
		mFlyBobPhase = 0.0f;

	f32 phase      = (mFlyBobPhase * 360.0f) / mFlyBobFrequency;
	mFlyBobOffsetY = mFlyBobAmplitude * MsSin(phase);
	f32 newRotX    = 10.0f - mFlyAngMax * MsCos(phase);
	if (abs(newRotX - mRotation.x) > 5.0f)
		mRotation.x == -newRotX; // HUH???
	else
		mRotation.x = newRotX;
}

void TTelesa::attackToMario()
{
	if (!checkLiveFlag(LIVE_FLAG_HIDDEN)) {
		f32 maxAttackY = mPosition.y + mAttackHeight - 50.0f;
		if (maxAttackY < SMS_GetMarioPos().y)
			return;
	}

	SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
	if (mIsAttacker) {
		if (mSpine->getCurrentNerve() != &TNerveWalkerPostAttack::theNerve())
			; // huh???
	}
}

void TTelesa::behaveToWater(THitActor* param_1)
{
	unk165 = 1;
	if (mSpine->getCurrentNerve() != &TNerveTelesaFreeze::theNerve()
	    && mSpine->getCurrentNerve() != &TNerveTelesaImitate::theNerve()) {
		f32 fVar2 = 2.0f;
		if (mIsAttacker)
			fVar2 = 30.0f;
		JGeometry::TVec3<f32> local_20(mPosition.x - SMS_GetMarioPos().x, fVar2,
		                               mPosition.z - SMS_GetMarioPos().z);
		mPosition.y += 2.0f;
		MsVECNormalize(&local_20, &local_20);
		f32 fVar1 = 5.0f;
		if (mIsAttacker) {
			fVar1 = unk194->mSLTelesaPowerByWater.get();
			mPosition.y += 30.0f;
		}
		local_20  = local_20 * fVar1;
		mVelocity = local_20;

		onLiveFlag(LIVE_FLAG_AIRBORNE);

		if (mFadeState != FADE_STATE_VISIBLE
		    && mFadeState != FADE_STATE_FADE_IN)
			mFadeState = FADE_STATE_FADE_IN;

		mSpine->pushNerve(&TNerveTelesaFreeze::theNerve());
		unk1C8 = 1;
		onHitFilter(HIT_CATEGORY_ENEMY);
	}
}

void TTelesa::walkBehavior(int param_1, f32 param_2)
{
	TWalkerEnemy::walkBehavior(param_1, param_2);
	if (mSpine->getCurrentNerve() != &TNerveTelesaDie::theNerve()
	    && mCurrentFlyHeight < mTargetFlyHeight)
		mCurrentFlyHeight += 1.0f;

	f32 fVar1 = mGroundHeight;
	if (mIsAttacker)
		fVar1 = 500.0f;

	if (mGroundHeightDampeningSpeed == 0.0f
	    && abs(mDampenedGroundHeight - fVar1) > 5.0f) {
		mGroundHeightDampeningSpeed = (mGroundHeight - fVar1) / 120.0f;
		if (mIsAttacker) {
			mGroundHeightDampeningSpeed
			    = MsClamp(mGroundHeightDampeningSpeed, -2.0f, 2.0f);
		} else {
			if (abs(mGroundHeightDampeningSpeed) > 10.0f)
				mGroundHeightDampeningSpeed = 0.0f;
		}
	}

	if (mGroundHeightDampeningSpeed > 0.0f) {
		mDampenedGroundHeight += mGroundHeightDampeningSpeed;
		if (mDampenedGroundHeight > fVar1)
			mGroundHeightDampeningSpeed = 0.0f;
	}

	if (mGroundHeightDampeningSpeed < 0.0f) {
		mDampenedGroundHeight += mGroundHeightDampeningSpeed;
		if (mDampenedGroundHeight < fVar1) {
			mGroundHeightDampeningSpeed = 0.0f;
			mDampenedGroundHeight       = fVar1 + 1.0f;
		}
	}

	mPosition.y = mDampenedGroundHeight + mCurrentFlyHeight + mFlyBobOffsetY;
}

void TTelesa::calcRootMatrix()
{
	if (mSpine->getCurrentNerve() != &TNerveTelesaDie::theNerve()) {
		for (u16 i = 0;
		     i < getMActor()->getModel()->getModelData()->getMaterialNum();
		     ++i) {
			Mtx44 afStack_94;
			SMS_GetLightPerspectiveForEffectMtx(afStack_94);
			mMActor->getModel()
			    ->getModelData()
			    ->getMaterialNodePointer(i)
			    ->getTexGenBlock()
			    ->getTexMtx(2)
			    ->setEffectMtx(afStack_94);
		}

		if (JPABaseEmitter* emitter
		    = gpMarioParticleManager->emitAndBindToMtxPtr(
		        PARTICLE_MS_TLS_YODARE_L, getMActor()->getModel()->getAnmMtx(4),
		        1, this)) {
			emitter->setGlobalAlpha(mTelesaFadeColor.a);
		}

		if (JPABaseEmitter* emitter
		    = gpMarioParticleManager->emitAndBindToMtxPtr(
		        PARTICLE_MS_TLS_YODARE_S, getMActor()->getModel()->getAnmMtx(3),
		        1, this)) {
			emitter->setGlobalAlpha(mTelesaFadeColor.a);
		}
	}

	MsMtxSetXYZRPH(getModel()->getBaseTRMtx(), mPosition.x, mPosition.y,
	               mPosition.z, mRotation.x, mRotation.y, mRotation.z);
	getModel()->setBaseScale(mScaling);
}

void TTelesa::moveObject()
{
	TWalkerEnemy::moveObject();
	changeTevKColor();
}

void TTelesa::bind()
{
	if (checkLiveFlag(LIVE_FLAG_NO_BIND))
		return;

	JGeometry::TVec3<f32> nextPos = getPosition();
	nextPos.y -= mCurrentFlyHeight + mFlyBobOffsetY;
	nextPos += mPositionDelta;
	nextPos += mVelocity;

	mVelocity.y -= getGravityY();

	if (mVelocity.y < mVelocityMinY)
		mVelocity.y = mVelocityMinY;

	if (mGroundHeightDampeningSpeed == 0.0f
	    || mSpine->getCurrentNerve() == &TNerveTelesaDie::theNerve()) {
		mGroundHeight
		    = gpMap->checkGround(nextPos.x, nextPos.y + mHeadHeight + 200.0f,
		                         nextPos.z, &mGroundPlane);

		if (!mIsAttacker
		    && mSpine->getCurrentNerve() != &TNerveTelesaDie::theNerve()) {
			if (getGraph() && !getGraph()->isDummy()) {
				JGeometry::TVec3<f32> VStack_24;
				getGraph()
				    ->getGraphNode(getTracer()->getCurGraphIndex())
				    .getPoint(&VStack_24);
				mGroundHeight = VStack_24.y;
			}
		}

		mGroundHeight += 1.0f;
	}

	bool landed = nextPos.y <= getGroundHeight() + 0.05f;
	if (landed) {
		offLiveFlag(LIVE_FLAG_AIRBORNE);
		mVelocity.set(0.0f, 0.0f, 0.0f);
		if (mSpine->getCurrentNerve() == &TNerveTelesaDie::theNerve())
			nextPos.y = getGroundHeight();
	} else {
		onLiveFlag(LIVE_FLAG_AIRBORNE);
	}

	mPositionDelta = nextPos - mPosition;
	mPositionDelta.y += mCurrentFlyHeight + mFlyBobOffsetY;
}

BOOL TTelesa::isReachedToGoal() const
{
	JGeometry::TVec3<f32> local_c;
	getGoal().getPoint(&local_c);
	local_c -= mPosition;
	local_c.y = 0.0f;

	if (local_c.x == 0.0f && local_c.z == 0.0f)
		return true;

	if (MsVECMag2(&local_c) < 200.0f)
		return true;

	return false;
}

bool TTelesa::changeByJuice()
{
	if (checkUnk150(0x40)) {

		if (mJuiceBlock != nullptr)
			return true;

		mJuiceBlock = (TJuiceBlock*)gpMapObjManager->makeObjAppear(
		    mPosition.x, mPosition.y, mPosition.z, ACTOR_TYPE_TELESA_BLOCK,
		    true);
		if (mJuiceBlock == nullptr)
			return false;

		mJuiceBlock->mScaling.set(1.0f, 1.0f, 1.0f);
		mJuiceBlock->unk140.set(0.1f, 0.1f, 0.1f);
		mJuiceBlock->mRotation.y = mRotation.y;
		mJuiceBlock->offLiveFlag(LIVE_FLAG_HIDDEN);
		onHitFilter(HIT_FILTER_NO_COLLISION);
		onLiveFlag(LIVE_FLAG_HIDDEN);

		mSpine->pushNerve(&TNerveSmallEnemyChange::theNerve());
		mSpine->pushAfterCurrent(&TNerveTelesaFreeze::theNerve());

		SMSGetMSound()->startSoundActor(MSD_SE_EN_TELESA_FIX, &mPosition, 0,
		                                nullptr, 0, 4);

		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_AWAY_INTO_GRAF, &mPosition,
		                                0, nullptr, 0, 4);

		unk185 = 1;

		return true;
	}

	return false;
}

void TTelesa::scalingChangeActor()
{
	mJuiceBlock->unk140.x = mJuiceBlock->unk140.z = MsClamp(
	    mJuiceBlock->unk140.x + 0.02f, 0.0f, TSmallEnemyManager::mBlockXZScale);

	mJuiceBlock->unk140.y = MsClamp(mJuiceBlock->unk140.y + 0.01f, 0.0f,
	                                TSmallEnemyManager::mBlockYScale);
}

void TTelesa::changeOut()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	SMSGetMSound()->startSoundActor(MSD_SE_EN_TELSA_RECOVER, &mPosition, 0,
	                                nullptr, 0, 4);
	offLiveFlag(LIVE_FLAG_HIDDEN);
	mPosition = mJuiceBlock->mPosition;
	gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_TLS_CHANGE,
	                                            &mPosition, 0, nullptr);
	getMActor()->setFrameRate(SMSGetAnmFrameRate(), ANM_TYPE_BCK);
	mJuiceBlock->kill();
	mJuiceBlock = nullptr;
}

const char** TTelesa::getBasNameTable() const { return telesa_bastable; }

void TTelesa::setWalkAnm()
{
	offHitFilter(HIT_FILTER_NO_COLLISION);
	if (!isBckAnm(6)) {
		setBckAnm(6);
		mFlyBobPhase = 0.0f;
	}
}

void TTelesa::setWaitAnm() { setBckAnm(6); }

// TODO: wut?
#pragma dont_inline on
void TTelesa::reduceFlyForce()
{
	if (mCurrentFlyHeight > 0.0f)
		mCurrentFlyHeight -= 4.0f;
	else
		mCurrentFlyHeight = 0.0f;

	if (mFlyBobOffsetY > 0.0f) {
		mFlyBobOffsetY -= 4.0f;
		if (mFlyBobOffsetY < 0.0f)
			mFlyBobOffsetY = 0.0f;
	}

	if (mFlyBobOffsetY < 0.0f) {
		mFlyBobOffsetY += 4.0f;
		if (mFlyBobOffsetY > 0.0f)
			mFlyBobOffsetY = 0.0f;
	}

	mFlyBobPhase *= 0.9f;
	mRotation.x *= 0.9f;
}
#pragma dont_inline off

f32 TTelesa::getGravityY() const
{
	if (mIsAttacker)
		return unk194->mSLTelesaAttackGravityY.get();

	return unk194->mSLTelesaGravityY.get();
}

bool TTelesa::isFlying()
{
	if (mCurrentFlyHeight != 0.0f)
		return true;

	if (mFlyBobOffsetY != 0.0f)
		return true;

	if (isAirborne())
		return true;

	mDampenedGroundHeight = mPosition.y;
	return false;
}

// is this an actual predicate or some kind of a "trans Y with isReset flag
// accounted for"???
bool TTelesa::isResetTransY() { }

void TTelesa::forceKill()
{
	if (!mGroundPlane->isLegal() && !isAirborne()) {
		if (mSpine->getCurrentNerve() != &TNerveTelesaDie::theNerve())
			mSpine; // huh???
	}
}

void TTelesa::kill()
{
	if (!checkLiveFlag(LIVE_FLAG_DEAD)) {
		offLiveFlag(LIVE_FLAG_HIDDEN);
		if (mSpine->getCurrentNerve() != &TNerveTelesaDie::theNerve())
			mSpine->pushNerve(&TNerveTelesaDie::theNerve());
		onLiveFlag(LIVE_FLAG_UNK40);
	}
}

void TTelesa::initAttacker(THitActor* param_1)
{
	reset();
	unk1B8 = 1;
	offLiveFlag(LIVE_FLAG_HIDDEN);
	setTypeCanSee();
	mIsAttacker = true;
	mSpine->initWith(&TNerveTelesaAttackMario::theNerve());

	TLiveActor* spawner = (TLiveActor*)param_1;
	MtxPtr mtx          = spawner->getModel()->getAnmMtx(5);
	mPosition.set(mtx[0][3], mtx[1][3] - 150.0f, mtx[2][3]);
	mDampenedGroundHeight = mPosition.y;

	mVelocity.set(0.0f, 8.0f, 0.0f);

	mRotation   = param_1->mRotation;
	mRotation.x = 0.0f;

	setFlyParam(1.0f);
	unk1C8 = 0;
	offHitFilter(HIT_CATEGORY_ENEMY);
	unk150 &= ~0x40;
	onLiveFlag(LIVE_FLAG_HIDDEN);
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	mHeadHeight = 250.0f;

	SMSGetMSound()->startSoundActor(MSD_SE_EN_TELESA_APPEAR, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TTelesa::initItemAttacker(THitActor* param_1)
{
	reset();
	offLiveFlag(LIVE_FLAG_HIDDEN);
	unk1B8 = 1;
	setTypeNormal();
	mSpine->initWith(&TNerveTelesaAttackMario::theNerve());
	mDampenedGroundHeight = SMS_GetMarioGrLevel() - 50.0f;
	mRotation             = param_1->mRotation;

	setFlyParam(1.0f);
	unk150 &= ~0x40;
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	mHeadHeight = 250.0f;
	SMSGetMSound()->startSoundActor(MSD_SE_EN_TELESA_APPEAR, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TTelesa::setAttacker()
{
	reset();
	unk1B8 = 1;
	offLiveFlag(LIVE_FLAG_HIDDEN);
	mIsAttacker = true;
	setTypeCanSee();
	mSpine->initWith(&TNerveTelesaAttackMario::theNerve());
	setGoal(SMS_GetMarioPos());
	unk1C8 = 0;
	offHitFilter(HIT_CATEGORY_ENEMY);
	unk150 &= ~0x40;
	moveObject();
}

bool TTelesa::isCollidMove(THitActor* param_1)
{
	return param_1->mActorType == ACTOR_TYPE_EFFECT_OBJ ? false : true;
}

// TODO: this FEELS real but it's 4 bytes too big!!!
bool TTelesa::resetBaseGround()
{
	bool result = unk165;
	if (result)
		unk165 = false;

	return result;
}

void TTelesa::setAttackPoint()
{
	JGeometry::TVec3<f32> pos = mPosition;

	JGeometry::TVec3<f32> marioDelta;
	marioDelta.sub(SMS_GetMarioPos(), mPosition);

	TMsRange<f32> range(0.7f, 1.6f);
	f32 rate = range.rand();

	pos.x += marioDelta.x * rate;
	pos.z += marioDelta.z * rate;

	setGoal(pos);
}

void TTelesa::setFirstAttackPoint()
{
	TPosition3f SStack_78;

	if (mIsAttacker)
		mRotation.y = 180.0f - mInstanceIndex * 720.0f;

	JGeometry::TVec3<f32> pos = mPosition;

	// TODO: probably done via TRotation calls? Why is is all so inlined ;(
	s16 angle = DEG2SHORTANGLE(mRotation.y);
	pos.x += JMASSin(angle) * 1000.0f;
	pos.z += JMASCos(angle) * 1000.0f;

	setGoal(pos);
}

void TTelesa::setTypeNormal()
{
	mTelesaType = TELESA_TYPE_NORMAL;
	mFadeState  = FADE_STATE_INVISIBLE;
	offLiveFlag(LIVE_FLAG_HIDDEN);
}

void TTelesa::setTypeLoop()
{
	mTelesaType = TELESA_TYPE_LOOP;
	mFadeState  = FADE_STATE_FADE_IN;
	offLiveFlag(LIVE_FLAG_HIDDEN);
}

void TTelesa::setTypeCanSee()
{
	mTelesaType = TELESA_TYPE_CAN_SEE;
	mFadeState  = FADE_STATE_VISIBLE;
	offLiveFlag(LIVE_FLAG_HIDDEN);
	mMActor->setLightType(LIGHT_TYPE_OBJECT);
}

void TTelesa::changeTevKColor()
{
	switch (mFadeState) {
	case FADE_STATE_VISIBLE:
		mTelesaFadeColor.a = 0xff;
		mFadeTimer         = 0;
		// Invisible by default & loop telesas stay visible for some time & then
		// loop back to fading out & becoming invisible. Visible by default
		// telesas simply stay visible until something makes them fade out.
		if (mTelesaType != TELESA_TYPE_CAN_SEE
		    && mSpine->getCurrentNerve() != &TNerveTelesaFreeze::theNerve()) {
			mFadeLoopTimer += 1;
			int loopAppearTime = unk194->mSLLoopAppearTime.get();
			if (mTelesaType == TELESA_TYPE_NORMAL)
				loopAppearTime = unk194->mSLAppearTime.get();
			if (mFadeLoopTimer <= loopAppearTime)
				break;
			mMActor->setLightType(LIGHT_TYPE_INDIRECT);
			mFadeState     = FADE_STATE_FADE_OUT;
			mFadeLoopTimer = 0;
			break;
		}
		mFadeTimer     = unk194->mSLFadeOutTime.get();
		mFadeLoopTimer = 0;
		break;

	case FADE_STATE_INVISIBLE:
		mFadeTimer         = 0;
		mTelesaFadeColor.a = 0;
		// For a telesa that loops through being visible & invisible, we re-use
		// the timer to count how long it should stay invisible before fading
		// back in
		if (mTelesaType == TELESA_TYPE_LOOP) {
			mFadeLoopTimer += 1;
			if (mFadeLoopTimer > unk194->mSLLoopHideTime.get()) {
				mFadeState     = FADE_STATE_FADE_IN;
				mFadeLoopTimer = 0;
			}
		}
		break;

	case FADE_STATE_FADE_IN: {
		int fadeInTime = unk194->mSLFadeInTime.get();
		++mFadeTimer;
		int progress = mFadeTimer * 0xff / fadeInTime;
		if (progress >= 0xff) {
			mFadeState         = FADE_STATE_VISIBLE;
			mFadeTimer         = 0;
			mTelesaFadeColor.a = 0xff;
			mMActor->setLightType(LIGHT_TYPE_OBJECT);
		} else {
			mTelesaFadeColor.a = progress;
		}
	} break;

	case FADE_STATE_FADE_OUT: {
		int fadeOutTime = unk194->mSLFadeOutTime.get();
		++mFadeTimer;
		int progress = 0xff - mFadeTimer * 0xff / fadeOutTime;
		if (mTelesaFadeColor.a == 0) {
			mFadeState         = FADE_STATE_INVISIBLE;
			mTelesaFadeColor.a = 0;
			mFadeTimer         = 0;
		} else {
			mTelesaFadeColor.a = progress;
		}
	} break;
	}
}

TSeeTelesa::TSeeTelesa(const char* name)
    : TTelesa(name)
{
}

void TSeeTelesa::load(JSUMemoryInputStream& stream)
{
	TTelesa::load(stream);
	setTypeCanSee();
}

TLoopTelesa::TLoopTelesa(const char* name)
    : TTelesa(name)
{
}

void TLoopTelesa::load(JSUMemoryInputStream& stream)
{
	TTelesa::load(stream);
	setTypeLoop();
}

TBoxTelesa::TBoxTelesa(const char* name)
    : TTelesa(name)
{
}

void TBoxTelesa::load(JSUMemoryInputStream& stream)
{
	TTelesa::load(stream);

	setTypeCanSee();

	unk150 = 0x40;
	if (TJuiceBlock* block
	    = (TJuiceBlock*)gpMapObjManager->newAndRegisterObj("TelesaBlock")) {
		block->onLiveFlag(LIVE_FLAG_DEAD);
		block->mPosition.set(0.0f, 0.0f, 0.0f);
		block->mScaling.set(1.0f, 1.0f, 1.0f);
	}
}

void TBoxTelesa::reset()
{
	TTelesa::reset();
	mTelesaBaseColor = cTelesaColor[1];
}

bool TBoxTelesa::isHitValid(u32 param_1)
{
	if (mSpine->getCurrentNerve() != &TNerveTelesaTrample::theNerve())
		mSpine->pushNerve(&TNerveTelesaTrample::theNerve());
	else
		setBckAnm(1);

	return false;
}

TMarioModokiTelesa::TMarioModokiTelesa(const char* name)
    : TTelesa(name)
    , mImitationIndex(IMITATION_INDEX_NOT_IMITATING)
{
}

void TMarioModokiTelesa::load(JSUMemoryInputStream& stream)
{
	TSmallEnemy::load(stream);

	stream >> mImitationIndex;

	TTelesaManager* manager  = (TTelesaManager*)getManager();
	SDLModelData* modelToUse = manager->mModokiTelesaModel;
	switch (mImitationIndex) {
		// NOTE: IMITATION_INDEX_NOT_IMITATING=0 stands for no model change

	case 1:
		if (void* data = JKRGetResource("/scene/mapObj/coin.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 2:
		if (void* data = JKRGetResource("/scene/mapObj/coin_red.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 3:
		if (void* data = JKRGetResource("/scene/mapObj/coin_blue.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 4:
		if (void* data = JKRGetResource("/scene/mapObj/fruitBanana.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 5:
		if (void* data = JKRGetResource("/scene/mapObj/fruitDurian.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 6:
		if (void* data = JKRGetResource("/scene/mapObj/fruitPapaya.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 7:
		if (void* data = JKRGetResource("/scene/mapObj/fruitPine.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 8:
		if (void* data = JKRGetResource("/scene/mapObj/fruitCoconut.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 9:
		if (void* data = JKRGetResource("/scene/mapObj/mashroom1up.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 10:
		if (void* data = JKRGetResource("/scene/mapObj/kibako.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 11:
		if (void* data = JKRGetResource("/scene/mapObj/woodbarrel.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	case 12:
		if (void* data = JKRGetResource("/scene/monteM/mom_model.bmd"))
			modelToUse = new SDLModelData(J3DModelLoaderDataBase::load(
			    data, J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift)));
		break;
	}

	mImitatedBmd = new TSharedParts(this, 0, modelToUse, 3);
	reset();
	mDampenedGroundHeight = getPosition().y;
	setTypeNormal();
}

void TMarioModokiTelesa::init(TLiveManager* manager)
{
	TTelesa::init(manager);
	mSpine->initWith(&TNerveTelesaImitate::theNerve());
	mIsAttacker = false;
}

void TMarioModokiTelesa::imitateAnm()
{
	if (mImitationIndex == IMITATION_INDEX_NOT_IMITATING)
		getImitatedBmd()->getMActor()->setBckFromIndex(0);
}

DEFINE_NERVE(TNerveTelesaImitate, TLiveActor)
{
	TTelesa* self = (TTelesa*)spine->getBody();

	TSharedParts* imitatedItem = self->getImitatedBmd();

	if (SMSGetApplication()->getCurrArea().getStage() != 7
	    && SMSGetApplication()->getCurrArea().getStage() != 14) {
		if (spine->getTime() == 0 && imitatedItem != nullptr) {
			((TMarioModokiTelesa*)self)->imitateAnm();
			imitatedItem->getMActor()->setBckFromIndex(0);
		}

		if (spine->getTime() > 500) {
			self->onHitFilter(HIT_FILTER_NO_COLLISION);
			self->onLiveFlag(LIVE_FLAG_DEAD);
		}

		return false;
	}

	self->walkBehavior(3, 1.0f);

	if (spine->getTime() == 10) {
		self->setGoal((THitActor*)gpMarioAddress);

		if (imitatedItem != nullptr) {
			((TMarioModokiTelesa*)self)->imitateAnm();
			imitatedItem->getMActor()->setBckFromIndex(0);
		} else {
			return true;
		}
	}

	TTelesaSaveLoadParams* params
	    = (TTelesaSaveLoadParams*)self->getSaveParam();

	f32 searchAware = params->mSLSearchAware.get();

	if (!self->checkLiveFlag(LIVE_FLAG_DEAD)) {
		// TODO: this is an inline

		if (self->resetBaseGround()
		    || self->isInSight(SMS_GetMarioPos(), 0.0f, 0.0f, searchAware)) {
			gpMarioParticleManager->emitAndBindToPosPtr(
			    PARTICLE_MS_TLS_CHANGE, &self->mPosition, 0, nullptr);

			self->mImitatedBmd = nullptr;
			self->setFlyParam(1.0f);

			spine->pushAfterCurrent(&TNerveWalkerGraphWander::theNerve());

			SMSGetMSound()->startSoundActor(MSD_SE_EN_KM_TELSA_REVEAL,
			                                &self->mPosition, 0, nullptr, 0, 4);

			// end of inline

			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveTelesaDie, TLiveActor)
{
	TTelesa* self = (TTelesa*)spine->getBody();

	if (spine->getTime() == 0) {
		self->decHitPoints();
		if (self->getHitPoints() == 0) {
			if (self->mFadeState == TTelesa::FADE_STATE_INVISIBLE
			    || self->mFadeState == TTelesa::FADE_STATE_FADE_OUT)
				self->mFadeState = TTelesa::FADE_STATE_FADE_IN;
			self->onHitFilter(HIT_FILTER_NO_COLLISION);
		}

		if (self->isAttacker()) {
			gpMarioParticleManager->emit(PARTICLE_MS_TLS_CHANGE,
			                             &self->mPosition, 0, nullptr);
		} else {
			self->setBckAnm(2);
		}
	}

	self->reduceFlyForce();

	if (self->checkCurAnmEnd(ANM_TYPE_BCK) || self->isAttacker()) {
		self->onLiveFlag(LIVE_FLAG_DEAD);
		self->onLiveFlag(LIVE_FLAG_NO_SHADOW);
		self->offLiveFlag(TSmallEnemy::LIVE_FLAG_MELT_ON_DEATH);
		self->mHolder = nullptr;
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		self->stopAnmSound();
		spine->reset();
		spine->setNext(&TNerveTelesaDie::theNerve());
		spine->pushAfterCurrent(spine->getDefault());

		if (!self->isAttacker()) {
			self->genRandomItem();
			TTelesaManager* manager = (TTelesaManager*)self->getManager();
			manager->generatePetBottle(self);

			gpMarioParticleManager->emitAndBindToPosPtr(
			    PARTICLE_MS_TLS_DEAD, &self->mPosition, 0, nullptr);
		}

		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveTelesaFreeze, TLiveActor)
{

	TTelesa* self = (TTelesa*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setBckAnm(5);
		self->setGoal((THitActor*)gpMarioAddress);
	} else if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		if (self->isBckAnm(4)) {
			if (!self->isFlying()) {
				self->unk1C8 = 0;
				self->offHitFilter(HIT_CATEGORY_ENEMY);
				return true;
			}
		} else if (self->resetBaseGround() || self->isBckAnm(5))
			self->setBckAnm(3);
		else
			self->setBckAnm(4);
	}

	self->reduceFlyForce();
	self->walkToCurPathNode(0.0f, self->getTurnSpeed() * 0.2f, 0.0f);

	return false;
}

DEFINE_NERVE(TNerveTelesaAttackMario, TLiveActor)
{
	TTelesa* self = (TTelesa*)spine->getBody();

	if (spine->getTime() == 0) {
		self->setBckAnm(6);
		self->setFirstAttackPoint();
	}

	if (spine->getTime() == 10)
		self->offLiveFlag(LIVE_FLAG_HIDDEN);

	if (self->isReachedToGoalXZ())
		self->setAttackPoint();

	self->walkBehavior(2, 2.0f);

	return false;
}

DEFINE_NERVE(TNerveTelesaTrample, TLiveActor)
{
	TTelesa* self = (TTelesa*)spine->getBody();

	if (spine->getTime() == 0)
		self->setBckAnm(1);
	else if (self->checkCurAnmEnd(ANM_TYPE_BCK))
		return true;

	return false;
}

void TKageMarioModokiManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TWalkerEnemyParams("/enemy/kagemariomodoki.prm");
	TSmallEnemyManager::load(stream);
}

TSmallEnemy* TKageMarioModokiManager::createEnemyInstance()
{
	return new TKageMarioModoki;
}

void TKageMarioModokiManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "default.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

void TKageMarioModoki::load(JSUMemoryInputStream& stream)
{
	TSmallEnemy::load(stream);
	reset();
}

void TKageMarioModoki::init(TLiveManager* manager)
{
	TWalkerEnemy::init(manager);
	getSpine()->initWith(&TNerveKageMarioModokiWait::theNerve());
	getMActor()->resetDL();
	getMActor()->setLightType(LIGHT_TYPE_INDIRECT);

	TScreenTexture* tex = static_cast<TScreenTexture*>(
	    JDrama::TNameRefGen::search("スクリーンテクスチャ"));
	const ResTIMG* img = tex->getTexture()->getTexInfo();
	SMS_ChangeTextureAll(getMActor()->getModel()->getModelData(),
	                     "H_kagemario_dummy", *img);
}

DEFINE_NERVE(TNerveKageMarioModokiWait, TLiveActor)
{
	TKageMarioModoki* self = (TKageMarioModoki*)spine->getBody();

	if (spine->getTime() == 0) {
		self->getMActor()->setBck("ma_wait");
		self->setGoal(SMS_GetMarioPos());
	}

	if (!self->checkLiveFlag(LIVE_FLAG_DEAD) && self->isFindMario(1.0f)) {
		if (JPABaseEmitter* emitter
		    = gpMarioParticleManager->emitAndBindToPosPtr(
		        PARTICLE_MS_TLS_CHANGE, &self->mPosition, 0, nullptr)) {
			JGeometry::TVec3<f32> scale(2.0f, 2.0f, 2.0f);
			emitter->setGlobalScale(scale);
		}

		self->onLiveFlag(LIVE_FLAG_DEAD);
		self->onHitFilter(HIT_FILTER_NO_COLLISION);
		TSpineEnemy* telesa = gpConductor->makeOneEnemyAppear(
		    self->mPosition, "テレサマネージャー",
		    TConductor::RECYCLE_OFFSCREEN);

		if (telesa) {
			telesa->reset();
			telesa->getTracer()->setGraph(self->unk124->getGraph());
		}

		return true;
	}

	self->walkBehavior(3, 1.0f);
	return false;
}
