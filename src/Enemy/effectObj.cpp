#include <Enemy/EffectObj.hpp>
#include <Enemy/Conductor.hpp>
#include <System/Particles.hpp>
#include <System/EmitterViewObj.hpp>
#include <Player/MarioAccess.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <M3DUtil/MActor.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <stdlib.h>

// rogue include
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

TEffectObjManager* gpEffectObjManager;

// JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::iterator::iterator(JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::TNode_*)
// JGadget::operator==(JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::iterator,
// JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::iterator) void
// JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::erase(JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::iterator) {} void
// JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::~TList() {} void
// JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::insert(JGadget::TList<TEffectObjBase*,
// JGadget::TAllocator<TEffectObjBase*>>::iterator, TEffectObjBase* const&) {}

void TSimpleEffect::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM)
		emitEffect();
}

void TEffectPinnaFunsui::loadAfter()
{
	SMS_LoadParticle("/scene/map/map/ms_pinna_funsui.jpa",
	                 SCENE_MAP_MAP_MS_PINNA_FUNSUI);
	gpConductor->registerOtherObj(this);
}

void TEffectPinnaFunsui::emitEffect()
{
	MsMtxSetXYZRPH(getEffectMtx(), mPosition.x, mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);

	gpMarioParticleManager->emitAndBindToMtxPtr(SCENE_MAP_MAP_MS_PINNA_FUNSUI,
	                                            getEffectMtx(), 1, this);

	SMSGetMSound()->startSoundActor(MSD_SE_EV_ARCHED_FOUNTAIN, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TEffectBiancoFunsui::loadAfter()
{
	SMS_LoadParticle("/scene/map/map/ms_bia_funsui.jpa",
	                 SCENE_MAP_MAP_MS_BIA_FUNSUI);
	gpConductor->registerOtherObj(this);
}

void TEffectBiancoFunsui::emitEffect()
{
	MsMtxSetXYZRPH(getEffectMtx(), mPosition.x, mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);

	gpMarioParticleManager->emitAndBindToMtxPtr(SCENE_MAP_MAP_MS_BIA_FUNSUI,
	                                            getEffectMtx(), 1, this);

	SMSGetMSound()->startSoundActor(MSD_SE_EV_ARCHED_FOUNTAIN, &mPosition, 0,
	                                nullptr, 0, 4);
}

TEffectObjBase::TEffectObjBase(const char* name)
    : THitActor(name)
    , mState(STATE_INACTIVE)
    , mMaxFireStrength(0.0f)
    , mFireStrength(0.0f)
{
}

void TEffectObjBase::load(JSUMemoryInputStream& stream)
{
	JDrama::TActor::load(stream);
	init();
	if (gpEffectObjManager)
		gpEffectObjManager->addListEffectObj(this);
}

void TEffectObjBase::init()
{
	initHitActor(ACTOR_TYPE_EFFECT_ENEMY, 5, HIT_CATEGORY_PLAYER, 30.0f, 150.0f,
	             30.0f, 150.0f);
	reset();
}

void TEffectObjBase::reset()
{
	mState           = STATE_READY;
	mMaxFireStrength = 200.0f;
	mFireStrength    = 200.0f;
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mActiveFrameCount = 0;
}

void TEffectObjBase::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		if (mState == STATE_READY) {
			mActiveFrameCount = 0;
			mState            = STATE_ACTIVE;
		}

		moveObject();
	}

	// debug draw or something. probably even a debug draw cue?
	if (cue & CUE_DRAW) { }
}

BOOL TEffectObjBase::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		behaveToWater(sender);
		return true;
	}

	return false;
}

void TEffectObjBase::moveObject()
{
	if (mState == STATE_ACTIVE) {
		mActiveFrameCount += 1;
		Vec scale;
		VECScale(&mScaling, &scale, mFireStrength / mMaxFireStrength);

		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_MAP_FIRE_C, &mPosition, 3, this)) {
			emitter->setGlobalScale(scale);
		}

		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_MAP_FIRE_A, &mPosition, 1, this)) {
			emitter->setGlobalScale(scale);
		}

		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_MAP_FIRE_B, &mPosition, 1, this)) {
			emitter->setGlobalScale(scale);
		}

		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_CALM_FLAME, &mPosition, 0,
		                                nullptr, 0, 4);
	}

	if (mState == STATE_EXTINGUISHED)
		mState = STATE_INACTIVE;

	for (int i = 0; i < mColCount; ++i)
		if (mCollisions[i]->isActorType(ACTOR_TYPE_MARIO))
			SMS_SendMessageToMario(this, HIT_MESSAGE_BURN);
}

void TEffectObjBase::behaveToWater(THitActor*)
{
	if (mState != STATE_ACTIVE)
		return;

	if (mFireStrength > 0.0f) {
		mFireStrength -= 1.0f;
		return;
	}

	SMSGetMSound()->startSoundActor(MSD_SE_BS_WANWAN_TO_COOL, &mPosition, 0,
	                                nullptr, 0, 4);
	mState = STATE_EXTINGUISHED;
	onHitFilter(HIT_FILTER_NO_COLLISION);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToPosPtr(
	        PARTICLE_MS_MOE_FIRE_OFF, &mPosition, 0, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}
}

void TEffectObjBase::forceKill() { }

TEffectObjManager::TEffectObjManager(const char* name)
    : JDrama::TViewObj(name)
    , mRegisteredEffectCount(0)
{
	gpConductor->registerOtherObj(this);
	gpEffectObjManager = this;

	mEffectObjPool = new TEffectObjBase*[EFFECT_OBJ_POOL_SIZE];
	for (int i = 0; i < EFFECT_OBJ_POOL_SIZE; ++i)
		mEffectObjPool[i] = new TEffectObjBase;
}

void TEffectObjManager::generateEffect(Vec)
{
	// presumably generated an effect from mEffectObjPool but was dead-stripped
}

void TEffectObjManager::load(JSUMemoryInputStream& stream)
{
	JDrama::TViewObj::load(stream);
}

void TEffectObjManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & (CUE_DRAW | CUE_MOVE)) {
		JGadget::TList<TEffectObjBase*>::iterator it  = mEffectObjList.begin();
		JGadget::TList<TEffectObjBase*>::iterator end = mEffectObjList.end();
		for (; it != end; ++it)
			(*it)->perform(cue, graphics);

		for (int i = 0; i < EFFECT_OBJ_POOL_SIZE; ++i)
			mEffectObjPool[i]->perform(cue, graphics);
	}
}

void TEffectObjManager::addListEffectObj(TEffectObjBase* effect_obj)
{
	mEffectObjList.push_back(effect_obj);
	++mRegisteredEffectCount;
}

void TEffectModel::init(TLiveManager* manager)
{
	TSpineEnemy::init(manager);

	onLiveFlag(LIVE_FLAG_DEAD);
	mScaling.set(0.0f, 0.0f, 0.0f);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mActorType = ACTOR_TYPE_EFFECT_OBJ;
	mRotation.zero();
}

void TEffectModel::reset()
{
	TSpineEnemy::reset();
	mRotation.y = TMsRange<f32>(0.0f, 360.0f).rand();
	onLiveFlag(LIVE_FLAG_NO_SHADOW);
	onLiveFlag(LIVE_FLAG_NO_BIND);
	offLiveFlag(LIVE_FLAG_DEAD);
	offLiveFlag(LIVE_FLAG_CLIPPED_OUT);
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEffectModel::moveObject()
{
	if (!checkLiveFlag(LIVE_FLAG_DEAD) && getMActor()->curAnmEndsNext()) {
		onLiveFlag(LIVE_FLAG_DEAD);
		onLiveFlag(LIVE_FLAG_CLIPPED_OUT);
	}
}

void TEffectModel::calcRootMatrix()
{
	TPosition3f mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, mPosition.y, mPosition.z, mRotation.x,
	               mRotation.y, mRotation.z);
	mtx.translation(mPosition.x, mPosition.y, mPosition.z);
	getMActor()->getModel()->setBaseTRMtx(mtx);
	getMActor()->getModel()->setBaseScale(mScaling);
}

TEffectColumWaterManager::TEffectColumWaterManager(const char* name)
    : TEffectModelManager(name)
{
}

void TEffectColumWaterManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TSpineEnemyParams("/enemy/watercolum.prm");
	TEnemyManager::load(stream);
}

void TEffectColumWaterManager::loadAfter()
{
	SMS_LoadParticle("/scene/columWater/jpa/ms_enehamon_a.jpa",
	                 COLUMWATER_JPA_MS_ENEHAMON_A);
	SMS_LoadParticle("/scene/columWater/jpa/ms_enehamon_b.jpa",
	                 COLUMWATER_JPA_MS_ENEHAMON_B);
}

TEffectModel* TEffectColumWaterManager::createEnemyInstance()
{
	return new TEffectColumWater;
}

void TEffectColumWaterManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "06_enem_tobikomi.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TEffectColumWater::TEffectColumWater(const char* name)
    : TEffectModel(name)
{
}

void TEffectColumWater::init(TLiveManager* manager)
{
	TEffectModel::init(manager);
	onLiveFlag(LIVE_FLAG_DEAD);
	mScaling.set(0.0f, 0.0f, 0.0f);
	mActorType = ACTOR_TYPE_EFFECT_OBJ;
	mMActor->setBck("06_enem_tobikomi");
	mMActor->setBrk("06_enem_tobikomi");
	mMActor->setBtk("06_enem_tobikomi");
	mMActor->setBpk("06_enem_tobikomi");
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEffectColumWater::reset()
{
	TEffectModel::reset();
	mMActor->setBck("06_enem_tobikomi");
	mMActor->setBrk("06_enem_tobikomi");
	mMActor->setBtk("06_enem_tobikomi");
	mMActor->setBpk("06_enem_tobikomi");
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	mMActor->getFrameCtrl(5)->setFrame(0.0f);
	mMActor->getFrameCtrl(4)->setFrame(0.0f);
	mMActor->getFrameCtrl(2)->setFrame(0.0f);
}

void TEffectColumWater::generate(JGeometry::TVec3<f32>& position,
                                 JGeometry::TVec3<f32>& scale)
{
	reset();
	mScaling = scale * 1.3f;

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        COLUMWATER_JPA_MS_ENEHAMON_A, &position, 0, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        COLUMWATER_JPA_MS_ENEHAMON_B, &position, 0, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}

	onHitFilter(HIT_FILTER_NO_COLLISION);
}

TEffectBombColumWaterManager::TEffectBombColumWaterManager(const char* name)
    : TEffectModelManager(name)
{
}

void TEffectBombColumWaterManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TSpineEnemyParams("/enemy/bombwatercolum.prm");
	TEnemyManager::load(stream);
}

void TEffectBombColumWaterManager::loadAfter()
{
	SMS_LoadParticle("/scene/bombColumWater/jpa/ms_m_tobikomi_a.jpa",
	                 PARTICLE_MS_M_TOBIKOMI_A);
	SMS_LoadParticle("/scene/bombColumWater/jpa/ms_m_tobikomi_b.jpa",
	                 PARTICLE_MS_M_TOBIKOMI_B);
	SMS_LoadParticle("/scene/bombColumWater/jpa/ms_m_tobikomi_c.jpa",
	                 PARTICLE_MS_M_TOBIKOMI_C);
}

TEffectModel* TEffectBombColumWaterManager::createEnemyInstance()
{
	return new TEffectBombColumWater;
}

void TEffectBombColumWaterManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "04_tobikomi.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TEffectBombColumWater::TEffectBombColumWater(const char* name)
    : TEffectModel(name)
{
}
void TEffectBombColumWater::init(TLiveManager* manager)
{
	TEffectModel::init(manager);
	onLiveFlag(LIVE_FLAG_DEAD);
	mScaling.set(0.0f, 0.0f, 0.0f);
	mActorType = ACTOR_TYPE_EFFECT_OBJ;
	mMActor->setBck("04_tobikomi");
	mMActor->setBrk("04_tobikomi");
	mMActor->setBtk("04_tobikomi");
	mMActor->setBpk("04_tobikomi");
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEffectBombColumWater::reset()
{
	TEffectModel::reset();
	mMActor->setBck("04_tobikomi");
	mMActor->setBrk("04_tobikomi");
	mMActor->setBtk("04_tobikomi");
	mMActor->setBpk("04_tobikomi");
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	mMActor->getFrameCtrl(5)->setFrame(0.0f);
	mMActor->getFrameCtrl(4)->setFrame(0.0f);
	mMActor->getFrameCtrl(2)->setFrame(0.0f);
}

void TEffectBombColumWater::generate(JGeometry::TVec3<f32>& position,
                                     JGeometry::TVec3<f32>& scale)
{
	reset();
	mScaling = scale;

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_M_TOBIKOMI_A, &position, 0, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_M_TOBIKOMI_B, &position, 0, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_M_TOBIKOMI_C, &position, 2, nullptr)) {
		emitter->setGlobalScale(mScaling);
	}

	onHitFilter(HIT_FILTER_NO_COLLISION);
}

TEffectColumSandManager::TEffectColumSandManager(const char* name)
    : TEffectModelManager(name)
{
}

void TEffectColumSandManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TSpineEnemyParams("/enemy/sandcolum.prm");
	TEnemyManager::load(stream);
}

void TEffectColumSandManager::loadAfter()
{
	SMS_LoadParticle("/scene/columSand/jpa/ms_boha_crash_a.jpa",
	                 COLUMSAND_JPA_MS_BOHA_CRASH_A);
}

TEffectModel* TEffectColumSandManager::createEnemyInstance()
{
	return new TEffectColumSand;
}

void TEffectColumSandManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "08_sunabashira.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TEffectColumSand::TEffectColumSand(const char* name)
    : TEffectModel(name)
{
}

void TEffectColumSand::init(TLiveManager* manager)
{
	TEffectModel::init(manager);
	onLiveFlag(LIVE_FLAG_DEAD);
	mScaling.set(0.0f, 0.0f, 0.0f);
	mActorType = ACTOR_TYPE_EFFECT_OBJ;
	getMActor()->setBck("08_sunabashira");
	getMActor()->setBrk("08_sunabashira");
	getMActor()->setBtk("08_sunabashira");
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEffectColumSand::reset()
{
	TEffectModel::reset();
	getMActor()->setBck("08_sunabashira");
	getMActor()->setBrk("08_sunabashira");
	getMActor()->setBtk("08_sunabashira");
	getMActor()->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	getMActor()->getFrameCtrl(5)->setFrame(0.0f);
	getMActor()->getFrameCtrl(4)->setFrame(0.0f);
}

void TEffectColumSand::generate(JGeometry::TVec3<f32>& position,
                                JGeometry::TVec3<f32>& scale)
{
	reset();
	mScaling  = scale;
	f32 fVar1 = scale.x;

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        COLUMSAND_JPA_MS_BOHA_CRASH_A, &position, 0, nullptr)) {
		emitter->setGlobalScale(JGeometry::TVec3<f32>(fVar1, fVar1, fVar1));
	}

	onHitFilter(HIT_FILTER_NO_COLLISION);
}

TEffectExplosionManager::TEffectExplosionManager(const char* name)
    : TEffectModelManager(name)
{
}

void TEffectExplosionManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TSpineEnemyParams("/enemy/explosion.prm");
	TEnemyManager::load(stream);
}

void TEffectExplosionManager::loadAfter()
{
	SMS_LoadParticle("/scene/explosion/jpa/ms_bomb_smoke.jpa",
	                 EXPLOSION_JPA_MS_BOMB_SMOKE);
	SMS_LoadParticle("/scene/explosion/jpa/ms_bomb_bomb.jpa",
	                 EXPLOSION_JPA_MS_BOMB_BOMB);
	SMS_LoadParticle("/scene/explosion/jpa/ms_bomb_hahen.jpa",
	                 EXPLOSION_JPA_MS_BOMB_HAHEN);
}

TEffectModel* TEffectExplosionManager::createEnemyInstance()
{
	return new TEffectExplosion;
}

void TEffectExplosionManager::createModelData()
{
	static TModelDataLoadEntry entry[] = {
		{ "10_bomb.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

TEffectExplosion::TEffectExplosion(const char* name)
    : TEffectModel(name)
{
}

void TEffectExplosion::init(TLiveManager* manager)
{
	TEffectModel::init(manager);
	onLiveFlag(LIVE_FLAG_DEAD);
	mScaling.set(0.0f, 0.0f, 0.0f);
	mActorType = ACTOR_TYPE_EFFECT_OBJ;
	getMActor()->setBck("10_bomb");
	getMActor()->setBrk("10_bomb");
	getMActor()->setBtk("10_bomb");
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEffectExplosion::reset()
{
	TEffectModel::reset();
	getMActor()->setBck("10_bomb");
	getMActor()->setBrk("10_bomb");
	getMActor()->setBtk("10_bomb");
	getMActor()->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
	getMActor()->getFrameCtrl(5)->setFrame(0.0f);
	getMActor()->getFrameCtrl(4)->setFrame(0.0f);
}

void TEffectExplosion::generate(JGeometry::TVec3<f32>& position,
                                JGeometry::TVec3<f32>& scale)
{
	reset();
	mScaling  = scale;
	f32 fVar1 = scale.x;
	JGeometry::TVec3<f32> scale2(fVar1, fVar1, fVar1);

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        EXPLOSION_JPA_MS_BOMB_SMOKE, &position, 0, nullptr)) {
		emitter->setGlobalScale(scale2);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        EXPLOSION_JPA_MS_BOMB_BOMB, &position, 0, nullptr)) {
		emitter->setGlobalScale(scale2);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        EXPLOSION_JPA_MS_BOMB_HAHEN, &position, 0, nullptr)) {
		emitter->setGlobalScale(scale2);
	}

	if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
	        PARTICLE_MS_POPO_BOMB_B, &position, 0, nullptr)) {
		emitter->setGlobalScale(scale2);
	}

	onHitFilter(HIT_FILTER_NO_COLLISION);
}
