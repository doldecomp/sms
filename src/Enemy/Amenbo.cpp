#include <Enemy/Amenbo.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <System/Particles.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/MirrorActor.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <Map/MapCollisionEntry.hpp>
#include <Map/MapMirror.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/ModelWaterManager.hpp>

static const char* amenbo_bastable[] = {
	nullptr, "/scene/amenbo/bas/amenbo_hit1_loop.bas",
	nullptr, "/scene/amenbo/bas/amenbo_run1.bas",
	nullptr, nullptr,
	nullptr,
};

namespace {

const char* const cJointNames[] = {
	"effrleg1",
	"effrarm1",
	"efflleg1",
	"efflarm1",
};

}

TAmenbo::TAmenbo(const char* name)
    : TSmallEnemy(name)
{
	onLiveFlag(LIVE_FLAG_NO_SHADOW);
}

void TAmenbo::init(TLiveManager* manager)
{
	mManager = manager;
	mManager->manageActor(this);
	mMActorKeeper = new TMActorKeeper(mManager, 1);
	mMActor       = mMActorKeeper->createMActor("amenbo_model1.bmd", 0);

	mSpine->initWith(&TNerveAmenboWalk::theNerve());

	initCollision();
	initParticle();
	initAnmSound();
	unk1E8 = new TMirrorActor("アメンボくんin鏡");
	unk1E8->init(getModel(), TMirrorActor::MIRROR_ACTOR_FLAG_SDL_MODEL
	                             | TMirrorActor::MIRROR_ACTOR_FLAG_UNK10);
	mInitialPosition.set(mPosition);
	mQuat.set(0.0f, 0.0f, 0.0f, 1.0f);
	mIsChasingMario        = false;
	mWaterGunHitCooldown   = 0;
	mSearchDisableCooldown = 0;
	mOutOfWaterDeathTimer  = 0;
	for (int i = 0; i < 4; ++i) {
		EffectOnJoint* effect = &unk1EC[i];
		effect->mJointIdx
		    = getModel()->getModelData()->getJointName()->getIndex(
		        cJointNames[i]);
	}
}

void TAmenbo::reset() { }

void TAmenbo::kill()
{
	unk1E8->onFlag(TMirrorActor::MIRROR_ACTOR_FLAG_HIDDEN);
	TSmallEnemy::kill();
}

void TAmenbo::initCollision()
{
	initHitActor(ACTOR_TYPE_AMENBO, 2,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_ENEMY | HIT_CATEGORY_BOSS,
	             60.0f, 120.0f, 100.0f, 150.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
	mWallRadius = getSaveParam2()->mSLWallRadius.get();
	unk1E4      = new TMapCollisionWarp;
	unk1E4->init("/scene/amenbo/col/amenbo.col", 0x8000, nullptr);
}

void TAmenbo::initParticle()
{
	SMS_LoadParticle("/scene/amenbo/jpa/ms_ame_hamon.jpa",
	                 AMENBO_JPA_MS_AME_HAMON);
}

void TAmenbo::bind()
{
	if (checkLiveFlag(LIVE_FLAG_NO_BIND))
		return;

	JGeometry::TVec3<f32> local_14 = mPosition;
	local_14.y += mHeadHeight;
	local_14 += mPositionDelta;
	local_14 += mVelocity;

	mVelocity.y -= getGravityY();

	if (mVelocity.y < mVelocityMinY)
		mVelocity.y = mVelocityMinY;

	mGroundHeight = gpMap->checkGround(local_14.x, local_14.y + mHeadHeight,
	                                   local_14.z, &mGroundPlane);
	mGroundHeight += 1.0f;
	if (local_14.y <= mGroundHeight + 0.05f) {
		if (mGroundPlane->isIllegalData())
			kill();

		offLiveFlag(LIVE_FLAG_AIRBORNE);

		if (mGroundPlane->isWaterSurface() || mGroundPlane->isSea()
		    || mGroundPlane->isPool()) {
			mVelocity.y           = 0.0f;
			mOutOfWaterDeathTimer = 0;
		} else {
			mVelocity.zero();
			mOutOfWaterDeathTimer += 1;
		}
		local_14.y = mGroundHeight;
	} else {
		onLiveFlag(LIVE_FLAG_AIRBORNE);
	}

	gpMap->isTouchedOneWallAndMoveXZ(&local_14.x, local_14.y + mHeadHeight,
	                                 &local_14.z, mWallRadius);

	local_14.y -= mHeadHeight;

	mPositionDelta = local_14 - mPosition;
}

void TAmenbo::control()
{
	if (!canTakeWaterHit())
		mWaterGunHitCooldown--;

	if (isSearchDisabled())
		mSearchDisableCooldown--;

	updateCollision();

	if (SMS_AskJumpIntoWaterEffectExist()) {
		checkMarioWaterIn();
	}

	TLiveActor::control();
}

void TAmenbo::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TSmallEnemy::perform(cue, graphics);
	if (checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
		if (gpMirrorModelManager->isInMirror(mPosition)) {
			if (cue & CUE_CALC_ANIM) {
				calcRootMatrix();
				mMActor->calc();
			}
			if (cue & CUE_CALC_VIEW)
				mMActor->viewCalc();
		}
	}
}

void TAmenbo::checkMarioWaterIn()
{
	JGeometry::TVec3<f32> local_60;

	if (!isOverTerritory(&local_60) && mSearchDisableCooldown <= 0) {
		if (isFreeze() && !isChangedBlock()) {
			decideTargetOnFingingMario();
			mSpine->reset();
			mSpine->setNext(&TNerveAmenboTurn::theNerve());
			mVelocity = JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f);
		}
	}
}

void TAmenbo::updateCollision()
{
	if (!isFreeze() && !mMActor->checkCurAnm("amenbo_hit1_end", ANM_TYPE_BCK)) {
		activateJumpBase();
	} else {
		deactivateJumpBase();
	}
}

BOOL TAmenbo::receiveMessage(THitActor* sender, u32 message)
{
	if (checkLiveFlag(LIVE_FLAG_DEAD))
		return false;

	switch (message) {
	case HIT_MESSAGE_TRAMPLE:
	case HIT_MESSAGE_HIP_DROP:
		return false;

	default:
		return TSmallEnemy::receiveMessage(sender, message);
	}
}

void TAmenbo::behaveToWater(THitActor* param_1)
{
	if (mWaterGunHitCooldown <= 0 && isWaterFromWaterGun(param_1)) {
		mWaterGunHitCooldown = 45;
		mSpine->reset();
		mSpine->setNext(&TNerveAmenboHitWater::theNerve());
	}
}

void TAmenbo::calcRootMatrix()
{
	if (isTaken()) {
		TSmallEnemy::calcRootMatrix();
		return;
	}

	TPosition3f mtx;
	mtx.setQT(mQuat, mPosition);
	getModel()->setBaseScale(mScaling);
	getModel()->setBaseTRMtx(mtx);
	MtxPtr baseMtx = getModel()->getBaseTRMtx();
	baseMtx[1][3] += mHeadHeight;

	updateRipple();
}

void TAmenbo::forceKill()
{
	if (mOutOfWaterDeathTimer < 600)
		return;

	// amenbo die if no water ;(
	if (mSpine->getLatestNerve() != &TNerveSmallEnemyDie::theNerve()) {
		onLiveFlag(TSmallEnemy::LIVE_FLAG_NO_ITEM_DROPS);
		kill();
	}
}

bool TAmenbo::isCollidMove(THitActor* param_1) { return param_1 != this; }

bool TAmenbo::doKeepDistance() { return !isAttacking(); }

void TAmenbo::attackToMario()
{
	if (isAttacking())
		sendAttackMsgToMario();
}

void TAmenbo::setDeadAnm()
{
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->init(1);
	mMActor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(0.0f);
}

bool TAmenbo::changeByJuice()
{
	if (!TSmallEnemy::changeByJuice())
		return false;

	unk1E8->onFlag(TMirrorActor::MIRROR_ACTOR_FLAG_HIDDEN);
	return true;
}

void TAmenbo::updateRipple()
{
	for (int i = 0; i < 4; ++i) {
		EffectOnJoint* effect = &unk1EC[i];
		MtxPtr mtx3           = getModel()->getAnmMtx(effect->mJointIdx);
		effect->mPos.set(mtx3[0][3], mtx3[1][3], mtx3[2][3]);
		if (JPABaseEmitter* emitter
		    = gpMarioParticleManager->emitAndBindToPosPtr(
		        AMENBO_JPA_MS_AME_HAMON, &effect->mPos, 1, effect)) {
			JGeometry::TVec3<f32> scale(3.0f, 3.0f, 3.0f);
			emitter->setGlobalScale(scale);
		}
	}
}

void TAmenbo::changeBck(const char* param_1, f32 param_2)
{
	getMActor()->setBck(param_1);
	setCurAnmSound();
	getMActor()
	    ->getFrameCtrl(ANM_TYPE_BCK)
	    ->setRate(SMSGetAnmFrameRate() * param_2);
}

void TAmenbo::prepareWalk()
{
	JGeometry::TVec3<f32> forward;
	mQuat.getZDir(forward);

	f32 speed = (mIsChasingMario ? getSaveParam2()->mAttackSpeed
	                             : getSaveParam2()->mSpeed)
	                .get();

	forward *= speed;
	mVelocity = forward;
}

bool TAmenbo::doWalk()
{
	bool result = false;

	JGeometry::TVec3<f32> vel = mVelocity;
	vel *= getSaveParam2()->mWaterFric.get();
	f32 eps = getSaveParam2()->mEpsilon.get();
	if (vel.x * vel.x + vel.z * vel.z < eps * eps) {
		result = true;
		vel.zero();
	}
	mVelocity = vel;

	return result;
}

bool TAmenbo::doAdjustTarget()
{
	f32 frame = mMActor->getFrameCtrl(ANM_TYPE_BCK)->getFrame();
	unk1E0    = frame * (1.0f / 63.0f);

	if (1.0f <= unk1E0)
		unk1E0 = 1.0f;

	mQuat.slerp(unk1C0, unk1D0, unk1E0);
	mQuat.normalize();

	return isStartMoving();
}

void TAmenbo::doChangeWaitAnm()
{
	if (checkCurAnmEnd(ANM_TYPE_BCK)) {
		if (mMActor->checkCurAnm("amenbo_wait1_start", ANM_TYPE_BCK))
			changeBck("amenbo_wait1_loop", 1.0f);
		else if (mMActor->checkCurAnm("amenbo_wait1_loop", ANM_TYPE_BCK))
			changeBck("amenbo_wait1_end", 1.0f);
		else
			changeBck("amenbo_wait1_start", 1.0f);
	}
}

void TAmenbo::decideTarget()
{
	mIsChasingMario = false;

	JGeometry::TVec3<f32> local_cc;

	if (isOverTerritory(&local_cc)) {
		local_cc.normalize();
		setWalkDir(local_cc);
		return;
	}

	if (isFindOutMario()) {
		decideTargetOnFingingMario();
		return;
	}

	JGeometry::TQuat4<f32> q;
	q.setRotate(JGeometry::TVec3<f32>(0.0f, 1.0f, 0.0f),
	            (1.5f - MsRandF()) * JGeometry::TUtil<f32>::PI());
	setWalkDir(q);
}

void TAmenbo::decideTargetOnFingingMario()
{
	JGeometry::TVec3<f32> diff = SMS_GetMarioPos();
	diff -= mPosition;
	diff.y = 0.0f;
	diff.normalize();

	setWalkDir(diff);

	mIsChasingMario        = true;
	mSearchDisableCooldown = getSaveParam2()->mIsNotSearchTimerMax.get();
}

void TAmenbo::setWalkDir(const JGeometry::TVec3<f32>& param_1)
{
	unk1D0.setRotate(JGeometry::TVec3<f32>(0.0f, 0.0f, 1.0f), param_1, 1.0f);
	unk1C0 = getQuat();
	unk1E0 = 0.0f;
}

void TAmenbo::setWalkDir(const JGeometry::TQuat4<f32>& param_1)
{
	unk1C0 = getQuat();
	unk1D0.set(param_1);
	unk1D0.mul(unk1D0, mQuat);
	unk1E0 = 0.0f;
}

bool TAmenbo::isWalking() const
{
	return mSpine->getLatestNerve() == &TNerveAmenboWalk::theNerve();
}

bool TAmenbo::isStartMoving() const
{
	return mMActor->getFrameCtrl(ANM_TYPE_BCK)->checkPass(63.0f);
}

bool TAmenbo::isFindOutMario() const
{
	if (!SMS_CheckMarioFlag(MARIO_FLAG_IN_SHALLOW_WATER)
	    && !SMS_GetMarioGroundPlane()->isWaterSurface()
	    && !SMS_CheckMarioFlag(MARIO_FLAG_IN_WATER))
		return false;

	JGeometry::TVec3<f32> diff = SMS_GetMarioPos();
	diff -= mPosition;

	f32 range = getSaveParam2()->mSearchRange.get();
	if (abs(diff.y) < getSaveParam2()->mSearchHeight.get()) {
		diff.y = 0;
		if (diff.squared() < range * range)
			return true;
	}

	return false;
}

bool TAmenbo::isOverTerritory(JGeometry::TVec3<f32>* param_1) const
{
	param_1->set(mInitialPosition);
	*param_1 -= mPosition;
	param_1->y            = 0.0f;
	TAmenboParams* params = (TAmenboParams*)getSaveParam();
	return params->mTerritoryRange.get() * params->mTerritoryRange.get()
	       < param_1->squared();
}

bool TAmenbo::isAttacking() const
{
	const TNerveBase<TLiveActor>* latest   = mSpine->getLatestNerve();
	const TNerveBase<TLiveActor>* hitWater = &TNerveAmenboHitWater::theNerve();
	if (latest != hitWater)
		return true;

	if (mMActor->checkCurAnm("amenbo_hit1_end", ANM_TYPE_BCK))
		return true;

	return false;
}

bool TAmenbo::isFreeze() const
{
	return mSpine->getLatestNerve() != &TNerveAmenboHitWater::theNerve();
}

bool TAmenbo::isChangedBlock() const
{
	return mSpine->getLatestNerve() == &TNerveSmallEnemyChange::theNerve();
}

bool TAmenbo::isWaterFromWaterGun(THitActor* param_1)
{
	TWaterHitActor* water = (TWaterHitActor*)param_1;
	return gpModelWaterManager->getParticleFlag(water) & 0x40;
}

void TAmenbo::activateJumpBase()
{
	if (isActivateJumpBase())
		deactivateJumpBase();

	unk1E4->setUpTrans(mPosition);
	onHitFilter(HIT_FILTER_NO_ATTACK);
	mDamageRadius = 215.0f;
	mDamageHeight = 120.0f;
	calcEntryRadius();
	onLiveFlag(LIVE_FLAG_NO_BIND);
}

void TAmenbo::deactivateJumpBase()
{
	if (!isActivateJumpBase())
		return;

	unk1E4->remove();
	offHitFilter(HIT_FILTER_NO_ATTACK);
	setDamageParams(100.0f, 150.0f);
	offLiveFlag(LIVE_FLAG_NO_BIND);
}

bool TAmenbo::isActivateJumpBase() const { return unk1E4->isSetUp(); }

TAmenboParams::TAmenboParams(const char* path)
    : TSmallEnemyParams(path)
    , PARAM_INIT(mSpeed, 10.0f)
    , PARAM_INIT(mAttackSpeed, 15.0f)
    , PARAM_INIT(mWaterFric, 0.995f)
    , PARAM_INIT(mEpsilon, 1.0f)
    , PARAM_INIT(mIsNotSearchTimerMax, 240)
    , PARAM_INIT(mSearchRange, 1000.0f)
    , PARAM_INIT(mSearchHeight, 200.0f)
    , PARAM_INIT(mTerritoryRange, 5000.0f)
    , PARAM_INIT(mHitWaterTimer, 600)
    , PARAM_INIT(mPreAttackTimer, 90)
{
	TParams::load(mPrmPath);
}

TAmenboManager::TAmenboManager(const char* name)
    : TSmallEnemyManager(name)
{
}

void TAmenboManager::load(JSUMemoryInputStream& stream)
{
	TAmenboParams* params = new TAmenboParams("/enemy/amenbo.prm");

	mParams = params;

	params->mSLAttackRadius.set(60);
	params->mSLAttackHeight.set(120);
	params->mSLDamageRadius.set(100);
	params->mSLDamageHeight.set(150);
	params->mSLWallRadius.set(150.0f);

	TSmallEnemyManager::load(stream);
}

void TAmenboManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "amenbo_model1.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

const char** TAmenbo::getBasNameTable() const { return amenbo_bastable; }

DEFINE_NERVE(TNerveAmenboSearch, TLiveActor)
{
	TAmenbo* self = (TAmenbo*)spine->getBody();
	if (spine->getTime() == 0) {
		self->decideTarget();
		spine->pushAfterCurrent(&TNerveAmenboTurn::theNerve());
		return true;
	}

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		self->decideTargetOnFingingMario();
		spine->pushAfterCurrent(&TNerveAmenboTurn::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveAmenboTurn, TLiveActor)
{
	TAmenbo* self = (TAmenbo*)spine->getBody();
	if (spine->getTime() == 0) {
		self->changeBck("amenbo_run1", self->mIsChasingMario ? 3.0f : 1.0f);
	}

	JGeometry::TVec3<f32> vel = self->getVelocity();
	vel *= 0.9f;
	self->setVelocity(vel);

	if (self->doAdjustTarget()) {
		if (self->mIsChasingMario) {
			spine->pushAfterCurrent(&TNerveAmenboPreAttack::theNerve());
		} else {
			spine->pushAfterCurrent(&TNerveAmenboWalk::theNerve());
		}
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveAmenboPreAttack, TLiveActor)
{
	TAmenbo* self = (TAmenbo*)spine->getBody();
	if (spine->getTime() == 0) {
		self->changeBck("amenbo_hit1_loop", 2.0f);
	}

	if (self->getSaveParam2()->mPreAttackTimer.get() < spine->getTime()) {
		self->changeBck("amenbo_run1", self->mIsChasingMario ? 3.0f : 1.0f);
		self->getMActor()->getFrameCtrl(ANM_TYPE_BCK)->setFrame(63.0f);
		spine->pushAfterCurrent(&TNerveAmenboWalk::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveAmenboWalk, TLiveActor)
{
	TAmenbo* self = (TAmenbo*)spine->getBody();

	if (spine->getTime() == 0) {
		self->prepareWalk();
	}

	if (self->doWalk()) {
		spine->pushAfterCurrent(&TNerveAmenboSearch::theNerve());
		return true;
	}

	self->doChangeWaitAnm();

	return false;
}

DEFINE_NERVE(TNerveAmenboHitWater, TLiveActor)
{
	TAmenbo* self = (TAmenbo*)spine->getBody();

	if (spine->getTime() == 0) {
		if (self->getMActor()->checkCurAnm("amenbo_hit1_end", ANM_TYPE_BCK)
		    || self->getMActor()->checkCurAnm("amenbo_hit1_loop",
		                                      ANM_TYPE_BCK)) {
			self->changeBck("amenbo_hit1_loop", 1.0f);
		} else if (!self->getMActor()->checkCurAnm("amenbo_hit1_start",
		                                           ANM_TYPE_BCK)) {
			self->changeBck("amenbo_hit1_start", 1.0f);
		}
	}

	self->setVelocity(JGeometry::TVec3<f32>(0.0f));

	if (self->checkCurAnmEnd(ANM_TYPE_BCK)) {
		if (self->getMActor()->checkCurAnm("amenbo_hit1_start", ANM_TYPE_BCK))
			self->changeBck("amenbo_hit1_loop", 1.0f);
		else if (self->getMActor()->checkCurAnm("amenbo_hit1_loop",
		                                        ANM_TYPE_BCK)
		         && self->getSaveParam2()->mHitWaterTimer.get()
		                < spine->getTime())
			self->changeBck("amenbo_hit1_end", 1.0f);
		else if (self->getMActor()->checkCurAnm("amenbo_hit1_end",
		                                        ANM_TYPE_BCK)) {
			spine->pushAfterCurrent(&TNerveAmenboSearch::theNerve());
			return true;
		}
	}

	return false;
}
