#include <NPC/NpcBase.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/EffectUtil.hpp>
#include <MoveBG/MapObjWave.hpp>
#include <Map/MapData.hpp>
#include <NPC/NpcParts.hpp>

// rogue
static const char dummy[] = "__ROOT_JOINT__";

void TBaseNPC::setHappyEffectMtxPtr_(const JUTNameTab* tab)
{
	const char* monte    = "koshi_null";
	const char* mare     = "koshi";
	const char* kinoppio = "jnt_body";

	const char* jointName;
	if (isNormalMonte())
		jointName = monte;
	else if (isNormalMare())
		jointName = mare;
	else if (getActorType() == ACTOR_TYPE_NPC_KINOPIO)
		jointName = kinoppio;
	else
		jointName = nullptr;

	if (jointName != nullptr) {
		int jointIndex     = tab->getIndex(jointName);
		mHappyEffectMtxPtr = getModel()->getAnmMtx((u16)jointIndex);
	}
}

void TBaseNPC::setNoteEffectMtxPtr_(const JUTNameTab* tab)
{
	const char* noseJnt  = "nose_jnt";
	const char* mouthJnt = "kuchi";

	const char* jointName = nullptr;

	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_MH:
		jointName = noseJnt;
		break;

	case ACTOR_TYPE_NPC_MARE_MD:
		jointName = mouthJnt;
		break;
	}

	if (jointName) {
		int jointIndex    = tab->getIndex(jointName);
		mNoteEffectMtxPtr = getModel()->getAnmMtx((u16)jointIndex);
	}
}

void TBaseNPC::setPollutionEffectMtxPtr_(const JUTNameTab* tab)
{
	const char* koshiNullJoint = "koshi_null";
	const char* koshiJoint     = "koshi";
	const char* bodyJoint      = "jnt_body";
	const char* leftFootJoint  = "footL_jnt";
	const char* rightFootJoint = "footR_jnt";

	const char* pcVar5;
	if (isNormalMonte()) {
		int leftFootIndex = tab->getIndex(leftFootJoint);
		unk200            = getModel()->getAnmMtx((u16)leftFootIndex);

		int rightFootIndex = tab->getIndex(rightFootJoint);
		unk204             = getModel()->getAnmMtx((u16)rightFootIndex);

		pcVar5 = koshiNullJoint;
	} else if (isNormalMare()) {
		pcVar5 = koshiJoint;
	} else if (getActorType() == ACTOR_TYPE_NPC_KINOPIO) {
		pcVar5 = bodyJoint;
	} else {
		pcVar5 = nullptr;
	}

	if (pcVar5) {
		int jointIndex         = tab->getIndex(pcVar5);
		mPollutionEffectMtxPtr = getModel()->getAnmMtx((u16)jointIndex);
	}
}

void TBaseNPC::setSmokeEffectMtxPtr_(bool param_1)
{
	J3DModel* model;
	const char* pcVar3;
	if (param_1) {
		model  = unk168->getPartsMActor(0xB, 0)->getModel();
		pcVar3 = "ef_null";
	} else {
		model  = getModel();
		pcVar3 = "yashi_jnt";
	}
	u16 idx = model->getModelData()->getJointName()->getIndex(pcVar3);
	mSmokeEffectMtxPtr = model->getAnmMtx(idx);
}

static bool IsCheckPassFrame(J3DFrameCtrl* param_1, const f32* param_2)
{
	bool result = false;
	for (int i = 0; param_2[i] >= 0.0f; ++i) {
		if (param_1->checkPass(param_2[i])) {
			result = true;
			break;
		}
	}
	return result;
}

JGeometry::TVec3<f32> TBaseNPC::getEffectScale_() const
{
	switch (mActorType) {
	case ACTOR_TYPE_NPC_KINOPIO:
	case ACTOR_TYPE_NPC_KINOJII:
		return JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f);
	}
	return mInitialScale;
}

void TBaseNPC::emitSinkEffect_()
{
	bool bVar1 = true;
	JGeometry::TVec3<f32> pos(mPosition.x, unk1C4, mPosition.z);
	if (checkLiveFlag(LIVE_FLAG_SINK_BOTTOM))
		bVar1 = false;
	SMS_EmitSinkInPollutionEffect(pos, mGroundPlane->getNormal(), bVar1);
}

void TBaseNPC::emitHappyEffect_()
{
	JGeometry::TVec3<f32> scale = getEffectScale_();
	scale *= mPtrSaveNormal->mSLCleanEffectScale.get();
	if (isNormalMonte()) {
		SMS_EasyEmitParticle(PARTICLE_MS_MNT_KIRA, mHappyEffectMtxPtr, this,
		                     scale);
	} else if (isNormalMare() || getActorType() == ACTOR_TYPE_NPC_KINOPIO) {
		SMS_EasyEmitParticle(PARTICLE_MS_MARE_KIRA, mHappyEffectMtxPtr, this,
		                     scale);
	}
}

inline void TBaseNPC::emitPollutionParticle_(int particle, MtxPtr mtx)
{
	if (JPABaseEmitter* emitter = gpMarioParticleManager->emitAndBindToMtxPtr(
	        particle, mtx, 0, nullptr)) {
		emitter->setGlobalScale(getEffectScale_());
		SMSSetEmitterPolColor(emitter, 6);
	}
}

inline void TBaseNPC::emitDirtyEffect_()
{
	if (isPolWaitCEffectEmitTime_()) {
		int particle = -1;
		if (isNormalMonte())
			particle = PARTICLE_MS_MNT_YOGORE_B;
		else if (isNormalMareW())
			particle = PARTICLE_MS_MARE_YOGORE;
		else if (getActorType() == ACTOR_TYPE_NPC_KINOPIO)
			particle = PARTICLE_MS_KINO_YOGORE;

		if (particle != -1) {
			emitPollutionParticle_(particle, mPollutionEffectMtxPtr);
		}
	}

	if (isNormalMonte()) {
		if (isPolWaitLEffectEmitTime_())
			emitPollutionParticle_(PARTICLE_MS_MNT_YOGORE_F, unk200);

		if (isPolWaitREffectEmitTime_())
			emitPollutionParticle_(PARTICLE_MS_MNT_YOGORE_F, unk204);
	}
}

inline void TBaseNPC::emitWashEffect_()
{
	int particle = -1;
	if (isNormalMonte())
		particle = PARTICLE_MS_MNT_WASH;
	else if (isNormalMare() || getActorType() == ACTOR_TYPE_NPC_KINOPIO)
		particle = PARTICLE_MS_MARE_WASH;

	if (particle != -1) {
		if (JPABaseEmitter* emitter
		    = gpMarioParticleManager->emitAndBindToMtxPtr(
		        particle, mPollutionEffectMtxPtr, 1, this)) {
			emitter->setGlobalScale(getEffectScale_());
			SMSSetEmitterPolColor(emitter, 6);
		}
	}
}

// fabricated
inline void TBaseNPC::emitWaveEffect_()
{
	if (getActorType() != ACTOR_TYPE_NPC_MONTE_MF
	    && SMSGetMarDirector()->getCurrentStage() != 4)
		return;

	f32 waveHeight              = 0.0f;
	bool doEmit                 = false;
	JGeometry::TVec3<f32> scale = getEffectScale_();

	if (getActorType() == ACTOR_TYPE_NPC_MONTE_MF) {
		doEmit = true;
		scale *= 1.5f;
	} else if (mPosition.y <= 30.0f
	           && (mPositionDelta.x != 0.0f || mPositionDelta.z != 0.0f)) {
		waveHeight = gpMapObjWave->getWaveHeight(mPosition.x, mPosition.z);
		if (mPosition.y <= waveHeight)
			doEmit = true;
	}

	if (doEmit) {
		mWaveParticlePos.set(mPosition.x, waveHeight, mPosition.z);
		SMS_EasyEmitParticle(PARTICLE_MS_NPC_HAMON_B, &mWaveParticlePos, this,
		                     scale);
		SMS_EasyEmitParticle(PARTICLE_MS_NPC_HAMON_A, &mWaveParticlePos, this,
		                     scale);
	}
}

inline bool TBaseNPC::isPolWaitCEffectEmitTime_() const
{
	bool result = false;

	const f32* checkFrames = nullptr;
	if (isNormalMonte()) {
		static const f32 sCheckFrameMonte[]
		    = { 28.0f, 52.0f, 76.0f, 128.0f, 152.0f, 176.0f, -1.0f };
		checkFrames = sCheckFrameMonte;
	} else if (isNormalMare()) {
		static const f32 sCheckFrameMare[] = { 126.0f, 156.0f, -1.0f };
		checkFrames                        = sCheckFrameMare;
	} else if (getActorType() == ACTOR_TYPE_NPC_KINOPIO) {
		static const f32 sCheckFrameKino[] = { 22.0f, 44.0f, -1.0f };
		checkFrames                        = sCheckFrameKino;
	}

	if (checkFrames)
		result = IsCheckPassFrame(mMActor->getFrameCtrl(ANM_TYPE_BCK),
		                          checkFrames);

	return result;
}

inline bool TBaseNPC::isPolWaitLEffectEmitTime_() const
{
	static const f32 sCheckFrameMonte[] = { 28.0f, 52.0f, 76.0f, -1.0f };
	return IsCheckPassFrame(mMActor->getFrameCtrl(ANM_TYPE_BCK),
	                        sCheckFrameMonte);
}

inline bool TBaseNPC::isPolWaitREffectEmitTime_() const
{
	static const f32 sCheckFrameMonte[] = { 128.0f, 152.0f, 176.0f, -1.0f };
	return IsCheckPassFrame(mMActor->getFrameCtrl(ANM_TYPE_BCK),
	                        sCheckFrameMonte);
}

void TBaseNPC::emitParticle_()
{
	if (mSmokeEffectMtxPtr != nullptr && checkActionFlag(NPC_ACTION_BURNING)) {
		JGeometry::TVec3<f32> scale = getEffectScale_();
		mFireParticlePos.set(mSmokeEffectMtxPtr[0][3], mSmokeEffectMtxPtr[1][3],
		                     mSmokeEffectMtxPtr[2][3]);
		SMS_EasyEmitParticle(PARTICLE_MS_NPC_KOKUEN, &mFireParticlePos, this,
		                     scale);
		JGeometry::TVec3<f32> local_30 = scale;
		local_30 *= mBurnStrength;
		SMS_EasyEmitParticle(PARTICLE_MS_MOE_FIRE_C, &mFireParticlePos, this,
		                     local_30);
		SMS_EasyEmitParticle(PARTICLE_MS_MOE_FIRE_A, &mFireParticlePos, this,
		                     local_30);
		SMS_EasyEmitParticle(PARTICLE_MS_MOE_FIRE_B, &mFireParticlePos, this,
		                     local_30);
	}

	if (mNoteEffectMtxPtr != nullptr
	    && (getActorType() != ACTOR_TYPE_NPC_MARE_MD
	        || mLodAnm->getCurrentAnmKind() != NPC_ANM_KIND_UNK5)) {
		JGeometry::TVec3<f32> scale = getEffectScale_();
		scale *= 0.75f;

		unk1F0.set(mNoteEffectMtxPtr[0][3], mNoteEffectMtxPtr[1][3],
		           mNoteEffectMtxPtr[2][3]);
		SMS_EasyEmitParticle(PARTICLE_MS_YNB_ONPU, &unk1F0, this, scale);
	}

	emitWaveEffect_();

	switch (mLodAnm->getCurrentAnmKind()) {
	case NPC_ANM_KIND_DIRTY:
		emitDirtyEffect_();
		break;

	case NPC_ANM_KIND_WASH:
		emitWashEffect_();
		break;
	}
}
