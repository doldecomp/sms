#include <Animal/AnimalBase.hpp>
#include <Animal/AnimalManager.hpp>
#include <Animal/AnimalNerve.hpp>
#include <Animal/AnimalSave.hpp>
#include <Camera/cameralib.hpp>
#include <Enemy/Graph.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <Map/Map.hpp>
#include <M3DUtil/MActor.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <MSound/SoundEffects.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/Strategy.hpp>
#include <System/Application.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

JGeometry::TQuat4<f32> SMS_Eular2Quat(const JGeometry::TVec3<f32>& rot)
{
	JGeometry::TQuat4<f32> qz;
	qz.setEulerZ(MsDegToRad(rot.z));

	JGeometry::TQuat4<f32> qy;
	qy.setEulerY(MsDegToRad(rot.y));

	JGeometry::TQuat4<f32> qx;
	qx.setEulerX(MsDegToRad(rot.x));

	qx.mul(qz);
	qy.mul(qy, qx);
	return qy;
}

TAnimalBase::TAnimalBase(u32 actorType, const char* name)
    : TSpineEnemy(name)
{
	mActorType = actorType;
}

void TAnimalBase::init(TLiveManager* manager)
{
	mManager = manager;
	manager->manageActor(this);

	mMActorKeeper = new TMActorKeeper(manager);
	mMActorKeeper->createMActorFromAllBmd(3);
	mMActor = mMActorKeeper->getMActor(0);

	initHitActor(mActorType, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f);
	mHitFilter |= HIT_FILTER_NO_COLLISION;
	mBodyScale  = 1.0f;
	mMarchSpeed = 0.0f;
	mBodyRadius = 10.0f;
	mWallRadius = 20.0f;
	mLiveFlag |= LIVE_FLAG_NO_BIND | LIVE_FLAG_UNK20 | LIVE_FLAG_NO_SHADOW;

	mSpine->initWith(&TNerveAnimalGraphWander::theNerve());
	unk124->reset();
	goToShortestNextGraphNode();

	mFrameTimer = new TRandomIntervalTimer();

	animalWalkIn();

	J3DFrameCtrl* bckCtrl = mMActor->getFrameCtrl(ANM_TYPE_BCK);
	if (bckCtrl) {
		TAnimalManagerBase* animalManager = (TAnimalManagerBase*)manager;
		TAnimalSaveIndividual* save       = animalManager->mAnimalSave;
		s32 sharedAnmNum                  = save->mSLSharedAnmNum.get();
		f32 phase;
		if (sharedAnmNum == 0) {
			phase = MsRandF();
		} else {
			f32 coeff = 1.0f / sharedAnmNum;
			int index = mInstanceIndex % sharedAnmNum;
			phase     = coeff * index;
		}
		s16 bckEnd   = bckCtrl->getEnd();
		f32 bckFrame = phase * bckEnd;
		bckCtrl->setFrame(bckFrame);
	}

	J3DFrameCtrl* btpCtrl = mMActor->getFrameCtrl(ANM_TYPE_BTP);
	if (btpCtrl) {
		f32 phase    = MsRandF();
		s16 btpEnd   = btpCtrl->getEnd();
		f32 btpFrame = btpEnd * phase;
		btpCtrl->setFrame(btpFrame);
	}
}

void TAnimalBase::initNoLoad_(TAnimalBase* other)
{
	other->mPosition.x = 1000.0f * (MsRandF() - 0.5f) + mPosition.x;
	other->mPosition.z = 1000.0f * (MsRandF() - 0.5f) + mPosition.z;
	if (mActorType == ACTOR_TYPE_ANIMAL_MEW)
		other->mPosition.y = 1000.0f * MsRandF() + mPosition.y;
	else
		other->mPosition.y = mPosition.y - 250.0f * MsRandF();

	other->mScaling = mScaling;

	other->mRotation.x = 0.0f;
	other->mRotation.y
	    = MsWrap(150.0f * (MsRandF() - 0.5f) + mRotation.y, 0.0f, 360.0f);
	other->mRotation.z = 0.0f;

	other->setCharacter(mCharacter);
	TGraphWeb* graph = getGraph();
	other->getTracer()->setGraph(graph);
	other->mGroundPlane = TMap::getIllegalCheckData();
	other->init(mManager);

	static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"))
	    ->getChildren()
	    .push_back(this);
}

void TAnimalBase::load(JSUMemoryInputStream& stream)
{
	TSpineEnemy::load(stream);

	s32 count = stream.readS32() - 1;

	for (int i = 0; i < count; ++i) {
		TAnimalBase* animal = new TAnimalBase(getActorType(), getName());
		initNoLoad_(animal);
	}
}

void TAnimalBase::loadAfter()
{
	TSpineEnemy::loadAfter();
	if (mActorType == ACTOR_TYPE_ANIMAL_MEW) {
		MSoundSESystem::MSRandPlay::registerTrans(MSD_SE_OBJ_KAMOME_SOLO,
		                                          &mPosition);
	}
}

void TAnimalBase::calcRootMatrix() { }

BOOL TAnimalBase::receiveMessage(THitActor* sender, u32 message)
{
	return FALSE;
}

void TAnimalBase::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		if (graphics->unk0 & 2) {
			mPositionDelta.zero();
			control();
			mPosition += mPositionDelta;
			if (mActorType == ACTOR_TYPE_ANIMAL_MEW) {
				SMSGetMSound()->startSeRandPlay(MSD_SE_OBJ_KAMOME_SOLO,
				                                mInstanceIndex);
			}
		}
		cue &= ~CUE_MOVE;
	}

	TAnimalManagerBase* manager = (TAnimalManagerBase*)mManager;
	s32 sharedAnmNum            = manager->mAnimalSave->mSLSharedAnmNum.get();

	if (cue & CUE_CALC_ANIM) {
		updateAnmSound();
		mMActor->frameUpdate();
		if (!checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT))
			calcRootMatrix();
		if ((sharedAnmNum != 0 && mInstanceIndex < sharedAnmNum)
		    || (sharedAnmNum == 0
		        && !checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT))) {
			mMActor->calc();
		}
		cue &= ~CUE_CALC_ANIM;
	}

	if (cue & CUE_CALC_VIEW) {
		if (!checkLiveFlag(LIVE_FLAG_HIDDEN | LIVE_FLAG_CLIPPED_OUT)) {
			Mtx save;
			Mtx world;
			Mtx local;
			MTXCopy(j3dSys.mViewMtx, save);
			CLBCalcRotateZXYTranslateMatrix(local, mRotation, mPosition);
			MTXConcat(save, local, world);
			MTXCopy(world, j3dSys.mViewMtx);

			if (sharedAnmNum == 0 || mInstanceIndex < sharedAnmNum) {
				mMActor->viewCalc();
			} else {
				J3DModel* shared
				    = manager->getObj(mInstanceIndex % sharedAnmNum)
				          ->getModel();
				J3DModel* model    = getModel();
				J3DModelData* data = model->getModelData();
				u16 i;
				int count = data->getDrawMtxNum();

				model->swapDrawMtx();
				model->swapNrmMtx();

				Mtx* srcArrays[2];
				srcArrays[0] = (Mtx*)shared->getAnmMtx(0);
				srcArrays[1] = (Mtx*)shared->getWeightAnmMtx(0);

				for (i = 0; i < count; ++i) {
					Mtx* src = srcArrays[data->getDrawMtxFlag(i)];
					MTXConcat(world, src[data->getDrawMtxIndex(i)],
					          model->getDrawMtx(i));
				}

				model->calcNrmMtx();
				DCStoreRange(model->getDrawMtxPtr(), count * sizeof(Mtx));
				DCStoreRange(model->getNrmMtxPtr(), count * sizeof(Mtx33));
				model->prepareShapePackets();
			}

			MTXCopy(save, j3dSys.mViewMtx);
		}
		cue &= ~CUE_CALC_VIEW;
	}

	TSpineEnemy::perform(cue, graphics);
}

void TAnimalBase::resetRandomCurPathNode()
{
	TPathNode curNode = getCurrentTarget();
	if (curNode.unk0 != nullptr)
		return;

	JGeometry::TVec3<f32> pos = curNode.getPoint();
	f32 randomX               = MsRandF();
	pos.x += 1000.0f * (randomX - 0.5f);
	f32 randomZ = MsRandF();
	pos.z += 1000.0f * (randomZ - 0.5f);

	f32 randomY;
	if (mActorType == ACTOR_TYPE_ANIMAL_MEW) {
		randomY = pos.y <= 1000.0f ? MsRandF() : (MsRandF() - 0.5f);
		pos.y += 1000.0f * randomY;
	} else {
		randomY = MsRandF();
		pos.y -= 250.0f * randomY;
	}

	curNode.unk0 = nullptr;
	curNode.unk4 = pos;
	setGoal(curNode);
}

void TAnimalBase::getRotationFlyToDir(JGeometry::TVec3<f32>* current_rot,
                                      const JGeometry::TVec3<f32>& target_diff,
                                      f32 speedX, f32 speedY)
{
	JGeometry::TVec3<f32> rot = MsGetRotFromZaxis(target_diff);
	rot.y                     = MsWrap<f32>(rot.y, 0.0f, 360.0f);

	f32 clampedDelta = JGeometry::TUtil<f32>::clamp(
	    MsAngleDiff(rot.y, current_rot->y), -speedY, speedY);

	current_rot->y += clampedDelta;
	current_rot->y = MsWrap<f32>(current_rot->y, 0.0f, 360.0f);

	CLBChaseSpeed(&current_rot->z,
	              MsClamp<f32>(30.0f * -clampedDelta, -45.0f, 45.0f),
	              0.1f * speedX);

	rot.x          = MsWrap<f32>(rot.x, -180.0f, 180.0f);
	current_rot->x = MsWrap<f32>(current_rot->x, -180.0f, 180.0f);
	CLBChaseGeneralConstantSpecifySpeed<f32>(&current_rot->x, rot.x,
	                                         0.1f * speedX);
}

// UNUSED (Size: 0x4a0 in MAP)
void TAnimalBase::flyToCurPathNode(f32 marchSpeed, f32 turnSpeed)
{
	JGeometry::TVec3<f32> diff = getCurrentTarget().getPoint();
	diff -= mPosition;

	f32 dist = diff.length();

	if (dist < 100.0f)
		return;

	if (dist <= 2.0f * calcMinimumTurnRadius(marchSpeed, turnSpeed))
		turnSpeed = calcTurnSpeedToReach(marchSpeed, 0.5f * dist);

	getRotationFlyToDir(&mRotation, diff, marchSpeed, turnSpeed);

	JGeometry::TQuat4<f32> quat = SMS_Eular2Quat(mRotation);
	JGeometry::TVec3<f32> velocity(0.0f, 0.0f, marchSpeed);
	quat.rotate(velocity);
	mPositionDelta = velocity;
}

// fabricated
// An acceleration changes a per-frame speed every frame, so it scales twice.
inline f32 getFrameAccel(f32 accel)
{
	f32 result = accel * SMSGetAnmFrameRate() * SMSGetAnmFrameRate();
	return result;
}

void TAnimalBase::execWalk(bool moving)
{
	TAnimalManagerBase* manager = (TAnimalManagerBase*)mManager;
	TAnimalSaveIndividual* save = manager->mAnimalSave;

	if (moving) {
		CLBChaseSpeed(&mMarchSpeed, getFrameSpeed(save->mSLMaxMarchSpeed.get()),
		              getFrameAccel(save->mSLMarchAccel.get()));
	} else {
		CLBChaseGeneralConstantSpecifySpeed<f32>(
		    &mMarchSpeed, 0.0f, getFrameAccel(save->mSLMarchDecrease.get()));
	}

	if (mMarchSpeed < 0.001f)
		mTurnSpeed = getFrameSpeed(save->mSLWaitTurnSpeed.get());
	else
		mTurnSpeed = getFrameSpeed(save->mSLWalkTurnSpeed.get());

	flyToCurPathNode(mMarchSpeed, mTurnSpeed);
}

// UNUSED (Size: 0x5c in MAP)
void TAnimalBase::animalWalkIn()
{
	mMActor->setBckFromIndex(0);
	mMarchSpeed                 = 0.0f;
	TAnimalManagerBase* manager = (TAnimalManagerBase*)mManager;
	TAnimalSaveIndividual* save = manager->mAnimalSave;
	setTurnSpeed(getFrameSpeed(save->mSLWalkTurnSpeed.get()));
}
