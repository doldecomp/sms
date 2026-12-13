#include <Enemy/EnemyManager.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/Enemy.hpp>
#include <System/TimeRec.hpp>
#include <MSound/MAnmSound.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Strategy.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <JSystem/JDrama/JDRViewObjPtrList.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTransform.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

bool TEnemyManager::mIsCopyAnmMtx = true;

TSpineEnemyParams::TSpineEnemyParams(const char* path)
    : TParams(path)
    , PARAM_INIT(mSLHeadHeight, 120.0f)
    , PARAM_INIT(mSLBodyRadius, 30.0f)
    , PARAM_INIT(mSLWallRadius, 50.0f)
    , PARAM_INIT(mSLClipRadius, 300.0f)
    , PARAM_INIT(mSLFarClip, 10000.0f)
    , PARAM_INIT(mSLHitPointMax, 1)
    , PARAM_INIT(mSLInstanceNum, 100)
    , PARAM_INIT(mSLActiveEnemyNum, 10)
{
	TParams::load(mPrmPath);
}

void TSharedMActorSet::init(MActorAnmData* param_1, J3DModelData* param_2,
                            const char* param_3, int param_4)
{
	unk4 = param_4;
	unk0 = new MActor*[unk4];

	f32 coeff = 1.0f / unk4;
	for (int i = 0; i < unk4; ++i) {
		J3DModel* model = new J3DModel(param_2, 0, 1);
		unk0[i]         = new MActor(param_1);
		unk0[i]->setModel(model, 0);
		unk0[i]->setBck(param_3);
		J3DFrameCtrl* ctrl = unk0[i]->getFrameCtrl(ANM_TYPE_BCK);
		ctrl->setFrame(coeff * ctrl->getEnd() * i);
	}

	unk8 = unk0[0]->getCurAnmIdx(ANM_TYPE_BCK);
}

void TSharedMActorSet::calcAnm()
{
	for (int i = 0; i < unk4; ++i)
		unk0[i]->calcAnm();
}

void TSharedMActorSet::setScale(const JGeometry::TVec3<f32>&) { }

TEnemyManager::TEnemyManager(const char* name)
    : TLiveManager(name)
    , mParams(nullptr)
    , mViewClipRadius(1.0f)
    , mSharedMActorSets(nullptr)
    , mSharedMActorSetNum(0)
    , unk48(0)
    , unk4C(0xffffffff)
    , unk50(0)
{
	gpConductor->registerEnemyManager(this);
}

TEnemyManager::~TEnemyManager() { }

void TEnemyManager::createSharedMActorSet(const char** param_1)
{
	if (mSharedMActorSetNum <= 0)
		return;

	u32 num = 0;
	for (int i = 0; param_1[i] != nullptr; ++i)
		++num;

	// TODO: ewwwwwwwwwwww
	u32 prev            = (volatile int&)mSharedMActorSetNum;
	mSharedMActorSetNum = num;
	mSharedMActorSets   = new TSharedMActorSet[mSharedMActorSetNum];

	for (int i = 0; i < mSharedMActorSetNum; ++i) {
		mSharedMActorSets[i].init(
		    getMActorAnmData(),
		    getModelDataKeeper()->getNthData(0)->getModelData(), param_1[i],
		    prev);
	}
}

TSharedMActorSet* TEnemyManager::getSharedMActorSet(int idx)
{
	if (!mSharedMActorSets)
		return nullptr;

	for (int i = 0; i < mSharedMActorSetNum; ++i)
		if (idx == mSharedMActorSets[i].getIdx())
			return &mSharedMActorSets[i];

	return nullptr;
}

void TEnemyManager::load(JSUMemoryInputStream& stream)
{
	TLiveManager::load(stream);
	createModelData();
	stream >> mSharedMActorSetNum;
}

TSpineEnemy* TEnemyManager::createEnemyInstance() { return nullptr; }

TSpineEnemy* TEnemyManager::createEnemy()
{
	TSpineEnemy* enemy = createEnemyInstance();

	if (!enemy)
		return nullptr;

	static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"))
	    ->getChildren()
	    .push_back(enemy);

	enemy->init(this);

	return enemy;
}

void TEnemyManager::createEnemies(int count)
{
	if (count + getObjNum() > getCapacity())
		count = getCapacity() - getObjNum();

	if (mParams != nullptr) {
		int instanceNum = mParams->mSLInstanceNum.get();
		if (count + getObjNum() > instanceNum)
			count = instanceNum - getObjNum();
	}

	if (count < 0)
		return;

	for (int i = 0; i < count; ++i)
		createEnemy();
}

void TEnemyManager::clipEnemies(JDrama::TGraphics* graphics)
{
	f32 actorRadius;
	f32 clipFar;
	if (mParams == nullptr) {
		actorRadius = 300.0f;
		clipFar     = gpConductor->getCondParams().mEnemyFarClip.get();
	} else {
		clipFar     = mParams->mSLFarClip.get();
		actorRadius = mParams->mSLClipRadius.get();
	}

	TLiveManager::clipActorsAux(graphics, clipFar, actorRadius);
}

void TEnemyManager::setSharedFlags()
{
	if (!mSharedMActorSets)
		return;

	for (int i = 0; i < getObjNum(); ++i) {
		TSpineEnemy* enemy = getObj(i);
		enemy->offLiveFlag(TSpineEnemy::LIVE_FLAG_USE_SHARED_ANIMATION);
		if (!enemy->checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT)) {
			int idx = enemy->getMActor()->getCurAnmIdx(ANM_TYPE_BCK);
			for (int i = 0; i < mSharedMActorSetNum; ++i) {
				if (idx < 0 || idx == mSharedMActorSets[i].getIdx()) {
					enemy->onLiveFlag(
					    TSpineEnemy::LIVE_FLAG_USE_SHARED_ANIMATION);
					break;
				}
			}
		}
	}
}

void TEnemyManager::updateAnmSoundShared()
{
	if (!mSharedMActorSets)
		return;

	if (!getObj(0)->getAnmSound())
		return;

	for (int i = 0; i < getObjNum(); ++i) {
		TSpineEnemy* enemy = getObj(i);
		if (!enemy->checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT)) {
			int idx = enemy->getMActor()->getCurAnmIdx(ANM_TYPE_BCK);
			for (int i = 0; i < mSharedMActorSetNum; ++i) {
				if (idx < 0 || idx == mSharedMActorSets[i].getIdx()) {
					// unused (mistake)
					J3DFrameCtrl* ctrl2
					    = mSharedMActorSets[i]
					          .getMActor(enemy->getInstanceIndex())
					          ->getFrameCtrl(ANM_TYPE_BCK);
					if (enemy->mAnmSoundPath) {
						J3DFrameCtrl* ctrl
						    = mSharedMActorSets[i]
						          .getMActor(enemy->getInstanceIndex())
						          ->getFrameCtrl(ANM_TYPE_BCK);

						enemy->getAnmSound()->animeLoop((Vec*)&enemy->mPosition,
						                                ctrl->getFrame(),
						                                ctrl->getRate(), 0, 4);
					}
					break;
				}
			}
		}
	}
}

void TEnemyManager::copyFromShared()
{
	Mtx afStack_88;
	MTXCopy(j3dSys.getViewMtx(), afStack_88);

	s32 r29 = getActiveObjNum();

	for (int i = 0; i < r29; ++i) {
		TSpineEnemy* enemy = getObj(i);
		if (!enemy->checkLiveFlag(TSpineEnemy::LIVE_FLAG_USE_SHARED_ANIMATION)
		    || enemy->checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT))
			continue;

		int anmIdx = enemy->getMActor()->getCurAnmIdx(ANM_TYPE_BCK);
		for (int j = 0; j < mSharedMActorSetNum; ++j) {
			if (anmIdx >= 0 && anmIdx != mSharedMActorSets[j].unk8)
				continue;

			J3DModel* model = mSharedMActorSets[j]
			                      .getMActor(enemy->getInstanceIndex())
			                      ->getModel();
			MtxPtr src = enemy->getModel()->getBaseTRMtx();
			MTXScaleApply(src, src, enemy->mScaling.x, enemy->mScaling.y,
			              enemy->mScaling.z);
			Mtx afStack_58;
			MTXConcat(afStack_88, src, afStack_58);
			j3dSys.setViewMtx(afStack_58);

			model->viewCalc();

			enemy->getModel()->swapAllMtx();
			enemy->getModel()->calcNrmMtx();
			enemy->getModel()->prepareShapePackets();

			J3DPSMtxArrayCopy(*model->getDrawMtxPtr(),
			                  *enemy->getModel()->getDrawMtxPtr(),
			                  model->getModelData()->getDrawMtxNum());

			DCStoreRange(enemy->getModel()->getDrawMtxPtr(),
			             model->getModelData()->getDrawMtxNum() * sizeof(Mtx));

			break;
		}
	}

	j3dSys.setViewMtx(afStack_88);
}

void TEnemyManager::performShared(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk30 & 1)
		TTimeRec::snapCPUTime(JUtility::TColor(0xff, 0xff, 0xff, 0xff));

	int num2     = getActiveObjNum();
	int aliveNum = 0;
	for (int i = 0; i < num2; ++i)
		if (!getObj(i)->checkLiveFlag(LIVE_FLAG_DEAD))
			++aliveNum;

	if (aliveNum <= 0) {
		if ((unk30 & 1))
			TTimeRec::snapCPUTime(0);
		return;
	}

	if (cue & CUE_CALC_ANIM) {
		clipEnemies(graphics);
		for (int i = 0; i < mSharedMActorSetNum; ++i)
			mSharedMActorSets[i].calcAnm();
		setSharedFlags();
		updateAnmSoundShared();
	}

	if (cue & CUE_CALC_VIEW)
		copyFromShared();

	if (unk30 & 1) {
		TTimeRec::snapCPUTime(0);
		TTimeRec::snapCPUTime(JUtility::TColor(0xff, 0x00, 0x00, 0xff));
	}

	int num = getActiveObjNum();
	if (cue & CUE_MOVE) {
		for (int i = num; i < mObjNum; ++i)
			getObj(i)->onHitFilter(HIT_FILTER_NO_COLLISION);
	}

	for (int i = 0; i < num; ++i) {
		TSpineEnemy* enemy = getObj(i);
		if (enemy->checkLiveFlag(LIVE_FLAG_DEAD))
			continue;

		if (cue & CUE_MOVE)
			enemy->moveObject();

		if (cue & CUE_CALC_ANIM) {
			enemy->updateSquareToMario();
			enemy->calcRootMatrix();
			if (!enemy->checkLiveFlag(
			        TSpineEnemy::LIVE_FLAG_USE_SHARED_ANIMATION)) {
				enemy->getMActor()->frameUpdate();
				if (!enemy->checkLiveFlag(LIVE_FLAG_HIDDEN
				                          | LIVE_FLAG_CLIPPED_OUT)) {
					enemy->getMActor()->calc();
					enemy->updateAnmSound();
				}
			} else {
				enemy->getMActor()->matAnmFrameUpdate();
			}
		}

		if (cue & CUE_CALC_VIEW)
			enemy->requestShadow();

		if (!enemy->checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT)) {
			if ((cue & CUE_CALC_VIEW)
			    && !enemy->checkLiveFlag(
			        TSpineEnemy::LIVE_FLAG_USE_SHARED_ANIMATION))
				enemy->getMActor()->viewCalc();
			if (cue & CUE_ENTRY) {
				enemy->getMActor()->setLightData(enemy->getGroundPlane(),
				                                 enemy->mPosition);
				enemy->getMActor()->entry();
			}
		}
	}

	if (unk30 & 1)
		TTimeRec::snapCPUTime(0);
}

void TEnemyManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	changeDrawBuffer(cue);
	if (mSharedMActorSets) {
		performShared(cue, graphics);
		restoreDrawBuffer(cue);
		return;
	}

	if (unk30 & 1)
		TTimeRec::snapCPUTime(JUtility::TColor(0xff, 0xff, 0xff, 0xff));

	if (cue & CUE_CALC_ANIM) {
		clipEnemies(graphics);
		setFlagOutOfCube();
	}

	if (unk30 & 1) {
		TTimeRec::snapCPUTime(0);
		TTimeRec::snapCPUTime(JUtility::TColor(0xff, 0x00, 0x00, 0xff));
	}

	int num = getActiveObjNum();
	if (cue & CUE_MOVE) {
		for (int i = num; i < mObjNum; ++i)
			getObj(i)->onLiveFlag(LIVE_FLAG_DEAD);
	} else {
		for (s32 i = num; i < mObjNum; ++i)
			; // TODO: debug print or something?
	}

	for (int i = 0; i < num; ++i)
		getObj(i)->testPerform(cue, graphics);

	restoreDrawBuffer(cue);
	if (unk30 & 1)
		TTimeRec::snapCPUTime(0);
}

TSpineEnemy* TEnemyManager::getNearestEnemy(const JGeometry::TVec3<f32>& p)
{
	f32 dist          = 0.0f;
	TSpineEnemy* best = nullptr;

	for (int i = 0; i < getActiveObjNum(); ++i) {
		TSpineEnemy* candidate = getObj(i);

		if (candidate->checkLiveFlag(LIVE_FLAG_DEAD))
			continue;

		f32 d = VECDistance((Vec*)&p, (Vec*)&candidate->mPosition);
		if (!best || dist > d) {
			best = candidate;
			dist = d;
		}
	}

	return best;
}

TSpineEnemy* TEnemyManager::getDeadEnemy()
{
	s32 num = getActiveObjNum();
	for (int i = 0; i < num; ++i)
		if (getObj(i)->checkLiveFlag(LIVE_FLAG_DEAD))
			return getObj(i);

	return nullptr;
}

TSpineEnemy* TEnemyManager::getFarOutEnemy()
{
	f32 dist          = -1.0f;
	TSpineEnemy* best = nullptr;

	for (int i = 0; i < getActiveObjNum(); ++i) {
		TSpineEnemy* enemy = getObj(i);
		if (enemy->checkLiveFlag(LIVE_FLAG_DEAD)) {
			best = enemy;
			break;
		}

		if (!enemy->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)
		    || !enemy->checkLiveFlag(TSpineEnemy::LIVE_FLAG_RECYCLABLE))
			continue;

		if (!best || dist > enemy->getDistToMarioSquared()) {
			best = enemy;
			dist = enemy->getDistToMarioSquared();
		}
	}

	return best;
}

void TEnemyManager::killChildren()
{
	for (int i = 0; i < mObjNum; ++i)
		getObj(i)->onLiveFlag(LIVE_FLAG_DEAD | LIVE_FLAG_UNK40);
}

void TEnemyManager::killChildrenWithin(const JGeometry::TVec3<f32>& position,
                                       f32 radius)
{
	if (!mObjNum)
		return;

	if (!getObj(0)->isHitCategory(HIT_CATEGORY_ENEMY)
	    && !getObj(0)->isHitCategory(HIT_CATEGORY_BOSS))
		return;

	for (int i = 0; i < mObjNum; ++i) {
		TSpineEnemy* enemy = getObj(i);
		if (VECSquareDistance((Vec*)&position, (Vec*)&enemy->mPosition)
		    <= radius * radius)
			enemy->onLiveFlag(LIVE_FLAG_DEAD | LIVE_FLAG_UNK40);
	}
}

void TEnemyManager::killOtherEnemies() { }

int TEnemyManager::countLivingEnemy() const
{
	s32 num = getActiveObjNum();

	int result = 0;
	for (int i = 0; i < num; ++i)
		if (!getObj(i)->checkLiveFlag(LIVE_FLAG_DEAD))
			++result;

	return result;
}

void TEnemyManager::createCopyAnmMtx(int) { }

bool TEnemyManager::copyAnmMtx(TSpineEnemy* enemy)
{
	if (unk4C != enemy->getMActor()->getCurAnmIdx(ANM_TYPE_BCK))
		return false;

	int f = enemy->getCurAnmFrameNo(ANM_TYPE_BCK);
	enemy->calcRootMatrix();
	enemy->updateAnmSound();
	enemy->getMActor()->frameUpdate();

	Mtx afStack_5C;
	MtxPtr wtf = afStack_5C;
	MtxPtr mtx = enemy->getMActor()->getModel()->getBaseTRMtx();

	mtx[0][0] *= enemy->mScaling.x;
	mtx[0][1] *= enemy->mScaling.y;
	mtx[0][2] *= enemy->mScaling.z;
	mtx[1][0] *= enemy->mScaling.x;
	mtx[1][1] *= enemy->mScaling.y;
	mtx[1][2] *= enemy->mScaling.z;
	mtx[2][0] *= enemy->mScaling.x;
	mtx[2][1] *= enemy->mScaling.y;
	mtx[2][2] *= enemy->mScaling.z;

	for (int i = 0; i < unk50; ++i) {
		MTXConcat(mtx, unk48[f][i], afStack_5C);
		enemy->getMActor()->getModel()->setAnmMtx(i, wtf);
	}

	if (enemy->getMActor()->getModel()->getModelData()->getWEvlpMtxNum())
		enemy->getModel()->calcWeightEnvelopeMtx();

	return true;
}
