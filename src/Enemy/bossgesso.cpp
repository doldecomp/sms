#include <Enemy/BossGesso.hpp>
#include <Enemy/BossGessoTentacle.hpp>
#include <Enemy/BossGessoPolDrop.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/EffectObj.hpp>
#include <Enemy/NameKuri.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <Map/Map.hpp>
#include <Map/PollutionManager.hpp>
#include <MoveBG/ItemManager.hpp>
#include <GC2D/GCConsole2.hpp>
#include <Player/Mario.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/ModelWaterManager.hpp>
#include <Camera/CameraShake.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <System/MSoundMainSide.hpp>
#include <Strategic/Spine.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Strategy.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DCluster.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <stdlib.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

const char* bgeso_bastable[] = {
	nullptr,
	"/scene/bgeso/bas/bgeso_cannon.bas",
	nullptr,
	"/scene/bgeso/bas/bgeso_damage.bas",
	nullptr,
	"/scene/bgeso/bas/bgeso_eyedamage.bas",
	"/scene/bgeso/bas/bgeso_fly.bas",
	"/scene/bgeso/bas/bgeso_hit.bas",
	nullptr,
	"/scene/bgeso/bas/bgeso_limit.bas",
	"/scene/bgeso/bas/bgeso_osen.bas",
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	"/scene/bgeso/bas/bgeso_roll_all_start.bas",
	nullptr,
	"/scene/bgeso/bas/bgeso_roll_start.bas",
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	"/scene/bgeso/bas/bgeso_wait.bas",
	"/scene/bgeso/bas/bgeso_wait2.bas",
	"/scene/bgeso/bas/bgeso_wait3.bas",
};

static void getAttackModeStr(int) { }

static BOOL isNozzleWater(THitActor* param_1)
{
	if (!param_1->isActorType(ACTOR_TYPE_WATER))
		return FALSE;

	TWaterHitActor* water = static_cast<TWaterHitActor*>(param_1);
	return gpModelWaterManager->checkParticleFlag(water, 0x40);
}

TBossGessoParams::TBossGessoParams(const char* path)
    : TSpineEnemyParams(path)
    , PARAM_INIT(mSLUnisonInter, 2000)
    , PARAM_INIT(mSLUnisonHoming, 200)
    , PARAM_INIT(mSLSingleHoming, 200)
    , PARAM_INIT(mSLBeakHoming, 200)
    , PARAM_INIT(mSLRegenFoot, 4800)
    , PARAM_INIT(mSLAmputeeTime, 1200)
    , PARAM_INIT(mSLRestTime, 360)
    , PARAM_INIT(mSLStunTime, 1200)
    , PARAM_INIT(mSLBeakDamageHeight, 150.0f)
    , PARAM_INIT(mSLBeakDamageRadius, 150.0f)
    , PARAM_INIT(mSLBeakLengthLimit, 1200.0f)
    , PARAM_INIT(mSLBeakLengthDamage, 600.0f)
    , PARAM_INIT(mSLBeakLengthPollute, 500.0f)
    , PARAM_INIT(mSLUnisonAttackSpeed, 2.0f)
    , PARAM_INIT(mSLDoubleAttackSpeed, 1.2f)
    , PARAM_INIT(mSLSkipRopeAttackSpeed, 1.0f)
    , PARAM_INIT(mSLSingleAttackLen, 2200.0f)
    , PARAM_INIT(mSLDoubleAttackLen, 1900.0f)
    , PARAM_INIT(mSLUnisonAttackLen, 1900.0f)
    , PARAM_INIT(mSLForceUnisonLen, 800.0f)
    , PARAM_INIT(mSLGuardLen, 500.0f)
    , PARAM_INIT(mSLTentacleStretch, 0.1f)
    , PARAM_INIT(mSLBeakStretch, 0.07f)
    , PARAM_INIT(mSLEyeDamageRadius, 100.0f)
    , PARAM_INIT(mSLEyeDamageHeight, 150.0f)
    , PARAM_INIT(mSLShootRadius, 8000.0f)
    , PARAM_INIT(mSLBlurJoint, 10)
    , PARAM_INIT(mSLBlurScale, 1.0f)
    , PARAM_INIT(mSLColumnScale, 3.0f)
    , PARAM_INIT(mSLSightAngle, 120.0f)
    , PARAM_INIT(mSLAmputeeWait, 720)
{
	TParams::load(mPrmPath);
}

TBGBeakHit::TBGBeakHit(TBossGesso* owner, const char* name)
    : TTakeActor(name)
    , mOwner(owner)
{
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);

	initHitActor(ACTOR_TYPE_BOSS_GESSO_BEAK_TAKE_HIT, 1, HIT_CATEGORY_PLAYER,
	             0.0f, 0.0f, mOwner->getSaveParams()->mSLBeakDamageRadius.get(),
	             mOwner->getSaveParams()->mSLBeakDamageHeight.get());
	offHitFilter(HIT_FILTER_NO_COLLISION);
	unkA4.zero();
}

MtxPtr TBGBeakHit::getTakingMtx() { return unk74; }

// TODO: fake
static inline JGeometry::TVec3<f32> fromPolar(f32 theta, f32 radius)
{
	f32 c = radius * MsCos(theta);
	f32 s = radius * MsSin(theta);
	return JGeometry::TVec3<f32>(s, 0.0f, c);
}

BOOL TBGBeakHit::moveRequest(const JGeometry::TVec3<f32>& where_to)
{
	f32 stretch = mOwner->getSaveParams()->mSLBeakStretch.get();

	unkA4 = fromPolar(gpMarioOriginal->getIntendedYaw(),
	                  stretch * gpMarioOriginal->mIntendedMag);

	JGeometry::TVec3<f32> delta = mOwner->mPosition;
	delta -= where_to;
	delta.scale(0.001f);
	unkA4 += delta;

	mPosition = where_to;
	return false;
}

BOOL TBGBeakHit::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->isActorType(ACTOR_TYPE_WATER)) {
		if (!isNozzleWater(sender))
			return true;

		mOwner->gotEyeDamage();

		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT,
		                             &sender->getPosition(), 0, nullptr);
		return true;
	}

	if (mOwner->getAttackMode() == TBossGesso::ASTATE_GUARD)
		return false;

	if (mOwner->getLatestNerve() == &TNerveBGPollute::theNerve()
	    || mOwner->getLatestNerve() == &TNerveBGPolDrop::theNerve()
	    || mOwner->getLatestNerve() == &TNerveBGBeakDamage::theNerve())
		return false;

	if (sender->getActorType() == ACTOR_TYPE_MARIO) {
		if (message == HIT_MESSAGE_TAKE) {
			TTakeActor* actor = (TTakeActor*)sender;
			if (actor->getHeldObject() != nullptr
			    && actor->getHeldObject() != this)
				return false;

			mHolder = actor;

			if (mOwner->unk190.color.a != 0)
				mOwner->showMessage(0xE0028);

			return true;
		}

		if (message == HIT_MESSAGE_THROWN || message == HIT_MESSAGE_DETACH) {
			JGeometry::TVec3<f32> delta = mPosition;
			delta -= mOwner->getPosition();
			f32 lenDamage = mOwner->getSaveParams()->mSLBeakLengthDamage.get();
			f32 beakPullDist     = delta.length();
			bool damageOnRelease = beakPullDist >= lenDamage;

			if (damageOnRelease)
				mOwner->gotBeakDamage();

			mHolder = nullptr;
			return true;
		}
	}

	return false;
}

void TBGBeakHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		mOwner->getJointTransByIndex(26, &mPosition);
		mPosition.y -= mDamageHeight * 0.5f;

		ensureTakeSituation();
		if (mHolder != nullptr && !unkA4.isZero()) {
			mPosition += unkA4;
			JGeometry::TVec3<f32> delta = mHolder->getPosition();
			delta += unkA4;
			mHolder->moveRequest(delta);
			unkA4.zero();
		}

		if (mHolder != nullptr) {
			JGeometry::TVec3<f32> us2mario = SMS_GetMarioPos();
			us2mario -= mOwner->getPosition();
			if (!us2mario.isZero())
				VECNormalize(&us2mario, &us2mario);
			else
				us2mario.set(0.0f, 0.0f, 1.0f);

			JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
			JGeometry::TVec3<f32> offset = us2mario;
			JGeometry::TVec3<f32> perp;
			perp.cross2(up, us2mario);
			if (!perp.isZero())
				VECNormalize(&perp, &perp);
			else
				perp.set(1.0f, 0.0f, 0.0f);

			unk74.setXYZDir(perp, up, us2mario);

			offset.scale(mDamageRadius);
			offset += mPosition;
			unk74.setTrans(offset);

			JGeometry::TVec3<f32> ownerToUs = mPosition;
			ownerToUs -= mOwner->getPosition();
			f32 beakPullDist = ownerToUs.length();

			f32 lenPollute
			    = mOwner->getSaveParams()->mSLBeakLengthPollute.get();
			if (mOwner->unk190.color.a != 0 && beakPullDist >= lenPollute) {
				mHolder->receiveMessage(this, HIT_MESSAGE_DETACH);
			}

			f32 lenLimit = mOwner->getSaveParams()->mSLBeakLengthLimit.get();
			if (beakPullDist >= lenLimit) {
				mHolder->receiveMessage(this, HIT_MESSAGE_DETACH);
				mOwner->gotBeakDamage();
			}
		}
	}
}

TBGEyeHit::TBGEyeHit(TBossGesso* owner, int joint_index, const char* name)
    : THitActor(name)
    , mOwner(owner)
    , mJointIndex(joint_index)
{
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);

	initHitActor(ACTOR_TYPE_BOSS_GESSO_EYE_HIT, 1, HIT_CATEGORY_WATER, 0.0f,
	             0.0f, mOwner->getSaveParams()->mSLEyeDamageRadius.get(),
	             mOwner->getSaveParams()->mSLEyeDamageHeight.get());
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TBGEyeHit::receiveMessage(THitActor* sender, u32 message)
{
	if (mOwner->getAttackMode() == 3)
		return false;

	if (sender->getActorType() == ACTOR_TYPE_WATER
	    && message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		mOwner->gotEyeDamage();
		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT, &sender->mPosition,
		                             0, nullptr);
		return true;
	}

	return mOwner->receiveMessage(sender, message);
}

void TBGEyeHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);
	if (cue & CUE_CALC_ANIM)
		mOwner->getJointTransByIndex(mJointIndex, &mPosition);
}

TBGBodyHit::TBGBodyHit(TBossGesso* owner, int joint_index, const char* name)
    : THitActor(name)
    , mOwner(owner)
    , mJointIndex(joint_index)
{
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);

	initHitActor(ACTOR_TYPE_BOSS_GESSO, 1,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_WATER, 300.0f, 300.0f,
	             300.0f, 300.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

BOOL TBGBodyHit::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->getActorType() == ACTOR_TYPE_WATER
	    && message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT, &sender->mPosition,
		                             0, nullptr);
		return true;
	}

	return mOwner->receiveMessage(sender, message);
}

void TBGBodyHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM)
		mOwner->getJointTransByIndex(mJointIndex, &mPosition);
	THitActor::perform(cue, graphics);
}

TBossGessoMtxCalc::TBossGessoMtxCalc(TBossGesso* owner)
    : M3UMtxCalcSIAnmBlendQuat(true)
    , mOwner(owner)
{
	mMotionBlendRatio = 0.0f;
}

void TBossGessoMtxCalc::joinAnm(int index)
{
	M3UMtxCalcSIAnmBlendQuat::joinAnm(
	    mOwner->getMActorAnmData()->mBckAnms->getAnmPtr(index));
}

void TBossGessoMtxCalc::setAnm(int index)
{
	M3UMtxCalcSIAnmBlendQuat::setAnm(
	    mOwner->getMActorAnmData()->mBckAnms->getAnmPtr(index));
}

void TBossGessoMtxCalc::calc(u16 param_1)
{
	M3UMtxCalcSIAnmBlendQuat::calc(param_1);
	if (param_1 != 26)
		return;

	TBGBeakHit* beak = mOwner->mBeak;
	if (beak != nullptr && beak->isTaken()) {
		TPosition3f& mtx26
		    = (TPosition3f&)*mOwner->getModel()->getAnmMtx(param_1);
		mtx26.mMtx[0][3] = beak->mPosition.x;
		mtx26.mMtx[1][3] = beak->mPosition.y + 50.0f;
		mtx26.mMtx[2][3] = beak->mPosition.z;

		JGeometry::TVec3<f32> local_28 = beak->mPosition;
		local_28 -= mOwner->mPosition;

		// The further the beak is pulled out, the thinner it gets
		f32 scale = VECMag(&local_28);
		if (scale > 0.0f)
			scale = 300.0f / scale;
		else
			scale = 1.0f;

		if (scale > 1.0f)
			scale = 1.0f;

		MTXCopy(mtx26.mMtx, J3DSys::mCurrentMtx);
		int row;
		for (row = 0; row < 3; ++row)
			mtx26.mMtx[row][0] *= scale;
		for (row = 0; row < 3; ++row)
			mtx26.mMtx[row][2] *= scale;
	} else {
		if (mOwner->mAttackMode == 3) {
			MtxPtr mtx26 = mOwner->getModel()->getAnmMtx(param_1);
			mtx26[0][0] *= 0.02f;
			mtx26[1][0] *= 0.02f;
			mtx26[2][0] *= 0.02f;
			MTXCopy(mtx26, J3DSys::mCurrentMtx);
		}
	}
}

TBGBinder::TBGBinder() { }

void TBGBinder::bind(TLiveActor* param_1)
{
	TBossGesso* gesso = (TBossGesso*)param_1;

	JGeometry::TVec3<f32> delta    = gesso->mPositionDelta;
	JGeometry::TVec3<f32> local_3c = gesso->mPosition;
	local_3c += delta;

	if (gesso->isAirborne()) {
		JGeometry::TVec3<f32> local_48 = gesso->getVelocity();
		local_3c += local_48;
		local_48.y -= gesso->getGravityY();
		if (local_48.y < TLiveActor::mVelocityMinY)
			local_48.y = TLiveActor::mVelocityMinY;
		gesso->setVelocity(local_48);
	}

	if (gesso->getSpine()->isNerve(&TNerveBGDie::theNerve())
	    && gesso->getMActor()->checkCurBckFromIndex(6)) {

		gesso->mPositionDelta = local_3c - gesso->mPosition;

		if (SMSGetMarDirector()->getCurrentStage() != 9
		    && gesso->mPosition.y - local_3c.y > 0.0f) {

			const TBGCheckData* pTStack_4c;
			f32 dVar7 = gpMap->checkGround(local_3c.x,
			                               local_3c.y + gesso->getHeadHeight(),
			                               local_3c.z, &pTStack_4c);
			dVar7 += 1.0f;
			const TBGCheckData* pTStack_50;
			f32 dVar8 = gpMap->checkGround(
			    local_3c.x, gesso->mPosition.y + gesso->getHeadHeight(),
			    local_3c.z, &pTStack_50);
			dVar8 += 1.0f;

			if (dVar8 > dVar7) {
				TEffectColumWater* enemy
				    = (TEffectColumWater*)gpConductor->makeOneEnemyAppear(
				        gesso->mPosition, "エフェクト水柱マネージャー",
				        TConductor::RECYCLE_OFFSCREEN);
				if (enemy) {
					TBossGessoParams* params
					    = (TBossGessoParams*)gesso->getSaveParam();
					JGeometry::TVec3<f32> scale(params->mSLColumnScale.get(),
					                            params->mSLColumnScale.get(),
					                            params->mSLColumnScale.get());
					enemy->generate(gesso->mPosition, scale);
				}

				SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_DOWN_DIVE,
				                                &gesso->mPosition, 0, nullptr,
				                                0, 4);

				gesso->definiteRumble();
			}
		}
	} else {
		const TBGCheckData* local_60;
		f32 probeY = local_3c.y + gesso->getHeadHeight();
		f32 fVar1
		    = gpMap->checkGround(local_3c.x, probeY, local_3c.z, &local_60);
		fVar1 += 1.0f;

		if (gesso->mPosition.y - local_3c.y > 0.0f) {
			const TBGCheckData* local_64;
			probeY = gesso->mPosition.y + gesso->getHeadHeight();
			f32 dVar8
			    = gpMap->checkGround(local_3c.x, probeY, local_3c.z, &local_64);
			dVar8 += 1.0f;

			if (dVar8 > fVar1) {
				local_60 = local_64;
				fVar1    = dVar8;
			}
		}

		if (local_3c.y <= fVar1) {
			local_3c.y       = fVar1;
			gesso->mVelocity = JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f);

			gesso->offLiveFlag(LIVE_FLAG_AIRBORNE);
		} else {
			gesso->onLiveFlag(LIVE_FLAG_AIRBORNE);
		}

		gesso->mGroundHeight = fVar1;
		gesso->mGroundPlane  = local_60;

		gesso->mPositionDelta = local_3c - gesso->mPosition;
	}
}

TBGCork::TBGCork(TBossGesso* owner)
    : mOwner(owner)
    , unk4(nullptr)
    , unk8(nullptr)
    , unkC(0)
{
	unk4 = mOwner->getActorKeeper()->createMActor("bgeso_kolk.bmd", 0);
	unk8 = mOwner->getActorKeeper()->createMActor("bgeso_kolk_break.bmd", 0);
}

void TBGCork::crush()
{
	if (unkC)
		return;

	unk8->setBckFromIndex(8);
	unk8->getModel()->setBaseTRMtx(unk4->getModel()->getBaseTRMtx());
	unkC = 1;
}

void TBGCork::perform(u32 cue, JDrama::TGraphics* graphics)
{
	MActor* cork;
	if (unkC == 0) {
		cork = unk4;
		if (cue & CUE_CALC_ANIM)
			cork->getModel()->setBaseTRMtx(mOwner->getModel()->getAnmMtx(27));
	} else {
		cork = unk8;
	}

	cork->perform(cue, graphics);
}

TBossGesso::TBossGesso(const char* name)
    : TSpineEnemy(name)
    , mBeak(nullptr)
    , mMtxCalc(nullptr)
    , mAttackMode(0)
    , mTimeInCurrentAttackMode(0)
    , unk178(nullptr)
    , unk17C(0)
    , mPolDrop(nullptr)
    , unk188(0.0f)
    , mCork(nullptr)
    , unk194(0)
    , unk195(0)
    , unk196(0)
    , unk198(0)
    , unk19C(0)
    , unk1A0(0)
    , unk1A1(0)
    , unk1A4(0.0f)
    , unk1A8(0)
    , unk1AC(0)
    , unk1AE(0)
{
	mBinder    = new TBGBinder;
	mTurnSpeed = 0.2f;
}

void TBossGesso::init(TLiveManager* manager)
{
	mManager = manager;
	mManager->manageActor(this);
	mMActorKeeper = new TMActorKeeper(mManager, 0xf);
	mMActor       = mMActorKeeper->createMActor("bgeso_body.bmd", 0);
	for (int i = 0; i < 4; ++i)
		mTentacles[i] = new TBGTentacle(this, 6, i);
	mBeak     = new TBGBeakHit(this);
	mLeftEye  = new TBGEyeHit(this, 7);
	mRightEye = new TBGEyeHit(this, 4);
	mBody     = new TBGBodyHit(this, 0);

	initHitActor(ACTOR_TYPE_BOSS_GESSO, 5,
	             HIT_CATEGORY_PLAYER | HIT_CATEGORY_WATER, 300.0f, 300.0f,
	             300.0f, 300.0f);
	onHitFilter(HIT_FILTER_NO_COLLISION);

	mSpine->initWith(&TNerveBGWait::theNerve());
	mMtxCalc = new TBossGessoMtxCalc(this);

	J3DMtxCalc* calc = mMtxCalc;
	getMActor()->setBckMtxCalc(calc);

	getMActor()->calc();
	getMActor()->setLightType(LIGHT_TYPE_OBJECT);

	unk178   = getActorKeeper()->createMActor("bgeso_dirty_white.bmd", 0);
	mPolDrop = new TBGPolDrop;

	mPolDrop->setMActors(
	    getActorKeeper()->createMActor("bgeso_osenball.bmd", 0),
	    getActorKeeper()->createMActor("bgeso_osenball_white.bmd", 0));

	mCork = new TBGCork(this);

	J3DModel* model = getMActor()->getModel();
	if (!model->getSkinDeform()) {
		J3DSkinDeform* skinDeform = new J3DSkinDeform;
		model->setSkinDeform(skinDeform, J3D_DEFORM_ATTACH_FLAG_UNK_1);
	}

	reset();

	resetHitPoints();

	offLiveFlag(LIVE_FLAG_ENABLE_CLIPPING);
	getMActor()->offMakeDL();
	onLiveFlag(LIVE_FLAG_NO_SHADOW);
	mScaledBodyRadius = 330.0f;
	initAnmSound();
	unk190 = JUtility::TColor(0, 0, 0, 0xE6);

	mMActor->getModel()
	    ->getModelData()
	    ->getMaterialNodePointer(0)
	    ->getTevBlock()
	    ->setTevKColor(0, &unk190);

	const ResTIMG* image
	    = (const ResTIMG*)JKRGetResource("/scene/map/pollution/H_ma_rak.bti");

	if (image)
		SMS_ChangeTextureAll(mMActor->getModel()->getModelData(),
		                     "H_ma_rak_dummy", *image);
}

void TBossGesso::rumblePad(int param_1, const JGeometry::TVec3<f32>& param_2)
{
	if (!SMS_IsMarioTouchGround4cm())
		return;

	JGeometry::TVec3<f32> delta = *gpMarioPos;
	delta -= param_2;
	f32 fVar2 = delta.length();
	f32 fVar1 = (3000.0f - fVar2) / 1000.0f;

	if (fVar1 < 0.0f)
		return;

	if (fVar1 > 1.0f)
		fVar1 = 1.0f;

	switch (param_1) {
	case 0:
		fVar1 *= 0.4f;
		break;
	case 1:
		fVar1 *= 0.7f;
		break;
	case 2:
		break;
	}

	unk1A4 = fVar1;
	SMSRumbleMgr->start(8, &unk1A4);
}

void TBossGesso::definiteRumble()
{
	unk1A4 = 1.0f;
	SMSRumbleMgr->start(8, &unk1A4);
}

void TBossGesso::continuousRumble() { }

f32 TBossGesso::lenFromToeToMario()
{
	f32 min = 100000.0f;

	for (int i = 0; i < 4; ++i) {
		if (mTentacles[i]->isThing2())
			continue;

		JGeometry::TVec3<f32> tipPos
		    = mTentacles[i]->getLastNode()->getPosition();

		f32 len = tipPos.length();
		if (len < min)
			min = len;
	}

	return min;
}

void TBossGesso::showMessage(u32 param_1)
{
	u32 idx;
	if (param_1 == 0xE0028)
		idx = 3;
	else
		idx = param_1 - 0xE0003;

	u32 flag;
	if (param_1 == 0xE0003)
		flag = 0;
	else
		flag = 1 << idx;

	if ((unk198 & flag) == 0)
		SMSGetMarDirector()->getConsole()->startAppearBalloon(param_1, true);

	unk198 |= flag;
}

void TBossGesso::checkTakeMsg()
{
	if (!unk1A0 && !is2ndFightNow() && mAttackMode == ASTATE_UNK6) {
		JGeometry::TVec3<f32> toMario = SMS_GetMarioPos();
		toMario -= mPosition;

		if (toMario.squared() < 4000000.0f) {
			unk19C++;
			if (unk19C >= 1200) {
				showMessage(0xE0004);
				unk1A0 = 1;
			}
		}
	}
}

void TBossGesso::changeBck(int index)
{
	mMtxCalc->joinAnm(index);
	getMActor()->setBckFrameCtrl(index);

	J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BCK);
	if (ctrl != nullptr) {
		s16 endFrame = ctrl->getEnd();
		unk188       = 10.0f / endFrame;
	}

	const char** table = getBasNameTable();
	setAnmSound(!table ? nullptr : table[index]);
}

// Whether Mario stands inside a cone in front of the boss. `angle` is the full
// width of the cone.
BOOL TBossGesso::inSightAngle(f32 angle)
{
	f32 rotY, diff, halfAngle;

	JGeometry::TVec3<f32> toMario = SMS_GetMarioPos();
	toMario -= mPosition;
	rotY      = MsGetRotFromZaxisY(toMario);
	diff      = MsAngleDiff(rotY, mRotation.y);
	halfAngle = 0.5f * angle;
	return fabsf(diff) < halfAngle ? TRUE : FALSE;
}

BOOL TBossGesso::inSight()
{
	f32 angle = getSaveParams()->mSLSightAngle.get();
	return inSightAngle(angle);
}

BOOL TBossGesso::is2ndFightNow() const
{
	if (SMSGetMarDirector()->getCurrentScenario() == 4)
		return TRUE;

	return FALSE;
}

void TBossGesso::stopIfRoll()
{
	if (mAttackMode != 7)
		return;

	changeAttackMode(ASTATE_SINGLE);

	mSpine->reset();
	mSpine->setNext(&TNerveBGWait::theNerve());

	changeAllTentacleState(0);
}

void TBossGesso::changeAttackMode(int new_mode)
{
	mAttackMode              = new_mode;
	mTimeInCurrentAttackMode = 0;
	switch (mAttackMode) {
	case ASTATE_SINGLE:
	case ASTATE_DOUBLE:
	case ASTATE_SKIP_ROPE:
		break;

	case ASTATE_GUARD:
		for (int i = 0; i < 2; ++i) {
			static int idx[]      = { 1, 3 };
			TBGTentacle* tentacle = mTentacles[idx[i]];
			if (!tentacle->isThing())
				tentacle->changeStateAndFixNodes(TBGTentacle::TSTATE_UNKA);
		}
		break;

	case ASTATE_UNISON:
		changeAllTentacleState(0);
		break;

	case ASTATE_ROLL:
		if ((int)(MsRandF() * 100.0f) < 0x28)
			unk1A1 = true;
		else
			unk1A1 = false;
		changeAllTentacleState(0x8);
		mSpine->reset();
		mSpine->setNext(&TNerveBGRoll::theNerve());
		mSpine->pushAfterCurrent(&TNerveBGWait::theNerve());
		break;

	case ASTATE_SHOOT:
		if (mSpine->getLatestNerve() != &TNerveBGPolDrop::theNerve()
		    && mSpine->getLatestNerve() != &TNerveBGPollute::theNerve()
		    && mSpine->getLatestNerve() != &TNerveBGTentacleDamage::theNerve()
		    && mSpine->getLatestNerve() != &TNerveBGEyeDamage::theNerve()
		    && mSpine->getLatestNerve() != &TNerveBGBeakDamage::theNerve()) {
			mSpine->reset();
			mSpine->setNext(&TNerveBGPolDrop::theNerve());
			mSpine->pushAfterCurrent(&TNerveBGWait::theNerve());
			changeAllTentacleState(0x8);
		}
		break;

	case ASTATE_UNK6:
		mTentacles[0]->changeStateAndFixNodes(0x9);
		break;
	}
}

void TBossGesso::gotTentacleDamage()
{
	if (mSpine->getLatestNerve() == &TNerveBGBeakDamage::theNerve())
		return;

	mSpine->reset();
	mSpine->setNext(&TNerveBGTentacleDamage::theNerve());
	mSpine->pushAfterCurrent(&TNerveBGWait::theNerve());
#if !defined(VERSION_GMSJ01)
	unk1A0 = 1;
#endif
}

void TBossGesso::gotEyeDamage()
{
	if (mSpine->getLatestNerve() == &TNerveBGEyeDamage::theNerve()
	    || mSpine->getLatestNerve() == &TNerveBGBeakDamage::theNerve()
	    || mSpine->getLatestNerve() == &TNerveBGPollute::theNerve())
		return;

	mSpine->reset();
	mSpine->setNext(&TNerveBGEyeDamage::theNerve());
	mSpine->pushAfterCurrent(&TNerveBGWait::theNerve());
}

void TBossGesso::gotBeakDamage()
{
	if (mSpine->getLatestNerve() == &TNerveBGTentacleDamage::theNerve())
		return;

	decHitPoints();

	if (mHitPoints == 0) {
		mSpine->setNext(&TNerveBGDie::theNerve());
	} else {
		mSpine->setNext(&TNerveBGBeakDamage::theNerve());
		mSpine->pushAfterCurrent(&TNerveBGWait::theNerve());
	}
}

void TBossGesso::changeAllTentacleState(int param_1)
{
	for (int i = 0; i < TENTACLE_NUM; ++i) {
		TBGTentacle* tentacle = mTentacles[i];
		if (tentacle->getState() != TBGTentacle::TSTATE_STUN
		    && !tentacle->isThing())
			tentacle->changeStateAndFixNodes(param_1);
	}
}

void TBossGesso::forceAllTentacleState(int param_1)
{
	for (int i = 0; i < TENTACLE_NUM; ++i)
		mTentacles[i]->changeStateAndFixNodes(param_1);
}

void TBossGesso::startPollute()
{
	unk178->setBckFromIndex(4);
	unk17C = 1;
}

void TBossGesso::stopPollute()
{
	unk178->setBckFromIndex(-1);
	unk17C = 0;
}

void TBossGesso::launchPolDrop()
{
	if (mPolDrop->getUnk58())
		return;

	JGeometry::TVec3<f32> local_14;
	if (checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
		local_14 = getPosition();
		local_14.x += 1.0f;
	} else {
		getJointTransByIndex(26, &local_14);
	}

	JGeometry::TVec3<f32> VStack_20;
	SMSCalcJumpVelocityXZ(SMS_GetMarioPos(), local_14, 32.0f, 0.2f, &VStack_20);
	mPolDrop->launch(local_14, VStack_20);

	MtxPtr ptr = getModel()->getAnmMtx(27);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_CANON_B, ptr,
	                                            0, nullptr);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_CANON_A, ptr,
	                                            0, nullptr);

	unk195 += 1;
}

void TBossGesso::setEyeDamageBtp(int damaged)
{
	if (damaged) {
		getMActor()->setBtpFromIndex(1);
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BTP);
		ctrl->setFrame(1.5f);
		ctrl->setRate(0.0f);
		getMActor()->resetDL();
	} else {
		getMActor()->setBtpFromIndex(2);
		J3DFrameCtrl* ctrl = getMActor()->getFrameCtrl(ANM_TYPE_BTP);
		ctrl->setFrame(0.0f);
		getMActor()->resetDL();
	}
}

BOOL TBossGesso::tentacleHeld() const
{
	for (int i = 0; i < TENTACLE_NUM; ++i)
		if (mTentacles[i]->getState() == TBGTentacle::TSTATE_HELD)
			return true;

	return false;
}

BOOL TBossGesso::tentacleAttack()
{
	for (int i = 0; i < TENTACLE_NUM; ++i)
		if (mTentacles[i]->mState == 1)
			return true;

	return false;
}

BOOL TBossGesso::beakHeld() const { return !!mBeak->getHolder(); }

void TBossGesso::tentacleWait() { }

const char** TBossGesso::getBasNameTable() const { return bgeso_bastable; }

BOOL TBossGesso::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->getActorType() == ACTOR_TYPE_WATER
	    && message == HIT_MESSAGE_SPRAYED_BY_WATER) {
		gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT, &sender->mPosition,
		                             0, nullptr);
		return true;
	}

	return false;
}

#pragma dont_inline on
void TBossGesso::doAttackSingle()
{
	if (getLatestNerve() != &TNerveBGPollute::theNerve()) {
		stopPollute();
	}

	if (SMSGetMarDirector()->getMoveTickCount() < 0x1E0
	    || SMSGetMarDirector()->isTalkOrDemoModeNow())
		return;

	if (unk1A8 > 0) {
		unk1A8 -= 1;
		return;
	}

	if (is2ndFightNow()) {

		JGeometry::TVec3<f32> delta = SMS_GetMarioPos();

		if (delta.y + 20.0f < mPosition.y)
			return;

		delta -= mPosition;

		if (delta.squared() > 3610000.0f)
			return;
	}

	for (int i = 0; i < 2; ++i) {
		static const int idxarray[] = { 1, 3 };
		TBGTentacle* tentacle       = mTentacles[idxarray[i]];

		if (inSight() && tentacle->mState == 0) {
			JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
			delta -= tentacle->getFirstNode()->getPosition();

			f32 len = getSaveParams()->mSLSingleAttackLen.get();
			len *= len;
			if (delta.squared() < len) {
				tentacle->changeStateAndFixNodes(1);
				break;
			}
		}
	}

	if (mTentacles[3]->isThing2() && mTentacles[1]->isThing2()
	    && (!mTentacles[2]->isThing2() || !mTentacles[0]->isThing2())) {
		if (mTimeInCurrentAttackMode <= getSaveParams()->mSLUnisonInter.get())
			return;

		if (is2ndFightNow())
			changeAttackMode(ASTATE_ROLL);
		return;
	}

	if (tentacleHeld())
		return;

	JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
	f32 unisonLen               = getSaveParams()->mSLUnisonAttackLen.get();
	unisonLen *= unisonLen;
	f32 forceUnisonLen = getSaveParams()->mSLForceUnisonLen.get();
	forceUnisonLen *= forceUnisonLen;
	// The original asks for the parameters once more and does not use them.
	getSaveParams();
	delta -= mPosition;

	if (mBeak->getHolder() != nullptr
	    && (!mTentacles[3]->isThing2() || !mTentacles[1]->isThing2())) {
		for (int i = 0; i < 2; ++i) {
			static const int idxarray[] = { 1, 3 };
			TBGTentacle* tentacle       = mTentacles[idxarray[i]];
			if (tentacle->mState != 1 && tentacle->mState != 4
			    && tentacle->mState != 5 && tentacle->mState != 3
			    && tentacle->mState != 6)
				tentacle->changeStateAndFixNodes(1);
		}
		return;
	}

	f32 dist = delta.squared();
	if (dist < forceUnisonLen && gpMarioOriginal->isTouchGround4cm()) {
		changeAttackMode(ASTATE_UNISON);
		return;
	}

	if (dist < unisonLen && gpMarioOriginal->isTouchGround4cm()) {
		if (mTimeInCurrentAttackMode > getSaveParams()->mSLUnisonInter.get()) {
			if (is2ndFightNow())
				changeAttackMode(ASTATE_ROLL);
			else
				changeAttackMode(ASTATE_UNISON);
		}
		return;
	}

	if (tentacleAttack())
		return;

	if (mCork->unkC != 0 && unk195 < 3) {
		f32 shootLen = getSaveParams()->mSLShootRadius.get();
		shootLen *= shootLen;
		if (mTimeInCurrentAttackMode > getSaveParams()->mSLUnisonInter.get()
		    && dist < shootLen) {
			if (inSightAngle(60.0f)) {
				changeAttackMode(ASTATE_SHOOT);
			}
		}
		return;
	}

	if (is2ndFightNow() && inSight()
	    && mTimeInCurrentAttackMode > getSaveParams()->mSLUnisonInter.get()) {
		changeAttackMode(ASTATE_ROLL);
		unk195 = 0;
	}
}
#pragma dont_inline off

void TBossGesso::doAttackDouble()
{
	if (mBeak->getHolder() != nullptr || tentacleHeld()) {
		changeAttackMode(ASTATE_SKIP_ROPE);
		return;
	}

	JGeometry::TVec3<f32> delta = mPosition;
	delta -= SMS_GetMarioPos();

	f32 doubleAttackLen2 = getSaveParams()->mSLDoubleAttackLen.get();
	doubleAttackLen2 *= doubleAttackLen2;

	if (inSight()) {
		f32 dist = delta.squared();
		if (dist < doubleAttackLen2) {
			for (int i = 0; i < 2; ++i) {
				static const int idxarray[] = { 0, 2 };
				TBGTentacle* tentacle       = mTentacles[idxarray[i]];
				if (tentacle->getState() == TBGTentacle::TSTATE_WAIT) {
					tentacle->changeStateAndFixNodes(
					    TBGTentacle::TSTATE_ATTACK);
				}
			}
		}
	}

	if (mBeak->getHolder() != nullptr)
		return;

	if (!mTentacles[3]->isThing2() || !mTentacles[1]->isThing2())
		changeAttackMode(ASTATE_SINGLE);
}

void TBossGesso::doAttackSkipRope()
{
	TTakeActor* holder = mBeak->getHolder();
	if (holder != nullptr) {
		changeAttackMode(ASTATE_SKIP_ROPE);
		return;
	}

	if (holder == nullptr && !tentacleHeld()) {
		changeAttackMode(ASTATE_SINGLE);
		return;
	}

	if (inSight()) {
		for (int i = 0; i < 2; ++i) {
			static const int idxarray[] = { 0, 2 };
			TBGTentacle* tentacle       = mTentacles[idxarray[i]];
			if (tentacle->getState() != TBGTentacle::TSTATE_REST
			    && tentacle->getState() != TBGTentacle::TSTATE_ATTACK
			    && tentacle->getState() != TBGTentacle::TSTATE_AMPUTEE
			    && tentacle->getState() != TBGTentacle::TSTATE_STUN
			    && tentacle->getState() != TBGTentacle::TSTATE_HELD
			    && tentacle->getState() != TBGTentacle::TSTATE_HIDE) {
				tentacle->changeStateAndFixNodes(TBGTentacle::TSTATE_ATTACK);
			}
		}
	}
}

void TBossGesso::doAttackUnison()
{
	if (mBeak->getHolder() != nullptr) {
		changeAttackMode(ASTATE_SKIP_ROPE);
		return;
	}
	JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
	delta -= mPosition;

	f32 unisonAttackLen2 = getSaveParams()->mSLUnisonAttackLen.get();
	unisonAttackLen2 *= unisonAttackLen2;

	if (inSight() && gpMarioOriginal->isTouchGround4cm()
	    && delta.squared() < unisonAttackLen2) {

		BOOL noneStarted = true;
		for (int i = 0; i < TENTACLE_NUM; ++i) {
			TBGTentacle* tentacle = mTentacles[i];
			int attackIndex       = mTimeInCurrentAttackMode / 8;
			if (i != attackIndex)
				continue;
			if (tentacle->getState() == TBGTentacle::TSTATE_WAIT) {
				tentacle->changeStateAndFixNodes(TBGTentacle::TSTATE_ATTACK);
				noneStarted = false;
			}
		}

		if (noneStarted && mTimeInCurrentAttackMode > 300)
			changeAttackMode(ASTATE_SINGLE);
	} else {
		for (int i = 0; i < TENTACLE_NUM; ++i) {
			TBGTentacle* tentacle = mTentacles[i];
			if (tentacle->getState() == TBGTentacle::TSTATE_ATTACK)
				return;

			if (!tentacle->isThing2()
			    && tentacle->getState() != TBGTentacle::TSTATE_WAIT
			    && tentacle->getState() != TBGTentacle::TSTATE_REST
			    && tentacle->getState() != TBGTentacle::TSTATE_STUN)
				tentacle->changeStateAndFixNodes(TBGTentacle::TSTATE_REST);
		}

		changeAttackMode(ASTATE_SINGLE);
	}
}

void TBossGesso::doAttackShoot()
{
	if (mBeak->getHolder() != nullptr) {
		changeAttackMode(ASTATE_SINGLE);
		return;
	}

	if (mTimeInCurrentAttackMode > 120
	    && mSpine->getLatestNerve() != &TNerveBGPolDrop::theNerve()) {
		changeAttackMode(ASTATE_SINGLE);
		return;
	}

	if (inSight()) {
		JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
		delta -= mPosition;

		f32 singleAttackLen2 = getSaveParams()->mSLSingleAttackLen.get();
		singleAttackLen2 *= singleAttackLen2;
		f32 dist = delta.squared();
		if (dist < singleAttackLen2) {
			changeAttackMode(ASTATE_SINGLE);
		}
	}
}

void TBossGesso::doAttackGuard()
{
	if (mBeak->getHolder() != nullptr) {
		changeAttackMode(ASTATE_SKIP_ROPE);
		return;
	}

	if (inSight()) {
		JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
		delta -= mPosition;

		f32 guardLen = getSaveParams()->mSLGuardLen.get();
		guardLen *= guardLen;
		if (guardLen < delta.squared()
		    || (mTentacles[3]->isThing2() && mTentacles[1]->isThing2())) {
			changeAllTentacleState(TBGTentacle::TSTATE_WAIT);
			changeAttackMode(ASTATE_SINGLE);
		}
	}
}

void TBossGesso::doAttackRoll()
{
	const TNerveBase<TLiveActor>* rollNerve = &TNerveBGRoll::theNerve();
	const TNerveBase<TLiveActor>* current   = getLatestNerve();
	if (current == rollNerve)
		return;

	changeAllTentacleState(0);
	changeAttackMode(ASTATE_SINGLE);
}

void TBossGesso::moveObject()
{
	TLiveActor::moveObject();

	if (mSpine->getLatestNerve() == &TNerveBGDie::theNerve())
		return;

	if (mSpine->getLatestNerve() == &TNerveBGPolDrop::theNerve())
		return;

	if (mSpine->getLatestNerve() == &TNerveBGPollute::theNerve())
		return;

	if (mSpine->getLatestNerve() == &TNerveBGBeakDamage::theNerve())
		return;

	switch (mAttackMode) {
	case ASTATE_SINGLE:
		doAttackSingle();
		break;

	case ASTATE_DOUBLE:
		doAttackDouble();
		break;

	case ASTATE_SKIP_ROPE:
		doAttackSkipRope();
		break;

	case ASTATE_UNISON:
		doAttackUnison();
		break;

	case ASTATE_SHOOT:
		doAttackShoot();
		break;

	case ASTATE_GUARD:
		doAttackGuard();
		break;

	case ASTATE_ROLL:
		doAttackRoll();
		break;
	}

	if (mSpine->getLatestNerve() != &TNerveBGTentacleDamage::theNerve()
	    && mSpine->getLatestNerve() != &TNerveBGBeakDamage::theNerve()
	    && mSpine->getLatestNerve() != &TNerveBGTug::theNerve()) {

		// TODO: inline?
		BOOL bVar4;
		if (mTentacles[0]->mState == 3)
			bVar4 = true;
		else if (mTentacles[1]->mState == 3)
			bVar4 = true;
		else if (mTentacles[2]->mState == 3)
			bVar4 = true;
		else if (mTentacles[3]->mState == 3)
			bVar4 = true;
		else
			bVar4 = false;

		if (bVar4 || mBeak->getHolder() != nullptr)
			mSpine->pushNerve(&TNerveBGTug::theNerve());
	}

	mTimeInCurrentAttackMode += 1;
}

void TBossGesso::reset()
{
	for (int i = 0; i < TENTACLE_NUM; ++i) {
		mTentacles[i]->resetAllNodes(mPosition);
		mTentacles[i]->mNodes[0].onUnk24();
	}

	if (SMSGetMarDirector()->getCurrentStage() == 3
	    && SMSGetMarDirector()->getCurrentScenario() == 0)
		changeAttackMode(ASTATE_UNK6);
	else
		changeAttackMode(ASTATE_SINGLE);

	calcRootMatrix();
	getMActor()->getModel()->calc();
}

void TBossGesso::calcRootMatrix()
{
	if (getLatestNerve() == &TNerveBGDie::theNerve()
	    && getMActor()->checkCurBckFromIndex(6)) {
		mRotation = MsGetRotFromZaxis(mVelocity);
		MtxPtr mA = getModel()->getBaseTRMtx();

		MsMtxSetXYZRPH(mA, mPosition.x, mPosition.y, mPosition.z, mRotation.x,
		               mRotation.y, mRotation.z);

		Mtx local_50;
		MsMtxSetRotX(local_50, 90.0f);

		MTXConcat(mA, local_50, mA);

		getModel()->setBaseScale(mScaling);
		return;
	}

	TSpineEnemy::calcRootMatrix();
}

void TBossGesso::performInContainer(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM) {
		if (static_cast<THitActor*>(JDrama::TNameRefGen::search("container"))
		    == nullptr) {
			changeAttackMode(0);
		} else if (mTentacles[0]->mState != 4) {
			JGeometry::TVec3<f32> pos(11603.0f, 2114.3f, 2411.4f);
			mTentacles[0]->mNodes[0].setPosition(pos);
			pos.x = 11510.0f;
			mTentacles[0]->mNodes[1].setPosition(pos);
		}
	}

	mTentacles[0]->testPerform(cue, graphics);
}

void TBossGesso::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM) {
		if (mBeak->getHolder() != nullptr || tentacleHeld()) {
			if (gpMarioOriginal->mIntendedMag > 0.1f) {
				SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_PULL, &mPosition,
				                                0, nullptr, 0, 4);
			}
		}
	}

	if (cue & CUE_MOVE) {
		checkTakeMsg();

		if (mBeak->getHolder() != nullptr
		    && mTimeInCurrentAttackMode % 4 == 0) {
			rumblePad(1, mBeak->mPosition);
		}

		if (unk1AC > 0)
			unk1AC--;

		if (unk1AE > 0)
			unk1AE--;
	}

	if (mAttackMode == 6) {
		performInContainer(cue, graphics);
		return;
	}

	if (cue & CUE_ENTRY) {
		if (mSpine->isNerve(&TNerveBGBeakDamage::theNerve())) {
			SMS_AddDamageFogEffect(mMActor->getModel()->getModelData(),
			                       mPosition, graphics);
		} else {
			SMS_ResetDamageFogEffect(mMActor->getModel()->getModelData());
		}

		mMActor->getModel()
		    ->getModelData()
		    ->getMaterialNodePointer(0)
		    ->getTevBlock()
		    ->setTevKColor(0, &unk190);
	}

	TSpineEnemy::perform(cue, graphics);
	mPolDrop->testPerform(cue, graphics);

	if (mLiveFlag & LIVE_FLAG_DEAD)
		return;

	if (cue & CUE_CALC_ANIM) {
		if (unk194 > 0) {
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    BGESO_JPA_MS_BOGE_WASH, getModel()->getAnmMtx(0), 1, this);
			unk194--;
		}
	}

	mCork->perform(cue, graphics);

	if (cue & CUE_CALC_VIEW) {
		TCircleShadowRequest request;

		MtxPtr joint = mMActor->getModel()->getAnmMtx(1);
		request.mPosition
		    = JGeometry::TVec3<f32>(joint[0][3], mPosition.y, joint[2][3]);

		JGeometry::TVec3<f32> right(joint[0][0], joint[1][0], joint[2][0]);
		JGeometry::TVec3<f32> front(joint[0][2], joint[1][2], joint[2][2]);

		request.mRadiusX = VECMag(right);
		request.mRadiusZ = VECMag(front);
		request.mRadiusX *= mScaledBodyRadius;
		request.mRadiusZ *= mScaledBodyRadius;
		request.mShadowType = getShadowType();
		request.mRotationY  = mRotation.y;

		gpBindShadowManager->request(request, getActorType());
	}

	mBeak->testPerform(cue, graphics);
	mLeftEye->testPerform(cue, graphics);
	mRightEye->testPerform(cue, graphics);
	mBody->testPerform(cue, graphics);

	if (cue & CUE_MOVE) {
		mMtxCalc->advanceMotionBlend(-unk188);
	}

	if (unk17C) {
		if (cue & CUE_CALC_ANIM) {
			unk178->getModel()->setBaseTRMtx(
			    mMActor->getModel()->getBaseTRMtx());
			unk178->calcAnm();
		}

		if (cue & CUE_ENTRY)
			gpPollution->stampModel(unk178->getModel());
	}

	if (cue & CUE_CALC_ANIM) {
		if (mLiveFlag & LIVE_FLAG_CLIPPED_OUT) {
			for (int i = 0; i < TENTACLE_NUM; ++i) {
				if (mTentacles[i]->mState != 4)
					mTentacles[i]->mNodes[0].setPosition(mPosition);
			}
		} else {
			static const int rootJoints[] = { 2, 3, 5, 6 };

			for (int i = 0; i < TENTACLE_NUM; ++i) {
				if (mTentacles[i]->mState == 4)
					continue;

				JGeometry::TVec3<f32> trans;
				if (getJointTransByIndex(rootJoints[i], &trans) >= 0)
					mTentacles[i]->mNodes[0].setPosition(trans);
			}
		}
	}

	for (int i = 0; i < TENTACLE_NUM; ++i) {
		if (cue & CUE_ENTRY) {
			if (mSpine->isNerve(&TNerveBGBeakDamage::theNerve())) {
				mTentacles[i]->unk2C->offMakeDL();
				SMS_AddDamageFogEffect(
				    mTentacles[i]->unk2C->getModel()->getModelData(), mPosition,
				    graphics);
			} else {
				SMS_ResetDamageFogEffect(
				    mTentacles[i]->unk2C->getModel()->getModelData());
			}
		}

		mTentacles[i]->testPerform(cue, graphics);
	}

	if (cue & CUE_CALC_ANIM) {
		if (mMActor->checkCurBckFromIndex(14)
		    || mMActor->checkCurBckFromIndex(15)) {
			SMSGetMSound()->startSoundActorWithInfo(
			    MSD_SE_BS_GESO_ROLL, &mPosition, nullptr, lenFromToeToMario(),
			    0, 0, nullptr, 0, 4);
		}
	}

	if (cue & CUE_MOVE) {
		if (mBeak->getHolder() != nullptr && unk190.color.a == 0) {
			if (!mTentacles[1]->isThing() || !mTentacles[3]->isThing()) {
				SMSGetMarDirector()->getConsole()->startAppearBalloon(0xE0003,
				                                                      true);
			}
		}
	}
}

TBossGessoManager::TBossGessoManager(const char* name)
    : TEnemyManager(name)
{
}

void TBossGessoManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "bgeso_body.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_hand.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_shand.bmd", J3DMLF_UseUniqueMaterials, 0 },
		{ "bgeso_dirty_white.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_osenball.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_osenball_white.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_kolk.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ "bgeso_kolk_break.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};
	createModelDataArray(entry);
}

void TBossGessoManager::initJParticle()
{
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_attack_a.jpa",
	                 BGESO_JPA_MS_BOGE_ATTACK_A);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_attack_b.jpa",
	                 BGESO_JPA_MS_BOGE_ATTACK_B);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_attack_c.jpa",
	                 BGESO_JPA_MS_BOGE_ATTACK_C);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_attack_d.jpa",
	                 BGESO_JPA_MS_BOGE_ATTACK_D);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_blur.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_BLUR);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_blur_f.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_BLUR_F);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_blur_j.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_BLUR_J);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_canon_a.jpa",
	                 BGESO_JPA_MS_BOGE_CANON_A);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_canon_b.jpa",
	                 BGESO_JPA_MS_BOGE_CANON_B);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_damage_a.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_DAMAGE_A);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_damage_b.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_DAMAGE_B);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_hit_a.jpa",
	                 BGESO_JPA_MS_BOGE_HIT_A);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_hit_b.jpa",
	                 BGESO_JPA_MS_BOGE_HIT_B);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_hit_c.jpa",
	                 BGESO_JPA_MS_BOGE_HIT_C);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_hitdown.jpa",
	                 BGESO_JPA_MS_BOGE_HITDOWN);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_jump.jpa",
	                 BGESO_JPA_MS_BOGE_JUMP);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_kizetsu.jpa",
	                 BGESO_JPA_MS_BOGE_KIZETSU);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_kizetsu_r.jpa",
	                 BGESO_JPA_MS_BOGE_KIZETSU_R);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_odanhit_a.jpa",
	                 BGESO_JPA_MS_BOGE_ODANHIT_A);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_odanhit_b.jpa",
	                 BGESO_JPA_MS_BOGE_ODANHIT_B);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_osen.jpa",
	                 BGESO_JPA_MS_BOGE_OSEN);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_ase.jpa", BGESO_JPA_MS_BOGE_ASE);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_namida.jpa",
	                 BGESO_JPA_MS_BOGE_NAMIDA);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_kiseki.jpa",
	                 SCENE_BGESO_JPA_MS_BOGE_KISEKI);
	SMS_LoadParticle("/scene/bgeso/jpa/ms_boge_wash.jpa",
	                 BGESO_JPA_MS_BOGE_WASH);
}

void TBossGessoManager::load(JSUMemoryInputStream& stream)
{
	mParams = new TBossGessoParams("/enemy/bossgesso.prm");
	TEnemyManager::load(stream);
	initJParticle();
}

DEFINE_NERVE(TNerveBGWait, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		if (self->mHitPoints == 1) {
			self->changeBck(27);
		} else if (self->mHitPoints == 2) {
			self->changeBck(26);
		} else {
			self->changeBck(25);
		}

		self->setGoal((THitActor*)gpMarioAddress);

		self->setEyeDamageBtp(0);
	}

	JGeometry::TVec3<f32> delta = *gpMarioPos;
	delta -= self->mPosition;
	f32 len = delta.length();

	f32 turnRate;
	if (len > 800.0f)
		turnRate = 1.0f;
	else
		turnRate = 3000.0f / len;

	self->walkToCurPathNode(0.0f, turnRate * self->getTurnSpeed(), 0.0f);

	return false;
}

DEFINE_NERVE(TNerveBGEyeDamage, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(5);

		if (self->mBeak->getHolder() == nullptr
		    && self->getAttackMode() != TBossGesso::ASTATE_UNISON) {
			self->changeAttackMode(TBossGesso::ASTATE_UNISON);
			self->changeAllTentacleState(1);
		}

		self->setEyeDamageBtp(1);
	}

	if (self->getMActor()->curAnmEndsNext()) {
		self->setEyeDamageBtp(0);
		return true;
	}

	MtxPtr leftEye = self->getModel()->getAnmMtx(7);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_NAMIDA,
	                                            leftEye, 1, self);
	MtxPtr rightEye = self->getModel()->getAnmMtx(4);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_NAMIDA,
	                                            rightEye, 1, self);

	if (self->unk1AE == 0) {
		self->unk1AE = 0x78;
		SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_WATER_HIT,
		                                &self->mPosition, 0, nullptr, 0, 4);
	}

	if (self->unk190.color.a != 0) {
		self->unk190.color.a -= 1;
		self->unk194 = 5;
	}

	return false;
}

DEFINE_NERVE(TNerveBGBeakDamage, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(7);
		self->getMActor()->setBtkFromIndex(0);
		self->changeAllTentacleState(8);

		J3DFrameCtrl* ctrl4 = self->getMActor()->getFrameCtrl(ANM_TYPE_BTK);
		ctrl4->setRate(1.0f);
		ctrl4->setFrame(0.0f);

		self->setEyeDamageBtp(1);

		if (SMSGetMarDirector()->getCurrentStage() == 3
		    || SMSGetMarDirector()->getCurrentStage() == 59) {
			MSBgm::stopBGM(MSD_BGM_BOSS, 10);
			MSMainProc::setBossNotDamagedFlag(false);
		}
	}

	if (spine->getTime() == 1)
		self->mCork->crush();

	if (spine->getTime() == 12) {
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    BGESO_JPA_MS_BOGE_HIT_A, self->getModel()->getAnmMtx(27), 0,
		    nullptr);
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    BGESO_JPA_MS_BOGE_HIT_C, self->getModel()->getAnmMtx(27), 0,
		    nullptr);
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    BGESO_JPA_MS_BOGE_HIT_B, self->getModel()->getAnmMtx(27), 0,
		    nullptr);
	}

	if (spine->getTime() == 18) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK12, 1.0f);
		self->rumblePad(1, self->mPosition);
	}

	if (spine->getTime() == 234) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK13, 1.0f);
		self->rumblePad(2, self->mPosition);
	}

	if (spine->getTime() == 510) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK14, 1.0f);
		self->rumblePad(1, self->mPosition);
	}

	if (spine->getTime() == 510 || spine->getTime() == 236) {
		JGeometry::TVec3<f32> local_28;
		self->getJointTransByIndex(47, &local_28);
		const TBGCheckData* data;
		local_28.y = gpMap->checkGround(local_28.x, local_28.y + 500.0f,
		                                local_28.z, &data);

		gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_HITDOWN, &local_28, 0,
		                             nullptr);
	}

	if (spine->getTime() == 40) {
		MtxPtr leftEye = self->getModel()->getAnmMtx(7);
		gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_KIZETSU,
		                                            leftEye, 0, nullptr);
		MtxPtr rightEye = self->getModel()->getAnmMtx(4);
		gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_KIZETSU_R,
		                                            rightEye, 0, nullptr);
	}

	if (self->getMActor()->curAnmEndsNext()) {

		self->forceAllTentacleState(0);

		J3DFrameCtrl* ctrl4 = self->getMActor()->getFrameCtrl(ANM_TYPE_BTK);
		ctrl4->setRate(0.0f);
		ctrl4->setFrame(0.0f);

		spine->pushAfterCurrent(&TNerveBGPollute::theNerve());
		if (SMSGetMarDirector()->getCurrentStage() == 3
		    || SMSGetMarDirector()->getCurrentStage() == 59)
			MSBgm::startBGM(MSD_BGM_BOSSGESO_2DN3RD);

		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBGTentacleDamage, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(3);
	}

	if (spine->getTime() == 30 || spine->getTime() == 304) {
		JGeometry::TVec3<f32> local_28;
		self->getJointTransByIndex(47, &local_28);
		const TBGCheckData* data;
		local_28.y = gpMap->checkGround(local_28.x, local_28.y + 500.0f,
		                                local_28.z, &data);

		gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_HITDOWN, &local_28, 0,
		                             nullptr);
	}

	if (spine->getTime() == 10) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK15, 1.0f);
		self->rumblePad(1, self->mPosition);
	}

	if (spine->getTime() == 304) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK14, 1.0f);
		self->rumblePad(1, self->mPosition);
	}

	if (self->getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (!self->tentacleHeld())
			return true;

		spine->pushAfterCurrent(&TNerveBGTentacleDamage::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBGTug, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(5);
	}

	gpMarioParticleManager->emitAndBindToMtxPtr(
	    BGESO_JPA_MS_BOGE_ASE, self->getModel()->getAnmMtx(47), 1, self);
	MtxPtr leftEye = self->getModel()->getAnmMtx(7);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_NAMIDA,
	                                            leftEye, 1, self);
	MtxPtr rightEye = self->getModel()->getAnmMtx(4);
	gpMarioParticleManager->emitAndBindToMtxPtr(BGESO_JPA_MS_BOGE_NAMIDA,
	                                            rightEye, 1, self);

	if (self->mBeak->getHolder() != nullptr) {
		JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
		delta -= self->mPosition;
		f32 lim = self->getSaveParams()->mSLBeakLengthDamage.get();

		if (delta.length() >= lim) {
			self->setEyeDamageBtp(1);
			if (!self->getMActor()->checkCurBckFromIndex(9))
				self->changeBck(9);
		}
	}

	if (self->getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
		if (self->tentacleHeld())
			self->changeBck(5);
		else
			return true;
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed() * 10.0f, 0.0f);
	return false;
}

DEFINE_NERVE(TNerveBGDie, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(2);

		self->setEyeDamageBtp(1);

		if (SMSGetMarDirector()->getCurrentStage() == 3
		    || SMSGetMarDirector()->getCurrentStage() == 59) {
			MSBgm::stopTrackBGMs(7, 10);
			MSMainProc::setBossLivesFlag(false);
		} else if (SMSGetMarDirector()->getCurrentStage() == 9) {
			MSBgm::stopTrackBGM(1, 10);
			MSMainProc::setBossLivesFlagOnlyFlag(false);
		}

		if (SMSGetMarDirector()->getCurrentStage() == 9) {
			SMSGetMarDirector()->fireStartDemoCamera(
			    "bgeso_fall_camera3", nullptr, -1, 0.0f, true, nullptr, 0,
			    nullptr, JDrama::TFlagT<u16>(0));
		} else if (!self->is2ndFightNow()) {
			SMSGetMarDirector()->fireStartDemoCamera(
			    "bgeso_fall_camera", nullptr, -1, 0.0f, true, nullptr, 0,
			    nullptr, JDrama::TFlagT<u16>(0));
		} else {
			SMSGetMarDirector()->fireStartDemoCamera(
			    "bgeso_fall_camera2", nullptr, -1, 0.0f, true, nullptr, 0,
			    nullptr, JDrama::TFlagT<u16>(0));
		}

		if (SMSGetMarDirector()->getCurrentStage() == 3
		    || SMSGetMarDirector()->getCurrentStage() == 59) {
			gpItemManager->makeShineAppearWithDemo(
			    "シャイン（ボス用）", "ボスシャインカメラ", self->mPosition.x,
			    self->mPosition.y + 6000.0f, self->mPosition.z);
		}

		TNameKuriManager* nameKuriMgr = static_cast<TNameKuriManager*>(
		    JDrama::TNameRefGen::search("ナメクリマネージャー"));
		if (nameKuriMgr)
			nameKuriMgr->killChildren();

		SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_MHIT_NOBOICE,
		                                &self->mPosition, 0, nullptr, 0, 4);
	}

	if (SMSGetMarDirector()->getCurrentStage() == 9 && spine->getTime() >= 740
	    && spine->getTime() <= 750) {
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_QUAKE, &self->mPosition, 0,
		                                nullptr, 0, 4);

		if (spine->getTime() == 745) {
			self->definiteRumble();
		}
	}

	if (self->getMActor()->checkCurBckFromIndex(2)
	    && self->getMActor()->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {

		self->changeBck(6);
		self->changeAllTentacleState(8);

		JGeometry::TVec3<f32> goal;
		goal.set(self->mPosition.x, -5000.0f, self->mPosition.z + 7000.0f);

		self->setGoal(goal);

		JGeometry::TVec3<f32> vel
		    = self->calcVelocityToJumpToY(goal, 50.0f, self->getGravityY());
		self->mVelocity = vel;
		self->onLiveFlag(LIVE_FLAG_AIRBORNE);
		return false;
	}

	if (self->isReachedToGoal()) {
		JGeometry::TVec3<f32> zero(0.0f, 0.0f, 0.0f);
		self->mVelocity      = zero;
		self->mPositionDelta = zero;
		self->onLiveFlag(LIVE_FLAG_NO_BIND);
	}

	if (self->isReachedToGoal() && !SMSGetMarDirector()->isInnerDemoModeNow()) {

		self->changeAllTentacleState(0);
		self->kill();

		THitActor* block = static_cast<THitActor*>(
		    JDrama::TNameRefGen::search("マーレボスゲッソー用ブロック"));

		if (block != nullptr) {
			block->receiveMessage(self, HIT_MESSAGE_ATTACK);
			MSBgm::stopTrackBGM(1, 10);
			MSBgm::setTrackVolume(0, 1.0f, 5, 0);
		}

		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBGPollute, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(10);
		self->startPollute();
		self->changeAllTentacleState(0);
		self->setEyeDamageBtp(0);
	}

	if (spine->getTime() == 90) {
		gpMarioParticleManager->emitAndBindToSRTMtxPtr(
		    BGESO_JPA_MS_BOGE_OSEN, self->getModel()->getAnmMtx(27), 0,
		    nullptr);
	}

	if (spine->getTime() == 226) {
		JGeometry::TVec3<f32> TStack_24;
		self->getJointTransByIndex(1, &TStack_24);
		gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_JUMP, &TStack_24, 0,
		                             nullptr);
		self->unk190.color.a = 230;
	}

	if (spine->getTime() == 230) {
		gpCameraShake->startShake(CAM_SHAKE_MODE_UNK14, 1.0f);
		self->rumblePad(2, self->mPosition);
	}

	if (self->getMActor()->curAnmEndsNext()) {
		self->stopPollute();
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveBGPolDrop, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();

	if (spine->getTime() == 0) {
		self->changeBck(1);
		self->changeAllTentacleState(0);
		self->setEyeDamageBtp(0);
	}

	J3DFrameCtrl* ctrl0 = self->getMActor()->getFrameCtrl(ANM_TYPE_BCK);
	if (83.0f < ctrl0->getFrame() && ctrl0->getFrame() < 87.0f) {
		self->launchPolDrop();
	}

	if (self->getMActor()->curAnmEndsNext()) {
		JGeometry::TVec3<f32> delta = SMS_GetMarioPos();
		delta -= self->mPosition;

		f32 shootRadius2 = self->getSaveParams()->mSLShootRadius.get();
		shootRadius2 *= shootRadius2;
		f32 singleAttackLen2 = self->getSaveParams()->mSLSingleAttackLen.get();
		singleAttackLen2 *= singleAttackLen2;

		if (self->unk195 < 3 && singleAttackLen2 <= delta.squared()
		    && delta.squared() < shootRadius2) {
			spine->pushAfterCurrent(&TNerveBGPolDrop::theNerve());
		}

		return true;
	}

	self->walkToCurPathNode(0.0f, self->getTurnSpeed(), 0.0f);
	return false;
}

DEFINE_NERVE(TNerveBGRoll, TLiveActor)
{
	TBossGesso* self = (TBossGesso*)spine->getBody();
	MActor* mactor   = self->getMActor();

	if (self->unk1A1 == 0) {
		if (spine->getTime() == 0)
			self->changeBck(19);

		if (mactor->curAnmEndsNext()) {
			if (mactor->checkCurBckFromIndex(14)) {
				if (self->unk196 < 3) {
					self->changeBck(14);
					self->unk196 += 1;
				} else {
					self->changeBck(18);
					self->unk196 = 0;
				}
			} else {
				if (mactor->checkCurBckFromIndex(19))
					self->changeBck(14);
				else
					return true;
			}
		}

		return false;
	} else {
		if (spine->getTime() == 0)
			self->changeBck(17);

		if (mactor->curAnmEndsNext()) {
			if (mactor->checkCurBckFromIndex(15)) {
				if (self->unk196 < 3) {
					self->changeBck(15);
					self->unk196 += 1;
				} else {
					self->changeBck(16);
					self->unk196 = 0;
				}
			} else {
				if (mactor->checkCurBckFromIndex(17))
					self->changeBck(15);
				else
					return true;
			}
		}
	}

	return false;
}
