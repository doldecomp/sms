#include <Enemy/EnemyAttachment.hpp>
#include <Enemy/SmallEnemy.hpp>
#include <Enemy/Conductor.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/SharedParts.hpp>
#include <System/MarDirector.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <M3DUtil/MActor.hpp>
#include <Player/MarioAccess.hpp>
#include <Camera/Camera.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Map/MapCollisionData.hpp>
#include <Map/PollutionManager.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>

TEnemyAttachment::TEnemyAttachment(const char* name)
    : TSpineEnemy(name)
    , unk154(0)
    , unk158(0)
    , unk160(nullptr)
    , unk164(1.0f)
    , unk168(0)
{
}

void TEnemyAttachment::loadInit(TSpineEnemy* param_1, const char* param_2)
{
	unk160        = param_1;
	mMActorKeeper = new TMActorKeeper(unk160->getManager(), 1);
	mMActor       = mMActorKeeper->createMActor(param_2, 3);
}

void TEnemyAttachment::behaveToHitGround()
{
	unk168 = 1;
	offLiveFlag(LIVE_FLAG_AIRBORNE);
	mVelocity.x = 0.0f;
	mVelocity.y = -0.3f;
	mVelocity.z = 0.0f;
	rebirth();
}

void TEnemyAttachment::behaveToHitWall(const TBGCheckData*) { rebirth(); }

void TEnemyAttachment::forceKill()
{
	if (!mGroundPlane->isPool() && gpMap->isInArea(mPosition.x, mPosition.z))
		return;

	kill();

	if (unk160->checkLiveFlag(LIVE_FLAG_HIDDEN)) {
		unk160->kill();
		unk160->onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
	}
}

void TEnemyAttachment::recoverScale()
{
	if (mScaling.x < unk164) {
		VECScale(&mScaling, &mScaling, 2.0f);
	} else {
		mScaling.x = mScaling.y = mScaling.z = unk164;
	}
}

void TEnemyAttachment::bind()
{
	JGeometry::TVec3<f32> local_1C = mPosition;
	local_1C += mPositionDelta;
	local_1C += mVelocity;
	recoverScale();
	mVelocity.y -= getNowGravity();
	if (mVelocity.y < mVelocityMinY)
		mVelocity.y = mVelocityMinY;
	if (!unk168) {
		mGroundHeight = gpMap->checkGround(local_1C.x, local_1C.y + mHeadHeight,
		                                   local_1C.z, &mGroundPlane);
		mGroundHeight += 1.0f;
	}

	if (local_1C.y + mVelocity.y <= mGroundHeight)
		behaveToHitGround();
	else
		onLiveFlag(LIVE_FLAG_AIRBORNE);

	TBGWallCheckRecord local_48(local_1C.x, local_1C.y + mHeadHeight,
	                            local_1C.z, 2.0f * mBodyRadius, 1, 0);
	if (gpMap->isTouchedWallsAndMoveXZ(&local_48)) {
		const TBGCheckData* wall = local_48.getResultWall(0);
		behaveToHitWall(wall);
	}

	mPosition      = local_1C;
	mPositionDelta = local_1C - mPosition;

	setBehavior();
	forceKill();

	mPosition += mPositionDelta;
}

void TEnemyAttachment::rebirth()
{
	unk150 = 0;
	unk158 = 0;
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mVelocity.y = 0.0f;
}

void TEnemyAttachment::kill()
{
	unk150 = 0;
	unk158 = 0;
	onHitFilter(HIT_FILTER_NO_COLLISION);
}

void TEnemyAttachment::set()
{
	mPosition = unk160->getPosition();
	mRotation = unk160->getRotation();
}

void TEnemyAttachment::moveObject()
{
	if (unk150 == 1) {
		set();
#if !defined(VERSION_GMSJ01)
		setBehavior();
#endif
	} else {
		calcRideMomentum();
		sendMessage();
		bind();
		calcRidePos();
	}
}

void TEnemyAttachment::sendMessage()
{
	for (int i = 0; i < mColCount; ++i) {
		if (mCollisions[i]->isActorType(ACTOR_TYPE_MARIO)) {
			SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
			continue;
		}

		if (mCollisions[i] != unk160) {
			kill();
		}
	}
}

void TEnemyAttachment::calcRootMatrix()
{
	MsMtxSetXYZRPH(getMActor()->getModel()->getBaseTRMtx(), mPosition.x,
	               mPosition.y, mPosition.z, mRotation.x, mRotation.y,
	               mRotation.z);
	getMActor()->getModel()->setBaseScale(mScaling);
}

void TEnemyAttachment::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk150 == 0) {
		if (cue & CUE_CALC_ANIM)
			behaveToHost();
		return;
	}

	if (!SMSGetMarDirector()->isDemoModeNow()
	    && SMSGetMarDirector()->isTalkModeNow()) {
		performOnlyDraw(cue, graphics);
		return;
	}

	if (cue & CUE_MOVE)
		moveObject();

	if (cue & CUE_CALC_ANIM) {
		calcRootMatrix();
		getMActor()->calcAnm();
	}

	if (cue & CUE_CALC_VIEW)
		getMActor()->viewCalc();

	if (cue & CUE_ENTRY)
		getMActor()->entry();
}

void TEnemyPolluteModelManager::init(TLiveActor* param_1)
{
	unk18 = new TEnemyPolluteModel*[unk14];
}

void TEnemyPolluteModelManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM) {
		f32 farClip  = gpConductor->getCondParams().getEnemyFarClip();
		f32 nearClip = graphics->getNearPlane();
		f32 aspect   = gpCamera->mAspect;
		f32 fovy     = gpCamera->mFovy;
		f32 radius   = 100.0f;
		SetViewFrustumClipCheckPerspective(fovy, aspect, nearClip, farClip);

		for (int i = 0; i < unk14; ++i) {
			if (unk18[i]->unk5D) {
				if (ViewFrustumClipCheck(graphics, &unk18[i]->unk44, radius))
					unk18[i]->unk5C = false;
				else
					unk18[i]->unk5C = true;
			}
		}
	}

	for (int i = 0; i < unk14; ++i)
		unk18[i]->perform(cue, graphics);
}

void TEnemyPolluteModelManager::generatePolluteModel(
    JGeometry::TVec3<f32>& param_1, JGeometry::TVec3<f32>& param_2)
{
	TEnemyPolluteModel* model = unk18[unk10];

	model->generate(param_1, param_2);

	++unk10;
	if (unk10 >= unk14)
		unk10 = 0;
}

TEnemyPolluteModel::TEnemyPolluteModel(TLiveActor* param_1, int param_2,
                                       SDLModelData* param_3, const char* name)
    : JDrama::TViewObj(name)
    , unk5C(1)
    , unk5D(0)
{
	unk10 = new TSharedParts(param_1, param_2, param_3, 3);
}

void TEnemyPolluteModel::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (!unk5D || unk5C)
		return;

	if (cue & CUE_CALC_ANIM) {
		if (unk10->getMActor()->curAnmEndsNext()) {
			unk5D = false;
			return;
		}

		unk10->getMActor()->getModel()->setBaseTRMtx(unk14);
		unk10->getMActor()->getModel()->setBaseScale(unk50);
		unk10->getMActor()->calcAnm();
	}

	if (cue & CUE_ENTRY)
		gpPollution->stampModel(unk10->getMActor()->getModel());
}

void TEnemyPolluteModel::generate(JGeometry::TVec3<f32>& param_1,
                                  JGeometry::TVec3<f32>& param_2)
{
	const TBGCheckData* check;
	gpMap->checkGround(param_1, &check);
	if (check->isIllegalData() || check->isWaterSurface())
		return;

	unk44 = param_1;
	unk50 = param_2;

	TPosition3f TStack_58;
	TStack_58.translation(param_1.x, param_1.y, param_1.z);
	unk14.translation(param_1.x, param_1.y, param_1.z);
	unk10->getMActor()->getModel()->setBaseTRMtx(TStack_58);
	unk5D = true;
	unk5C = false;
	setAnm();
}
