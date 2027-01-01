#include <Enemy/Kukku.hpp>
#include <Strategic/ObjModel.hpp>
#include <Map/PollutionManager.hpp>
#include <System/EmitterViewObj.hpp>
#include <Player/MarioAccess.hpp>
#include <Map/MapData.hpp>
#include <Strategic/LiveActor.hpp>
#include <Animal/AnimalBase.hpp>
#include <Strategic/Strategy.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <System/Particles.hpp>
#include <MoveBG/Item.hpp>
#include <MoveBG/ItemManager.hpp>
#include <Map/Map.hpp>
#include <Enemy/Graph.hpp>
#include <MSound/MSound.hpp>
#include <macros.h>

// to match __sinit__
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

static const char* tori_bastable[] = {
	"/scene/tori/bas/tori_back.bas",
	"/scene/tori/bas/tori_down.bas",
	nullptr,
	"/scene/tori/bas/tori_fall_end.bas",
	"/scene/tori/bas/tori_hit.bas",
	"/scene/tori/bas/tori_wait.bas",
};

namespace {

const int cDropCoinNumTable[] = { 3, 3, 1, 2 };

}

TKukkuBall::TKukkuBall(MActor* mMActor)
    : THitActor("クック玉")
    , mMActor(mMActor)
    , mDeadFlag(FLAG_DEAD)
    , mHitpoints(0)
{
}

void TKukkuBall::init()
{
	initHitActor(ACTOR_TYPE_KUKKU_BALL, 1, HIT_CATEGORY_PLAYER, 30.0f, 30.0f,
	             0.0f, 0.0f);
	onHitFilter(HIT_FILTER_NO_COLLISION);
	onHitFilter(HIT_FILTER_NO_DAMAGE);
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));

	group->getChildren().push_back(this);
	const ResTIMG* res = static_cast<const ResTIMG*>(
	    JKRFileLoader::getGlbResource("/scene/map/pollution/H_ma_rak.bti"));

	if (res) {
		J3DModelData* modelData = mMActor->getModel()->getModelData();
		SMS_ChangeTextureAll(modelData, "K_name_dummy", *res);
	}
}

void TKukkuBall::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (checkDeadFlag(FLAG_DEAD))
		return;

	if (cue & CUE_CALC_ANIM) {
		TPosition3f mtx;
		mtx.identity33();
		mtx.setTrans(mPosition);
		mMActor->getModel()->setBaseScale(mScaling);
		mMActor->getModel()->setBaseTRMtx(mtx);
		mMActor->getModel()->calc();
	}

	if (cue & CUE_MOVE) {
		checkHitActors();
		moveObject();
		bind();
	}

	if (!checkDeadFlag(FLAG_ALIVE))
		mMActor->perform(cue, graphics);
}

void TKukkuBall::moveObject()
{
	mVelocity.y -= 0.9f;
	mVelocity.scale(0.94f);
}

void TKukkuBall::bind()
{
	JGeometry::TVec3<f32> next = mPosition;
	next += mVelocity;

	const TBGCheckData* ground;
	f32 groundHeight = gpMap->checkGround(next.x, next.y + getAttackHeight(),
	                                      next.z, &ground);
	groundHeight += 1.0f;
	if (next.y <= 0.05f + groundHeight)
		kill();

	gpMap->isTouchedOneWallAndMoveXZ(&next.x, next.y + getAttackHeight(),
	                                 &next.z, getAttackRadius());
	mPosition = next;
}

void TKukkuBall::checkHitActors()
{
	THitActor** end = mCollisions + getColNum();
	for (THitActor** it = mCollisions; it != end; ++it) {
		switch ((*it)->getActorType()) {
		case ACTOR_TYPE_MARIO:
			SMS_SendMessageToMario(this, HIT_MESSAGE_ATTACK);
			kill();
			break;
		}
	}
}

void TKukkuBall::startToMove(const JGeometry::TVec3<f32>& pos,
                             const JGeometry::TVec3<f32>& vel)
{
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mDeadFlag &= ~FLAG_DEAD;
	mPosition = pos;
	mVelocity = vel;
}

void TKukkuBall::kill()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	onDeadFlag(FLAG_DEAD);
	gpPollution->pollute(getPosition().x, getPosition().y, getPosition().z,
	                     500.0f);
}

bool TKukkuBall::isDead() const
{
	return checkDeadFlag(FLAG_DEAD) && mHitpoints == 0;
}

TEnemyCoinUnit::TEnemyCoinUnit(int) { }

void TEnemyCoinUnit::init() { }

TMapObjBase* TEnemyCoinUnit::getUnusedItem() { return nullptr; }

TKukku::TKukku(const char* name)
    : TSmallEnemy(name)
    , mOneUp(nullptr)
{
}

void TKukku::init(TLiveManager* manager)
{
	mManager = manager;
	mManager->manageActor(this);
	mMActorKeeper = new TMActorKeeper(mManager, 4);
	mMActor       = mMActorKeeper->createMActor("tori.bmd", 0);

	mSpine->initWith(&TNerveKukkuGraphWander::theNerve());

	mOneUp = TMapObjBaseManager::newAndRegisterObj("mushroom1upR");
	initBalls();
	initCollision();
	initAnmSound();
	initParticle();
	mCenterJointIndex
	    = getModel()->getModelData()->getJointName()->getIndex("center");
	reset();
}

void TKukku::initBalls()
{
	for (TKukkuBall** it = mBalls; it != mBalls + ARRAY_COUNT(mBalls); ++it) {
		*it = new TKukkuBall(mMActorKeeper->createMActor("torifun.bmd", 3));
		(*it)->init();
	}
}

void TKukku::initCollision()
{
	initHitActor(ACTOR_TYPE_KUKKU_BALL, 1, HIT_CATEGORY_PLAYER, 30.0f, 30.0f,
	             100.0f, 100.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

void TKukku::initParticle()
{
	SMS_LoadParticle("/scene/tori/jpa/ms_cooc_ase.jpa", COOC_JPA_MS_ASE);
	SMS_LoadParticle("/scene/tori/jpa/ms_cooc_hane.jpa", COOC_JPA_MS_HANE);
}

void TKukku::reset()
{
	unk1A4        = 0;
	mShootTimer   = 0;
	mGravity      = 0.0f;
	mDroppedCoins = 0;
	onLiveFlag(LIVE_FLAG_AIRBORNE);
	mScaledBodyRadius = 75.0f;
}

BOOL TKukku::receiveMessage(THitActor* sender, u32 message)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD)) {
		return false;
	}

	switch (message) {
	case HIT_MESSAGE_TRAMPLE:
	case HIT_MESSAGE_HIP_DROP: {
		behaveHitTrample();
		return true;
	}

	default:
		return TSmallEnemy::receiveMessage(sender, message);
	}
}

void TKukku::control()
{
	if (getUnk1A4() > 0)
		unk1A4 -= 1;

	TLiveActor::control();
}

void TKukku::calcRootMatrix()
{
	if (isDying()) {
		JGeometry::TVec3<f32> normal;
		if (mGroundPlane) {
			JGeometry::TVec3<f32> groundNormal;
			groundNormal.set(getGroundPlane()->getNormal());
			normal.normalize(groundNormal);
		} else {
			normal.set(0.0f, 1.0f, 0.0f);
		}

		JGeometry::TQuat4<f32> yaw;
		yaw.setEulerY(mRotation.y * 0.017453294f);
		JGeometry::TQuat4<f32> tilt;
		tilt.setRotate(JGeometry::TVec3<f32>(0.0f, 1.0f, 0.0f), normal, 1.0f);
		tilt.mul(tilt, yaw);

		TPosition3f mtx;
		mtx.setQT(tilt, mPosition);
		getModel()->setBaseTRMtx(mtx);
		getModel()->setBaseScale(mScaling);
	} else {
		TSpineEnemy::calcRootMatrix();
	}

	updateEffect();
}

void TKukku::bind() { TLiveActor::bind(); }

void TKukku::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TSmallEnemy::perform(cue, graphics);

	for (TKukkuBall** it = mBalls; it != mBalls + ARRAY_COUNT(mBalls); it++)
		(*it)->perform(cue, graphics);
}

void TKukku::updateEffect()
{
	if (isFalling()) {
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    COOC_JPA_MS_HANE, getModel()->getAnmMtx(mCenterJointIndex), 1,
		    this);
	}

	if (getMActor()->checkCurAnm("tori_back", 0)) {
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    COOC_JPA_MS_ASE, getModel()->getAnmMtx(mCenterJointIndex), 1, this);
	}
}

void TKukku::behaveToWater(THitActor* sender)
{
	if (!isFalling() && !isRecoveringGraph()) {
		mSpine->reset();
		mSpine->setNext(&TNerveKukkuFall::theNerve());
	}
}

void TKukku::behaveHitTrample()
{
	mSpine->reset();
	mSpine->setNext(&TNerveSmallEnemyDie::theNerve());
}

void TKukku::doFlyToCurPathNode()
{
	updateRotation();
	setPositionDelta(calcMomentum(getKukkuParams()->mMarchSpeed.get()));
}

void TKukku::updateRotation()
{
	JGeometry::TVec3<f32> toTarget = getCurrentTarget().getPoint();
	toTarget -= mPosition;

	f32 dist = toTarget.length();

	if (dist < 100.0f)
		return;

	f32 marchSpeed = getKukkuParams()->mMarchSpeed.get();
	f32 turnSpeed  = getKukkuParams()->mTurnSpeed.get();

	if (dist <= 2.0f * calcMinimumTurnRadius(marchSpeed, turnSpeed))
		turnSpeed = calcTurnSpeedToReach(marchSpeed, 0.5f * dist);

	TAnimalBase::getRotationFlyToDir(&mRotation, toTarget, marchSpeed,
	                                 turnSpeed);

	mRotation.x *= isFalling() ? 0.0f : 1.0f;
	mRotation.z *= isFalling() ? 0.0f : 1.0f;
}

JGeometry::TVec3<f32> TKukku::calcMomentum(f32 speed)
{
	JGeometry::TQuat4<f32> quat = SMS_Eular2Quat(mRotation);
	JGeometry::TVec3<f32> momentum(0.0f, 0.0f, speed);

	quat.rotate(momentum);
	return momentum;
}

void TKukku::doRecoverToCurPathNode() { doFlyToCurPathNode(); }

BOOL TKukku::doHabataki()
{
	JGeometry::TVec3<f32> velocity = mVelocity;
	velocity.scale(getKukkuParams()->mAirFric.get());
	velocity.y += getKukkuParams()->mUpperVelocityY.get();
	bool stopped = false;
	if (-0.1f < velocity.y) {
		stopped    = true;
		velocity.y = 0.0f;
	}
	mVelocity = velocity;
	return stopped;
}

void TKukku::decideFlyingAnm()
{
	if (getMActor()->checkCurAnm("tori_back", 0))
		changeBck("tori_back");
	else
		changeBck("tori_wait");
}

void TKukku::shotBall()
{
	if (getShootTimer() >= 0) {
		mShootTimer--;
		return;
	}

	TKukkuBall* ball = getUnusedBall();
	if (ball) {
		JGeometry::TVec3<f32> velocity(0.0f, 1.0f, 0.0f);
		velocity.setLength(getKukkuParams()->mShootSpeed.get());
		J3DModel* model           = getModel();
		JUTNameTab* names         = model->getModelData()->getJointName();
		s32 idx                   = names->getIndex("null_osen");
		JGeometry::TVec3<f32> pos = mPosition;
		ball->startToMove(pos, velocity);
		mShootTimer = getKukkuParams()->mShootInterval.get();
		SMSGetMSound()->startSoundActor(MSD_SE_EN_TORI_SHIT, &mPosition, 0,
		                                nullptr, 0, 4);
	}
}

void TKukku::dropCoins()
{
	if (mDroppedCoins <= 10) {
		if (mDroppedCoins == 10 && mOneUp) {
			mDroppedCoins++;
			mOneUp->appear();
			mOneUp->JSGSetTranslation(mPosition);
			mOneUp->setVelocityAndFlag10(0.0f, 0.0f, 0.0f);
		} else {
			int index = 4.0f * MsRandF();
			if (index < 1)
				index = 1;
			else if (index > 3)
				index = 3;
			int num = cDropCoinNumTable[index];

			JGeometry::TQuat4<f32> step;
			f32 angleStep = (M_PI * 2) / num;
			step.setEulerY(angleStep);
			JGeometry::TQuat4<f32> tilt;
			tilt.setEulerX(M_PI * getKukkuParams()->mDropAngleX.get());

			f32 rot                    = mRotation.y;
			const TKukkuParams* params = getKukkuParams();
			JGeometry::TVec3<f32> velocity
			    = polarXZ(rot, params->mDropSpeed.get());
			tilt.rotate(velocity);
			step.rotate(velocity);

			for (int i = 0; i < num; i++) {
				TMapObjBase* coin
				    = gpItemManager->makeObjAppear(ACTOR_TYPE_COIN);
				if (!coin)
					break;
				coin->appear();
				coin->JSGSetTranslation(mPosition);
				coin->setVelocityAndFlag10(velocity.x, velocity.y, velocity.z);
				if (++mDroppedCoins == 10)
					break;
				step.rotate(velocity);
			}
		}
	}
}

bool TKukku::isFalling() const
{
	const TNerveBase<TLiveActor>* nerve = mSpine->getLatestNerve();
	return nerve == &TNerveKukkuFall::theNerve()
	       || nerve == &TNerveKukkuPostFall::theNerve();
}

bool TKukku::isRecoveringGraph() const
{
	const TNerveBase<TLiveActor>* nerve = mSpine->getLatestNerve();
	if (nerve != &TNerveKukkuRecoverGraph::theNerve())
		return false;
	return true;
}

BOOL TKukku::isDying() const
{
	return mSpine->getLatestNerve() == &TNerveSmallEnemyDie::theNerve();
}

BOOL TKukku::isFindOutMario() const
{
	JGeometry::TVec3<f32> toMario = *gpMarioPos;
	toMario -= mPosition;
	toMario.y = 0.0f;
	f32 range = getKukkuParams()->mSearchRange.get();
	return toMario.squared() < range * range;
}

void TKukku::changeBck(const char* name)
{
	getMActor()->setBck(name);
	setCurAnmSound();
}

void TKukku::setDeadAnm() { changeBck("tori_down"); }

void TKukku::setAfterDeadEffect()
{
	TSmallEnemy::setAfterDeadEffect();
	TSmallEnemyManager* manager = (TSmallEnemyManager*)getManager();
	gpPollution->stamp(manager->getPollutionStampId(), mPosition.x, mPosition.y,
	                   mPosition.z, 1000.0f);
}

f32 TKukku::getWaterDamageRate() const { return 1.0f; }

f32 TKukku::getWaterPowerY() const
{
	return getKukkuParams()->mWaterPowerY.get();
}

TKukkuBall* TKukku::getUnusedBall()
{
	for (TKukkuBall** it = mBalls; it != mBalls + ARRAY_COUNT(mBalls); ++it)
		if ((*it)->isDead())
			return *it;
	return nullptr;
}

TKukkuParams::TKukkuParams(const char* path)
    : TSmallEnemyParams(path)
    , PARAM_INIT(mMarchSpeed, 3.0f)
    , PARAM_INIT(mTurnSpeed, 0.2f)
    , PARAM_INIT(mWaterPowerY, 12.0f)
    , PARAM_INIT(mShootSpeed, 1.0f)
    , PARAM_INIT(mShootInterval, 60)
    , PARAM_INIT(mSearchRange, 800.0f)
    , PARAM_INIT(mHabatakiTimer, 45)
    , PARAM_INIT(mAirFric, 0.97f)
    , PARAM_INIT(mUpperVelocityY, 0.0f)
    , PARAM_INIT(mDropSpeed, 5.0f)
    , PARAM_INIT(mDropAngleX, -0.25f)
{
	TParams::load(mPrmPath);
}

TKukkuManager::TKukkuManager(const char* name)
    : TSmallEnemyManager(name)
{
}

void TKukkuManager::load(JSUMemoryInputStream& stream)
{
	TKukkuParams* params = new TKukkuParams("/enemy/kukku.prm");
	mParams              = params;
	params->mSLAttackRadius.set(30);
	params->mSLAttackHeight.set(30);
	params->mSLDamageRadius.set(100);
	params->mSLDamageHeight.set(100);
	params->mSLBodyRadius.set(5.0f);

	TSmallEnemyManager::load(stream);
}

void TKukkuManager::initCoins() { }

void TKukkuManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "tori.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

const char** TKukku::getBasNameTable() const { return tori_bastable; }

DEFINE_NERVE(TNerveKukkuGraphWander, TLiveActor)
{
	TKukku* kukku = static_cast<TKukku*>(spine->getBody());

	if (spine->getTime() == 0) {
		JGeometry::TVec3<f32> zero(0.0f, 0.0f, 0.0f);
		kukku->mVelocity             = zero;
		kukku->getTracer()->mPrevIdx = -1;
		kukku->goToShortestNextGraphNode();
		kukku->decideFlyingAnm();
	}

	if (kukku->isReachedToGoal()) {
		kukku->goToRandomNextGraphNode();
		if (!kukku->getMActor()->checkCurAnm("tori_wait", 0)) {
			kukku->changeBck("tori_wait");
		}
	}

	if (kukku->isFindOutMario()) {
		kukku->shotBall();
	}

	kukku->doFlyToCurPathNode();
	return false;
}

// UNUSED - 0xfc size from map
// The stripped body left the "tori_hit" string behind in .rodata.
// TODO: this body is 0xc bytes smaller than the map, and the next nerve is a
// guess based on the other nerves here.
DEFINE_NERVE(TNerveKukkuHit, TLiveActor)
{
	TKukku* kukku = static_cast<TKukku*>(spine->getBody());

	if (spine->getTime() == 0) {
		kukku->changeBck("tori_hit");
	}

	if (kukku->checkCurAnmEnd(ANM_TYPE_BCK)) {
		spine->pushAfterCurrent(&TNerveKukkuGraphWander::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveKukkuFall, TLiveActor)
{
	TKukku* kukku = static_cast<TKukku*>(spine->getBody());

	if (spine->getTime() == 0) {
		kukku->changeBck("tori_wait");
		J3DFrameCtrl* ctrl = kukku->getMActor()->getFrameCtrl(ANM_TYPE_BCK);
		ctrl->setRate(2.0f * SMSGetAnmFrameRate());
		kukku->setVelocity(
		    JGeometry::TVec3<f32>(0.0f, -kukku->getWaterPowerY(), 0.0f));
		kukku->dropCoins();
	}

	if (!kukku->checkLiveFlag(LIVE_FLAG_AIRBORNE)) {
		SMS_EasyEmitParticle(PARTICLE_MS_POPO_BOMB_A, &kukku->mPosition,
		                     nullptr, JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
		SMS_EasyEmitParticle(PARTICLE_MS_POPO_BOMB_B, &kukku->mPosition,
		                     nullptr, JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));
		spine->pushAfterCurrent(&TNerveSmallEnemyDie::theNerve());
		return true;
	}

	if (kukku->doHabataki()) {
		spine->pushAfterCurrent(&TNerveKukkuRecoverGraph::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveKukkuPostFall, TLiveActor)
{
	TKukku* kukku = static_cast<TKukku*>(spine->getBody());

	if (spine->getTime() == 0) {
		kukku->changeBck("tori_back");
		kukku->mVelocity = JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f);
	}

	if (kukku->checkCurAnmEnd(0)) {
		if (kukku->getKukkuParams()->mHabatakiTimer.get() < spine->getTime()) {
			spine->pushAfterCurrent(&TNerveKukkuGraphWander::theNerve());
			return true;
		}
	}

	return false;
}

DEFINE_NERVE(TNerveKukkuRecoverGraph, TLiveActor)
{
	TKukku* kukku = static_cast<TKukku*>(spine->getBody());

	if (spine->getTime() == 0) {
		kukku->changeBck("tori_back");
		kukku->mVelocity = JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f);
	}

	if (kukku->getKukkuParams()->mHabatakiTimer.get() < spine->getTime()) {
		spine->pushAfterCurrent(&TNerveKukkuGraphWander::theNerve());
		return true;
	}

	kukku->doRecoverToCurPathNode();

	return false;
}
