#include <MoveBG/MapObjRailBlock.hpp>
#include <Map/MapCollisionManager.hpp>
#include <Map/MapCollisionEntry.hpp>
#include <Map/MapData.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <Player/MarioAccess.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/Conductor.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>

TRailMapObj::TRailMapObj(const char* name)
    : TMapObjBase(name)
    , unk138(nullptr)
    , unk13C(0)
    , unk140(0)
    , unk144(2.0f)
    , mRecycleState(RECYCLE_STATE_NORMAL)
    , mRecycleTimer(180)
    , unk14C(1)
{
}

void TRailMapObj::initGraphTracer(TGraphWeb* graph)
{
	unk138 = new TGraphTracer;

	unk138->unk0 = graph;
	if (!graph)
		return;

	if (graph->isDummy())
		return;

	unk138->setTo(graph->findNearestNodeIndex(mPosition, TRailNode::FLAG_ALL));
	if (graph->unk14 != nullptr) {
		JGeometry::TVec3<f32> splineStart = unk138->getCurrentPos();
		mPosition                         = splineStart;
		unk138->moveToShortestNext();
	}

	if (graph->getGraphNode(unk138->getCurGraphIndex()).getRailNode()->mFlags
	    & TRailNode::FLAG_START_PAUSED)
		onRailFlag(2);

	resetStep(unk144);
}

void TRailMapObj::resetStep(float param_1)
{
	JGeometry::TVec3<f32> point = unk138->getCurrentPos();
	unk13C                      = VECDistance(&point, &mPosition) / param_1;
}

BOOL TRailMapObj::moveToNextNode(float param_1)
{
	TGraphWeb* graph = unk138->getGraph();
	if (!graph || graph->isDummy())
		return false;

	if (unk138->getGraph()->getSplineRail() ? TRUE : FALSE) {

		BOOL result = unk138->traceSpline(unk138->calcSplineSpeed(param_1));
		JGeometry::TVec3<f32> local_1C;
		JGeometry::TVec3<f32> local_28;
		unk138->getGraph()->getSplineRail()->getPosAndRot(unk138->unk14,
		                                                  &local_1C, &local_28);
		local_1C.sub(mPosition);
		mPositionDelta.add(local_1C);

		mRotation = local_28;
		if (result)
			readRailFlag();
		if (unk13C > 0)
			--unk13C;
		return result;
	}

	JGeometry::TVec3<f32> local_34 = unk138->getCurrentPos();
	local_34.sub(mPosition);
	if (local_34.squared() < param_1 * param_1 * 2.0f || unk13C == 0) {
		readRailFlag();
		graph->getGraphNode(unk138->mCurrIdx).getPoint(&mPosition);
		return true;
	} else {
		VECNormalize(&local_34, &local_34);
		local_34.scale(param_1);
		mPositionDelta.add(local_34);
		if (unk13C > 0)
			--unk13C;
		return false;
	}
}

bool TRailMapObj::checkMarioRiding()
{
	const TBGCheckData* data = SMS_GetMarioGrPlane();
	if (!checkRailFlag(1)) {
		if (data && data->getActor() == this && SMS_IsMarioTouchGround4cm()) {
			u32 status = SMS_GetMarioStatus(SMS_GetMarioHitActor());
			if ((status & MARIO_STATUS_FLAG_UNK200)
			    && !(status & MARIO_STATUS_FLAG_CEILING_HANGING)) {
				onRailFlag(1);
				offRailFlag(2);
			}
		}
	} else {
		if (!data || data->getActor() != this || !SMS_IsMarioTouchGround4cm()) {
			offRailFlag(1);
		}
	}

	if (checkRailFlag(1))
		return true;
	else
		return false;
}

BOOL TRailMapObj::calcRecycle()
{
	switch (mRecycleState) {
	case RECYCLE_STATE_NORMAL:
		return false;
	case RECYCLE_STATE_RECOVERING:
		if (mRecycleTimer < 180) {
			++mRecycleTimer;
			return true;
		} else {
			mRecycleState = RECYCLE_STATE_NORMAL;
			mRecycleTimer = 180;
			unk14C        = 1;
			return false;
		}
	case RECYCLE_STATE_DISAPPEARING:
		if (mRecycleTimer > 0) {
			--mRecycleTimer;
			if (mRecycleTimer < 90) {
				int uVar2 = SMSGetMarDirector()->getMoveTickCount() / 4;
				if (uVar2 % 2 > 0)
					unk14C = 1;
				else
					unk14C = 0;
			} else {
				int uVar2 = SMSGetMarDirector()->getMoveTickCount() / 4;
				if (uVar2 % 4 > 0)
					unk14C = 1;
				else
					unk14C = 0;
			}
			return true;
		}
		resetPosition();
		return false;
	}

	return false;
}

void TRailMapObj::resetPosition()
{
	mPosition     = getInitialPosition();
	mRotation     = getInitialRotation();
	mRecycleState = RECYCLE_STATE_NORMAL;
	mRecycleTimer = 180;
	unk14C        = 1;
	unk138->setToNearest(mPosition);
	readRailFlag();
}

void TRailMapObj::initMapObj()
{
	TMapObjBase::initMapObj();
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mMActor->setLightType(LIGHT_TYPE_MAPOBJECT);
}

void TRailMapObj::load(JSUMemoryInputStream& stream)
{
	JDrama::TActor::load(stream);
	mIndividualName = stream.readString();
	char buffer[256];
	stream.readString(buffer, 256);
	mInitialPosition       = mPosition;
	mInitialRotation       = mRotation;
	mInitialScaling        = mScaling;
	TGraphWeb* graphByName = gpConductor->getGraphByName(buffer);
	initGraphTracer(graphByName);
	initMapObj();
	makeObjAppeared();
}

void TRailMapObj::setGroundCollision()
{
	if (!mMapCollisionManager)
		return;

	if (mRecycleTimer != 0
	    && (!checkMapObjFlag(MAP_OBJ_FLAG_MOVE_COLLISION_ON_CONTACT)
	        || mColCount != 0)) {
		TPosition3f mtx;
		mtx.set(getModel()->getAnmMtx(0));
		mMapCollisionManager->moveActiveCollisionMtx(mtx);
	}
}

u32 TRailMapObj::getShadowType() { return SHADOW_TYPE_SQUARE; }

void TRailMapObj::readRailFlag()
{
	TGraphNode& graphNode
	    = unk138->getGraph()->getGraphNode(unk138->getCurGraphIndex());

	if (graphNode.getRailNode()->mFlags & TRailNode::FLAG_STOP)
		onRailFlag(2);

	if ((graphNode.getRailNode()->mFlags & TRailNode::FLAG_RECYCLE)) {
		mRecycleTimer = 180;
		mRecycleState = RECYCLE_STATE_DISAPPEARING;
	}
}

void TRailMapObj::control()
{
	TMapObjBase::control();
	checkMarioRiding();
	if (!calcRecycle() && !checkRailFlag(2)) {
		if (moveToNextNode(getUnk144())) {
			readRailFlag();
			unk138->moveToShortestNext();
			resetStep(getUnk144());
		}
	}
}

void TRailMapObj::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if ((cue & CUE_ENTRY) && unk14C == 0)
		cue &= ~CUE_ENTRY;
	TMapObjBase::perform(cue, graphics);
}

TNormalLift::TNormalLift(const char* name)
    : TRailMapObj(name)
    , unk150(0)
    , unk152(0)
    , unk154(0.0f)
    , unk158(0)
{
	unk144 = 1.0f;
}

void TNormalLift::resetPosition()
{
	TRailMapObj::resetPosition();
	unk158 = 1;
}

void TNormalLift::load(JSUMemoryInputStream& stream)
{
	TRailMapObj::load(stream);

	stream >> unk154;
	if (unk154 > 0.0f && mMapCollisionManager) {
		TMapCollisionBase* col = mMapCollisionManager->getActiveCollision();
		col->setAllBGType(BG_TYPE_BOUNCE_ON_LANDING);
		col->setAllActor(this);
		col->setAllData(unk154);
	}
}

void TNormalLift::readRailFlag()
{
	TRailMapObj::readRailFlag();

	TGraphWeb* graph = unk138->getGraph();

	if (!graph)
		return;

	if (graph->isDummy())
		return;

	TGraphNode& node = graph->getGraphNode(unk138->getCurGraphIndex());
	if (node.getRailNode()->mFlags & TRailNode::FLAG_UNK800) {
		unk150 = node.getRailNode()->unkC;
	}
	if (node.getRailNode()->mFlags & TRailNode::FLAG_RECYCLE) {
		u16 roll = node.getRailNode()->mRoll;
		if (roll == 0xffff)
			roll = 0;
		unk152 = roll;
	}
}

void TNormalLift::initMapObj() { TRailMapObj::initMapObj(); }

void TNormalLift::control()
{
	TMapObjBase::control();
	checkMarioRiding();
	if (unk158 != 0 && unk152 != 0) {
		--unk152;
		if (unk152 == 0)
			unk158 = 0;
	} else {
		if (unk150 != 0) {
			--unk150;
		} else {
			bool stopped = checkRailFlag(2);
			if (!stopped && !calcRecycle()) {
				if (moveToNextNode(getUnk144())) {
					readRailFlag();
					unk138->moveToShortestNext();

					TGraphWeb* graph = unk138->getGraph();
					u16 yaw = graph->getGraphNode(unk138->getCurGraphIndex())
					              .getRailNode()
					              ->mYaw;
					if (yaw != 0xffff)
						unk144 = yaw * 0.01f;

					resetStep(getUnk144());
				}
			}
		}
	}
}

void TNormalLift::setGroundCollision()
{
	if (unk158 == 0 || unk152 == 0)
		TRailMapObj::setGroundCollision();
}

void TNormalLift::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk158 && unk152 && (cue & CUE_ENTRY))
		cue &= ~CUE_ENTRY;

	TRailMapObj::perform(cue, graphics);
}

TRailBlock::TRailBlock(const char* name)
    : TRailMapObj(name)
    , unk150(0.0f)
    , unk154(0.0f)
    , unk158(0.0f)
    , unk15C(0.0f, 0.0f, 0.0f)
    , unk168(0.0f, 0.0f, 0.0f)
{
	MTXIdentity(unk174);
}

void TRailBlock::initMapObj()
{
	TRailMapObj::initMapObj();
	onLiveFlag(LIVE_FLAG_FORCE_SHADOW);
	unk15C = mRotation;
	unk168 = mRotation;
}

Mtx* TRailBlock::getRootJointMtx() const
{
	return (Mtx*)getModel()->getBaseTRMtx();
}

void TRailBlock::calcRootMatrix()
{
	J3DModel* model = getModel();
	MtxPtr mtx      = model->getBaseTRMtx();
	MsMtxSetRotRPH(mtx, unk168.x, unk168.y, unk168.z);
	MTXConcat(mtx, unk174, mtx);
	mtx[0][3] = mPosition.x;
	mtx[1][3] = mPosition.y;
	mtx[2][3] = mPosition.z;
	model->setBaseScale(mScaling);
}

void TRailBlock::control()
{
	TMapObjBase::control();
	mDamageRadius = 300.0f;
	mDamageHeight = 50.0f;
	calcEntryRadius();

	checkMarioRiding();

	if (!calcRecycle() && !checkRailFlag(2)) {
		if (moveToNextNode(getUnk144())) {
			TGraphWeb* graph = unk138->getGraph();
			TGraphNode& node = graph->getGraphNode(unk138->getCurGraphIndex());
			if (node.checkFlag(TRailNode::FLAG_RECYCLE)) {
				mRecycleTimer = 180;
				mRecycleState = RECYCLE_STATE_DISAPPEARING;
			}

			unk138->moveToShortestNext();

			if (unk138->getCurrent().getRailNode()->mSpeed != 0xffff)
				unk144 = unk138->getCurrent().getRailNode()->mSpeed * 0.01f;

			resetStep(getUnk144());

			if (checkRailFlag(2)) {
				MTXIdentity(unk174);
				unk168.zero();
			} else {
				unk168 = unk15C;

				Mtx rotMtx;
				MsMtxSetRotRPH(rotMtx, unk168.x, unk168.y, unk168.z);
				MTXConcat(rotMtx, unk174, unk174);

				unk168.zero();

				JGeometry::TVec3<f32> xAxis;
				xAxis.x = unk174[0][0];
				xAxis.y = unk174[1][0];
				xAxis.z = unk174[2][0];

				JGeometry::TVec3<f32> yAxis;
				yAxis.x = unk174[0][1];
				yAxis.y = unk174[1][1];
				yAxis.z = unk174[2][1];

				JGeometry::TVec3<f32> zAxis;
				zAxis.x = unk174[0][2];
				zAxis.y = unk174[1][2];
				zAxis.z = unk174[2][2];

				PSVECNormalize(&xAxis, &xAxis);
				PSVECNormalize(&yAxis, &yAxis);
				PSVECNormalize(&zAxis, &zAxis);

				xAxis.x -= 1.0f;
				yAxis.y -= 1.0f;
				zAxis.z -= 1.0f;
				if (fabsf(xAxis.x) < 0.02f && fabsf(xAxis.y) < 0.02f
				    && fabsf(xAxis.z) < 0.02f && fabsf(yAxis.x) < 0.02f
				    && fabsf(yAxis.y) < 0.02f && fabsf(yAxis.z) < 0.02f
				    && fabsf(zAxis.x) < 0.02f && fabsf(zAxis.y) < 0.02f
				    && fabsf(zAxis.z) < 0.02f)
					MTXIdentity(unk174);
			}

			JGeometry::TVec3<f32> point;
			TGraphNode& rotateNode
			    = graph->getGraphNode(unk138->getCurGraphIndex());
			rotateNode.getPoint(&point);
			f32 distance        = VECDistance(&mPosition, &point);
			f32 speed           = unk144;
			f32 rotateStep      = distance / speed;
			TRailNode* railNode = rotateNode.getRailNode();
			unk15C.set<f32>(railNode->unkC, railNode->mYaw, railNode->mRoll);
			f32 diffX = MsAngleDiff(unk15C.x, unk168.x);
			unk150    = diffX / rotateStep;
			f32 diffY = MsAngleDiff(unk15C.y, unk168.y);
			unk154    = diffY / rotateStep;
			f32 diffZ = MsAngleDiff(unk15C.z, unk168.z);
			unk158    = diffZ / rotateStep;
		} else {
			mRotation.x += unk150;
			mRotation.y += unk154;
			mRotation.z += unk158;
			unk168.x += unk150;
			unk168.y += unk154;
			unk168.z += unk158;

			mRotation.x = MsWrap<f32>(mRotation.x, 0.0f, 360.0f);
			mRotation.y = MsWrap<f32>(mRotation.y, 0.0f, 360.0f);
			mRotation.z = MsWrap<f32>(mRotation.z, 0.0f, 360.0f);
		}
	}
}

TRollBlock::TRollBlock(const char* name)
    : TMapObjBase(name)
    , unk138(0.0f)
    , unk13C(0.0f)
{
}

void TRollBlock::load(JSUMemoryInputStream& stream)
{
	JDrama::TActor::load(stream);
	mIndividualName = stream.readString();
	s32 local_18;
	stream >> local_18;
	unk13C = local_18 * 0.01f;
	initMapObj();
	makeObjAppeared();
}

void TRollBlock::setGroundCollision()
{
	if (mMapCollisionManager == nullptr)
		return;

	MtxPtr mtx = getModel()->getAnmMtx(0);
	mMapCollisionManager->moveActiveCollisionMtx(mtx);
}

Mtx* TRollBlock::getRootJointMtx() const
{
	return (Mtx*)getModel()->getAnmMtx(0);
}

void TRollBlock::calcRootMatrix()
{
	J3DModel* model = getModel();
	f32 bottom      = mPosition.y - getObjCollisionHeightOffset();
#ifdef VERSION_GMSP01
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, bottom, mPosition.z,
	               mInitialRotation.x, mInitialRotation.y, mInitialRotation.z);
#else
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, bottom, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
#endif
	model->setBaseScale(mScaling);

	Mtx rot;
	MsMtxSetRotZ(rot, unk138);
	MTXConcat(model->getBaseTRMtx(), rot, model->getBaseTRMtx());
}

void TRollBlock::control()
{
	TMapObjBase::control();
	unk138 += unk13C;
	f32 angle = unk138;
	while (angle >= 360.0f)
		angle -= 360.0f;
	while (angle < 0.0f)
		angle += 360.0f;
	unk138 = angle;
}

TWoodBlock::TWoodBlock(const char* name)
    : TNormalLift(name)
{
	unk164.r = 0;
	unk164.g = 0;
	unk164.b = 0;
	unk164.a = 0;

	unk15C = unk164;
}

BOOL TWoodBlock::calcRecycle()
{
	switch (mRecycleState) {
	case RECYCLE_STATE_NORMAL:
		unk14C = 1;
		unk164 = unk15C;
		return false;
	case RECYCLE_STATE_RECOVERING:
		if (mRecycleTimer < 180) {
			++mRecycleTimer;
			unk164 = unk15C;
			return true;
		} else {
			mRecycleState = RECYCLE_STATE_NORMAL;
			mRecycleTimer = 180;
			unk14C        = 1;
			return false;
		}
	case RECYCLE_STATE_DISAPPEARING:
		if (mRecycleTimer > 0) {
			--mRecycleTimer;
			f32 mult = mRecycleTimer / 180.0f;
			unk164.r = (int)(unk15C.r * mult) & 0xff;
			unk164.g = (int)(unk15C.g * mult) & 0xff;
			unk164.b = (int)(unk15C.b * mult) & 0xff;
			unk164.a = (int)(unk15C.a * mult) & 0xff;
			unk14C   = 1;
			return true;
		}
		if (JPABaseEmitter* emitter = gpMarioParticleManager->emit(
		        PARTICLE_MS_EX_CUBE_DISA, &mPosition, 0, nullptr)) {
			f32 scale = (mScaling.x + mScaling.y + mScaling.z) / 3.0f;
			Vec effectScale;
			effectScale.x = effectScale.y = effectScale.z = scale;
			emitter->setGlobalDynamicsScale(effectScale);
			effectScale.x = effectScale.y = 1.0f;
			effectScale.z                 = 0.0f;
			emitter->setGlobalParticleScale(effectScale);
		}
		resetPosition();
		unk164 = unk15C;
		return 0;
	}

	return 0;
}

void TWoodBlock::load(JSUMemoryInputStream& stream)
{
	TNormalLift::load(stream);

	s32 local_20, local_24, local_28, local_2C;
	stream >> local_20 >> local_24 >> local_28 >> local_2C;
	unk164.r = local_20 & 0xff;
	unk164.g = local_24 & 0xff;
	unk164.b = local_28 & 0xff;
	unk164.a = 0xFF;
	unk15C   = unk164;
	SMS_InitPacket_OneTevColor(getModel(), 0, GX_TEVREG0, &unk164);
}
