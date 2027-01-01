#include <Enemy/BossPakkun.hpp>
#include <Enemy/AreaCylinder.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/Graph.hpp>
#include <Enemy/NameKuri.hpp>
#include <Enemy/Walker.hpp>
#include <Camera/cameralib.hpp>
#include <Camera/CameraShake.hpp>
#include <GC2D/GCConsole2.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JMath.hpp>
#include <Map/Map.hpp>
#include <Map/MapCollisionManager.hpp>
#include <Map/MapData.hpp>
#include <Map/PollutionManager.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/MActorData.hpp>
#include <MoveBG/ItemManager.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <MSound/MSModBgm.hpp>
#include <Player/ModelWaterManager.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/Mario.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/Strategy.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <System/TargetArrow.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <stdlib.h>

static const char* bosspakkun_bastable[] = {
	nullptr,
	nullptr,
	"/scene/bosspakkun/bas/bosspaku_ball_end.bas",
	"/scene/bosspakkun/bas/bosspaku_down.bas",
	"/scene/bosspakkun/bas/bosspaku_down_end.bas",
	nullptr,
	"/scene/bosspakkun/bas/bosspaku_down_loop.bas",
	nullptr,
	"/scene/bosspakkun/bas/bosspaku_fall_end.bas",
	nullptr,
	"/scene/bosspakkun/bas/bosspaku_fall_start.bas",
	"/scene/bosspakkun/bas/bosspaku_fly.bas",
	"/scene/bosspakkun/bas/bosspaku_fly_pollut.bas",
	"/scene/bosspakkun/bas/bosspaku_fly_start.bas",
	"/scene/bosspakkun/bas/bosspaku_getup.bas",
	"/scene/bosspakkun/bas/bosspaku_head.bas",
	"/scene/bosspakkun/bas/bosspaku_hovering.bas",
	"/scene/bosspakkun/bas/bosspaku_jump_reaction.bas",
	"/scene/bosspakkun/bas/bosspaku_land.bas",
	"/scene/bosspakkun/bas/bosspaku_panpan.bas",
	"/scene/bosspakkun/bas/bosspaku_pollut_end.bas",
	"/scene/bosspakkun/bas/bosspaku_pollut_start.bas",
	"/scene/bosspakkun/bas/bosspaku_return.bas",
	"/scene/bosspakkun/bas/bosspaku_sleep.bas",
	"/scene/bosspakkun/bas/bosspaku_tornado.bas",
	nullptr,
	"/scene/bosspakkun/bas/bosspaku_water_hit.bas",
	nullptr,
	nullptr,
	nullptr,
};

// fabricated
static inline JGeometry::TVec3<f32> fromPolar(s16 angle, f32 radius)
{
	return JGeometry::TVec3<f32>(radius * JMASSin(angle), 0.0f,
	                             radius * JMASCos(angle));
}

TBossPakkunParams::TBossPakkunParams(const char* path)
    : TSpineEnemyParams(path)
    , PARAM_INIT(mSLWaitFrameStg0, 400)
    , PARAM_INIT(mSLWaterMarkLimit, 600)
    , PARAM_INIT(mSLSwingLength, 600.0f)
    , PARAM_INIT(mSLPollBallStampScale, 1.0f)
    , PARAM_INIT(mSLTumbleTime, 2400)
    , PARAM_INIT(mSLAnmBlendTime0, 60)
    , PARAM_INIT(mSLFlySpeed, 5.0f)
    , PARAM_INIT(mSLPivotSpeed, 0.7f)
    , PARAM_INIT(mSLPivotSpeedAware, 1.5f)
    , PARAM_INIT(mSLVomitAnmRate, 0.6f)
    , PARAM_INIT(mSLHeadHomingLimit, 30.0f)
    , PARAM_INIT(mSLDamageAngle, 180.0f)
    , PARAM_INIT(mSLTornadoProp, 0.4f)
    , PARAM_INIT(mSLTornadoSpeed, 2.0f)
    , PARAM_INIT(mSLTornadoRollSpeed, 0.06f)
    , PARAM_INIT(mSLTornadoMoveInit, 10000.0f)
    , PARAM_INIT(mSLTornadoMoveInc, 1.0f)
    , PARAM_INIT(mSLTornadoMoveLimit, 10720.0f)
    , PARAM_INIT(mSLWaterHitTimer, 20)
    , PARAM_INIT(mSLHoverTimer, 1200)
    , PARAM_INIT(mSLPollBallRange, 10000.0f)
    , PARAM_INIT(mSLPollBallSpeed, 20.0f)
    , PARAM_INIT(mSLPollBallFront, 1000.0f)
{
	TParams::load(mPrmPath);
}

TBPPolDrop::TBPPolDrop(TBossPakkun* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
    , unk78(nullptr)
    , unk7C(nullptr)
    , unk80(0)
    , unk84(0)
    , unk88(0.0f)
{
	unk6C.zero();
	initHitActor(ACTOR_TYPE_BOSS_PAKKUN, 1, HIT_CATEGORY_PLAYER, 0.0f, 0.0f,
	             100.0f, 200.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);
}

void TBPPolDrop::drop()
{
	unk80 = 2;
	unk6C.zero();
	unk7C->setBck("pollut_ball_stamp");
	gpMarioParticleManager->emit(PARTICLE_MS_OSENDAN, &mPosition, 0, nullptr);
	SMSGetMSound()->startSoundActor(MSD_SE_BS_BSPAKU_POLLUT_GND, &mPosition, 0,
	                                nullptr, 0, 4);
	mOwner->rumblePad(2, mPosition);
}

void TBPPolDrop::move()
{
	if (unk80 == 0) {
		onHitFilter(HIT_FILTER_NO_COLLISION);
		return;
	}

	JGeometry::TVec3<f32> nextPosition = mPosition;
	nextPosition += unk6C;

	if (unk80 == 1) {
		if (unk78->curAnmEndsNext())
			unk78->setBck("pollut_ball");

		unk6C.y -= 0.1f;
		if (unk84 >= 60 || mOwner->is2ndFightNow()) {
			const TBGCheckData* ground;
			f32 groundHeight = gpMap->checkGround(nextPosition.x, mPosition.y,
			                                      nextPosition.z, &ground);
			groundHeight += 1.0f;
			if (ground->isIllegalData())
				groundHeight = unk88;
			unk88 = groundHeight;

			if (nextPosition.y < groundHeight) {
				drop();
				nextPosition.y = groundHeight;
				onHitFilter(HIT_FILTER_NO_COLLISION);
				return;
			}

			offHitFilter(HIT_FILTER_NO_COLLISION);
			if (gpMap->isTouchedOneWallAndMoveXZ(
			        &nextPosition.x, nextPosition.y, &nextPosition.z, 80.0f))
				unk80 = 0;

			SMSGetMSound()->startSoundActorWithInfo(
			    MSD_SE_BS_BSPAKU_POLLUT_IMI, &mPosition, nullptr, -unk6C.y, 0,
			    0, nullptr, 0, 4);
			SMSGetMSound()->startSoundActorWithInfo(
			    MSD_SE_BS_BSPAKU_POLLUT_FLY, &mPosition, nullptr, -unk6C.y, 0,
			    0, nullptr, 0, 4);
		}
	} else if (unk80 == 2) {
		BOOL landingEnds = unk7C->curAnmEndsNext();
		if (landingEnds)
			unk80 = 0;
	}

	mPosition = nextPosition;
}

void TBPPolDrop::launch(const JGeometry::TVec3<f32>& position,
                        const JGeometry::TVec3<f32>& velocity)
{
	unk6C     = velocity;
	mPosition = position;
	mScaling.set(1.0f, 1.0f, 1.0f);
	mRotation.zero();
	unk80 = 1;
	unk84 = 0;
	unk78->setBck("pollut_ball");
	unk78->setBtk("pollut_ball_01");
	unk78->setBtk("pollut_ball_02");
	unk88 = position.y;
}

void TBPPolDrop::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk80 == 0)
		return;

	if (cue & CUE_MOVE) {
		move();
		++unk84;
	}

	if (cue & CUE_MOVE) {
		for (s32 i = 0; i < mColCount; ++i) {
			THitActor* collision = mCollisions[i];
			if (!collision->isActorType(ACTOR_TYPE_MARIO))
				continue;

			collision->receiveMessage(this, HIT_MESSAGE_ATTACK);
			mOwner->rumblePad(2, mPosition);
			if (SMS_IsMarioTouchGround4cm())
				unk80 = 2;
			else
				unk80 = 0;
		}
	}

	if (cue & CUE_CALC_ANIM) {
		MtxPtr mtx = unk78->getModel()->getBaseTRMtx();
		MTXIdentity(mtx);
		mtx[0][3] = mPosition.x;
		mtx[1][3] = mPosition.y;
		mtx[2][3] = mPosition.z;
		unk78->getModel()->setBaseScale(mScaling);

		if (unk80 == 2) {
			f32 scale
			    = mOwner->getBossPakkunParams()->mSLPollBallStampScale.get();
			JGeometry::TVec3<f32> stampScale(scale, scale, scale);
			unk7C->getModel()->setBaseScale(stampScale);
			unk7C->getModel()->setBaseTRMtx(mtx);
		}
	}

	if (unk80 == 1) {
		unk78->perform(cue, graphics);

		if (cue & CUE_CALC_VIEW) {
			TCircleShadowRequest request;
			request.mPosition = mPosition;
			request.mRadiusX = request.mRadiusZ = 400.0f;
			request.mRotationY                  = 0.0f;
			request.mShadowType                 = SHADOW_TYPE_CIRCLE;
			gpBindShadowManager->request(request, 0);
		}
	}

	if (unk80 == 2) {
		if (cue & CUE_CALC_ANIM)
			unk7C->calcAnm();
		if (cue & CUE_ENTRY)
			gpPollution->stampModel(unk7C->getModel());
	}
}

TBPVomit::TBPVomit(TBossPakkun* owner, const char* name)
    : JDrama::TViewObj(name)
    , mOwner(owner)
    , unk14(nullptr)
    , unk18(nullptr)
{
}

void TBPVomit::vomit()
{
	unk14->setBckFromIndex(0);
	unk18->setBckFromIndex(1);

	MtxPtr mtx = mOwner->getModel()->getBaseTRMtx();
	unk14->getModel()->setBaseTRMtx(mtx);
	unk14->getModel()->setBaseScale(mOwner->mScaling);
	unk18->getModel()->setBaseTRMtx(mtx);
	unk18->getModel()->setBaseScale(mOwner->mScaling);
}

// TODO: 4 bytes more than the 0x3C in the map
void TBPVomit::vomitFinished()
{
	unk14->setBckFromIndex(-1);
	unk18->setBckFromIndex(-1);
}

void TBPVomit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (unk14->getCurAnmIdx(ANM_TYPE_BCK) < 0)
		return;

	if (cue & CUE_CALC_ANIM && unk14->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		vomitFinished();
		return;
	}

	if (cue & CUE_CALC_ANIM)
		unk18->calcAnm();

	if (cue & CUE_ENTRY)
		gpPollution->stampModel(unk18->getModel());

	unk14->perform(cue, graphics);
}

TBPTornado::TBPTornado(TBossPakkun* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
    , unk94(0.0f)
    , unk98(0)
{
	mActor = mOwner->getActorKeeper()->createMActor("trunade.bmd", 0);
	initHitActor(ACTOR_TYPE_BOSS_PAKKUN_ATTACK, 5,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_WATER, 150.0f, 600.0f,
	             100.0f, 600.0f);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mActor->setBtkFromIndex(2);
	mActor->setBckFromIndex(29);
	mActor->setBrkFromIndex(1);
	mScaling.set(2.0f, 2.0f, 2.0f);
}

void TBPTornado::vanish()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	unk98 = 2;

	J3DFrameCtrl* frameCtrl = mActor->getFrameCtrl(ANM_TYPE_BRK);
	frameCtrl->setFrame(0.0f);
	frameCtrl->setRate(SMSGetAnmFrameRate());
}

void TBPTornado::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);

	if (mOwner->checkLiveFlag(LIVE_FLAG_DEAD))
		return;
	if (unk98 == 0)
		return;

	if (cue & CUE_MOVE) {
		if (unk98 == 2) {
			mPosition += unk88;
			if (mActor->curAnmEndsNext(ANM_TYPE_BRK, nullptr)) {
				unk98 = 0;
				return;
			}
		} else {
			unk94 += mOwner->getBossPakkunParams()->mSLTornadoMoveInc.get();
			if (unk94
			    > mOwner->getBossPakkunParams()->mSLTornadoMoveLimit.get()) {
				vanish();
				return;
			}

			f32 angle = 360.0f - static_cast<s32>(unk94) % 360;
			f32 radius
			    = unk94
			      * mOwner->getBossPakkunParams()->mSLTornadoRollSpeed.get();
			JGeometry::TVec3<f32> direction = unk70;
			direction -= unk7C;
			if (PSVECMag(&direction) < 100.0f) {
				vanish();
				return;
			}

			PSVECNormalize(&direction, &direction);
			direction *= mOwner->getBossPakkunParams()->mSLTornadoSpeed.get();
			unk7C += direction;

			s32 shortAngle = DEG2SHORTANGLE(angle);
			JGeometry::TVec3<f32> nextPosition(
			    unk7C.x + radius * JMASCos(shortAngle), unk7C.y,
			    unk7C.z + radius * JMASSin(shortAngle));

			const TBGCheckData* ground;
			f32 groundHeight
			    = gpMap->checkGround(nextPosition.x, nextPosition.y + 200.0f,
			                         nextPosition.z, &ground);
			if (!ground->isIllegalData())
				nextPosition.y = groundHeight;

			if (gpMap->isTouchedOneWallAndMoveXZ(
			        &nextPosition.x, nextPosition.y, &nextPosition.z, 80.0f))
				vanish();

			unk88 = nextPosition;
			unk88.sub(mPosition);
			mPosition = nextPosition;

			for (s32 i = 0; i < mColCount; ++i) {
				if (!mCollisions[i]->isActorType(ACTOR_TYPE_MARIO))
					continue;

				static const JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
				SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
				SMS_SendMessageToMario(this, HIT_MESSAGE_THROWN);
				SMS_ThrowMario(up, 100.0f);
				vanish();
			}
		}
	}

	if (cue & CUE_CALC_ANIM) {
		J3DModel* model = mActor->getModel();
		MtxPtr mtx      = model->getBaseTRMtx();
		MTXIdentity(mtx);
		mtx[0][3] = mPosition.x;
		mtx[1][3] = mPosition.y;
		mtx[2][3] = mPosition.z;
		model->setBaseScale(mScaling);
	}

	if (cue & CUE_CALC_ANIM) {
		MtxPtr mtx              = mActor->getModel()->getBaseTRMtx();
		JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_ROCK, mtx, 1, this);
		if (emitter)
			emitter->setGlobalScale(mScaling);

		emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_SMOKE, mtx, 1, (u8*)this + 1);
		if (emitter)
			emitter->setGlobalScale(mScaling);

		emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_WEED, mtx, 1, (u8*)this + 2);
		if (emitter)
			emitter->setGlobalScale(mScaling);
	}

	if (cue & CUE_CALC_ANIM) {
		JGeometry::TVec3<f32> toMario = mPosition;
		toMario -= SMS_GetMarioPos();
		SMSGetMSound()->startSoundActorWithInfo(
		    MSD_SE_BS_BSPAKU_TORNADO, &mPosition, nullptr, toMario.length(), 0,
		    0, nullptr, 0, 4);
	}

	mActor->perform(cue, graphics);
}

void TBPTornado::launch(const JGeometry::TVec3<f32>& target)
{
	unk98     = 1;
	unk70     = target;
	mPosition = mOwner->mPosition;
	unk7C     = mOwner->mPosition;
	unk94     = mOwner->getBossPakkunParams()->mSLTornadoMoveInit.get();
	offHitFilter(HIT_FILTER_NO_COLLISION);

	J3DFrameCtrl* frameCtrl = mActor->getFrameCtrl(ANM_TYPE_BRK);
	frameCtrl->setFrame(0.0f);
	frameCtrl->setRate(0.0f);
}

TBPHeadHit::TBPHeadHit(TBossPakkun* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
{
	initHitActor(ACTOR_TYPE_BOSS_PAKKUN_ATTACK, 5,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_WATER, 300.0f, 500.0f,
	             300.0f, 500.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TBPHeadHit::receiveMessage(THitActor* sender, u32 message)
{
	if (mOwner->getLatestNerve() == &TNerveBPSleep::theNerve())
		return mOwner->receiveMessage(sender, message);

	if (mOwner->getWeakPoint() == TBossPakkun::WEAK_POINT_FLY
	    && (sender->getActorType() == ACTOR_TYPE_POPO
	        || sender->getActorType() == ACTOR_TYPE_WATER)) {
		mOwner->gotFlyingDamage();
		return true;
	}

	if (mOwner->getWeakPoint() != TBossPakkun::WEAK_POINT_MOUTH) {
		mOwner->showFlyMessage();
		if (sender->getActorType() == ACTOR_TYPE_WATER)
			return true;
		return false;
	}

	if (sender->getActorType() == ACTOR_TYPE_WATER
	    && message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		JGeometry::TVec3<f32> toMario = SMS_GetMarioPos();
		toMario -= mPosition;

		f32 angle = MsWrap(MsGetRotFromZaxisY(toMario), 0.0f, 360.0f);
		angle = MsAngleDiff(MsGetRotFromZaxisY(toMario), mOwner->mRotation.y);
		f32 damageAngle = mOwner->getBossPakkunParams()->mSLDamageAngle.get();
		if (fabsf(angle) < 0.5f * damageAngle)
			mOwner->gotWaterDamage();

		return true;
	}

	return true;
}

void TBPHeadHit::throwActor(THitActor* actor)
{
	if (actor->getActorType() != ACTOR_TYPE_MARIO)
		return;
	if (!mOwner->getMActor()->checkCurBckFromIndex(15))
		return;

	static JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
	JGeometry::TVec3<f32> direction = mOwner->mPosition;
	direction -= actor->mPosition;
	if (direction.isZero())
		direction.set(0.0f, 0.0f, 1.0f);
	else
		PSVECNormalize(&direction, &direction);

	JGeometry::TVec3<f32> perpendicular;
	perpendicular.cross2(up, direction);
	if (perpendicular.isZero())
		perpendicular.set(1.0f, 0.0f, 0.0f);
	else
		PSVECNormalize(&perpendicular, &perpendicular);

	perpendicular *= 2.0f;
	perpendicular += up;
	SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
	SMS_SendMessageToMario(this, HIT_MESSAGE_THROWN);
	SMS_ThrowMario(perpendicular, 100.0f);
}

void TBPHeadHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if ((cue & CUE_MOVE)
	    && mOwner->getWeakPoint() != TBossPakkun::WEAK_POINT_NAVEL) {
		for (int i = 0; i < mColCount; ++i) {
			THitActor* actor = mCollisions[i];
			if (actor->isActorType(ACTOR_TYPE_MARIO))
				throwActor(actor);
		}
	}

	if (cue & CUE_CALC_ANIM)
		mOwner->getJointTransByIndex(1, &mPosition);

	THitActor::perform(cue, graphics);
}

TBPNavel::TBPNavel(TBossPakkun* owner, const char* name)
    : THitActor(name)
    , mOwner(owner)
{
	initHitActor(ACTOR_TYPE_BOSS_PAKKUN_HEAD, 1, HIT_CATEGORY_PLAYER, 200.0f,
	             300.0f, 200.0f, 300.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TBPNavel::receiveMessage(THitActor* sender, u32 message)
{
	if (mOwner->getLatestNerve() == &TNerveBPSleep::theNerve())
		return mOwner->receiveMessage(sender, message);

	if (sender->getActorType() == ACTOR_TYPE_WATER)
		return false;

	if (mOwner->getWeakPoint() != TBossPakkun::WEAK_POINT_NAVEL)
		return true;

	if (sender->getActorType() == ACTOR_TYPE_MARIO) {
		if (message == HIT_MESSAGE_HIP_DROP)
			mOwner->gotHipDropDamage();
		else if (message == HIT_MESSAGE_TRAMPLE)
			mOwner->gotTrampleDamage();
	}

	return true;
}

void TBPNavel::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM)
		mOwner->getJointTransByIndex(6, &mPosition);

	THitActor::perform(cue, graphics);
}

TBossPakkunMtxCalc::TBossPakkunMtxCalc(TBossPakkun* owner)
    : M3UMtxCalcSIAnmBlendQuat(true)
    , mOwner(owner)
{
}

void TBossPakkunMtxCalc::calcBellyScale(u16 jointIndex)
{
	if (jointIndex != 4 && jointIndex != 36)
		return;

	Mtx scaleMtx;
	f32 progress;
	if (mOwner->unk17C != 0) {
		progress = static_cast<f32>(mOwner->unk1B8) / 50.0f;
	} else {
		s32 limit = mOwner->getBossPakkunParams()->mSLWaterMarkLimit.get();
		s32 mark  = MsMin(mOwner->unk178, limit);
		progress  = static_cast<f32>(mark) / static_cast<f32>(limit);
	}

	f32 blend = JMAHermiteInterpolation(progress, 0.0f, 0.0f, 10.0f, 1.0f, 1.0f,
	                                    0.0f);
	MtxPtr jointMtx = mOwner->getModel()->getAnmMtx(jointIndex);

	if (jointIndex == 36) {
		static JGeometry::TVec3<f32> goal(1.4f, 1.4f, 1.6f);
		static JGeometry::TVec3<f32> start(1.0f, 0.8f, 0.8f);
		JGeometry::TVec3<f32> scale;
		scale.x = blend * (goal.x - start.x) + start.x;
		scale.y = blend * (goal.y - start.y) + start.y;
		scale.z = blend * (goal.z - start.z) + start.z;
		MTXScale(scaleMtx, scale.x, scale.y, scale.z);
	} else {
		static JGeometry::TVec3<f32> goal(1.3f, 1.7f, 1.7f);
		static JGeometry::TVec3<f32> start(1.0f, 0.9f, 0.9f);
		JGeometry::TVec3<f32> scale;
		scale.x = blend * (goal.x - start.x) + start.x;
		scale.y = blend * (goal.y - start.y) + start.y;
		scale.z = blend * (goal.z - start.z) + start.z;
		MTXScale(scaleMtx, scale.x, scale.y, scale.z);
	}

	MTXConcat(jointMtx, scaleMtx, jointMtx);
	MTXCopy(jointMtx, J3DSys::mCurrentMtx);
}

void TBossPakkunMtxCalc::calcHeadDir(u16 jointIndex)
{
	if (jointIndex != 18)
		return;

	MtxPtr headMtx    = mOwner->getModel()->getAnmMtx(jointIndex);
	TPosition3f* head = (TPosition3f*)headMtx;
	JGeometry::TVec3<f32> headPos;
	headPos.x = head->ref(0, 3);
	headPos.y = head->ref(1, 3);
	headPos.z = head->ref(2, 3);

	JGeometry::TVec3<f32> toMario = SMS_GetMarioPos();
	JGeometry::TVec3<f32> headAxis;
	head->getYDir(headAxis);
	toMario -= headPos;

	f32 headRotation = mOwner->unk184;
	f32 headAngle    = MsGetRotFromZaxisY(headAxis);
	f32 desiredAngle;
	if (mOwner->getMActor()->checkCurBckFromIndex(25)) {
		desiredAngle
		    = MsWrap(headRotation + MsGetRotFromZaxisY(toMario), 0.0f, 360.0f);
	} else {
		desiredAngle = headAngle;
	}

	f32 delta = MsAngleDiff(desiredAngle, headAngle);
	f32 limit = mOwner->getBossPakkunParams()->mSLHeadHomingLimit.get();

	if (delta > 0.0f)
		delta = MsMin(delta, limit);
	else
		delta = MsMax(delta, -limit);

	f32 turn = MsAngleDiff(delta, headRotation);
	if (turn > 0.0f)
		turn = MsMin(turn, 1.0f);
	else
		turn = MsMax(turn, -1.0f);

	headRotation += turn;
	mOwner->unk184 = headRotation;

	Mtx rotation;
	MsMtxSetRotX(rotation, headRotation);

	MTXConcat(headMtx, rotation, headMtx);
	MTXConcat(J3DSys::mCurrentMtx, rotation, J3DSys::mCurrentMtx);
}

void TBossPakkunMtxCalc::joinAnm(int index)
{
	M3UMtxCalcSIAnmBlendQuat::joinAnm(
	    mOwner->getActorKeeper()->getMActorAnmData()->mBckAnms->getAnmPtr(
	        index));
}

void TBossPakkunMtxCalc::setAnm(int index)
{
	J3DAnmTransformKey* anm = mOwner->getActorKeeper()
	                              ->getMActorAnmData()
	                              ->getBckAnmData()
	                              ->getAnmPtr(index);

	mNewAnm           = anm;
	mOldAnm           = nullptr;
	mMotionBlendRatio = 0.0f;
}

void TBossPakkunMtxCalc::calc(u16 jointIndex)
{
	M3UMtxCalcSIAnmBlendQuat::calc(jointIndex);
	calcBellyScale(jointIndex);
	calcHeadDir(jointIndex);
}

TBossPakkun::TBossPakkun(const char* name)
    : TSpineEnemy(name)
    , unk154(0.0f)
    , mPolDrop(nullptr)
    , mVomit(nullptr)
    , mTornado(nullptr)
    , mHeadHit(nullptr)
    , mNavel(nullptr)
    , mWeakPoint(WEAK_POINT_NONE)
    , unk170(0)
    , unk174(0)
    , unk178(0)
    , unk17C(0)
    , unk180(nullptr)
    , unk184(0.0f)
    , unk188(nullptr)
    , unk18C(nullptr)
    , unk190(0)
    , unk1B8(0)
    , unk1BC(0)
    , unk1C0(0)
#if defined(VERSION_GMSJ01)
    , unk1C4(0)
#else
    , unk1C4(1)
#endif
    , unk1CC(0)
{
	offLiveFlag(LIVE_FLAG_ENABLE_CLIPPING);
	mBinder = new TWalker;
}

void TBossPakkun::init(TLiveManager* manager)
{
	mManager = manager;
	mManager->manageActor(this);

	mMActorKeeper = new TMActorKeeper(mManager, 7);
	mMActor       = mMActorKeeper->createMActor("bosspaku_model.bmd", 0);

	if (static_cast<TBossPakkunManager*>(mManager)->unk54 == 0) {
		unk180 = mMActorKeeper->createMActor("bosspaku_end.bmd", 0);
		unk180->setBckFromIndex(7);
		unk180->setBrkFromIndex(0);
	}

	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	initHitActor(ACTOR_TYPE_BOSS_PAKKUN, 1, HIT_CATEGORY_PLAYER, 80.0f, 300.0f,
	             80.0f, 300.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);

	if (static_cast<TBossPakkunManager*>(mManager)->unk54 == 0) {
		mHeadHit = new TBPHeadHit(this, "ボスパックン頭部");
		mNavel   = new TBPNavel(this, "ボスパックンへそ");
		group->getChildren().push_back(mHeadHit);
		group->getChildren().push_back(mNavel);

		mMapCollisionManager
		    = new TMapCollisionManager(1, "/scene/bosspakkun", this);
		mMapCollisionManager->init("col_body.col", 1, nullptr);

		mMapCollisionManager->setUpActiveCollisionTRS(mPosition, mRotation,
		                                              mScaling);

		mMtxCalc = new TBossPakkunMtxCalc(this);
		mMActor->setBckMtxCalc(mMtxCalc);
		mMActor->calc();
	}

	if (static_cast<TBossPakkunManager*>(mManager)->unk54 != 0) {
		mSpine->initWith(&TNerveBPWaitL::theNerve());
	} else if (SMSGetMarDirector()->getCurrentStage() == 0x37) {
		mSpine->initWith(&TNerveBPFall::theNerve());
	} else if (SMSGetMarDirector()->getCurrentScenario() == 4) {
		mSpine->initWith(&TNerveBPSleep::theNerve());
	} else {
		mSpine->initWith(&TNerveBPWait::theNerve());
	}

	mPolDrop = new TBPPolDrop(this);
	mPolDrop->setMActors(
	    getActorKeeper()->createMActor("pollut_ball.bmd", 0),
	    getActorKeeper()->createMActor("pollut_ball_stamp.bmd", 0));

	const ResTIMG* res = static_cast<const ResTIMG*>(
	    JKRFileLoader::getGlbResource("/scene/map/pollution/H_ma_rak.bti"));
	if (res != nullptr) {
		SMS_ChangeTextureAll(mPolDrop->unk78->getModel()->getModelData(),
		                     "M_dummy", *res);
	}

	if (static_cast<TBossPakkunManager*>(mManager)->unk54 == 0) {
		mVomit = new TBPVomit(this);
		mVomit->setMActors(
		    getActorKeeper()->createMActor("bosspakuPollut.bmd", 0),
		    getActorKeeper()->createMActor("bosspakuPollut_white.bmd", 0));

		mTornado = new TBPTornado(this, "<TBPTornado>");
		group->getChildren().push_back(mTornado);

		unk18C = new TWaterEmitInfo("/enemy/bosspakuwater.prm");
	}

	initAnmSound();
	onLiveFlag(LIVE_FLAG_FORCE_SHADOW);
	mScaledBodyRadius = 400.0f;

	unk124->setGraph(gpConductor->getGraphByName("bosspakkun"));
	if (unk124->getGraph() != nullptr) {
		unk124->reset();
		goToShortestNextGraphNode();
	}

	resetHitPoints();
}

BOOL TBossPakkun::checkMarioRiding()
{
	const TBGCheckData* ground = SMS_GetMarioGrPlane();
	if (unk190 == 0) {
		if (ground != nullptr && ground->getActor() == this
		    && SMS_IsMarioTouchGround4cm()) {
			u32 status = SMS_GetMarioStatus();
			if ((status & MARIO_STATUS_FLAG_UNK200)
			    && !(status & MARIO_STATUS_FLAG_CEILING_HANGING)) {
				unk190 = 1;
				return true;
			}
		}
	} else if (ground == nullptr || ground->getActor() != this
	           || !SMS_IsMarioTouchGround4cm()) {
		unk190 = 0;
	}
	return false;
}

void TBossPakkun::startBGM()
{
	if (unk1CC == 0) {
		MSBgm::startBGM(MSD_BGM_BOSS);
		unk1CC = 1;
	}
}

void TBossPakkun::rumblePad(int type, const JGeometry::TVec3<f32>& position)
{
	if (!SMS_IsMarioTouchGround4cm())
		return;

	JGeometry::TVec3<f32> delta = *gpMarioPos;
	delta -= position;
	f32 distance = delta.length();
	f32 power    = (3000.0f - distance) / 1000.0f;

	if (power < 0.0f)
		return;
	if (power > 1.0f)
		power = 1.0f;

	switch (type) {
	case 0:
		power *= 0.4f;
		break;
	case 1:
		power *= 0.7f;
		break;
	case 2:
		break;
	}

	unk1C8 = power;
	SMSRumbleMgr->start(8, &unk1C8);
}

void TBossPakkun::showMessage(u32 message)
{
	u32 index = message - 0xe0000;
	u32 mask;
	if (index == 1)
		mask = 0;
	else
		mask = 1 << index;

	if (!(unk1C0 & mask)) {
		SMSGetMarDirector()->getConsole()->startAppearBalloon(message, true);
	}
	unk1C0 |= mask;
}

bool TBossPakkun::is2ndFightNow() const
{
	if (SMSGetMarDirector()->getCurrentStage() == 2
	    && SMSGetMarDirector()->getCurrentScenario() == 4)
		return true;
	return false;
}

void TBossPakkun::ignoreWaterCheck() { }

void TBossPakkun::startTornadoBlur()
{
	gpMarioParticleManager->emitAndBindToPosPtr(
	    SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR1, &unk194, 0, nullptr);
	gpMarioParticleManager->emitAndBindToPosPtr(
	    SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR1, &unk1A0, 0, nullptr);
}

void TBossPakkun::resetWaterMark()
{
	if (unk17C == 0) {
		unk17C = 1;
		unk174 = 0;
		unk170 = 0;
		unk1B8 = 50;
		if (unk18C != nullptr) {
			JGeometry::TVec3<f32> position;
			getJointTransByIndex(18, &position);
			position.y += 250.0f;
			TWaterEmitInfo* emitInfo = unk18C;
			emitInfo->mPos.get()     = position;
			gpModelWaterManager->emitRequest(*unk18C);
		}
	}
}

BOOL TBossPakkun::inArea(const JGeometry::TVec3<f32>& position)
{
	if (unk188 == nullptr) {
		unk188 = static_cast<TAreaCylinderManager*>(
		    gpConductor->search("ゲロエリアマネージャー"));
	}

	return unk188 == nullptr ? false : unk188->contain(position);
}

void TBossPakkun::gotFlyingDamage()
{
	mWeakPoint = WEAK_POINT_NONE;
	mSpine->reset();
	mSpine->setNext(&TNerveBPFall::theNerve());
	SMSGetMSound()->startSoundActor(MSD_SE_BS_BSPAKU_FALL, &mPosition, 0,
	                                nullptr, 0, 4);
}

void TBossPakkun::gotWaterDamage()
{
	if (unk17C == 0) {
		unk170 += 1;
		if (unk178 < getBossPakkunParams()->mSLWaterMarkLimit.get())
			unk178 += 1;
		unk174 = getBossPakkunParams()->mSLWaterHitTimer.get();

		// Feels fake, but used other places in bosspakkun rn
		// I tried everything to use existing spine functions, but could not
		// improve AZ
		if (getLatestNerve() != &TNerveBPSwallow::theNerve()) {
			mSpine->reset();
			mSpine->setNext(&TNerveBPSwallow::theNerve());
		}
	}
}

void TBossPakkun::gotHipDropDamage()
{
	decHitPoints();
	mWeakPoint = WEAK_POINT_NONE;
	if (getHitPoints() == 0) {
		if (!mSpine->isNerve(&TNerveBPPreDie::theNerve())
		    && !mSpine->isNerve(&TNerveBPDie::theNerve())) {
			mSpine->setNext(&TNerveBPPreDie::theNerve());
			SMSGetMSound()->startSoundActor(MSD_SE_BS_BSPAKU_DOWN, &mPosition,
			                                0, nullptr, 0, 4);
		}
	} else if (!mSpine->isNerve(&TNerveBPTumbleOut::theNerve())) {
		SMSGetMSound()->startSoundActor(MSD_SE_BS_BSPAKU_DAMAGE, &mPosition, 0,
		                                nullptr, 0, 4);
		if (SMSGetMarDirector()->getCurrentScenario() == 4) {
			mSpine->reset();
			mSpine->setNext(&TNerveBPTakeOff::theNerve());
			pushNerve(&TNerveBPGetUp::theNerve());
			pushNerve(&TNerveBPStompReact::theNerve());
		} else {
			mSpine->reset();
			mSpine->setNext(&TNerveBPWait::theNerve());
			pushNerve(&TNerveBPGetUp::theNerve());
			pushNerve(&TNerveBPStompReact::theNerve());
		}
	}
}

void TBossPakkun::gotTrampleDamage() { }

void TBossPakkun::launchPolDrop()
{
	if (mPolDrop->unk80 != 0)
		return;

	JGeometry::TVec3<f32> launchPosition;
	if (checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
		launchPosition = mPosition;
		launchPosition.x += 1.0f;
	} else {
		getJointTransByIndex(18, &launchPosition);
	}

	f32 marioYaw = gpMarioOriginal->mRotation.y;
	f32 front    = getBossPakkunParams()->mSLPollBallFront.get();
	s16 angle    = DEG2SHORTANGLE(marioYaw);
	JGeometry::TVec3<f32> target = fromPolar(angle, front);
	target += SMS_GetMarioPos();

	JGeometry::TVec3<f32> velocity;
	SMSCalcJumpVelocityXZ(target, launchPosition,
	                      getBossPakkunParams()->mSLPollBallSpeed.get(), 0.1f,
	                      &velocity);
	mPolDrop->launch(launchPosition, velocity);
}

void TBossPakkun::launchTornado() { mTornado->launch(SMS_GetMarioPos()); }

void TBossPakkun::killSmallEnemies()
{
	JDrama::TNameRefGen* gen = JDrama::TNameRefGen::getInstance();
	JDrama::TNameRef* root   = gen->getRootNameRef();
	JDrama::TNameRef* ref    = root->search("ナメクリマネージャー");
	if (ref != nullptr) {
		TNameKuriManager* manager = static_cast<TNameKuriManager*>(ref);
		manager->killChildren();
	}
}

void TBossPakkun::changeBck(int index)
{
	if (getMActor()->checkCurBckFromIndex(index)
	    && !getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr))
		return;

	int previous = getMActor()->getCurAnmIdx(ANM_TYPE_BCK);
	mMtxCalc->joinAnm(index);
	getMActor()->setBckFrameCtrl(index);

	if (index == 21) {
		getMActor()
		    ->getFrameCtrl(ANM_TYPE_BCK)
		    ->setRate(getBossPakkunParams()->mSLVomitAnmRate.get());
	}

	f32 blendTime = -1.0f;
	if (previous == 25) {
		if (index == 21 || index == 26)
			blendTime = getBossPakkunParams()->mSLAnmBlendTime0.get();
	} else if (previous == 18) {
		if (index == 25)
			blendTime = getBossPakkunParams()->mSLAnmBlendTime0.get();
	} else if (previous == 2) {
		if (index == 25)
			blendTime = getBossPakkunParams()->mSLAnmBlendTime0.get();
	} else if (previous == 20) {
		if (index == 25)
			blendTime = getBossPakkunParams()->mSLAnmBlendTime0.get();
	} else if (previous == 26) {
		if (index == 22)
			blendTime = getBossPakkunParams()->mSLAnmBlendTime0.get();
	}

	if (blendTime < 0.0f) {
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		if (ctrl != nullptr)
			blendTime = 0.1f * ctrl->getEnd();
	}

	if (blendTime == 0.0f)
		unk154 = 1.0f;
	else
		unk154 = 1.0f / blendTime;

	setAnmSound(getBas(index));
}

void TBossPakkun::flyToCurPathNode(f32 flySpeed, f32 turnSpeed)
{
	turnToCurPathNode(turnSpeed);

	const TPathNode& target = getCurrentTarget();
	JGeometry::TVec3<f32> velocityStep;
	target.getPoint(&velocityStep);
	velocityStep.sub(getPosition());
	PSVECNormalize(&velocityStep, &velocityStep);
	velocityStep.scale(flySpeed);
	JGeometry::TVec3<f32> velocity = mPositionDelta;
	velocity += velocityStep;
	mPositionDelta = velocity;
}

const char** TBossPakkun::getBasNameTable() const
{
	return bosspakkun_bastable;
}

void TBossPakkun::setGroundCollision()
{
	if (!mSpine->isNerve(&TNerveBPDie::theNerve())
#if !defined(VERSION_GMSJ01)
	    && !mSpine->isNerve(&TNerveBPTumbleOut::theNerve())
#endif
	    && mMapCollisionManager != nullptr) {
		TPosition3f collisionMtx;
		collisionMtx.set(getModel()->getAnmMtx(2));
		mMapCollisionManager->moveActiveCollisionMtx(collisionMtx);
	}
}

void TBossPakkun::kill()
{
	TLiveActor::kill();
	onHitFilter(HIT_FILTER_NO_COLLISION);
	if (mHeadHit != nullptr)
		mHeadHit->onHitFilter(HIT_FILTER_NO_COLLISION);
	if (mNavel != nullptr)
		mNavel->onHitFilter(HIT_FILTER_NO_COLLISION);
	if (mPolDrop != nullptr)
		mPolDrop->onHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TBossPakkun::receiveMessage(THitActor* sender, u32 message)
{
	if (static_cast<TBossPakkunManager*>(mManager)->unk54 != 0)
		return false;

	if (mSpine->isNerve(&TNerveBPSleep::theNerve())
	    && sender->getActorType() == ACTOR_TYPE_POPO) {
		mSpine->reset();
		mSpine->setNext(&TNerveBPBreakSleep::theNerve());
		return true;
	}

	if (mWeakPoint == WEAK_POINT_FLY
	    && (sender->getActorType() == ACTOR_TYPE_POPO
	        || sender->getActorType() == ACTOR_TYPE_WATER)) {
		if (mPosition.y - 300.0f > sender->getPosition().y)
			return true;
		if (mPosition.y + 1500.0f < sender->getPosition().y)
			return true;
		gotFlyingDamage();
		return true;
	}
	return false;
}

void TBossPakkun::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (mPolDrop != nullptr)
		mPolDrop->perform(cue, graphics);
	if (mVomit != nullptr)
		mVomit->perform(cue, graphics);
	if (mTornado != nullptr)
		mTornado->perform(cue, graphics);

	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return;

	if (mHeadHit != nullptr)
		mHeadHit->perform(cue, graphics);
	if (mNavel != nullptr)
		mNavel->perform(cue, graphics);

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0
	    && (cue & CUE_MOVE)) {
		mMtxCalc->advanceMotionBlend(-unk154);

		if (unk17C) {
			if (unk178 <= 0) {
				unk17C = 0;
				unk178 = 0;
			} else {
				s32 step = getBossPakkunParams()->mSLWaterMarkLimit.get();
				step /= 100;
				if (step == 0)
					step = 1;
				unk178 -= step;
				if (unk178 < 0)
					unk178 = 0;
			}
		}

		if (unk17C == 0) {
			if (unk174 > 0) {
				unk174--;
				unk170++;
			}
		}

		if (unk1BC) {
			if (unk1B8 <= 0) {
				unk1BC = 0;
				unk1B8 = 0;
			} else {
				unk1B8--;
			}
		}

		if (mWeakPoint == WEAK_POINT_NAVEL && checkMarioRiding()) {
			if (!mSpine->isNerve(&TNerveBPJumpReact::theNerve())) {
				pushNerve(&TNerveBPJumpReact::theNerve());
			}
		}
	}

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0
	    && (cue & CUE_CALC_ANIM)) {
		if (getMActor()->checkCurBckFromIndex(24)) {
			TPosition3f* mtx
			    = (TPosition3f*)getMActor()->getModel()->getAnmMtx(43);
			unk194.set(mtx->ref(0, 3), mtx->ref(1, 3), mtx->ref(2, 3));
			mtx = (TPosition3f*)getMActor()->getModel()->getAnmMtx(44);
			unk1A0.set(mtx->ref(0, 3), mtx->ref(1, 3), mtx->ref(2, 3));
		}

		if (getMActor()->checkCurBckFromIndex(23)) {
			TPosition3f* mtx
			    = (TPosition3f*)getMActor()->getModel()->getAnmMtx(20);
			unk1AC.set(mtx->ref(0, 3), mtx->ref(1, 3), mtx->ref(2, 3));
			JPABaseEmitter* emitter
			    = gpMarioParticleManager->emitAndBindToPosPtr(
			        PARTICLE_MS_POI_ZZZ, &unk1AC, 1, this);
			if (emitter != nullptr) {
				static JGeometry::TVec3<f32> s(2.5f, 2.5f, 2.5f);
				emitter->setGlobalScale(s);
			}
		}

		if (getMActor()->checkCurBckFromIndex(11)
		    || getMActor()->checkCurBckFromIndex(13)
		    || getMActor()->checkCurBckFromIndex(12)) {
			MtxPtr blurA = getModel()->getAnmMtx(38);
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR2, blurA, 1, this);
			MtxPtr blurB = getModel()->getAnmMtx(46);
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR2, blurB, 1, (u8*)this + 1);
		}

		if (getMActor()->checkCurBckFromIndex(11)
		    || getMActor()->checkCurBckFromIndex(6)
		    || getMActor()->checkCurBckFromIndex(26)) {
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    SCENE_BOSSPAKKUN_JPA_MS_BOPA_ASE, getModel()->getAnmMtx(20), 1,
			    (u8*)this + 1);
		}
	}

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0) {
		const TNerveBase<TLiveActor>* dieNerve = &TNerveBPDie::theNerve();
		if (mSpine->isNerve(dieNerve)) {
			MActor* origActor = getMActor();
			mMActor           = unk180;
			TSpineEnemy::perform(cue, graphics);
			mMActor = origActor;
			return;
		}
	}

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0
	    && (cue & CUE_CALC_ANIM)) {
		updateSquareToMario();
		getModel()->getModelData()->getJointNodePointer(0)->setMtxCalc(
		    mMtxCalc);
	}

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0
	    && (cue & CUE_CALC_ANIM)) {
		if (mWeakPoint == WEAK_POINT_NAVEL) {
			JGeometry::TVec3<f32> pos = mNavel->mPosition;
			pos.y += 100.0f;
			gpTargetArrow->unk14 = 1;
			gpTargetArrow->setPos(pos);
		} else {
			gpTargetArrow->unk14 = 0;
		}
	}

	if (static_cast<TBossPakkunManager*>(getManager())->unk54 == 0
	    && (cue & CUE_ENTRY)) {
		if (mSpine->isNerve(&TNerveBPPreDie::theNerve())
		    || mSpine->isNerve(&TNerveBPStompReact::theNerve())) {
			getMActor()->offMakeDL();
			SMS_AddDamageFogEffect(getMActor()->getModel()->getModelData(),
			                       mPosition, graphics);
		} else {
			SMS_ResetDamageFogEffect(getMActor()->getModel()->getModelData());
		}
	}

	TSpineEnemy::perform(cue, graphics);
}

TBossPakkunManager::TBossPakkunManager(const char* name, int value)
    : TEnemyManager(name)
    , unk54(value)
{
}

void TBossPakkunManager::initJParticle()
{
	if (unk54 != 0)
		return;

	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_blur1.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR1);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_down.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_DOWN);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_swing1.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_SWING1);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_swing2.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_SWING2);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_wathit.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_WATHIT);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_wathit_w.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_WATHIT_W);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_ase.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_ASE);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_blur2.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_BLUR2);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_jita.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_JITA);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_tr_rock.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_ROCK);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_tr_smoke.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_SMOKE);
	SMS_LoadParticle("/scene/bosspakkun/jpa/ms_bopa_tr_weed.jpa",
	                 SCENE_BOSSPAKKUN_JPA_MS_BOPA_TR_WEED);
}

void TBossPakkunManager::createModelData()
{
	if (unk54 != 0) {
		static const TModelDataLoadEntry entry[] = {
			{ "bosspaku_model.bmd",
			  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
			{ "pollut_ball.bmd",
			  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
			      | (4 << J3DMLF_TevStageNumShift),
			  0 },
			{ "pollut_ball_stamp.bmd",
			  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
			{ nullptr, 0, 0 },
		};
		createModelDataArray(entry);
	} else {
		static const TModelDataLoadEntry entry[] = {
			{ "bosspaku_model.bmd",
			  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
			{ "bosspaku_end.bmd",
			  J3DMLF_MaterialPEFull | (16 << J3DMLF_TevStageNumShift), 0 },
			{ "pollut_ball.bmd",
			  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
			      | (4 << J3DMLF_TevStageNumShift),
			  0 },
			{ "pollut_ball_stamp.bmd",
			  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
			{ "bosspakuPollut.bmd",
			  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
			      | (2 << J3DMLF_TevStageNumShift),
			  0 },
			{ "bosspakuPollut_white.bmd",
			  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
			{ "trunade.bmd",
			  J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift), 0 },
			{ nullptr, 0, 0 },
		};
		createModelDataArray(entry);
	}
}

void TBossPakkunManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TBossPakkunParams("/enemy/bosspakkun.prm");
	TEnemyManager::load(stream);

	initJParticle();
}

DEFINE_NERVE(TNerveBPWait, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());

	JGeometry::TVec3<f32> fromMario = boss->mPosition;
	fromMario -= SMS_GetMarioPos();
	f32 swingLength = boss->getBossPakkunParams()->mSLSwingLength.get();
	swingLength *= swingLength;
	if (fromMario.squared() < swingLength) {
		f32 desiredYaw = MsGetRotFromZaxisY(-fromMario);
		f32 angleDiff  = MsAngleDiff(desiredYaw, boss->mRotation.y);
		if (fabsf(angleDiff) < 60.0f) {
			spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			spine->pushAfterCurrent(&TNerveBPSwing::theNerve());
			return true;
		}

		spine->pushAfterCurrent(&TNerveBPWait::theNerve());
		spine->pushAfterCurrent(&TNerveBPVomit::theNerve());
		boss->pushGoalPathNode(SMS_GetMarioPos());
		spine->pushAfterCurrent(&TNerveBPPivot::theNerve());
		return true;
	}

	if (spine->getTime() == 0)
		boss->changeBck(25);

	if (spine->getTime() >= boss->getBossPakkunParams()->mSLWaitFrameStg0.get()
	    && boss->getMActor()->isCurAnmAlreadyEnd(ANM_TYPE_BCK)) {
		if (SMSGetMarDirector()->getCurrentStage() == 2
		    && (SMSGetMarDirector()->getCurrentScenario() == 0
		        || SMSGetMarDirector()->getCurrentScenario() == 1)) {
			if (boss->inArea(SMS_GetMarioPos())) {
				const TBGCheckData* ground = SMS_GetMarioGroundPlane();
				if (!ground->isWaterSurface()) {
					spine->pushAfterCurrent(&TNerveBPCannon::theNerve());
					return true;
				}
			}
			spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			return true;
		}

		if (SMSGetMarDirector()->getCurrentScenario() == 4) {
			f32 tornadoProp = boss->getBossPakkunParams()->mSLTornadoProp.get();
			if (boss->mTornado->unk98 != 0
			    || rand() * (1.0f / 32768.0f) < tornadoProp) {
				spine->pushAfterCurrent(&TNerveBPTakeOff::theNerve());
				spine->pushAfterCurrent(&TNerveBPVomit::theNerve());
			} else if (boss->mTornado->unk98 == 0) {
				spine->pushAfterCurrent(&TNerveBPWait::theNerve());
				spine->pushAfterCurrent(&TNerveBPTornado::theNerve());
			} else {
				spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			}
			return true;
		}

		spine->pushAfterCurrent(&TNerveBPWait::theNerve());
		spine->pushAfterCurrent(&TNerveBPVomit::theNerve());
		JGeometry::TVec3<f32> goalPosition = boss->mPosition;
		f32 randomX                        = rand() * (1.0f / 32768.0f);
		goalPosition.x += 10000.0f * (randomX - 0.5f);
		f32 randomZ = rand() * (1.0f / 32768.0f);
		goalPosition.z += 10000.0f * (randomZ - 0.5f);
		boss->pushGoalPathNode(goalPosition);
		spine->pushAfterCurrent(&TNerveBPPivot::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBPCannon, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();

	if (spine->getTime() == 0)
		boss->changeBck(21);

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (actor->checkCurBckFromIndex(21)) {
			boss->changeBck(2);
			boss->launchPolDrop();
		} else {
			spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveBPVomit, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(21);

	if (actor->checkCurBckFromIndex(21)) {
		f32 frame = actor->getFrameCtrl(ANM_TYPE_BCK)->getFrame();
		if (25.0f < frame && frame < 165.0f)
			boss->mWeakPoint = TBossPakkun::WEAK_POINT_MOUTH;
		else
			boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
	}

	if (actor->checkCurBckFromIndex(20) && rand() * (1.0f / 32768.0f) < 0.2f
	    && spine->getTime() == 500) {
		JGeometry::TVec3<f32> offset;
		offset = fromPolar(static_cast<s16>(DEG2SHORTANGLE(boss->mRotation.y)),
		                   700.0f);
		gpItemManager->makeObjAppear(
		    boss->mPosition.x + offset.x, boss->mPosition.y + 1.0f,
		    boss->mPosition.z + offset.z, ACTOR_TYPE_BOTTLE_LARGE, false);
	}

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (actor->checkCurBckFromIndex(21)) {
			boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
			boss->changeBck(20);
			boss->mVomit->vomit();
			boss->rumblePad(1, boss->mPosition);
		} else {
			if (!boss->is2ndFightNow()) {
				if (!(boss->unk1C0 & 1))
					SMSGetMarDirector()->getConsole()->startAppearBalloon(
					    0xE0000, true);
				boss->unk1C0 |= 1;
			}
			return true;
		}
	}

	if (actor->checkCurBckFromIndex(20)) {
		JGeometry::TVec3<f32> wind(MsSin(boss->mRotation.y), 0.0f,
		                           MsCos(boss->mRotation.y));
		gpModelWaterManager->wind(wind);
	}
	return false;
}

DEFINE_NERVE(TNerveBPTornado, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->changeBck(24);
		MtxPtr jointMtx = boss->getModel()->getAnmMtx(3);
		gpMarioParticleManager->emitAndBindToSRTMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_SWING1, jointMtx, 0, boss);
		boss->startTornadoBlur();
	}
	if (spine->getTime() == 150)
		boss->launchTornado();
	if (actor->isCurAnmAlreadyEnd(ANM_TYPE_BCK))
		return true;
	return false;
}

DEFINE_NERVE(TNerveBPPivot, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0)
		boss->changeBck(25);

	JGeometry::TVec3<f32> delta = boss->mPosition;
	delta -= SMS_GetMarioPos();
	f32 swingLength2 = boss->getBossPakkunParams()->mSLSwingLength.get();
	swingLength2 *= swingLength2;
	f32 pivotSpeed;
	if (delta.squared() < swingLength2)
		pivotSpeed = boss->getBossPakkunParams()->mSLPivotSpeedAware.get();
	else
		pivotSpeed = boss->getBossPakkunParams()->mSLPivotSpeed.get();

	if (boss->turnToCurPathNode(pivotSpeed)) {
		boss->switchNextGoalPathNode();
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPSwallow, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0)
		boss->changeBck(26);

	s32 limit   = boss->getBossPakkunParams()->mSLWaterMarkLimit.get();
	s32 mark    = boss->unk178;
	BOOL isFull = mark >= limit;
	if (isFull) {
		spine->pushAfterCurrent(&TNerveBPTumbleIn::theNerve());
		boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
		boss->unk170     = 0;
		return true;
	}

	MtxPtr jointMtx = boss->getModel()->getAnmMtx(18);
	gpMarioParticleManager->emitAndBindToMtxPtr(
	    SCENE_BOSSPAKKUN_JPA_MS_BOPA_WATHIT, jointMtx, 1, boss);
	gpMarioParticleManager->emitAndBindToMtxPtr(
	    SCENE_BOSSPAKKUN_JPA_MS_BOPA_WATHIT_W, jointMtx, 1, (u8*)boss + 1);

	BOOL keepSwallowing = boss->unk170 != 0;
	if (keepSwallowing) {
		boss->changeBck(26);
		boss->unk170 = 0;
		return false;
	}

	boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
	spine->pushAfterCurrent(&TNerveBPWait::theNerve());
	return true;
}

DEFINE_NERVE(TNerveBPTumbleIn, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(3);

	if (spine->getTime() == 336) {
		MtxPtr jointMtx = boss->getModel()->getAnmMtx(14);
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_DOWN, jointMtx, 0, boss);
	}
	if (spine->getTime() == 348) {
		gpCameraShake->startShake(static_cast<EnumCamShakeMode>(0xe), 1.0f);
		boss->rumblePad(2, boss->mPosition);
	}

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		spine->pushAfterCurrent(&TNerveBPTumble::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPTumble, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0) {
		boss->changeBck(6);
		boss->mWeakPoint = TBossPakkun::WEAK_POINT_NAVEL;
	}

	MtxPtr jointMtx = boss->getModel()->getAnmMtx(0);
	gpMarioParticleManager->emitAndBindToMtxPtr(
	    SCENE_BOSSPAKKUN_JPA_MS_BOPA_JITA, jointMtx, 1, (u8*)boss + 8);
	gpCameraShake->keepShake(static_cast<EnumCamShakeMode>(0x11), 1.0f);
	int seconds = spine->getTime() / 60;
	if (seconds % 2 != 0)
		boss->rumblePad(0, boss->mPosition);

	s32 tumbleDuration = boss->getBossPakkunParams()->mSLTumbleTime.get();
	if (spine->getTime() >= tumbleDuration) {
		boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
		spine->pushAfterCurrent(&TNerveBPTumbleOut::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPTumbleOut, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->changeBck(14);
		gpCameraShake->startShake(static_cast<EnumCamShakeMode>(0x10), 1.0f);
		boss->rumblePad(0, boss->mPosition);
	}

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (actor->checkCurBckFromIndex(14)) {
			boss->changeBck(22);
			if (!boss->is2ndFightNow()) {
#ifdef VERSION_GMSP01
				boss->unk1C4 -= 1;
				if (boss->unk1C4 <= 0) {
					SMSGetMarDirector()->getConsole()->startAppearBalloon(1,
					                                                      true);
					boss->unk1C4 = 3;
				}
#else
				boss->unk1C4 += 1;
				if (boss->unk1C4 >= 3) {
					boss->showMessage(0xe0001);
					boss->unk1C4 = 0;
				}
#endif
			}
		} else {
			spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			return true;
		}
	}

	if (actor->checkCurBckFromIndex(22)) {
		f32 frame = actor->getFrameCtrl(ANM_TYPE_BCK)->getFrame();
		if (140.0f < frame && frame < 160.0f)
			boss->resetWaterMark();
		if (35.0f < frame)
			boss->unk1BC = 1;
	}
	return false;
}

DEFINE_NERVE(TNerveBPGetUp, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->changeBck(14);
		gpCameraShake->startShake(static_cast<EnumCamShakeMode>(0x10), 1.0f);
		boss->rumblePad(0, boss->mPosition);
	}
	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (actor->checkCurBckFromIndex(14))
			boss->changeBck(19);
		else
			return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPSwing, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(15);
	if (spine->getTime() == 0) {
		gpMarioParticleManager->emitAndBindToSRTMtxPtr(
		    SCENE_BOSSPAKKUN_JPA_MS_BOPA_SWING2,
		    boss->getModel()->getAnmMtx(18), 0, boss);
	}
	if (actor->curAnmEndsNext(0, nullptr))
		return true;
	return false;
}

DEFINE_NERVE(TNerveBPStompReact, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();

	if (spine->getTime() == 0) {
		boss->changeBck(5);
		boss->mHeadHit->onHitFilter(HIT_FILTER_NO_COLLISION);
	}

	if (spine->getTime() == 30)
		boss->resetWaterMark();

	if (spine->getTime() == 50)
		boss->unk1BC = 1;

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		boss->mHeadHit->offHitFilter(HIT_FILTER_NO_COLLISION);
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBPJumpReact, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(17);
	if (actor->curAnmEndsNext(0, nullptr))
		return true;
	return false;
}

DEFINE_NERVE(TNerveBPPreDie, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->changeBck(5);
		boss->mHeadHit->onHitFilter(HIT_FILTER_NO_COLLISION);
		boss->resetWaterMark();
		boss->killSmallEnemies();
		MSBgm::stopTrackBGM(1, 10);
	}

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		spine->pushAfterCurrent(&TNerveBPDie::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPDie, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();

	if (spine->getTime() == 0) {
		SMSGetMSound()->unk98->modBgm(0, 1);
	} else {
		SMSGetMSound()->unk98->modBgm(0, 1);
	}

	if (actor->checkCurBckFromIndex(7) && spine->getTime() == 680)
		boss->onLiveFlag(LIVE_FLAG_NO_SHADOW);

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)
	    && actor->checkCurBckFromIndex(7)) {
		boss->kill();
		gpItemManager->makeShineAppearWithDemo(
		    "シャイン（ボス用）", "ボスシャインカメラ", boss->mPosition.x,
		    boss->mPosition.y, boss->mPosition.z);
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBPTakeOff, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->onLiveFlag(LIVE_FLAG_NO_BIND);
		boss->onLiveFlag(LIVE_FLAG_AIRBORNE);
		boss->changeBck(13);
	}

	if (actor->checkCurBckFromIndex(13)
	    && actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr))
		boss->changeBck(11);

	if (actor->checkCurBckFromIndex(11)) {
		boss->mPosition.y += 5.0f;
		JGeometry::TVec3<f32> goal = boss->getGoal().getPoint();
		if (goal.y < boss->mPosition.y) {
			boss->mPosition.y = goal.y;
			if (boss->getTracer()->getGraph() != nullptr)
				spine->pushAfterCurrent(&TNerveBPFly::theNerve());
			else
				spine->pushAfterCurrent(&TNerveBPTouchDown::theNerve());
			return true;
		}
	}
	return false;
}

DEFINE_NERVE(TNerveBPFly, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0) {
		boss->changeBck(11);
		boss->goToRandomNextGraphNode();
		boss->startBGM();
	}

	const TPathNode& goal = boss->getGoal();
	JGeometry::TVec3<f32> toNext;
	goal.getPoint(&toNext);
	toNext -= boss->mPosition;
	toNext.y = 0.0f;
	if (PSVECMag(&toNext) < 100.0f) {
		if (!(boss->getGraph()
		          ->getGraphNode(boss->getTracer()->getCurGraphIndex())
		          .getRailNode()
		          ->mFlags
		      & TRailNode::FLAG_UNK800)) {
			boss->goToRandomNextGraphNode();
		} else {
			spine->pushAfterCurrent(&TNerveBPHover::theNerve());
			return true;
		}
	}

	boss->flyToCurPathNode(boss->getBossPakkunParams()->mSLFlySpeed.get(),
	                       boss->getTurnSpeed());
	return false;
}

DEFINE_NERVE(TNerveBPTouchDown, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(11);

	if (actor->checkCurBckFromIndex(11)) {
		boss->mPosition.y -= 5.0f;
		JGeometry::TVec3<f32> goal = boss->getGoal().getPoint();
		if (goal.y > boss->mPosition.y) {
			boss->mPosition.y = goal.y;
			boss->changeBck(18);
			boss->offLiveFlag(LIVE_FLAG_NO_BIND);
		}
	}

	if (actor->checkCurBckFromIndex(18)
	    && actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		spine->pushAfterCurrent(&TNerveBPWait::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPFlyCannon, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0)
		boss->changeBck(12);
	if (spine->getTime() == 168)
		boss->launchPolDrop();
	if (actor->curAnmEndsNext(0, nullptr))
		return true;
	return false;
}

DEFINE_NERVE(TNerveBPFlyPivot, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0)
		boss->changeBck(11);
	if (boss->turnToCurPathNode(
	        boss->getBossPakkunParams()->mSLPivotSpeed.get())) {
		boss->switchNextGoalPathNode();
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPHover, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0) {
		boss->changeBck(16);
		boss->mWeakPoint = TBossPakkun::WEAK_POINT_FLY;
	}

	f32 range        = boss->getBossPakkunParams()->mSLPollBallRange.get();
	BOOL marioInArea = boss->inArea(SMS_GetMarioPos());
	if (marioInArea && boss->getDistToMarioSquared() < range * range) {
		spine->pushAfterCurrent(&TNerveBPHover::theNerve());
		spine->pushAfterCurrent(&TNerveBPFlyCannon::theNerve());
		boss->pushGoalPathNode(SMS_GetMarioPos());
		spine->pushAfterCurrent(&TNerveBPFlyPivot::theNerve());
		return true;
	}

	s32 hoverDuration = boss->getBossPakkunParams()->mSLHoverTimer.get();
	if (spine->getTime() >= hoverDuration) {
		spine->pushAfterCurrent(&TNerveBPFly::theNerve());
		boss->mWeakPoint = TBossPakkun::WEAK_POINT_NONE;
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBPFall, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();
	if (spine->getTime() == 0) {
		boss->offLiveFlag(LIVE_FLAG_NO_BIND);
		boss->onLiveFlag(LIVE_FLAG_AIRBORNE);
		boss->changeBck(10);
	}

	if (actor->checkCurBckFromIndex(10)) {
		BOOL fallStartEnds = actor->curAnmEndsNext();
		if (fallStartEnds)
			boss->changeBck(9);
	} else if (actor->checkCurBckFromIndex(9)) {
		if (!boss->isAirborne()) {
			boss->changeBck(8);
			gpCameraShake->startShake(static_cast<EnumCamShakeMode>(15), 1.0f);
			boss->rumblePad(2, boss->mPosition);
		}
	} else if (actor->checkCurBckFromIndex(8)) {
		BOOL landingEnds = actor->curAnmEndsNext();
		if (landingEnds) {
			boss->changeBck(14);
			gpCameraShake->startShake(static_cast<EnumCamShakeMode>(16), 1.0f);
			boss->rumblePad(0, boss->mPosition);
		}
	} else if (actor->checkCurBckFromIndex(14)) {
		BOOL getUpEnds = actor->curAnmEndsNext();
		if (getUpEnds) {
			if (boss->is2ndFightNow()) {
				f32 tornadoProp
				    = boss->getBossPakkunParams()->mSLTornadoProp.get();
				if (boss->mTornado->unk98 != 0
				    || rand() * (1.0f / 32768.0f) < tornadoProp) {
					spine->pushAfterCurrent(&TNerveBPTakeOff::theNerve());
					spine->pushAfterCurrent(&TNerveBPVomit::theNerve());
				} else if (boss->mTornado->unk98 == 0) {
					spine->pushAfterCurrent(&TNerveBPWait::theNerve());
					spine->pushAfterCurrent(&TNerveBPTornado::theNerve());
				} else {
					spine->pushAfterCurrent(&TNerveBPWait::theNerve());
				}
			} else {
				spine->pushAfterCurrent(&TNerveBPWait::theNerve());
			}
			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveBPSleep, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0)
		boss->changeBck(23);
	return false;
}

DEFINE_NERVE(TNerveBPBreakSleep, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	if (spine->getTime() == 0) {
		boss->changeBck(14);
		MSBgm::stopTrackBGMs(7, 10);
	}
	if (boss->getMActor()->curAnmEndsNext()) {
		spine->pushAfterCurrent(&TNerveBPTakeOff::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveBPWaitL, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();

	if (spine->getTime() == 0)
		actor->setBck("bosspaku_wait");

	if (spine->getTime()
	    >= boss->getBossPakkunParams()->mSLWaitFrameStg0.get()) {
		if (boss->inArea(SMS_GetMarioPos())) {
			if (!SMS_GetMarioGroundPlane()->isWaterSurface()) {
				spine->pushAfterCurrent(&TNerveBPCannonL::theNerve());
				return true;
			}
		}

		if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			spine->pushAfterCurrent(&TNerveBPWaitL::theNerve());
			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveBPCannonL, TLiveActor)
{
	TBossPakkun* boss = static_cast<TBossPakkun*>(spine->getBody());
	MActor* actor     = boss->getMActor();

	if (spine->getTime() == 0)
		actor->setBck("bosspaku_pollut_start");

	if (actor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (actor->checkCurAnm("bosspaku_pollut_start", ANM_TYPE_BCK)) {
			actor->setBck("bosspaku_ball_end");
			boss->launchPolDrop();
		} else {
			spine->pushAfterCurrent(&TNerveBPWaitL::theNerve());
			return true;
		}
	}

	return false;
}
