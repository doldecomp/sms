#include <Player/Yoshi.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTexture.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DShape.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/ModelUtil.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/M3UModelMario.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <Strategic/question.hpp>
#include <Strategic/MirrorActor.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MAnmSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <MoveBG/Item.hpp>
#include <Player/Tongue.hpp>
#include <Player/Mario.hpp>
#include <Player/ModelWaterManager.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/WaterGun.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

static const GXColor bodyColor[4] = {
	{ 0x40, 0xA1, 0x24, 0xFF },
	{ 0xFF, 0x8C, 0x1C, 0xFF },
	{ 0xAA, 0x4C, 0xFF, 0xFF },
	{ 0xFF, 0xA0, 0xBE, 0xFF },
};

void TYoshi::startVoice(u32 voice)
{
	SMSGetMSound()->startMarioVoice(voice, 1, MSVoiceStatus_Yoshi);
}

static BOOL YoshiHeadCtrl(J3DNode* param_1, int param_2)
{
	if (param_2 == 0) {
		s16 angle = SMS_GetMarioWaterGun()->getCurrentNozzle()->getGunAngle();
		Mtx mtx;
		MsMtxSetRotRPH(mtx, 0.0f, 0.0f, SHORTANGLE2DEG(angle));
		MTXConcat(J3DSys::mCurrentMtx, mtx, J3DSys::mCurrentMtx);
	}
	return true;
}

J3DFrameCtrl* TYoshi::getFrameCtrl() const
{
	return getMActor()->getFrameCtrl(ANM_TYPE_BCK);
}

MtxPtr TYoshi::getMtxPtrFootL() const
{
	return getMActor()->getModel()->getAnmMtx(mJointIdxFootL);
}

MtxPtr TYoshi::getMtxPtrFootR() const
{
	return getMActor()->getModel()->getAnmMtx(mJointIdxFootR);
}

void TYoshi::init(TMario* mario)
{
	mMario = mario;
	mState = STATE_EGG;
	unk1   = 0;
	unk2   = unk6;
	unk4   = 7200;
	unk6   = 7200;
	unk8   = 21300;
	unkC   = unk8;
	mTranslation.set(0.0f, 0.0f, 0.0f);
	unk2C       = 0.0f;
	mFaceAngleY = 0;
	unk72       = 0x180;
	unk30       = new MActorAnmData;
	unk30->init("yoshi", nullptr);
	mActor              = new MActor(unk30);
	void* yoshiModelRaw = JKRGetResource("/yoshi/yoshi_model.bmd");
	J3DModel* yoshiModel
	    = new J3DModel(J3DModelLoaderDataBase::load(
	                       yoshiModelRaw, J3DMLF_MaterialPEFull
	                                          | (4 << J3DMLF_TevStageNumShift)),
	                   0, 1);
	mActor->setModel(yoshiModel, 0);
	mActor->initBckNormalMotionBlend();
	mActor->offMakeDL();

	mJointIdxTongue
	    = (u8)mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "null_tongue");
	mJointIdxFootL
	    = (u8)mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "jnt_foot_L");
	mJointIdxFootR
	    = (u8)mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "jnt_foot_R");
	mJointIdxCenter
	    = (u8)mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "center");

	mMirrorModels[0] = SMS_CreatePartsModel(
	    "/yoshi/yoshi_hand2_l.bmd",
	    J3DMLF_MaterialPEFull | (4 << J3DMLF_TevStageNumShift));
	mMirrorModels[1] = SMS_CreatePartsModel(
	    "/yoshi/yoshi_hand2_r.bmd",
	    J3DMLF_MaterialPEFull | (4 << J3DMLF_TevStageNumShift));

	{
		J3DModelData* modelData = mMirrorModels[0]->getModelData();
		modelData->getTexture()->setResTIMG(
		    0,
		    *mActor->getModel()->getModelData()->getTexture()->getResTIMG(0));
		DCFlushRange(modelData->getTexture()->getResTIMG(0), sizeof(ResTIMG));
	}

	{
		J3DModelData* modelData = mMirrorModels[1]->getModelData();
		modelData->getTexture()->setResTIMG(
		    0,
		    *mActor->getModel()->getModelData()->getTexture()->getResTIMG(0));
		DCFlushRange(modelData->getTexture()->getResTIMG(0), sizeof(ResTIMG));
	}

	unk4C = J3DAnmLoaderDataBase::load(JKRGetResource("/yoshi/yoshi_eat.bck"));
	unk54 = J3DNewMtxCalcAnm(mActor->getModel()->getModelData()->getFlag()
	                             & J3DMLF_MtxCalcMask,
	                         (J3DAnmTransform*)unk4C);
	unk50 = J3DAnmLoaderDataBase::load(
	    JKRGetResource("/yoshi/yoshi_eat_end.bck"));
	unk58 = J3DNewMtxCalcAnm(mActor->getModel()->getModelData()->getFlag()
	                             & J3DMLF_MtxCalcMask,
	                         (J3DAnmTransform*)unk50);

	unk5C.setFrame(unk5C.getStart());
	unk5C.setRate(1.0f);
	unk5C.setAttribute(0);
	unk5C.setRate(0.5f);

	mTongue = new TYoshiTongue;
	mTongue->init(this);
	unk80   = 0.01f;
	unk84.x = (f32)bodyColor[GREEN].r;
	unk84.y = (f32)bodyColor[GREEN].g;
	unk84.z = (f32)bodyColor[GREEN].b;
	unk90   = 160.0f;
	unk94   = new TRidingInfo;
	unk98   = 20.0f;
	unk9C   = 30.0f;
	unkA0   = 0.1f;
	unkA4   = 0.045f;
	unkA8   = new J3DDrawBuffer(0x20);
	unkAC   = new J3DDrawBuffer(0x20);
	unkB0   = 0;
	unkB4   = 0;
	unkA8->frameInit();
	unkAC->frameInit();
	mFlutterState        = FLUTTER_STATE_INACTIVE;
	mFlutterTimer        = 0;
	mMaxFlutterTimer     = 120;
	mMaxVSpdStartFlutter = -5.0f;
	mFlutterAcceleration = 1.2f;
	mType                = GREEN;
	unkD8                = 2000;
	unkD4                = unkD8;
	unkDC                = 0;
	unkDE                = 0;
	unkE0                = 0;
	unkE4                = 0.1f;
	unkE8                = 120;
	unkEA                = 240;
	unkEC                = 4.0f;
	mBtpIndex            = 4;
	mEgg                 = nullptr;

	mJointIdxMouth
	    = mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "jnt_mouth");
	mJointIdxNeck2
	    = mActor->getModel()->getModelData()->getJointName()->getIndex(
	        "jnt_neck_2");
	mMouthPos.zero();
	mNeck2Pos.zero();
	unk114 = 80.0f;
	mActor->getFrameCtrl(ANM_TYPE_BCK)->setRate(0.5f);
	mActor->getFrameCtrl(ANM_TYPE_BTP)->setRate(0.5f);

	mActor->getModel()->setBaseTRMtx(
	    mMario->getModel()->getModel()->getBaseTRMtx());
	mActor->getModel()->calc();

	mActor->getModel()->getModelData()->hide();

	mMirrorModels[0]->setBaseTRMtx(mActor->getModel()->getAnmMtx(37));
	mMirrorModels[1]->setBaseTRMtx(mActor->getModel()->getAnmMtx(32));
	mMirrorModels[0]->calc();
	mMirrorModels[1]->calc();

	for (int i = 0; i < 2; ++i)
		mMirrorModels[i]->getModelData()->hide();

#if defined(VERSION_GMSJ01)
	mBodyAnmSound = new MAnmSound(SMSGetMSound());
#else
	mBodyAnmSound = new MAnmSoundMario(SMSGetMSound());
#endif
	mBodyAnmSound->initAnmSound(nullptr, 1, 0.0f);
#if defined(VERSION_GMSJ01)
	mTongueAnmSound = new MAnmSound(SMSGetMSound());
#else
	mTongueAnmSound = new MAnmSoundMario(SMSGetMSound());
#endif
	mTongueAnmSound->initAnmSound(nullptr, 1, 0.0f);

	{
		u32 tableSize      = 26;
		mBodyAnmSoundTable = new void*[tableSize];
		for (int i = 0; i < 26; ++i)
			mBodyAnmSoundTable[i] = nullptr;
	}

	// clang-format off
	mBodyAnmSoundTable[0]  = JKRGetResource("/yoshi/bas/yoshi_born.bas");
	mBodyAnmSoundTable[1]  = JKRGetResource("/yoshi/bas/yoshi_damage.bas");
	mBodyAnmSoundTable[2]  = JKRGetResource("/yoshi/bas/yoshi_demo_shine_get.bas");
	mBodyAnmSoundTable[3]  = JKRGetResource("/yoshi/bas/yoshi_eat.bas");
	mBodyAnmSoundTable[4]  = JKRGetResource("/yoshi/bas/yoshi_eat_end.bas");
	mBodyAnmSoundTable[5]  = JKRGetResource("/yoshi/bas/yoshi_goff.bas");
	mBodyAnmSoundTable[6]  = JKRGetResource("/yoshi/bas/yoshi_hip_end.bas");
	mBodyAnmSoundTable[8]  = JKRGetResource("/yoshi/bas/yoshi_hip_start.bas");
	mBodyAnmSoundTable[9]  = JKRGetResource("/yoshi/bas/yoshi_hold_jump.bas");
	mBodyAnmSoundTable[10] = JKRGetResource("/yoshi/bas/yoshi_jump.bas");
	mBodyAnmSoundTable[11] = JKRGetResource("/yoshi/bas/yoshi_jump_end.bas");
	mBodyAnmSoundTable[13] = JKRGetResource("/yoshi/bas/yoshi_pivot.bas");
	mBodyAnmSoundTable[14] = JKRGetResource("/yoshi/bas/yoshi_ride.bas");
	mBodyAnmSoundTable[15] = JKRGetResource("/yoshi/bas/yoshi_run.bas");
	mBodyAnmSoundTable[16] = JKRGetResource("/yoshi/bas/yoshi_sidewalk_l.bas");
	mBodyAnmSoundTable[17] = JKRGetResource("/yoshi/bas/yoshi_sidewalk_r.bas");
	mBodyAnmSoundTable[18] = JKRGetResource("/yoshi/bas/yoshi_slide_end.bas");
	mBodyAnmSoundTable[22] = JKRGetResource("/yoshi/bas/yoshi_wait.bas");
	mBodyAnmSoundTable[23] = JKRGetResource("/yoshi/bas/yoshi_wait_alone.bas");
	mBodyAnmSoundTable[24] = JKRGetResource("/yoshi/bas/yoshi_walk.bas");
	mBodyAnmSoundTable[25] = JKRGetResource("/yoshi/bas/yoshi_water_die.bas");
	// clang-format on

	changeAnimation(0x17);
}

void TYoshi::initInLoadAfter()
{
	mTongue->initInLoadAfter();

	TMirrorActor* mirrorMain = new TMirrorActor("ヨッシーin鏡");
#if defined(VERSION_GMSJ01)
	mirrorMain->init(mActor->getModel(), TMirrorActor::MIRROR_ACTOR_FLAG_MARIO);
#else
	mirrorMain->init(mActor->getModel(), TMirrorActor::MIRROR_ACTOR_FLAG_YOSHI);
#endif

	for (int i = 0; i < 2; ++i) {
		TMirrorActor* mirror = new TMirrorActor("ヨッシー手in鏡");
#if defined(VERSION_GMSJ01)
		mirror->init(mMirrorModels[i], TMirrorActor::MIRROR_ACTOR_FLAG_MARIO);
#else
		mirror->init(mMirrorModels[i], TMirrorActor::MIRROR_ACTOR_FLAG_YOSHI);
#endif
	}

	mActor->getModel()->getModelData()->getJointNodePointer(21)->setCallBack(
	    &YoshiHeadCtrl);
}

void TYoshi::thinkBtp(int id)
{
	u16 btpId = 4;

	switch (id) {
	case 0:
		btpId = 0;
		break;
	case 1:
		btpId = 1;
		break;
	case 9:
		btpId = 2;
		break;
	case 25:
		btpId = 3;
		break;
	}

	if (mBtpIndex != btpId) {
		mActor->setBtpFromIndex(btpId);
		J3DFrameCtrl* frameCtrl = mActor->getFrameCtrl(ANM_TYPE_BTP);
		frameCtrl->setRate(0.5f);
		mBtpIndex = btpId;
	}
}

void TYoshi::changeAnimation(int id)
{
	if (id != mActor->getCurAnmIdx(ANM_TYPE_BCK)) {
		mActor->setBck(id);
		thinkBtp(id);
		mBodyAnmSound->initAnmSound(mBodyAnmSoundTable[id], 1, 0.0f);
	}
}

void TYoshi::changeHand()
{
	switch (mActor->getCurAnmIdx(ANM_TYPE_BCK)) {
	case 10:
	case 12:
	case 15:
		mActor->getModel()->getModelData()->getShapeNodePointer(0)->hide();
		mActor->getModel()->getModelData()->getShapeNodePointer(1)->hide();
		mMirrorModels[0]->getModelData()->show();
		mMirrorModels[1]->getModelData()->show();
		break;
	default:
		mActor->getModel()->getModelData()->getShapeNodePointer(0)->show();
		mActor->getModel()->getModelData()->getShapeNodePointer(1)->show();
		mMirrorModels[0]->getModelData()->hide();
		mMirrorModels[1]->getModelData()->hide();
		break;
	}
}

void TYoshi::getEmitPosDir(JGeometry::TVec3<f32>* pos,
                           JGeometry::TVec3<f32>* dir) const
{
	MtxPtr mtx = mActor->getModel()->getAnmMtx(mJointIdxTongue);

	for (int i = 0; i < 3; ++i)
		(&dir->x)[i] = mtx[i][0];
	for (int i = 0; i < 3; ++i)
		(&pos->x)[i] = mtx[i][3];
}

void TYoshi::setEggYoshiPtr(TEggYoshi* egg) { mEgg = egg; }

void TYoshi::appear() { }

bool TYoshi::appearFromEgg(const JGeometry::TVec3<f32>& pos, f32 yrot,
                           TEggYoshi* egg)
{
	mLastTranslation = pos;
	mTranslation     = pos;
	mTranslation.y += 1.0f;
	mFaceAngleY = DEG2SHORTANGLE(yrot);
	mState      = STATE_UNK2;

	changeAnimation(0);

	THitActor* fruit      = egg->getFruit();
	TTakeActor* heldFruit = (TTakeActor*)fruit;
	if (mMario->getHeldObject() == fruit) {
		heldFruit->receiveMessage(mMario->getFloorHitActor(),
		                          HIT_MESSAGE_DETACH);
		heldFruit->mHolder  = nullptr;
		mMario->mHeldObject = nullptr;
	}

	fruit->receiveMessage(mMario->getFloorHitActor(), HIT_MESSAGE_UNKB);

	doEat(fruit->getActorType());
	unkC = unk8;
	mEgg = egg;
	unk2 = unk4;
	return true;
}

bool TYoshi::disappear()
{
	if (isHatched()) {
		if (mState == STATE_MOUNTED)
			mMario->getOffYoshi(true);

		if (mMario->checkFlag(MARIO_FLAG_IN_ANY_WATER)) {
			mState = STATE_DROWNING;
			changeAnimation(25);
		} else {
			mState = STATE_DYING;
		}

		mType = GREEN;
		unk2  = 30;
		return true;
	}

	return false;
}

void TYoshi::kill()
{
	disappear();
	mBodyAnmSound->stop();
	mTongueAnmSound->stop();
}

void TYoshi::ride()
{
	mState = STATE_MOUNTED;

	changeAnimation(0x16);

	gpModelWaterManager->setWaterType(mType);

	SMSGetMSound()->startSoundActor(MSD_SE_YV_DELICIOUS, &mTranslation, 0,
	                                nullptr, 0, 4);

	SMSGetMSound()->unk88 = 1;
	MSBgm::setStageBgmYoshiPercussion(true);
	SMSGetMarDirector()->fireRideYoshi(this);
}

void TYoshi::getOff(bool knocked_off)
{
	if (mState == STATE_MOUNTED) {
		unk2C  = 0.0f;
		mState = STATE_UNMOUNTED;
		unk2   = unk4;

		if (knocked_off == true) {
			changeAnimation(1);

			SMSGetMSound()->startSoundActor(MSD_SE_YV_DAMAGE, &mTranslation, 0,
			                                nullptr, 0, 4);

			SMSRumbleMgr->start(0x15, 0x14, (f32*)nullptr);
		} else {
			changeAnimation(0x17);

			SMSGetMSound()->startSoundActor(MSD_SE_YV_PURU_PURU, &mTranslation,
			                                0, nullptr, 0, 4);
		}

		SMS_RideMoveCalcLocalPos(unk94, mTranslation);
		SMSGetMSound()->unk88 = 1;
		MSBgm::setStageBgmYoshiPercussion(false);
	}
#if !defined(VERSION_GMSJ01)
	mTongue->mState = TYoshiTongue::STATE_IDLE;
#endif
}

BOOL TYoshi::thinkJumpEnd(u16 cur_idx, u16* new_idx)
{
	if (cur_idx == 12) {
		*new_idx = 11;
		return TRUE;
	}
	return FALSE;
}

inline void TYoshi::selectAnimation(u16 cur_idx, u16* new_idx, f32* rate)
{
	if (mMario->getStatus() & MARIO_STATUS_FLAG_RUNNING) {
		if (thinkJumpEnd(cur_idx, new_idx))
			return;

		*new_idx = 15;
		if (mMario->getStatus() == MARIO_STATUS_CATCH
		    || mMario->getStatus() == MARIO_STATUS_OIL_SLIP
		    || mMario->getStatus() == MARIO_STATUS_OIL_SLOPE
		    || mMario->checkStatusType(MARIO_STATUS_FLAG_SLIPPING))
			*new_idx = 19;
		return;
	}

	if (mMario->getStatus() & MARIO_STATUS_FLAG_JUMPING) {
		if (mFlutterState == FLUTTER_STATE_ACTIVE) {
			*new_idx = 9;
			return;
		}
		if (mMario->getStatus() == MARIO_STATUS_HIP_DROP) {
			switch (mMario->mStatusState) {
			case 0:
			case 1:
				*new_idx = 8;
				return;
			case 2:
			case 3:
				*new_idx = 7;
				return;
			}
		}
		if (mMario->mVel.y > 0.0f) {
			*new_idx = 10;
			return;
		}
		*new_idx = 12;
		return;
	}

	if ((mMario->getStatus() & MARIO_STATUS_FLAG_UNK200)
	    && (mMario->getStatus() == MARIO_STATUS_CATCH_LOST
	        || mMario->getStatus() == MARIO_STATUS_BRAKE_END
	        || mMario->getStatus() == MARIO_STATUS_SLIP_END)) {
		*new_idx = 18;
		return;
	}

	if (mMario->checkStatusType(MARIO_STATUS_FLAG_SQUATTING)) {
		if (mMario->getGamePad()->checkMeaning(TMarioGamePad::MEANING_L)) {
			f32 sideSpeed;
			E_SIDEWALK_TYPE type;
			mMario->getSideWalkValues(&type, rate, &sideSpeed);
			switch (type) {
			case SIDEWALK_TYPE_UNK0:
				*new_idx = 22;
				return;
			case SIDEWALK_TYPE_UNK1:
				*new_idx = 16;
				return;
			case SIDEWALK_TYPE_UNK2:
				*new_idx = 17;
				return;
			}
		}
		if (mMario->getGamePad()->checkMeaning(TMarioGamePad::MEANING_R)) {
			*new_idx = 13;
			return;
		}
	}

	if (mMario->getStatus() == MARIO_STATUS_HIP_ATTACK_END) {
		*new_idx = 6;
		return;
	}
	if (mMario->getStatus() == MARIO_STATUS_WIN_DEMO) {
		*new_idx = 2;
		return;
	}
	*new_idx = 22;
}

void TYoshi::thinkAnimation()
{
	f32 rate   = mMario->getMotionFrameCtrl().getRate();
	u16 curIdx = mActor->getCurAnmIdx(ANM_TYPE_BCK);
	u16 newIdx = curIdx;
	selectAnimation(curIdx, &newIdx, &rate);

	if (curIdx == 24)
		curIdx = 15;
	if (newIdx == 24)
		newIdx = 15;

	if (newIdx != curIdx) {
		if (newIdx == 15) {
			mActor->setBckFromIndex(24);
			mActor->setBckFromIndex(15);
		} else {
			mActor->setBck(newIdx);
		}
		thinkBtp(newIdx);
		mBodyAnmSound->initAnmSound(mBodyAnmSoundTable[newIdx], 1, 0.0f);
	}

	if (newIdx == 15) {
		f32 minSpeed = unk98;
		f32 maxSpeed = unk9C;
		f32 ratio    = (mMario->mForwardVel - minSpeed) / (maxSpeed - minSpeed);
		if (ratio < 0.0f)
			ratio = 0.0f;
		if (ratio > 1.0f)
			ratio = 1.0f;

		f32 blendRatio = 1.0f - ratio;
		mActor->setBckMotionBlendRatio(blendRatio);

		J3DAnmTransform* oldAnm = mActor->getBckOldMotionBlendAnmPtr();
		oldAnm->setFrame(mActor->getFrameCtrl(ANM_TYPE_BCK)->getFrame());

		if (mMario->getStatus() == MARIO_STATUS_OIL_RUN)
			rate = mMario->getMotionFrameCtrl().getRate();
		else
			rate = unkA0 + unkA4 * mMario->mForwardVel;
	} else {
		mActor->setBckMotionBlendRatio(0.0f);
	}

	getFrameCtrl()->setRate(rate);
}

void TYoshi::thinkUpper()
{
	if (mState != STATE_MOUNTED)
		return;

	unk5C.update();

	J3DJoint* joint
	    = mActor->getModel()->getModelData()->getJointNodePointer(18);
	if (mTongue->mState != TYoshiTongue::STATE_IDLE
	    || mMario->getWaterGun()->isEmitting()) {
		if (joint->getMtxCalc() != unk54) {
			unk5C.setFrame(unk5C.getStart());
			unk5C.setRate(1.0f);
			unk5C.setEnd(unk4C->getFrameMax());
			unk5C.setFrame(0.0f);
			joint->setMtxCalc(unk54);
			mTongueAnmSound->initAnmSound(mBodyAnmSoundTable[3], 1, 0.0f);
		}

		unk4C->setFrame(unk5C.getFrame());
	} else {
		if (joint->getMtxCalc() == unk54) {
			unk5C.setFrame(unk5C.getStart());
			unk5C.setRate(1.0f);
			unk5C.setEnd(unk50->getFrameMax());
			unk5C.setFrame(0.0f);
			joint->setMtxCalc(unk58);
			mTongueAnmSound->initAnmSound(mBodyAnmSoundTable[4], 1, 0.0f);
		} else if (joint->getMtxCalc() == unk58) {
			if (unk5C.checkState(J3DFrameCtrl::STATE_COMPLETED_ONCE
			                     | J3DFrameCtrl::STATE_LOOPED_ONCE))
				joint->setMtxCalc(nullptr);
		}

		unk50->setFrame(unk5C.getFrame());
	}
}

void TYoshi::emitTongue()
{
	JGeometry::TVec3<f32> pos;
	JGeometry::TVec3<f32> dir;
	getEmitPosDir(&pos, &dir);
	const Vec& vel = mMario->mVel;
	mTongue->emit(pos, dir, vel);

	int tries = 0;
	do {
		mTongue->movement();
		if ((mTongue->getTipPos() - pos).length() > unk90)
			break;
		++tries;
	} while (tries < 10);
}

void TYoshi::doSearch()
{
	switch (unkDC) {
	case 0:
		unkDE -= 1;
		if ((s16)unkDE <= 0) {
			THitActor* target = mTongue->findTarget(false, false);
			if (target != nullptr) {
				JGeometry::TVec3<f32> diff;
				diff.sub(target->mPosition, mTranslation);
				unkE0 = matan(diff.z, diff.x);
				unkDC = 1;
				return;
			}
			unkDE = (s16)((f32)(unkEA - unkE8) * MsRandF() + (f32)unkE8);
		}
		return;

	case 1: {
		s16 prev    = mFaceAngleY;
		s16 delta   = (s16)(unkE4 * (f32)(unkE0 - prev));
		mFaceAngleY = prev + delta;
		if (delta > -256 && delta < 256) {
			emitTongue();
			unkDC = 3;
			changeAnimation(3);
		}
		break;
	}

	case 2:
		if (mTongue->findTarget(false, true) != nullptr) {
			emitTongue();
			unkDC = 3;
		} else {
			unkDE = (s16)((f32)(unkEA - unkE8) * MsRandF() + (f32)unkE8);
			unkDC = 0;
		}
		break;

	case 3: {
		thinkEat();
		if (mTongue->mState == TYoshiTongue::STATE_IDLE) {
			unkDE = (s16)((f32)(unkEA - unkE8) * MsRandF() + (f32)unkE8);
			unkDC = 0;
			changeAnimation(0x17);
		}
		break;
	}
	}
}

void TYoshi::doEat(u32 actor_type)
{
	Color color;
	BOOL changesColor = TRUE;

	switch (actor_type) {
	case ACTOR_TYPE_FRUIT_PAPAYA:
	case ACTOR_TYPE_FRUIT_PINE:
		color = ORANGE;
		break;
	case ACTOR_TYPE_FRUIT_DURIAN:
	case ACTOR_TYPE_RED_PEPPER:
		color = PURPLE;
		break;
	case ACTOR_TYPE_FRUIT_BANANA:
	case ACTOR_TYPE_FRUIT_COCONUT:
		color = PINK;
		break;
	default:
		changesColor = FALSE;
		break;
	}

	gpMarioParticleManager->emitAndBindToMtxPtr(
	    PARTICLE_MS_YOS_NOMU_A, mActor->getModel()->getAnmMtx(mJointIdxMouth),
	    0, this);

	if (changesColor == TRUE) {
		mType = color;
		unkC  = unk8;
		gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_YOS_NOMU_B,
		                                            &mNeck2Pos, 0, this);
		SMSGetMSound()->startSoundActor(
		    MSD_SE_YO_TONGUE_GOKKUN, &mTongue->getTipPos(), 0, nullptr, 0, 4);
	}
}

void TYoshi::thinkEat()
{
	if (mTongue->getActorTypeInMouth() != 0) {
		doEat(mTongue->getActorTypeInMouth());
		if (mMario->onYoshi())
			SMSRumbleMgr->start(0x15, 0x14, (f32*)nullptr);
		mTongue->setActorTypeInMouth(0);
	}
}

void TYoshi::thinkHoldOut()
{
	switch (mFlutterState) {
	case FLUTTER_STATE_READY:
		if (mMario->mVel.y < mMaxVSpdStartFlutter
		    && mMario->getGamePad()->checkMeaning(TMarioGamePad::MEANING_A))
			mFlutterState = FLUTTER_STATE_ACTIVE;
		break;
	case FLUTTER_STATE_ACTIVE:
		gpMarioParticleManager->emitAndBindToMtxPtr(
		    PARTICLE_MS_YOS_ASE, mActor->getModel()->getAnmMtx(mJointIdxMouth),
		    1, this);
		if (mMario->mVel.y < 0.0f
		    && 0.0f <= mFlutterAcceleration + mMario->mVel.y)
			SMSGetMSound()->startSoundActor(MSD_SE_YV_FUNBARI, &mTranslation, 0,
			                                nullptr, 0, 4);
		if (mFlutterTimer != 0) {
			mFlutterTimer -= 1;
			mMario->mVel.y += mFlutterAcceleration;
		} else {
			mFlutterState = FLUTTER_STATE_INACTIVE;
		}

		if (!mMario->getGamePad()->checkMeaning(TMarioGamePad::MEANING_A))
			mFlutterState = FLUTTER_STATE_INACTIVE;
		break;
	case FLUTTER_STATE_INACTIVE:
		mFlutterTimer = 0;
		break;
	}
}

#if !defined(VERSION_GMSJ01)
void TYoshi::checkGroundYoshi(const JGeometry::TVec3<f32>& pos, f32* height,
                              const TBGCheckData** ground)
{
	*height = gpMap->checkGround(pos.x, 200.0f + pos.y, pos.z, ground);
	for (int i = 0; i < 5; ++i) {
		if (!(*ground)->isMarioThrough() || (*ground)->isWaterSurface())
			break;
		*height = gpMap->checkGround(pos.x, *height - 1.0f, pos.z, ground);
	}
}
#endif

void TYoshi::movement()
{
	if (!SMSGetMarDirector()->isInnerDemoModeNow()
	    && !SMSGetMarDirector()->isTalkingDemoModeNow()
	    && !SMSGetMarDirector()->isTalkModeNow()) {
		if (!mMario->checkStatusType(MARIO_STATUS_FLAG_DEMO) && unkC > 0) {
			unkC -= 1;
		}
	}

	thinkEat();

	switch (mState) {
	case STATE_UNK2:
		if (mActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mState = STATE_UNMOUNTED;
			changeAnimation(0x17);
			startVoice(MSD_SE_YV_YOSHI1);
		}
		break;

	case STATE_UNMOUNTED: {
		if (mActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr))
			mActor->setBckFromIndex(0x17);

		f32 rot = SHORTANGLE2DEG(mFaceAngleY);
		SMS_RideMoveByGroundActor(unk94, &mTranslation, &rot);
		mFaceAngleY = DEG2SHORTANGLE(rot);

		const TBGCheckData* ground;
#if defined(VERSION_GMSJ01)
		JGeometry::TVec3<f32> trans = mTranslation;
		f32 groundY
		    = gpMap->checkGround(trans.x, 200.0f + trans.y, trans.z, &ground);
#else
		ground = nullptr;
		f32 groundY;
		checkGroundYoshi(mTranslation, &groundY, &ground);
#endif
		mActor->setLightData(ground, mTranslation);
		unk2C -= mMario->mJumpParams.mGravity.get();
		mTranslation.y += unk2C;

		if (groundY > mTranslation.y) {
			if (ground->isIllegalData() || ground->isWaterSurface()
			    || ground->isDeathPlane()) {
				disappear();
				break;
			} else {
				mTranslation.y = groundY;
				unk2C          = 0.0f;
			}
		}
		doSearch();
		if (unkC <= 0)
			disappear();
		break;
	}

	case STATE_UNK7: {
		s16 prev = mFaceAngleY;
		mFaceAngleY
		    = (s16)(unkE4 * (f32)(mMario->getFaceAngleY() - prev) + (f32)prev);
		break;
	}

	case STATE_MOUNTED: {
		mTranslation = mMario->getPosition();
		mFaceAngleY  = mMario->getFaceAngleY();

		if (mMario->getGamePad()->checkFrameMeaning(TMarioGamePad::MEANING_B)) {
			emitTongue();
		}
		if (unkC <= 0)
			disappear();
		break;
	}

	case STATE_UNK1:
		unk2 -= 1;
		if (unk2 <= 0) {
			mState = STATE_UNMOUNTED;
			changeAnimation(0x17);
			unk2 = unk4;
		}
		break;

	case STATE_DROWNING:
		if (mActor->getFrameCtrl(ANM_TYPE_BCK)->checkPass(60.0f)) {
			gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_YOS_WARP,
			                                            &unk74, 0, this);
		}
		if (mActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr)) {
			mState = STATE_UNK5;
			unk2   = 30;
		}
		break;

	case STATE_DYING:
		gpMarioParticleManager->emitAndBindToPosPtr(PARTICLE_MS_YOS_WARP,
		                                            &unk74, 0, this);
		mState = STATE_UNK5;
		unk2   = 30;
		break;

	case STATE_UNK5:
		mState = STATE_EGG;
		if (mEgg != nullptr)
			mEgg->startFruit();
		break;
	}

	if (isHatched()) {
		f32 dr = unk80 * ((f32)bodyColor[mType].r - unk84.x);
		unk84.x += dr;
		f32 dg = unk80 * ((f32)bodyColor[mType].g - unk84.y);
		unk84.y += dg;
		f32 db = unk80 * ((f32)bodyColor[mType].b - unk84.z);
		unk84.z += db;

		mTongue->movement();

		const TBGCheckData* ground;
#if defined(VERSION_GMSJ01)
		f32 groundY = gpMap->checkGround(
		    mTranslation.x, 200.0f + mTranslation.y, mTranslation.z, &ground);
#else
		f32 groundY;
		checkGroundYoshi(mTranslation, &groundY, &ground);
#endif
		mActor->setLightData(ground, mTranslation);

		if (mState == STATE_UNMOUNTED && groundY > mTranslation.y) {
			if (ground->isWaterSurface()) {
				disappear();
			} else {
				mTranslation.y = groundY;
				unk2C          = 0.0f;
			}
		}

		mActor->getModel()->getModelData()->show();
		mMirrorModels[0]->getModelData()->show();
		mMirrorModels[1]->getModelData()->show();
	} else {
		mActor->getModel()->getModelData()->hide();
		mMirrorModels[0]->getModelData()->hide();
		mMirrorModels[1]->getModelData()->hide();
	}

	if (mMario->onYoshi())
		gpModelWaterManager->setWaterType(mType);

	{
		MtxPtr m = mActor->getModel()->getAnmMtx(mJointIdxCenter);
		unk74.x  = m[0][3];
		unk74.y  = m[1][3];
		unk74.z  = m[2][3];
	}
}

void TYoshi::calcAnim()
{
	Mtx mtx;

	switch (mState) {
	case STATE_UNK2:
	case STATE_DROWNING:
	case STATE_UNMOUNTED:
	case STATE_UNK7:
		J3DGetTranslateRotateMtx(0, mFaceAngleY, 0, mTranslation.x,
		                         mTranslation.y, mTranslation.z, mtx);
		break;
	case STATE_MOUNTED:
		thinkAnimation();
		MTXCopy(mMario->getTakenMtx(), mtx);
		break;
	case STATE_UNK1:
		J3DGetTranslateRotateMtx(0, mFaceAngleY, 0, mTranslation.x,
		                         mTranslation.y + 100.0f * (f32)unk2,
		                         mTranslation.z, mtx);
		break;
	case STATE_UNK5:
		J3DGetTranslateRotateMtx(0, mFaceAngleY, 0, mTranslation.x,
		                         mTranslation.y, mTranslation.z, mtx);
		break;
	case STATE_DYING:
	case STATE_EGG:
		break;
	}

	if (isHatched()) {
		thinkUpper();
		changeHand();

		MTXCopy(mtx, mActor->getModel()->getBaseTRMtx());
		mActor->calcAnm();
		MTXCopy(mActor->getModel()->getAnmMtx(37),
		        mMirrorModels[0]->getBaseTRMtx());
		MTXCopy(mActor->getModel()->getAnmMtx(32),
		        mMirrorModels[1]->getBaseTRMtx());
		mMirrorModels[0]->calc();
		mMirrorModels[1]->calc();
		Mtx tongueMtx;
		MTXCopy(mActor->getModel()->getAnmMtx(mJointIdxTongue), tongueMtx);
		mTongue->calcAnim(tongueMtx);
	}

	{
		MtxPtr m    = mActor->getModel()->getAnmMtx(mJointIdxMouth);
		mMouthPos.x = m[0][3];
		mMouthPos.y = m[1][3];
		mMouthPos.z = m[2][3];
	}
	{
		MtxPtr m    = mActor->getModel()->getAnmMtx(mJointIdxNeck2);
		mNeck2Pos.x = m[0][3];
		mNeck2Pos.y = m[1][3];
		mNeck2Pos.z = m[2][3];
	}

	u32 soundFlags = mMario->mSoundFlags;

	mBodyAnmSound->animeLoop(
	    &mTranslation, getFrameCtrl()->getFrame(), getFrameCtrl()->getRate(),
	    soundFlags
	        + (MSVoiceStatus_Yoshi << MSGroundNumberFlag_VoiceStatusShift),
	    4);
	mTongueAnmSound->animeLoop(
	    &mMouthPos, unk5C.getFrame(), unk5C.getRate(),
	    soundFlags
	        + (MSVoiceStatus_Yoshi << MSGroundNumberFlag_VoiceStatusShift),
	    4);
}

void TYoshi::viewCalc()
{
	if (!isHatched())
		return;
	mActor->viewCalc();
	mMirrorModels[0]->viewCalc();
	mMirrorModels[1]->viewCalc();
	mTongue->viewCalc();
}

void TYoshi::entry()
{
	if (!isHatched())
		return;

	s32 timer;
	bool visible = true;
	if (mState == STATE_UNMOUNTED || mState == STATE_MOUNTED) {
		timer = unkC;
		if (timer >= 360 && timer < 600 && !(timer & 0x10))
			visible = false;

		if (unkC < 360 && !(timer & 0x8))
			visible = false;
	}

	if (mState == STATE_EGG)
		visible = false;

#if !defined(VERSION_GMSJ01)
	if (SMSGetMarDirector()->isInnerDemoModeNow()
	    || SMSGetMarDirector()->isTalkingDemoModeNow()
	    || SMSGetMarDirector()->isTalkModeNow())
		visible = true;
#endif

	if (unkC < 600)
		mType = GREEN;

	if (!isHatched())
		return;

	if (visible != true)
		return;

	J3DModelData* modelData = mActor->getModel()->getModelData();
	s16 r                   = (s16)unk84.x;
	s16 g                   = (s16)unk84.y;
	s16 b                   = (s16)unk84.z;

	for (u16 i = 0; i < modelData->getMaterialNum(); ++i) {
		J3DGXColorS10 tevColor;
		tevColor.color.r = r;
		tevColor.color.g = g;
		tevColor.color.b = b;
		tevColor.color.a = 0xFF;
		modelData->getMaterialNodePointer(i)->getTevBlock()->setTevColor(
		    2, tevColor);
	}

	{
		J3DGXColorS10 tevColor;
		tevColor.color.r = r;
		tevColor.color.g = g;
		tevColor.color.b = b;
		tevColor.color.a = 0xFF;
		mMirrorModels[0]
		    ->getModelData()
		    ->getMaterialNodePointer(0)
		    ->getTevBlock()
		    ->setTevColor(2, tevColor);
	}

	{
		J3DGXColorS10 tevColor;
		tevColor.color.r = r;
		tevColor.color.g = g;
		tevColor.color.b = b;
		tevColor.color.a = 0xFF;
		mMirrorModels[1]
		    ->getModelData()
		    ->getMaterialNodePointer(0)
		    ->getTevBlock()
		    ->setTevColor(2, tevColor);
	}

	mActor->entry();
#if !defined(VERSION_GMSJ01)
	gpLightManager->getLightSet(LIGHT_TYPE_OBJECT)
	    ->changeLightDrawBuffer(mActor->getLightID());
#endif
	mMirrorModels[0]->entry();
	mMirrorModels[1]->entry();
	mTongue->entry();
#if !defined(VERSION_GMSJ01)
	gpLightManager->getLightSet(LIGHT_TYPE_OBJECT)->resetLightDrawBuffer();
#endif

	TCircleShadowRequest shadowRequest;
	shadowRequest.mPosition = mTranslation;
	shadowRequest.mRadiusX = shadowRequest.mRadiusZ = unk114;

	gpBindShadowManager->request(shadowRequest, 0);
	gpQuestionManager->request(mTranslation, unk114);
}
