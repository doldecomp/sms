#include <Enemy/Conductor.hpp>
#include <NPC/NpcSave.hpp>
#include <Enemy/EnemyManager.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/Enemy.hpp>
#include <Enemy/AreaCylinder.hpp>
#include <Enemy/Generator.hpp>
#include <Enemy/EnemyTable.hpp>
#include <Map/Map.hpp>
#include <Map/PollutionManager.hpp>
#include <Player/MarioAccess.hpp>
#include <Camera/Camera.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <System/MarDirector.hpp>
#include <JSystem/JMath.hpp>

// rogue include
#include <M3DUtil/MActorAnm.hpp>

TConductor* gpConductor;

TConductor::TCondParams::TCondParams()
    : TParams("/conductor.prm")
    , PARAM_INIT(mEnemyFarClip, 5000.0f)
    , PARAM_INIT(mGenerateRadiusMax, 1000.0f)
    , PARAM_INIT(mGenerateRadiusMin, 200.0f)
    , PARAM_INIT(mGenerateTime, 300)
    , PARAM_INIT(mGenerateProp, 0.01f)
{
	TParams::load(mPrmPath);
}

TConductor::TConductor()
    : JDrama::TViewObj("コンダクター")
    , mGraphGroup(nullptr)
    , mStageEnemyInfoTable(nullptr)
    , mNpcParams(nullptr)
    , mPollutionSpawnAreaManager(nullptr)
    , mPollutionSpawningEnabled(TRUE)
{
	mNpcParams = new TNpcParams;
}

TConductor::~TConductor() { }

void TConductor::makeGraphGroup(void* param_1)
{
	mGraphGroup = new TGraphGroup(param_1);
}

void TConductor::initGraphGroup() { mGraphGroup->initGraphGroup(); }

void TConductor::registerManager(TLiveManager* param_1)
{
	mLiveManagers.push_back(param_1);
}

void TConductor::registerEnemyManager(TEnemyManager* param_1)
{
	mEnemyManagers.push_back(param_1);
}

void TConductor::registerAloneActor(TLiveActor* param_1)
{
	mAloneActors.push_back(param_1);
}

void TConductor::registerOtherObj(JDrama::TViewObj* param_1)
{
	mOtherObjects.push_back(param_1);
}

void TConductor::registerGenerator(TGenerator* param_1)
{
	mGenerators.push_back(param_1);
}

void TConductor::registerAreaCylinderManager(TAreaCylinderManager* param_1)
{
	mAreaCylinderManagers.push_back(param_1);
}

void TConductor::registerSDLModelData(SDLModelData* param_1)
{
	mSDLModelDatas.push_back(param_1);
}

void TConductor::registerEnemyInfoTable(TStageEnemyInfoTable* param_1)
{
	mStageEnemyInfoTable = param_1;
}

void TConductor::init()
{
	for (JGadget::TList<TEnemyManager*>::iterator it = mEnemyManagers.begin(),
	                                              e  = mEnemyManagers.end();
	     it != e; ++it)
		if ((*it)->search("ヒノクリ２マネージャー") == nullptr
		    && (*it)->search("ボスゲッソーマネージャー") == nullptr)
			(*it)->createEnemies((*it)->getCapacity());

	mPollutionSpawnAreaManager
	    = (TAreaCylinderManager*)search("ナメクリ出現エリアマネージャー");
}

static void dummy(JDrama::TNameRef* v) { v->search("ナメクリマネージャー"); }

TGraphWeb* TConductor::getGraphByName(const char* name)
{
	if (!mGraphGroup)
		return nullptr;

	return mGraphGroup->getGraphByName(name);
}

TLiveManager* TConductor::getManagerByName(const char* name)
{
	u16 key = JDrama::TNameRef::calcKeyCode(name);

	for (JGadget::TList<TLiveManager*>::iterator it = mLiveManagers.begin(),
	                                             e  = mLiveManagers.end();
	     it != e; ++it)
		if ((*it)->searchF(key, name))
			return *it;

	return nullptr;
}

void TConductor::polluterExterminated() { }

BOOL TConductor::isBossDefeated()
{
	switch (SMSGetMarDirector()->getCurrentStage()) {
	default:
	case 1: {
		TEnemyManager* mgr
		    = (TEnemyManager*)getManagerByName("ヒノクリ２マネージャー");
		if (!mgr)
			return true;
		for (int i = 0; i < mgr->getObjNum(); ++i) {
			TSpineEnemy* enemy = mgr->getObj(i);
			if (!enemy->checkLiveFlag(LIVE_FLAG_UNK40))
				return false;
		}

		return true;
	}

	case 3: {
		TEnemyManager* mgr
		    = (TEnemyManager*)getManagerByName("ボスゲッソーマネージャー");
		if (!mgr || mgr->countLivingEnemy() == 0)
			return true;

		return false;
	}
	}
}

void TConductor::conduct()
{
	if (SMSGetMarDirector()->getGameMode() == TMarDirector::GAME_MODE_NORMAL)
		genEnemyFromPollution();
}

// debug feature, only called from JOR stuff
void TConductor::maskNFlagOfChildren(int, u32) { }

int TConductor::makeEnemyAppear(const JGeometry::TVec3<f32>& position,
                                const char* manager_name, int count,
                                int recycling_policy)
{
	TLiveManager* mgr = getManagerByName(manager_name);

	if (!mgr)
		return 0;

	int result = 0;

	for (int i = 0; i < mgr->getObjNum(); ++i) {
		TSpineEnemy* actor = (TSpineEnemy*)mgr->getObj(i);
		if (actor->checkLiveFlag(LIVE_FLAG_DEAD)) {
			actor->resetToPosition(position);
			++result;
			if (result >= count)
				return result;
		}
	}

	if (recycling_policy == RECYCLE_NONE)
		return result;

	for (int i = 0; i < mgr->getObjNum(); ++i) {
		TSpineEnemy* actor = (TSpineEnemy*)mgr->getObj(i);
		if (!actor->checkLiveFlag(LIVE_FLAG_DEAD)
		    && actor->checkLiveFlag(TSpineEnemy::LIVE_FLAG_RECYCLABLE)
		    && actor->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
			actor->resetToPosition(position);
			++result;
			if (result >= count)
				return result;
		}
	}

	if (recycling_policy == RECYCLE_OFFSCREEN)
		return result;

	for (int i = 0; i < mgr->getObjNum(); ++i) {
		TSpineEnemy* actor = (TSpineEnemy*)mgr->getObj(i);
		if (!actor->checkLiveFlag(LIVE_FLAG_DEAD)
		    && !actor->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)
		    && actor->checkLiveFlag(TSpineEnemy::LIVE_FLAG_RECYCLABLE)) {
			actor->resetToPosition(position);
			++result;
			if (result >= count)
				return result;
		}
	}

	return result;
}

TSpineEnemy*
TConductor::makeOneEnemyAppear(const JGeometry::TVec3<f32>& position,
                               const char* manager_name, int recycling_policy)
{
	TEnemyManager* mgr = (TEnemyManager*)getManagerByName(manager_name);

	if (!mgr)
		return nullptr;

	TSpineEnemy* result;

	result = (TSpineEnemy*)mgr->getActorByFlag(LIVE_FLAG_DEAD);
	if (result) {
		result->resetToPosition(position);
		return result;
	}

	if (recycling_policy == RECYCLE_NONE)
		return nullptr;

	result = (TSpineEnemy*)mgr->getActorByFlag(
	    LIVE_FLAG_CLIPPED_OUT | TSpineEnemy::LIVE_FLAG_RECYCLABLE);
	if (result) {
		result->resetToPosition(position);
		return result;
	}

	if (recycling_policy == RECYCLE_OFFSCREEN)
		return nullptr;

	result = mgr->getObj(0);
	result->resetToPosition(position);
	return result;
}

void TConductor::killEnemiesWithin(const JGeometry::TVec3<f32>& position,
                                   f32 radius)
{
	for (JGadget::TList<TEnemyManager*>::iterator it = mEnemyManagers.begin(),
	                                              e  = mEnemyManagers.end();
	     it != e; ++it)
		if (!(*it)->search("ボスワンワンマネージャー"))
			(*it)->killChildrenWithin(position, radius);
}

void TConductor::genEnemyFromPollution()
{
	if (!mPollutionSpawningEnabled)
		return;

	if (!mStageEnemyInfoTable)
		return;

	if (SMSGetMarDirector()->getMoveTickCount()
	        % mCondParams.mGenerateTime.get()
	    != 1)
		return;

	TStageEnemyInfo* info = mStageEnemyInfoTable->getMatchedInfo(0x1);

	if (!info)
		return;

	TEnemyManager* mgr = (TEnemyManager*)getManagerByName(info->mManagerName);

	if (!mgr)
		return;

	JGeometry::TVec3<f32> targetPos = SMS_GetMarioPos();
	f32 min                         = mCondParams.mGenerateRadiusMin.get();
	f32 max                         = mCondParams.mGenerateRadiusMax.get();
	f32 r                           = MsRandF(min, max);

	f32 theta = MsRandF() * 360 * (65536.0f / 360.0f);
	targetPos.x += r * JMASSin(theta);
	targetPos.z += r * JMASCos(theta);

	const TBGCheckData* data;
	targetPos.y = gpMap->checkGround(targetPos, &data) + 1.0f;

	if (!gpPollution->isPolluted(targetPos.x, targetPos.y, targetPos.z))
		return;

	if (mPollutionSpawnAreaManager != nullptr) {
		TAreaCylinder* cyl
		    = mPollutionSpawnAreaManager->getCylinderContains(targetPos);
		if (!cyl) {
			f32 f = mCondParams.mGenerateProp.get();
			if (MsRandF() > f)
				return;
		} else {
			if (MsRandF() > cyl->mProbability)
				return;
		}
	} else {
		f32 f = mCondParams.mGenerateProp.get();
		if (MsRandF() > f)
			return;
	}

	TSpineEnemy* enemy = mgr->getFarOutEnemy();
	if (!enemy)
		return;

	enemy->resetToPosition(targetPos);
	enemy->calcRootMatrix();
	if (enemy->getModel())
		enemy->getModel()->calc();
}

void TConductor::clipAloneActors(JDrama::TGraphics* param_1)
{
	JGadget::TList<TLiveActor*>::iterator it = mAloneActors.begin(),
	                                      e  = mAloneActors.end();

	SetViewFrustumClipCheckPerspective(
	    gpCamera->getFovy(), gpCamera->getAspect(), param_1->getNearPlane(),
	    mCondParams.getEnemyFarClip());

	for (; it != e; ++it) {
		TLiveActor* actor = *it;
		if (!actor->checkLiveFlag(LIVE_FLAG_ENABLE_CLIPPING)) {
			actor->offLiveFlag(LIVE_FLAG_CLIPPED_OUT);
		} else if (ViewFrustumClipCheck(param_1, &actor->mPosition, 300.0f)) {
			actor->offLiveFlag(LIVE_FLAG_CLIPPED_OUT);
		} else {
			actor->onLiveFlag(LIVE_FLAG_CLIPPED_OUT);
		}
	}
}

void TConductor::clipGenerators(JDrama::TGraphics* param_1) { }

JDrama::TNameRef* TConductor::searchF(u16 key, const char* name)
{
	if (JDrama::TNameRef* ref = JDrama::TNameRef::searchF(key, name))
		return ref;

	for (JGadget::TList<TLiveManager*>::iterator it = mLiveManagers.begin(),
	                                             e  = mLiveManagers.end();
	     it != e; ++it)
		if (JDrama::TNameRef* ref = (*it)->searchF(key, name))
			return ref;

	for (JGadget::TList<TLiveActor*>::iterator it = mAloneActors.begin(),
	                                           e  = mAloneActors.end();
	     it != e; ++it)
		if (JDrama::TNameRef* ref = (*it)->searchF(key, name))
			return ref;

	for (JGadget::TList<TAreaCylinderManager*>::iterator it
	     = mAreaCylinderManagers.begin(),
	     e = mAreaCylinderManagers.end();
	     it != e; ++it)
		if (JDrama::TNameRef* ref = (*it)->searchF(key, name))
			return ref;

	for (JGadget::TList<JDrama::TViewObj*>::iterator it = mOtherObjects.begin(),
	                                                 e  = mOtherObjects.end();
	     it != e; ++it)
		if (JDrama::TNameRef* ref = (*it)->searchF(key, name))
			return ref;

	return nullptr;
}

void TConductor::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE)
		conduct();

	for (int i = 1; i >= 0; --i) {
		{
			JGadget::TList<TLiveManager*>::iterator it = mLiveManagers.begin();
			if (i != 0) {
				for (; it != mLiveManagers.end(); ++it)
					if ((*it)->hasMapCollision())
						(*it)->testPerform(cue, graphics);
			} else {
				for (; it != mLiveManagers.end(); ++it)
					if (!(*it)->hasMapCollision())
						(*it)->testPerform(cue, graphics);
			}
		}

		if (cue & CUE_CALC_ANIM)
			clipAloneActors(graphics);

		{
			JGadget::TList<TLiveActor*>::iterator it = mAloneActors.begin(),
			                                      e  = mAloneActors.end();
			if (i != 0) {
				for (; it != e; ++it)
					if ((*it)->hasMapCollision())
						(*it)->testPerform(cue, graphics);
			} else {
				for (; it != e; ++it)
					if (!(*it)->hasMapCollision())
						(*it)->testPerform(cue, graphics);
			}
		}
	}

	for (JGadget::TList<TGenerator*>::iterator it = mGenerators.begin(),
	                                           e  = mGenerators.end();
	     it != e; ++it)
		(*it)->testPerform(cue, graphics);

	for (JGadget::TList<JDrama::TViewObj*>::iterator it = mOtherObjects.begin(),
	                                                 e  = mOtherObjects.end();
	     it != e; ++it)
		(*it)->testPerform(cue, graphics);

	for (JGadget::TList<TAreaCylinderManager*>::iterator it
	     = mAreaCylinderManagers.begin(),
	     e = mAreaCylinderManagers.end();
	     it != e; ++it)
		(*it)->testPerform(cue, graphics);

	if (cue & CUE_ENTRY) {
		for (JGadget::TList<SDLModelData*>::iterator it
		     = mSDLModelDatas.begin(),
		     e = mSDLModelDatas.end();
		     it != e; ++it)
			(*it)->entrySDLModels();
	}

	mGraphGroup->perform(cue, graphics);
}
