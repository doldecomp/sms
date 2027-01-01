#include <NPC/NpcBase.hpp>
#include <Enemy/EnemyMario.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/Emario.hpp>
#include <Enemy/Graph.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DMaterialAnm.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DDrawBuffer.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JSupport/JSUMemoryInputStream.hpp>
#include <M3DUtil/MActor.hpp>
#include <M3DUtil/MActorUtil.hpp>
#include <M3DUtil/M3UJoint.hpp>
#include <M3DUtil/M3UModelMario.hpp>
#include <MSound/MAnmSound.hpp>
#include <Map/MapData.hpp>
#include <Map/PollutionManager.hpp>
#include <MoveBG/MapObjWave.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/ShadowUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <Player/MarioRecord.hpp>
#include <Player/MarioEffect.hpp>
#include <Player/ModelWaterManager.hpp>
#include <Strategic/question.hpp>
#include <System/Application.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/FlagManager.hpp>
#include <System/MarDirector.hpp>
#include <System/MSoundMainSide.hpp>
#include <System/Particles.hpp>
#include <dolphin/gx.h>
#include <math.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

#include <Player/MarioAnimeData.hpp>

static const TEnemyMario::TReplayLink replayLinkMonteMan[6] = {
	{ 1, 0 },       { 1, 1 },       { 1, 2 },
	{ 0xff, 0xff }, { 0xff, 0xff }, { 0xff, 0xff },
};

static const char* recordFileNamesDolpic1[8] = {
	nullptr, "BH", "CH", "DH", "EH", "FH", "GH", nullptr,
};

static const char* recordFileNamesMonteMan[3] = { "AB0", "AB1", "AB2" };

TEnemyMario::TSettingParams::TSettingParams(const char* path)
    : TParams(path)
    , PARAM_INIT(mSearchDist, 1000.0f)
    , PARAM_INIT(mSearchHeight, 300.0f)
    , PARAM_INIT(mWaterCtMax, 64)
    , PARAM_INIT(mStopFlag, 1)
    , PARAM_INIT(mStampFlag, 1)
    , PARAM_INIT(mRandomFlag, 1)
    , PARAM_INIT(mCarryFlag, 0)
    , PARAM_INIT(mInvincibleFlag, 0)
    , PARAM_INIT(mRandomPow, 1.0f)
    , PARAM_INIT(mDownTime, 1200)
    , PARAM_INIT(mPolluteFlag, 0)
    , PARAM_INIT(mPolluteSize, 160.0f)
{
	TParams::load(mPrmPath);
}

void TEnemyMario::initValues()
{
	mHealth     = mDeParams.mHPMax.get();
	mDirty      = 0.0f;
	mOilBrake   = 1.0f;
	mDirtyTimer = 0;
	unk140      = 0.0f;

	unk108              = new TMarioControllerWork;
	unk108->mStickHS16  = 0;
	unk108->mStickVS16  = 0;
	unk108->mStickH     = 0.0f;
	unk108->mStickV     = 0.0f;
	unk108->mStickDist  = 0.0f;
	unk108->mInput      = TMarioControllerWork::NONE;
	unk108->mFrameInput = TMarioControllerWork::NONE;
	unk108->mAnalogRU8  = 0;
	unk108->mAnalogLU8  = 0;
	unk10C              = 0.0f;
	unk110              = 0.0f;

	unk154 = new TWaterEmitInfo("/Mario/DamageWaterEmit.prm");
	unk158 = new TWaterEmitInfo("/Mario/WetWaterEmit.prm");

	mPlayerType = PLAYER_TYPE_SHADOW_MARIO;
	unk530      = nullptr;
	unk534      = 0;
	unk536      = 0;
	unk538      = 0;
	unk53A      = 0;
	unk53B      = 0;
	unk530      = new s16[60];
	for (int i = 0; i < 60; ++i) {
		unk530[i] = 0;
	}

	initModel();

	mWaistRoll  = 0.0f;
	mWaistPitch = 0.0f;
	mCap        = nullptr;
	mWaterGun   = nullptr;
	mYoshi      = nullptr;

	mMarioEffect = new TMarioEffect;
	mMarioEffect->init(this);
	unk414.set(0.0f, 0.0f, 1.0f);
	mMarioScreenPos.set(0.0f, 0.0f, 0.0f);
	mWarpInDir.set(0.0f, 0.0f, 0.0f);
	unk468 = 0.0f;
	unk46C = 0.0f;

#if !defined(VERSION_GMSJ01)
	mAnmSound = new MAnmSoundMario(SMSGetMSound());
#else
	mAnmSound = new MAnmSound(SMSGetMSound());
#endif
	mAnmSound->initAnmSound(nullptr, 1, 0.0f);
	unk4EC          = 0;
	mBlendLogicOp   = 10;
	mWaterWakeAlpha = 0;

	unk390 = new TMBindShadowBody(this, mModel->getModel(), 1.0f);
}

void TEnemyMario::initModel()
{
	unk394 = nullptr;
	unk398 = nullptr;
	unk39C = nullptr;
	unk3A0 = nullptr;

	TMario* original = gpMarioOriginal;
	mBodyModelData   = original->mModel->getModel()->getModelData();
	mJointIdCenter   = mBodyModelData->getJointName()->getIndex("center");
	mJointIdChnChest = mBodyModelData->getJointName()->getIndex("chn_chest");
	mJointIdChest    = mBodyModelData->getJointName()->getIndex("jnt_chest");
	mJointIdArmR1    = mBodyModelData->getJointName()->getIndex("jnt_arm_R1");
	mJointIdArmL1    = mBodyModelData->getJointName()->getIndex("jnt_arm_L1");
	mJointIdHandR    = mBodyModelData->getJointName()->getIndex("jnt_hand_R");
	mJointIdHandL    = mBodyModelData->getJointName()->getIndex("jnt_hand_L");
	mJointIdChnFootR = mBodyModelData->getJointName()->getIndex("chn_foot_R");
	mJointIdFootR    = mBodyModelData->getJointName()->getIndex("jnt_foot_R");
	mJointIdChnFootL = mBodyModelData->getJointName()->getIndex("chn_foot_L");
	mJointIdFootL    = mBodyModelData->getJointName()->getIndex("jnt_foot_L");
	mJointIdHead     = mBodyModelData->getJointName()->getIndex("jnt_head");
	mJointIdMHead    = mBodyModelData->getJointName()->getIndex("M_head");

	J3DModel* bodyModel = new J3DModel(mBodyModelData, 0, 1);
	mHandModels[0][0]   = nullptr;
	mHandModels[0][1]   = nullptr;
	mHandModels[1][0]   = nullptr;
	mHandModels[1][1]   = nullptr;

	mAnmSoundTbl = new JAIAnimeSound*[199];
	char buffer[0x10C];
	for (int i = 0; i < 199; ++i) {
		snprintf(buffer, 0xff, "/mario/bas/ma_%s.bas", marioAnimeFiles[i].unk4);
		loadBas((void**)&mAnmSoundTbl[i], buffer);
	}

	J3DAnmTexPattern** anmTexPattern = new J3DAnmTexPattern*[24];
	J3DTexNoAnm** anmTexNoAnm        = new J3DTexNoAnm*[24];
	for (int i = 0; i < 24; ++i) {
		loadAnmTexPattern(&anmTexPattern[i], marioAnimeTexPatternFilenames[i],
		                  mBodyModelData);
		anmTexNoAnm[i]
		    = new J3DTexNoAnm[anmTexPattern[i]->getUpdateMaterialNum()];
		for (int j = 0; j < anmTexPattern[i]->getUpdateMaterialNum(); ++j) {
			anmTexNoAnm[i][j].setAnmIndex(j);
			anmTexNoAnm[i][j].setAnmTexPattern(anmTexPattern[i]);
		}
	}

	M3UMtxCalcSIAnmBlendQuat* anmBlendQuat = new M3UMtxCalcSIAnmBlendQuat[2];
	anmBlendQuat[0].mMotionBlendRatio      = 0.0f;
	J3DFrameCtrl* frameCtrl                = new J3DFrameCtrl[3];

	M3UModelCommonMario* marioCommon = new M3UModelCommonMario;
	marioCommon->unk4                = original->mModel->unk4->unk4;
	marioCommon->unk18               = anmBlendQuat;
	marioCommon->unk8                = anmTexPattern;
	marioCommon->unk8                = original->mModel->unk4->unk8;
	marioCommon->unkC                = anmTexNoAnm;

	M3UModelMario* modelMario = new M3UModelMario;
	modelMario->unk8          = bodyModel;
	modelMario->unk4          = marioCommon;
	modelMario->unk20         = marioCommon;
	modelMario->unkC          = frameCtrl;
	frameCtrl[2].setRate(SMSGetAnmFrameRate());

	SomeModelMarioStruct* setInfo = new SomeModelMarioStruct[2];
	setInfo[0]        = (SomeModelMarioStruct) { 0, 2, 0, 0x14, 0x41, 0 };
	setInfo[1]        = (SomeModelMarioStruct) { mJointIdChest, 2, 1, 0, 0, 1 };
	modelMario->unk10 = 2;
	modelMario->unk24 = setInfo;

	M3UModel::Unk1CStruct* unk = new M3UModel::Unk1CStruct;
	*unk                       = (M3UModel::Unk1CStruct) { 0, 2 };
	modelMario->unk1C          = unk;
	modelMario->changeMtxCalcSIAnmBQAnmTransform(0, 0, 0x3e);
	modelMario->changeMtxCalcSIAnmBQAnmTransform(1, 0, 0x41);
	modelMario->unkC[1].setRate(0.0f);
	marioCommon->unk18[1].mMotionBlendRatio = 0.0f;
	mModel                                  = modelMario;

	setAnimation(ANIM_WAIT, 1.0f);

	J3DTransformInfo transformInfo;
	transformInfo.mScale.x     = 1.0f;
	transformInfo.mScale.y     = 1.0f;
	transformInfo.mScale.z     = 1.0f;
	transformInfo.mRotation.x  = mFaceAngle.x;
	transformInfo.mRotation.y  = mModelFaceAngle;
	transformInfo.mRotation.z  = mFaceAngle.z;
	transformInfo.mTranslate.x = mPosition.x;
	transformInfo.mTranslate.y = mPosition.y;
	transformInfo.mTranslate.z = mPosition.z;
	Mtx transform;
	J3DGetTranslateRotateMtx(transformInfo, transform);
	mModel->getModel()->setBaseTRMtx(transform);

	mModel->updateInMotion();
	mModel->getModel()->calc();

	mSurfGesso = nullptr;
	mTorocco   = nullptr;
	mPinaRail  = nullptr;
	mKoopaRail = nullptr;

	mMultiMtxEffect = new TMultiMtxEffect;
	mMultiMtxEffect->init(3);
	u16* boneIDs = new u16[3];
	boneIDs[0]   = mJointIdChest;
	boneIDs[1]   = mJointIdArmR1;
	boneIDs[2]   = mJointIdArmL1;
	mMultiMtxEffect->setBoneIDs(boneIDs);
	u8* mtxEffectTypes = new u8[3];
	mtxEffectTypes[0]  = TMTX_EFFECT_TIME_LAG;
	mtxEffectTypes[1]  = TMTX_EFFECT_TIME_LAG;
	mtxEffectTypes[2]  = TMTX_EFFECT_TIME_LAG;
	mMultiMtxEffect->setMtxEffectType(mtxEffectTypes);
	mMultiMtxEffect->setup(mModel->getModel(), "Mario");
}

bool TEnemyMario::canJumpToNode() const
{
	int nodeIndex = mEMario->getGraph()->findNearestNodeIndex(
	    mPosition, TRailNode::FLAG_ALL);
	TGraphWeb* graph          = mEMario->getGraph();
	const TGraphNode& node    = graph->getGraphNode(nodeIndex);
	const TRailNode* railNode = node.getRailNode();
	return (railNode->mFlags & TRailNode::FLAG_JUMP_END) != 0;
}

bool TEnemyMario::isDispPencil() const { return false; }

void TEnemyMario::initEnemyValues()
{
	static const char* names[5] = {
		"マリオモドキ_0", "マリオモドキ_1", "マリオモドキ_2",
		"マリオモドキ_3", "モンテマン",
	};
	static const char* bmdFileNames[7] = {
		"/kagemario/kagemario_model.bmd",
		"/kagemario/kagemario_model.bmd",
		"/kagemario/kagemario_model.bmd",
		"/kagemario/kagemario_model.bmd",
		"/scene/map/map/pad/monteman_model.bmd",
		nullptr,
		nullptr,
	};

	mEMFlags             = EM_FLAG_DISP_PENCIL;
	mEMDoing             = EM_DOING_UNK1A;
	mWaterCounter        = 0;
	mAngleToMario        = 0;
	mTargetAngle         = 0;
	mDistanceToMario     = 0.0f;
	mEMDoingTimer        = 0;
	mReplayIndex         = 0;
	mTrembleStrength     = 2.5f;
	mPadIndex            = 0;
	mAttackRange         = 120.0f;
	mWaterEffectTimer    = 0;
	mWaterEffectTimerMax = 120;
	mTrampleCount        = 3;
	mWaterHitTimer       = 0;
	mReplayJumpSpeed     = 15.0f;
	mRunAwayNodeIndex    = 0;
	mRunAwaySpeed        = 10.0f;

	onHitFilter(HIT_FILTER_NO_COLLISION);
	mEMario->onHitFilter(HIT_FILTER_NO_COLLISION);

	int modelIndex = 6;
	for (int i = 0; i < 5; ++i) {
		if (strcmp(names[i], mEMario->getName()) == 0) {
			modelIndex = i;
			break;
		}
	}

	J3DModelData* specialModelData = nullptr;
	switch (modelIndex) {
	case 0:
	case 1:
	case 2:
	case 3:
		mPlayerType = PLAYER_TYPE_SHADOW_MARIO;
		break;
	case 4:
		specialModelData = J3DModelLoaderDataBase::load(
		    JKRFileLoader::getGlbResource(bmdFileNames[modelIndex]),
		    0x10040000);
		mPlayerType = PLAYER_TYPE_MONTE_MAN;
		break;
	}

	mBrushModel                = nullptr;
	mStampActor                = nullptr;
	mBrushScaleupDuringDrawing = 3.0f;
	if (specialModelData != nullptr) {
		mPlayerType   = PLAYER_TYPE_MONTE_MAN;
		mSpecialModel = new J3DModel(specialModelData, 0, 1);
	} else {
		mPlayerType                   = PLAYER_TYPE_SHADOW_MARIO;
		mSpecialModel                 = nullptr;
		J3DModelData* pencilModelData = J3DModelLoaderDataBase::load(
		    JKRGetResource("/scene/kagemario/kagemario_brush.bmd"), 0x11040000);
		mBrushModel = new J3DModel(pencilModelData, 0, 1);
		ResTIMG* dirtyTexture
		    = (ResTIMG*)JKRFileLoader::getGlbResource(cDirtyFileName);
		if (dirtyTexture != nullptr)
			SMS_ChangeTextureAll(pencilModelData, cDirtyTexName, *dirtyTexture);

		mStampActor = SMS_MakeMActor(
		    "/scene/kagemario/stamp_koopa_sign",
		    "/scene/kagemario/stamp_koopa_sign/stamp_koopa_sign_model1.bmd", 3,
		    0x10210000);
		SMS_LoadParticle("/scene/kagemario/jpa/ms_kgm_change.jpa",
		                 SCENE_KAGEMARIO_JPA_MS_KGM_CHANGE);
		SMS_LoadParticle("/scene/kagemario/jpa/ms_kgm_move_a.jpa",
		                 SCENE_KAGEMARIO_JPA_MS_KGM_MOVE_A);
		SMS_LoadParticle("/scene/kagemario/jpa/ms_kgm_move_b.jpa",
		                 SCENE_KAGEMARIO_JPA_MS_KGM_MOVE_B);
	}

	mDisappearPosition.zero();
	int shadowMarioEvent
	    = TFlagManager::getInstance()->getFlag(MSF_SHADOW_MARIO_EVENT);
	if (shadowMarioEvent == 0) {
		onHitFilter(HIT_FILTER_NO_COLLISION);
		mEMario->onHitFilter(HIT_FILTER_NO_COLLISION);
	} else {
		offHitFilter(HIT_FILTER_NO_COLLISION);
		mEMario->offHitFilter(HIT_FILTER_NO_COLLISION);
	}

	switch (shadowMarioEvent) {
	case 0:
	case 1:
		mPadIndex      = 0;
		mSettingParams = new TSettingParams("/../map/pad/Setting.prm");
		break;
	case 2:
		mPadIndex      = 1;
		mSettingParams = new TSettingParams("/../map/pad2/Setting.prm");
		break;
	case 3:
		mPadIndex      = 2;
		mSettingParams = new TSettingParams("/../map/pad3/Setting.prm");
		break;
	}

	mWaterCounter          = mSettingParams->mWaterCtMax.get();
	char** replayFileNames = nullptr;
	int replayCount        = 0;
	char linkDataPath[0x100];
	if (mPadIndex == 0) {
		snprintf(linkDataPath, sizeof(linkDataPath),
		         "/scene/map/map/pad/linkdata.bin");
	} else {
		snprintf(linkDataPath, sizeof(linkDataPath),
		         "/scene/map/map/pad%d/linkdata.bin", mPadIndex);
	}

	void* linkData = JKRFileLoader::getGlbResource(linkDataPath);
	if (linkData != nullptr) {
		s32 linkDataSize
		    = JKRFileLoader::getVolume("scene")->getResSize(linkData);
		JSUMemoryInputStream stream(linkData, linkDataSize);
		stream.skip(6);
		stream.readString();
		stream.skip(2);
		stream.readString();

		u32 nodeCount   = stream.readU32();
		mReplayLinks    = new TReplayLink[nodeCount][3];
		replayFileNames = new char*[nodeCount * 3];
		for (u32 i = 0; i < nodeCount * 3; ++i) {
			replayFileNames[i] = new char[3];
		}

		int count = 0;
		for (u32 node = 0; node < nodeCount; ++node) {
			stream.skip(6);
			stream.readString();
			stream.skip(2);
			stream.readString();
			for (int link = 0; link < 3; ++link) {
				stream.skip(2);
				char replayLetter = stream.readS8();
				if (replayLetter == '*') {
					mReplayLinks[node][link].mNodeIndex   = 0xff;
					mReplayLinks[node][link].mReplayIndex = 0xff;
				} else {
					snprintf(replayFileNames[count], 3, "%c%c",
					         (char)(node + 'A'), replayLetter);
					mReplayLinks[node][link].mNodeIndex   = replayLetter - 'A';
					mReplayLinks[node][link].mReplayIndex = count++;
				}
			}
		}
		replayCount = count;
	}

	if (mPadIndex != 0) {
		char graphName[0x100];
		snprintf(graphName, sizeof(graphName), "mariomodoki%d", mPadIndex);
		mEMario->getTracer()->setGraph(gpConductor->getGraphByName(graphName));
	}

	int numReplays   = replayCount;
	mTrembleStrength = 2.5f;
	if (mPlayerType == PLAYER_TYPE_MONTE_MAN) {
		replayFileNames = (char**)recordFileNamesMonteMan;
		numReplays      = 3;
	}

	if (numReplays > 0) {
		mInputReplays = new TMarioInputReplay*[numReplays];
		for (int i = 0; i < numReplays; ++i) {
			char replayPath[0x100];
			if (mPadIndex == 0) {
				snprintf(replayPath, sizeof(replayPath),
				         "/scene/map/map/pad/tutorial%s.pad",
				         replayFileNames[i]);
			} else {
				snprintf(replayPath, sizeof(replayPath),
				         "/scene/map/map/pad%d/tutorial%s.pad", mPadIndex,
				         replayFileNames[i]);
			}
			u8* replayData   = (u8*)JKRFileLoader::getGlbResource(replayPath);
			mInputReplays[i] = new TMarioInputReplay;
			mInputReplays[i]->init(replayData);
		}
	}

	mGamePad = SMSGetMarDirector()->getGamePad(1);
	mEMFlags = EM_FLAG_DISP_PENCIL;
	switch (mEMario->getInitialState()) {
	case 0:
		mEMDoing = EM_DOING_REPLAY_WAITING;
		break;
	case 1:
		mEMDoing = EM_DOING_REPLAY;
		break;
	case 2:
		mEMDoing = EM_DOING_UNK12;
		break;
	case 3:
		mEMDoing = EM_DOING_WAITING_MARIO;
		break;
	default:
		mEMDoing = EM_DOING_DISAPPEAR;
		break;
	}

	if (shadowMarioEvent == 0)
		mEMDoing = EM_DOING_DISAPPEAR;

	switch (shadowMarioEvent) {
	case 0:
	case 1:
		mReplayIndex = mEMario->getStartIndex(0);
		break;
	case 2:
		mReplayIndex = mEMario->getStartIndex(1);
		break;
	case 3:
		mReplayIndex = mEMario->getStartIndex(2);
		break;
	}
	const TGraphNode& startNode
	    = mEMario->unk124->getGraph()->getGraphNode(mReplayIndex);
	startNode.getPoint(&mPosition);
	mEMario->mPosition = mPosition;
	if (numReplays > 0) {
		mInputReplays[mReplayIndex]->reset();
		mInputReplays[mReplayIndex]->start();
	} else {
		mInputReplays = nullptr;
	}

	if (SMSGetMarDirector()->getCurrentStage() == 1
	    && SMSGetMarDirector()->getCurrentScenario() == 1) {
		mRunAwayInputReplays = new TMarioInputReplay*[8];
		for (int i = 0; i < 8; ++i) {
			if (recordFileNamesDolpic1[i] != nullptr) {
				char runAwayPath[0x100];
				snprintf(runAwayPath, sizeof(runAwayPath),
				         "/scene/map/map/pad/tutorial%s.pad",
				         recordFileNamesDolpic1[i]);
				u8* replayData
				    = (u8*)JKRFileLoader::getGlbResource(runAwayPath);
				mRunAwayInputReplays[i] = new TMarioInputReplay;
				mRunAwayInputReplays[i]->init(replayData);
			} else {
				mRunAwayInputReplays[i] = nullptr;
			}
		}
		u8* gateReplayData
		    = (u8*)JKRGetResource("/scene/map/map/pad/tutorialHI.pad");
		mGateReplay = new TMarioInputReplay;
		mGateReplay->init(gateReplayData);
	} else {
		mRunAwayInputReplays = nullptr;
		mGateReplay          = nullptr;
	}

	if (SMSGetMarDirector()->getCurrentStage() == 12) {
		if (strcmp(mEMario->getName(), "マリオ２Ｐ") == 0) {
			mPlayerType = TMario::PLAYER_TYPE_P2;
			mGamePad    = SMSGetMarDirector()->getGamePad(1);
		}
		if (strcmp(mEMario->getName(), "マリオ３Ｐ") == 0) {
			mPlayerType = TMario::PLAYER_TYPE_P3;
			mGamePad    = SMSGetMarDirector()->getGamePad(2);
		}
		if (strcmp(mEMario->getName(), "マリオ４Ｐ") == 0) {
			mPlayerType = TMario::PLAYER_TYPE_P4;
			mGamePad    = SMSGetMarDirector()->getGamePad(3);
		}
		mEMDoing = EM_DOING_GET_PAD;
		if (mPlayerType == TMario::PLAYER_TYPE_P2
		    || mPlayerType == TMario::PLAYER_TYPE_P3
		    || mPlayerType == TMario::PLAYER_TYPE_P4) {
			mTrembleModelEffect = new TTrembleModelEffect;
			mTrembleModelEffect->init(mModel->getModel());
		}
	}
	if (mTrembleModelEffect != nullptr) {
		mTrembleModelEffect->clash(mTrembleStrength);
	}

	onUnk114(2);
	mStatus     = MARIO_STATUS_WAIT;
	mPrevStatus = MARIO_STATUS_WAIT;
	offFlag(MARIO_FLAG_HAS_FLUDD);
	if (mPadIndex == 2)
		gpMapObjWave->noWave();

	mHandModels[0][0] = nullptr;
	mHandModels[0][1] = nullptr;
	mHandModels[1][0] = nullptr;
	mHandModels[1][1] = nullptr;
	mWaterGun         = nullptr;
	mCap              = nullptr;
	mYoshi            = nullptr;
	mMultiMtxEffect   = nullptr;
}

void TEnemyMario::kill() { }

// NOTE: Always zero in retail, so setStickToAngle never tilts the stick.
f32 TEnemyMario::getStickPower() { return 0.0f; }

void TEnemyMario::setStickAgainstMario() { }

void TEnemyMario::setStickToAngle(s16 angle, f32 power)
{
	unk108->mStickHS16 = JMASSin(angle) * getStickPower() * power;
	unk108->mStickVS16 = -JMASCos(angle) * getStickPower() * power;
}

void TEnemyMario::resetReplayStatus()
{
	mVel.set(0.0f, 0.0f, 0.0f);
	mForwardVel = 0.0f;
	resetHistory();
	changePlayerStatus(MARIO_STATUS_WAIT, 0, true);
}

void TEnemyMario::startMonteReplay(u32 replayIndex)
{
	int nodeIndex = mEMario->getGraph()->findNearestNodeIndex(
	    mPosition, TRailNode::FLAG_ALL);
	const TGraphNode& currentNode
	    = mEMario->getGraph()->getGraphNode(nodeIndex);
	JGeometry::TVec3<f32> currentPoint;
	currentNode.getPoint(&currentPoint);
	mPosition = currentPoint;

	const TGraphNode& nextNode
	    = mEMario->getGraph()->getGraphNode(nodeIndex + 1);
	JGeometry::TVec3<f32> nextPoint;
	nextNode.getPoint(&nextPoint);
	f32 xDifference = nextPoint.x - currentPoint.x;
	f32 zDifference = nextPoint.z - currentPoint.z;
	mFaceAngle.y    = matan(zDifference, xDifference);
	resetReplayStatus();
	mReplayIndex = replayIndex;
	mInputReplays[mReplayIndex]->reset();
	mInputReplays[mReplayIndex]->start();
	changeEMDoing(EM_DOING_REPLAY_TO_GOAL);
}

void TEnemyMario::changeEMDoing(u16 doing)
{
	mEMDoingTimer = 0;
	mEMDoing      = doing;
}

void TEnemyMario::changeEMJumping()
{
	unk108->mInput |= TMarioControllerWork::A;
	changeEMDoing(EM_DOING_JUMPING);
}

void TEnemyMario::changeEMWalkGraph()
{
	TEMario* emario = mEMario;
	emario->getTracer()->reset();
	emario->goToShortestNextGraphNode();
	changeEMDoing(EM_DOING_WALK_GRAPH);
}

bool TEnemyMario::tryTake()
{
	if (mHeldObject != nullptr && mStatus != MARIO_STATUS_TAKE)
		return TRUE;

	for (s32 i = 0; i < mEMario->getColNum(); ++i) {
		THitActor* actor = mEMario->mCollisions[i];
		int actorType    = actor->mActorType;
		if (actorType == ACTOR_TYPE_NPC_PEACH
		    || actorType == ACTOR_TYPE_BACK_NOZZLE_ITEM
		    || actorType == ACTOR_TYPE_ROCKET_NOZZLE_ITEM
		    || actorType == ACTOR_TYPE_EGG_YOSHI) {
			if (actorType == ACTOR_TYPE_NPC_PEACH) {
				((TLiveActor*)actor)
				    ->onLiveFlag(TBaseNPC::LIVE_FLAG_CAN_BE_TAKEN);
				onEMFlag(EM_FLAG_ENFORCE_TAKE);
			}
			unk384 = actor;
			changePlayerStatus(MARIO_STATUS_TAKE, 0, false);
		}
	}
	return FALSE;
}

void TEnemyMario::emWaiting()
{
	s16 angleDifference = mAngleToMario - mFaceAngle.y;
	if (angleDifference < -0x1555 || angleDifference > 0x1555)
		setStickToAngle(mAngleToMario, 0.2f);

	if (mDistanceToMario < 800.0f)
		changeEMDoing(EM_DOING_RUN_AWAY);

	if (mDistanceToMario > 1500.0f || rand() < 0x88)
		changeEMWalkGraph();
}

void TEnemyMario::emRunAway()
{
	if (mDistanceToMario < 400.0f)
		changeEMJumping();

	if (mDistanceToMario < 1300.0f) {
		setStickToAngle(mAngleToMario, 1.0f);
		unk108->mStickHS16 = -unk108->mStickHS16;
		unk108->mStickVS16 = -unk108->mStickVS16;
	} else {
		mEMDoing = EM_DOING_WAITING;
	}
}

void TEnemyMario::emJumping()
{
	if (mStatus & MARIO_STATUS_FLAG_JUMPING) {
		if (mStatus != MARIO_STATUS_WALL_SLIDE || mStatusTimer >= 10) {
			setStickToAngle(mFaceAngle.y, 1.0f);
			unk108->mInput |= TMarioControllerWork::A;
			if (-1.0f < mVel.y && mVel.y < 1.0f && rand() < 0xFFF) {
				unk108->mInput |= TMarioControllerWork::B;
			}
		}
	} else if (mStatus == MARIO_STATUS_HANGING) {
		if (mStatusTimer >= 10) {
			unk108->mInput |= TMarioControllerWork::A;
		}
	} else if (mStatus
	           & (MARIO_STATUS_FLAG_UNK200 | MARIO_STATUS_FLAG_RUNNING)) {
		gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z, 384.0f);
		changeEMDoing(EM_DOING_WAITING);
	}
}

void TEnemyMario::emGetCloser()
{
	if (mDistanceToMario > 1500.0f) {
		setStickToAngle(mAngleToMario, 1.0f);
	} else {
		changeEMDoing(EM_DOING_WAITING);
	}
}

void TEnemyMario::emWalkAround()
{
	if (mDistanceToMario < 1500.0f) {
		changeEMDoing(EM_DOING_WAITING);
		return;
	}
	if (rand() < 10) {
		changeEMDoing(EM_DOING_GET_CLOSER);
	}
	if (rand() < 100) {
		changeEMJumping();
		return;
	}
	if (rand() < 100) {
		mTargetAngle = (u16)rand();
		changeEMDoing(EM_DOING_TURNING);
		return;
	}
	if (rand() < 50) {
		changeEMWalkGraph();
		return;
	}
	if (rand() < 50) {
		gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z, 384.0f);
		changeEMDoing(EM_DOING_HIDE);
	}
	if (mWallPlane != nullptr) {
		changeEMJumping();
		return;
	}
	setStickToAngle(mFaceAngle.y, 0.5f);
}

void TEnemyMario::emWalkGraph()
{
	if (mEMario->getGoalDistance() < 100.0f) {
		if (mDistanceToMario > 3000.0f)
			mEMario->goToRandomNextGraphNode();
		else
			mEMario->goToRandomEscapeGraphNode();
	}
	const JGeometry::TVec3<f32>& goal = mEMario->getCurrentTarget().getPoint();
	f32 xDifference                   = goal.x - mPosition.x;
	f32 zDifference                   = goal.z - mPosition.z;
	u16 angle                         = matan(zDifference, xDifference);
	setStickToAngle(angle, 1.0f);
	++mEMDoingTimer;
	if (mEMDoingTimer % 100 == 0)
		gpConductor->makeEnemyAppear(mPosition, "ハムクリマネージャー", 1);
}

void TEnemyMario::emTurning()
{
	s16 angleDifference = mTargetAngle - mFaceAngle.y;
	if (rand() < 100) {
		changeEMJumping();
	} else if (angleDifference < -0x1555 || angleDifference > 0x1555) {
		setStickToAngle(mTargetAngle, 0.2f);
	} else {
		changeEMDoing(EM_DOING_WAITING);
	}
}

void TEnemyMario::emHide()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mEMario->onHitFilter(HIT_FILTER_NO_COLLISION);
	++mEMDoingTimer;
	if (!gpPollution->isPolluted(mPosition.x, mPosition.y, mPosition.z)
	    || mEMDoingTimer > 7200) {
		mEMDoingTimer        = 0;
		mInvincibilityFrames = 120;
		changeEMDoing(EM_DOING_APPEAR);
	}
}

void TEnemyMario::emAppear()
{
	if (mInvincibilityFrames == 0) {
		changeEMDoing(EM_DOING_WAITING);
		offHitFilter(HIT_FILTER_NO_COLLISION);
		mEMario->offHitFilter(HIT_FILTER_NO_COLLISION);
	}
}

void TEnemyMario::startDisappear(u16 doing)
{
	mDisappearPosition = mPosition;

	u8 currentMap      = SMSGetMarDirector()->getCurrentStage();
	u8 currentStage    = SMSGetMarDirector()->getCurrentScenario();
	bool keepBossLives = false;
	if (currentMap == 1 && currentStage == 1) {
		keepBossLives = true;
	} else if (currentMap == 1 && currentStage == 9) {
		keepBossLives = true;
	}

	if (!keepBossLives) {
		MSMainProc::setBossLivesFlag(false);
	}

	gpMarioParticleManager->emitAndBindToPosPtr(
	    SCENE_KAGEMARIO_JPA_MS_KGM_CHANGE, &mDisappearPosition, 0, nullptr);
	changeEMDoing(doing);
}

void TEnemyMario::emDisappear()
{
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mEMario->onHitFilter(HIT_FILTER_NO_COLLISION);
	offEMFlag(EM_FLAG_DISP_PENCIL);
	offUnk114(UNK114_FLAG_VISIBLE);
	changePlayerStatus(MARIO_STATUS_NOMOTION, 0, false);
}

void TEnemyMario::emDisappearToGate()
{
	if (mEMDoingTimer >= 8) {
		offEMFlag(EM_FLAG_DISP_PENCIL);
	} else {
		onEMFlag(EM_FLAG_DISP_PENCIL);
	}

	onHitFilter(HIT_FILTER_NO_COLLISION);
	mEMario->onHitFilter(HIT_FILTER_NO_COLLISION);
	runAwayMoveEffect();

	if (mEMDoingTimer == 0) {
		mDisappearPosition = mCenterPos;
		gpMarioParticleManager->emit(SCENE_KAGEMARIO_JPA_MS_KGM_CHANGE,
		                             &mDisappearPosition, 0, nullptr);
		SMSGetMSound()->startSoundActor(MSD_SE_MA_KAGE_FIELD_AWAY, &mPosition,
		                                0, nullptr, 0, 4);
	}

	if (mEMDoingTimer > 100) {
		mDisappearPosition.y += 0.025f * mEMDoingTimer;
		mDisappearPosition.z -= 0.03f * mEMDoingTimer;
	}
	++mEMDoingTimer;
}

void TEnemyMario::emReplay()
{
	mInputReplays[mReplayIndex]->play(&mIntendedMag, &mIntendedYaw,
	                                  &unk108->mInput, &unk108->mFrameInput,
	                                  &unk108->mAnalogLU8, &unk108->mAnalogRU8);

	if (mSettingParams->mPolluteFlag.get() && gpPollution != nullptr) {
		gpPollution->pollute(mPosition.x, mPosition.y, mPosition.z,
		                     mSettingParams->mPolluteSize.get());
	}

	if (mInputReplays[mReplayIndex]->canPlay()) {
		return;
	}

	if (mSettingParams->mCarryFlag.get() == 1 && mHeldObject == nullptr) {
		changeEMDoing(EM_DOING_UNK12);
		return;
	}

	if (mStampActor != nullptr && mSettingParams->mStampFlag.get() == 1) {
		mStampActor->setBck("stamp_koopa_sign_draw1");
		MActor* stampActor = mStampActor;
		stampActor->setFrameRate(SMSGetAnmFrameRate(), ANM_TYPE_BCK);
#ifdef VERSION_GMSP01
		mStampActor->getFrameCtrl(ANM_TYPE_BCK)->setRate(0.8333333f);
#endif
		changeEMDoing(EM_DOING_UNK13);
		startSoundActor(MSD_SE_MA_KAGE_PAINTS);
		startSoundActor(MSD_SE_MA_KAGE_PAINTINGWIND);
		return;
	}

	int nodeIndex = mEMario->getGraph()->findNearestNodeIndex(
	    mPosition, TRailNode::FLAG_ALL);
	TGraphWeb* graph          = mEMario->getGraph();
	const TGraphNode& node    = graph->getGraphNode(nodeIndex);
	const TRailNode* railNode = node.getRailNode();
	if (railNode->mFlags & TRailNode::FLAG_TERMINAL) {
		changeEMDoing(EM_DOING_WAITING_MARIO);
		return;
	}

	if (mSettingParams->mStopFlag.get() == 1) {
		changeEMDoing(EM_DOING_REPLAY_WAITING);
		return;
	}

	emReplayWaitingToReplayJumpToNearestNode();
}

void TEnemyMario::emReplayWaitingToReplayJumpToNearestNode()
{
	if (canJumpToNode()) {
		mFaceAngle.y = mAngleToMario;
		unk108->mFrameInput |= TMarioControllerWork::A;
		unk108->mInput |= TMarioControllerWork::A;
	}
	changeEMDoing(EM_DOING_REPLAY_JUMP_TO_NEAREST_NODE);
}

void TEnemyMario::emReplayWaiting()
{
	f32 dist = mPosition.distance(SMS_GetMarioPos());
	if (dist < mSettingParams->mSearchDist.get()) {
		if (SMS_GetMarioPos().y
		    < mPosition.y + mSettingParams->mSearchHeight.get()) {
			emReplayWaitingToReplayJumpToNearestNode();
		}
	}
}

void TEnemyMario::emReplayJumpToNearestNode()
{
	// TODO: Recover the original vector temporary and inline lifetimes; the
	// logic matches, but retail reserves a larger stack frame and saves two
	// additional floating-point registers.
	if (canJumpToNode()) {
		unk108->mFrameInput |= TMarioControllerWork::A;
		unk108->mInput |= TMarioControllerWork::A;
		if (mVel.y > mReplayJumpSpeed)
			mVel.y = mReplayJumpSpeed;
	}

	++mEMDoingTimer;
	int nodeIndex = mEMario->getGraph()->findNearestNodeIndex(
	    mPosition, TRailNode::FLAG_ALL);
	TGraphNode* currentNode = &mEMario->getGraph()->getGraphNode(nodeIndex);
	JGeometry::TVec3<f32> currentPoint;
	currentNode->getPoint(&currentPoint);
	mPosition.x = mPosition.x + 0.05f * (currentPoint.x - mPosition.x);
	mPosition.z = mPosition.z + 0.05f * (currentPoint.z - mPosition.z);
	mPosition.y = mPosition.y + 0.05f * (currentPoint.y - mPosition.y);

	if (mStatus != MARIO_STATUS_WAIT)
		if (canJumpToNode())
			return;

	mPosition = currentPoint;
	resetReplayStatus();
	TReplayLink(*replayLinks)[3] = mReplayLinks;
	currentNode->getPoint(&mPosition);

	JGeometry::TVec3<f32> marioDirection(*gpMarioPos - currentPoint);
	marioDirection.normalize();
	JGeometry::TVec3<f32> nextPoint;
	TGraphNode* nextNode = nullptr;
	f32 smallestDot      = 1.0f;

	if (mSettingParams->mRandomFlag.get() == 0) {
		for (int i = 0; i < 3; ++i) {
			TReplayLink& link = replayLinks[nodeIndex][i];
			if (link.mNodeIndex == 0xFF) {
				continue;
			}

			TGraphNode* candidate
			    = &mEMario->getGraph()->getGraphNode(link.mNodeIndex);
			candidate->getPoint(&nextPoint);
			JGeometry::TVec3<f32> candidateDirection(nextPoint - currentPoint);
			candidateDirection.normalize();
			f32 dot = marioDirection.dot(candidateDirection);
			if (dot < smallestDot) {
				smallestDot  = dot;
				nextNode     = candidate;
				mReplayIndex = link.mReplayIndex;
			}
		}
	} else {
		TReplayLink* links = replayLinks[nodeIndex];
		f32 dots[3];
		int validLinks[3];
		int validCount = 0;
		for (int i = 0; i < 3; ++i) {
			dots[i] = 0.0f;
			if (links[i].mNodeIndex == 0xFF) {
				continue;
			}
			mEMario->getGraph()
			    ->getGraphNode(links[i].mNodeIndex)
			    .getPoint(&nextPoint);
			JGeometry::TVec3<f32> candidateDirection(nextPoint - currentPoint);
			candidateDirection.normalize();
			dots[validCount]       = marioDirection.dot(candidateDirection);
			validLinks[validCount] = i;
			++validCount;
		}

		f32 weights[3];
		f32 weightTotal = 0.0f;
		for (int i = 0; i < validCount; ++i) {
			weights[i] = 1.0f - dots[i];
			weights[i] = powf(weights[i], mSettingParams->mRandomPow.get());
			weightTotal += weights[i];
		}
		for (int i = 0; i < validCount; ++i) {
			weights[i] /= weightTotal;
		}

		f32 choice = MsRandF();
		// BUG: stays uninitialized if no weight brings choice down to zero
		int selected;
		for (int i = 0; i < validCount; ++i) {
			choice -= weights[i];
			if (choice <= 0.0f) {
				selected = i;
				break;
			}
		}

		mReplayIndex
		    = replayLinks[nodeIndex][validLinks[selected]].mReplayIndex;
		nextNode = &mEMario->getGraph()->getGraphNode(
		    replayLinks[nodeIndex][validLinks[selected]].mNodeIndex);
	}

	if (nextNode != nullptr) {
		nextNode->getPoint(&nextPoint);
	}
	mPosition       = currentPoint;
	f32 xDifference = nextPoint.x - currentPoint.x;
	f32 zDifference = nextPoint.z - currentPoint.z;
	mFaceAngle.y    = matan(zDifference, xDifference);
	resetReplayStatus();
	mInputReplays[mReplayIndex]->reset();
	mInputReplays[mReplayIndex]->start();
	changeEMDoing(EM_DOING_REPLAY);
}

void TEnemyMario::emPreDownAnimation()
{
	changePlayerStatus(MARIO_STATUS_NOMOTION, 0, true);
	setAnimation(ANIM_SDWNF, 1.0f);
	J3DFrameCtrl& frameCtrl = getMotionFrameCtrl();
	if (frameCtrl.getFrame() > 25.0f) {
		mEMDoingTimer = 0;
		mEMDoing      = EM_DOING_DOWN_ANIMATION;
	}
}

void TEnemyMario::emDownAnimation()
{
	changePlayerStatus(MARIO_STATUS_NOMOTION, 0, true);
	setAnimation(ANIM_FALL_DOWN_WAIT, 1.0f);

	if (SMSGetMarDirector()->getGameMode() == TMarDirector::GAME_MODE_INNER_DEMO
	    || SMSGetMarDirector()->getGameMode()
	           == TMarDirector::GAME_MODE_TALKING_DEMO
	    || SMSGetMarDirector()->isTalkModeNow()) {
		mReferencePosition = mPosition;
		mDisappearPosition = mReferencePosition;
		return;
	}

	++mEMDoingTimer;
	mReferencePosition = mPosition;
	mDisappearPosition = mReferencePosition;
	if (SMSGetMarDirector()->getCurrentStage() != 1
	    && mEMDoingTimer > mSettingParams->mDownTime.get()) {
		mWaterCounter = mSettingParams->mWaterCtMax.get();
		changeEMDoing(EM_DOING_RUN_AWAY_TO_NEAREST_NODE);
	}
}

void TEnemyMario::startRunAway()
{
	changeEMDoing(EM_DOING_RUN_AWAY_TO_NEAREST_NODE);
}

void TEnemyMario::findRunAwayNearestNode()
{
	int nearestIndex    = 0;
	int secondIndex     = 0;
	f32 nearestDistance = 100000.0f;
	f32 secondDistance  = 100000.0f;
	JGeometry::TVec3<f32> point;
	JGeometry::TVec3<f32> nearestPoint;
	JGeometry::TVec3<f32> secondPoint;

	for (int i = 0; i < mEMario->unk124->getGraph()->getNodeNum(); ++i) {
		mEMario->getGraph()->getGraphNode(i).getPoint(&point);
		f32 distance = (point - mPosition).length();
		if (distance < nearestDistance) {
			secondDistance  = nearestDistance;
			secondIndex     = nearestIndex;
			secondPoint     = nearestPoint;
			nearestDistance = distance;
			nearestIndex    = i;
			nearestPoint    = point;
		} else if (distance < secondDistance) {
			secondDistance = distance;
			secondIndex    = i;
			secondPoint    = point;
		}
	}

	if ((mPosition - nearestPoint).length()
	    < (mPosition - secondPoint).length()) {
		mRunAwayNodeIndex = nearestIndex;
	} else {
		mRunAwayNodeIndex = secondIndex;
	}
}

void TEnemyMario::runAwayMoveEffect()
{
	gpMarioParticleManager->emitAndBindToPosPtr(
	    SCENE_KAGEMARIO_JPA_MS_KGM_MOVE_A, &mDisappearPosition, 1, this);
	gpMarioParticleManager->emitAndBindToPosPtr(
	    SCENE_KAGEMARIO_JPA_MS_KGM_MOVE_B, &mDisappearPosition, 1, this);
}

void TEnemyMario::emRunAwayToNearestNode()
{
	JGeometry::TVec3<f32> targetPoint;
	mEMario->getGraph()->getGraphNode(mRunAwayNodeIndex).getPoint(&targetPoint);
	runAwayMoveEffect();

	if (mEMDoingTimer >= 8 && mEMDoingTimer < 300) {
		offEMFlag(EM_FLAG_DISP_PENCIL);
	} else {
		onEMFlag(EM_FLAG_DISP_PENCIL);
	}

	switch (mEMDoingTimer) {
	case 0:
		findRunAwayNearestNode();
		mDisappearPosition = mPosition;
		mDisappearPosition.y += 80.0f;
		gpMarioParticleManager->emit(SCENE_KAGEMARIO_JPA_MS_KGM_CHANGE,
		                             &mDisappearPosition, 0, nullptr);
		SMSGetMSound()->startSoundActor(MSD_SE_MA_KAGE_FIELD_AWAY, &mPosition,
		                                0, nullptr, 0, 4);
		break;
	case 8:
		break;
	case 100: {
		JGeometry::TVec2<f32> offset;
		JGeometry::TVec3<f32> direction = targetPoint - mReferencePosition;
		direction.normalize();
		direction.scale(mRunAwaySpeed);
		mDisappearPosition += direction;
		f32 dx = targetPoint.x - mDisappearPosition.x;
		f32 dz = targetPoint.z - mDisappearPosition.z;
		offset.set(dx, dz);
		if (offset.squared() < mRunAwaySpeed * mRunAwaySpeed) {
			mEMDoingTimer = 200;
		}
		--mEMDoingTimer;
		break;
	}
	case 200:
		mPosition = targetPoint;
		mPosition.y += 5.0f;
		break;
	case 220:
		gpMarioParticleManager->emit(SCENE_KAGEMARIO_JPA_MS_KGM_CHANGE,
		                             &mDisappearPosition, 0, nullptr);
		SMSGetMSound()->startSoundActor(MSD_SE_MA_KAGE_FIELD_APPEAR, &mPosition,
		                                0, nullptr, 0, 4);
		break;
	case 300:
		if (SMSGetMarDirector()->getCurrentStage() == 1) {
			JGeometry::TVec3<f32> waitingPoint;
			mEMario->getGraph()->getGraphNode(7).getPoint(&waitingPoint);
			f32 dx          = waitingPoint.x - targetPoint.x;
			f32 dz          = waitingPoint.z - targetPoint.z;
			mFaceAngle.y    = matan(dz, dx);
			mModelFaceAngle = mFaceAngle.y;
			mPosition       = targetPoint;
			mPosition.y += 5.0f;
			changePlayerStatus(MARIO_STATUS_WAIT, 0, true);
			mReplayIndex  = mRunAwayNodeIndex;
			mInputReplays = mRunAwayInputReplays;
			mInputReplays[mReplayIndex]->reset();
			mInputReplays[mReplayIndex]->start();
			changeEMDoing(EM_DOING_REPLAY_RUN_AWAY);
		} else {
			mPosition = targetPoint;
			mPosition.y += 5.0f;
			changePlayerStatus(MARIO_STATUS_WAIT, 0, true);
			emReplayWaitingToReplayJumpToNearestNode();
		}
		break;
	}
	++mEMDoingTimer;
}

void TEnemyMario::emReplayRunAway()
{
	mInputReplays[mReplayIndex]->play(&mIntendedMag, &mIntendedYaw,
	                                  &unk108->mInput, &unk108->mFrameInput,
	                                  &unk108->mAnalogLU8, &unk108->mAnalogRU8);
	if (!mInputReplays[mReplayIndex]->canPlay()) {
		changePlayerStatus(MARIO_STATUS_NOMOTION, 0, true);
		setAnimation(ANIM_MONTEMAN_WAIT, 1.0f);
		changeEMDoing(EM_DOING_WAITING_TO_INVITE_MARIO);
	}
}

void TEnemyMario::decideDoingAfterCarry()
{
	if (checkEMFlag(EM_FLAG_ENFORCE_TAKE)) {
		offEMFlag(EM_FLAG_ENFORCE_TAKE);
		emReplayWaitingToReplayJumpToNearestNode();
		return;
	}

	if (mSettingParams->mStopFlag.get() == 1) {
		changeEMDoing(EM_DOING_REPLAY_WAITING);
		return;
	}

	emReplayWaitingToReplayJumpToNearestNode();
}

void TEnemyMario::emEnforceTake()
{
	if (tryTake()) {
		if (mStampActor != nullptr && mSettingParams->mStampFlag.get() == 1) {
			mStampActor->setBck("stamp_koopa_sign_draw1");
#ifdef VERSION_GMSP01
			mStampActor->getFrameCtrl(ANM_TYPE_BCK)->setRate(0.8333333f);
#endif
			changeEMDoing(EM_DOING_UNK13);
		} else {
			decideDoingAfterCarry();
		}
	}
}

void TEnemyMario::emDrawStamp()
{
	if (mStampActor->curAnmEndsNext())
		decideDoingAfterCarry();
}

void TEnemyMario::emWaitingToInviteMario()
{
	int waitingNodeIndex = 7;
	const TGraphNode& waitingNode
	    = mEMario->getGraph()->getGraphNode(waitingNodeIndex);
	JGeometry::TVec3<f32> waitingPoint;
	waitingNode.getPoint(&waitingPoint);
	mPosition = waitingPoint;
	emKeepStay();
	changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	changeMontemanWaitingAnim();

	f32 distanceToMario = mPosition.distance(*gpMarioPos);
	if (distanceToMario < mSettingParams->mSearchDist.get()
	    && SMS_GetMarioPos().y
	           < mPosition.y + mSettingParams->mSearchHeight.get()) {
		int gateNodeIndex = 8;
		const TGraphNode& gateNode
		    = mEMario->getGraph()->getGraphNode(gateNodeIndex);
		JGeometry::TVec3<f32> gatePoint;
		gateNode.getPoint(&gatePoint);
		f32 dx          = gatePoint.x - waitingPoint.x;
		f32 dz          = gatePoint.z - waitingPoint.z;
		mFaceAngle.y    = matan(dz, dx);
		mModelFaceAngle = mFaceAngle.y;
		changePlayerStatus(MARIO_STATUS_WAIT, 0, true);
		mReplayIndex = 0;
		mGateReplay->reset();
		mGateReplay->start();
		changeEMDoing(EM_DOING_REPLAY_RUN_AWAY_TO_GATE);
	}
}

void TEnemyMario::emReplayRunAwayToGate()
{
	mGateReplay->play(&mIntendedMag, &mIntendedYaw, &unk108->mInput,
	                  &unk108->mFrameInput, &unk108->mAnalogLU8,
	                  &unk108->mAnalogRU8);
	if (!mGateReplay->canPlay()) {
		changePlayerStatus(MARIO_STATUS_NOMOTION, 0, true);
		setAnimation(ANIM_MONTEMAN_WAIT, 1.0f);
		changeEMDoing(EM_DOING_UNK18);
	}
}

void TEnemyMario::emReplayToGoal()
{
	mInputReplays[mReplayIndex]->play(&mIntendedMag, &mIntendedYaw,
	                                  &unk108->mInput, &unk108->mFrameInput,
	                                  &unk108->mAnalogLU8, &unk108->mAnalogRU8);
	if (!mInputReplays[mReplayIndex]->canPlay())
		reachGoal();
}

void TEnemyMario::emWaitingMario()
{
	emKeepStay();
	changePlayerStatus(MARIO_STATUS_WAIT, 0, false);
	changeMontemanWaitingAnim();
}

void TEnemyMario::emKeepStay()
{
	s16 angleDifference = mAngleToMario - mFaceAngle.y;
	mFaceAngle.y = mAngleToMario - IConverge(angleDifference, 0, 0x180, 0x180);
}

void TEnemyMario::startGateDrawing()
{
	changePlayerStatus(MARIO_STATUS_NOMOTION, 0, true);
	setAnimation(ANIM_DRAW, 1.0f);
	mEMDoingTimer = 0;
	mEMDoing      = EM_DOING_GATE_DRAWING;
	startSoundActor(MSD_SE_MA_KAGE_PAINTS);
}

void TEnemyMario::emGateDrawing()
{
	int gateNodeIndex = 8;
	const TGraphNode& gateNode
	    = mEMario->getGraph()->getGraphNode(gateNodeIndex);
	gateNode.getPoint(&mPosition);
	mFaceAngle.y    = -0x8000;
	mModelFaceAngle = -0x8000;
	if (isLast1AnimeFrame())
		startDisappear(EM_DOING_DISAPPEAR_TO_GATE);
}

void TEnemyMario::emGetPad()
{
	JDrama::TGraphics graphics;
	TMario::checkController(&graphics);
}

// TODO: Reconstruct the retail deferred-inline boundaries that emit the
// TMatrix34/TRotation3 constructors and TPathNode::getPoint without changing
// shared JGeometry/Graph code generation.
void TEnemyMario::consider()
{
	switch (mEMDoing) {
	case EM_DOING_WAITING:
		emWaiting();
		break;
	case EM_DOING_RUN_AWAY:
		emRunAway();
		break;
	case EM_DOING_JUMPING:
		emJumping();
		break;
	case EM_DOING_GET_CLOSER:
		emGetCloser();
		break;
	case EM_DOING_WALK_AROUND:
		emWalkAround();
		break;
	case EM_DOING_WALK_GRAPH:
		emWalkGraph();
		break;
	case EM_DOING_TURNING:
		emTurning();
		break;
	case EM_DOING_HIDE:
		emHide();
		break;
	case EM_DOING_APPEAR:
		emAppear();
		break;
	case EM_DOING_DISAPPEAR:
		emDisappear();
		break;
	case EM_DOING_DISAPPEAR_TO_GATE:
		emDisappearToGate();
		break;
	case EM_DOING_REPLAY_WAITING:
		emReplayWaiting();
		break;
	case EM_DOING_REPLAY_JUMP_TO_NEAREST_NODE:
		emReplayJumpToNearestNode();
		break;
	case EM_DOING_PRE_DOWN_ANIMATION:
		emPreDownAnimation();
		break;
	case EM_DOING_DOWN_ANIMATION:
		emDownAnimation();
		break;
	case EM_DOING_RUN_AWAY_TO_NEAREST_NODE:
		emRunAwayToNearestNode();
		break;
	case EM_DOING_WAITING_MARIO:
		emWaitingMario();
		break;
	case EM_DOING_UNK12:
		emEnforceTake();
		break;
	case EM_DOING_UNK13:
		emDrawStamp();
		break;
	case EM_DOING_WAITING_TO_INVITE_MARIO:
		emWaitingToInviteMario();
		break;
	case EM_DOING_UNK18:
	case EM_DOING_UNK1A:
		emKeepStay();
		break;
	case EM_DOING_GATE_DRAWING:
		emGateDrawing();
		break;
	case EM_DOING_GET_PAD:
		emGetPad();
		break;
	default:
		return;
	}
}

void TEnemyMario::considerAfter()
{
	if (mEMDoing == EM_DOING_REPLAY)
		emReplay();

	if (mEMDoing == EM_DOING_REPLAY_RUN_AWAY)
		emReplayRunAway();

	if (mEMDoing == EM_DOING_REPLAY_RUN_AWAY_TO_GATE)
		emReplayRunAwayToGate();

	if (mEMDoing == EM_DOING_REPLAY_TO_GOAL)
		emReplayToGoal();
}

void TEnemyMario::hitWater(THitActor* sender)
{
	if (mSpecialModel != nullptr)
		return;

	if (mSettingParams->mInvincibleFlag.get())
		return;

	switch (mEMDoing) {
	case EM_DOING_REPLAY:
	case EM_DOING_REPLAY_WAITING:
	case EM_DOING_REPLAY_JUMP_TO_NEAREST_NODE:
		mWaterHitTimer = 600;
		if (mWaterCounter > 0) {
			--mWaterCounter;
			gpMarioParticleManager->emit(PARTICLE_MS_ENM_WATHIT,
			                             &sender->mPosition, 0, nullptr);
			SMSGetMSound()->startSoundSet(MSD_SE_EN_COMMON_W_HIT_OK,
			                              &sender->mPosition, 0, 30.0f, 0, 0,
			                              4);
			mWaterEffectTimer = mWaterEffectTimerMax;

			if (mEMDoing == EM_DOING_REPLAY_WAITING) {
				sleepingEffectKill();
				emReplayWaitingToReplayJumpToNearestNode();
			}
			break;
		}

		if (mStatus == MARIO_STATUS_RUN && canSleep()) {
			if (mHeldObject != nullptr) {
				((TLiveActor*)mHeldObject)
				    ->offLiveFlag(TBaseNPC::LIVE_FLAG_CAN_BE_TAKEN);
				dropObject();
			}
			changeEMDoing(EM_DOING_PRE_DOWN_ANIMATION);
		}
		break;
		// NOTE: insane but matches
	case EM_DOING_PRE_DOWN_ANIMATION:
		return;
	case EM_DOING_DOWN_ANIMATION:
		return;
	case EM_DOING_RUN_AWAY_TO_NEAREST_NODE:
		return;
	case EM_DOING_REPLAY_RUN_AWAY:
		return;
	case EM_DOING_UNK12:
		return;
	case EM_DOING_UNK13:
		return;
	case EM_DOING_WAITING_TO_INVITE_MARIO:
		return;
	case EM_DOING_REPLAY_RUN_AWAY_TO_GATE:
		return;
	case EM_DOING_WAITING_MARIO:
		return;
	case EM_DOING_GATE_DRAWING:
		return;
	case EM_DOING_UNK18:
		return;
	case EM_DOING_REPLAY_TO_GOAL:
		return;
	}
}

u8 TEnemyMario::thinkTrample()
{
	if (mSpecialModel != nullptr)
		return FALSE;

	switch (mEMDoing) {
	case EM_DOING_DOWN_ANIMATION:
		--mTrampleCount;
		if (mTrampleCount > 0)
			changeEMDoing(EM_DOING_REPLAY_JUMP_TO_NEAREST_NODE);
		return TRUE;

	default:
		return FALSE;
	}
}

void TEnemyMario::reachGoal()
{
	mEMFlags |= EM_FLAG_GOAL_REACHED;
	changeEMWaitingMario();
}

void TEnemyMario::checkReturn()
{
	if (!mGroundPlane->isIllegalData())
		return;

	int nodeIndex = mEMario->getGraph()->findNearestNodeIndex(
	    mPosition, TRailNode::FLAG_ALL);
#if !defined(VERSION_GMSJ01)
	int nodeNum = mEMario->getGraph()->getNodeNum();
	for (int i = 0; i < nodeNum; ++i) {
		JGeometry::TVec3<f32> point;
		mEMario->getGraph()
		    ->getGraphNode((nodeIndex + i) % nodeNum)
		    .getPoint(&point);

		if (point.distance(SMS_GetMarioPos()) > 1000.0f)
			mPosition = point;
	}
#else
	BOOL searching = true;
	while (searching) {
		JGeometry::TVec3<f32> point;
		mEMario->getGraph()->getGraphNode(nodeIndex).getPoint(&point);

		f32 distanceToMario = point.distance(SMS_GetMarioPos());
		if (distanceToMario > 1000.0f) {
			searching = false;
			mPosition = point;
		}

		nodeIndex = (nodeIndex + 1) % mEMario->getGraph()->getNodeNum();
	}
#endif
}

void TEnemyMario::checkController(JDrama::TGraphics*)
{
	f32 dx           = SMS_GetMarioPos().x - mPosition.x;
	f32 dz           = SMS_GetMarioPos().z - mPosition.z;
	mAngleToMario    = matan(dz, dx);
	mDistanceToMario = std::sqrtf(dx * dx + dz * dz);

	u32 previousInput   = unk108->mInput;
	unk108->mStickHS16  = 0;
	unk108->mStickVS16  = 0;
	unk108->mInput      = TMarioControllerWork::NONE;
	unk108->mFrameInput = TMarioControllerWork::NONE;
	unk108->mAnalogRU8  = 0;
	unk108->mAnalogLU8  = 0;
	consider();

	unk108->mStickH = 0.0f;
	unk108->mStickV = 0.0f;
	if (unk108->mStickHS16 < -7)
		unk108->mStickH = unk108->mStickHS16 + 6;

	if (unk108->mStickHS16 > 7)
		unk108->mStickH = unk108->mStickHS16 - 6;

	if (unk108->mStickVS16 < -7)
		unk108->mStickV = unk108->mStickVS16 + 6;

	if (unk108->mStickVS16 > 7)
		unk108->mStickV = unk108->mStickVS16 - 6;

	unk108->mStickDist = std::sqrtf(unk108->mStickH * unk108->mStickH
	                                + unk108->mStickV * unk108->mStickV);
	if (unk108->mStickDist > 64.0f) {
		unk108->mStickH *= 64.0f / unk108->mStickDist;
		unk108->mStickV *= 64.0f / unk108->mStickDist;
		unk108->mStickDist = 64.0f;
	}
	unk108->mFrameInput = unk108->mInput & (unk108->mInput ^ previousInput);

	f32 stickRatio = unk108->mStickDist / 64.0f;
	mIntendedMag   = 64.0f * (stickRatio * stickRatio) / 2.0f;
	if (mIntendedMag > 0.0f)
		mIntendedYaw = matan(-unk108->mStickV, unk108->mStickH);
	else
		mIntendedYaw = mFaceAngle.y;

	considerAfter();

	if (mIntendedMag > 0.0f)
		mInput |= INPUT_STICK_ACTIVE;

	if (unk108->isAPressed())
		mInput |= INPUT_A_PRESSED;

	if (unk108->isAHeld())
		mInput |= INPUT_A_HELD;

	if (unk108->isBHeld())
		mInput |= INPUT_B_HELD;

	if (unk108->isBPressed())
		mInput |= INPUT_ACTION_PRESSED;
}

void TEnemyMario::playerControl(JDrama::TGraphics* graphics)
{
	unk9C         = mFaceAngle.y;
	mPrevPosition = mPosition;
	offUnk114(UNK114_FLAG_ALIGN_TO_GROUND);
	checkPlayerAction(graphics);
	stateMachine();
	stateMachineUpper();
	thinkSituation();
	thinkWaterSurface();
	thinkSand();
	thinkHeight();
	thinkParams();
	checkRideReCalc();
	checkWet();
}

void TEnemyMario::damageExec(THitActor*, int, int, int, f32, int, f32, s16) { }

void TEnemyMario::drawHPMeter(MtxPtr viewMtx)
{
	JGeometry::TVec3<f32> worldPosition = mPosition;
	worldPosition.y += 210.0f;
	JGeometry::TVec3<f32> screenPosition;
	MTXMultVec(viewMtx, &worldPosition, &screenPosition);

	TPosition3f identity;
	MTXIdentity(identity);
	GXSetCurrentMtx(GX_PNMTX0);
	GXLoadPosMtxImm(identity, GX_PNMTX0);
	GXLoadNrmMtxImm(identity, GX_PNMTX0);
	GXClearVtxDesc();
	GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
	GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
	GXSetNumChans(1);
	GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL,
	              GX_DF_NONE, GX_AF_NONE);
	GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL,
	              GX_DF_NONE, GX_AF_NONE);
	GXSetNumTexGens(0);
	GXSetNumTevStages(1);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
	GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
	GXSetCullMode(GX_CULL_NONE);

	JGeometry::TVec2<s16> size(96, 20);
	f32 maxCount = 64.0f;
	f32 scale    = size.x / maxCount;
	f32 top, bottom, left, right;
	left             = screenPosition.x - size.x / 2.0f;
	top              = screenPosition.y - size.y / 2.0f;
	bottom           = screenPosition.y + size.y / 2.0f;
	f32 borderLeft   = left - 5.0f;
	f32 borderRight  = left + size.x + 5.0f;
	f32 borderTop    = top - 5.0f;
	f32 borderBottom = bottom + 5.0f;
	GXSetChanMatColor(GX_COLOR0A0, (GXColor) { 0, 0, 0, 0xC0 });
	GXBegin(GX_QUADS, GX_VTXFMT0, 4);
	GXPosition3f32(borderLeft, borderTop, screenPosition.z);
	GXPosition3f32(borderRight, borderTop, screenPosition.z);
	GXPosition3f32(borderRight, borderBottom, screenPosition.z);
	GXPosition3f32(borderLeft, borderBottom, screenPosition.z);
	GXEnd();

	right = left + mWaterCounter * scale;
	GXSetChanMatColor(GX_COLOR0A0, (GXColor) { 0x40, 0x40, 0xFF, 0xFF });
	GXBegin(GX_QUADS, GX_VTXFMT0, 4);
	GXPosition3f32(left, top, screenPosition.z);
	GXPosition3f32(right, top, screenPosition.z);
	GXPosition3f32(right, bottom, screenPosition.z);
	GXPosition3f32(left, bottom, screenPosition.z);
	GXEnd();
}

void TEnemyMario::perform(u32 cue, JDrama::TGraphics* graphics)
{
	MActor* emarioActor   = nullptr;
	J3DModel* emarioModel = nullptr;

	if (mSpecialModel == nullptr) {
		emarioActor = mEMario->getMActor();
		emarioModel = emarioActor->getModel();
	}

	if (mFreezeTimer > 0)
		--mFreezeTimer;

	if (mWaterHitTimer > 0)
		--mWaterHitTimer;

	if (cue & CUE_MOVE) {
		if (checkEMFlag(EM_FLAG_FORCE_WATER_HIT)) {
			mWaterCounter = 0;
			hitWater(this);
		}

		if (mStatus != MARIO_STATUS_RUN || mFreezeTimer == 0) {
			playerControl(graphics);
			setPositions();
		}
	}

	if (cue & CUE_MOVE) {
		if (mStatus != MARIO_STATUS_RUN || mFreezeTimer == 0) {
			calcAnim(CUE_CALC_ANIM, graphics);
#if !defined(VERSION_GMSJ01)
			animSound();
#endif
		}

		if (mSpecialModel != nullptr) {
			for (u16 i = 0;
			     i < mModel->getModel()->getModelData()->getJointNum(); ++i) {
				MTXCopy(mModel->getModel()->getAnmMtx(i),
				        mSpecialModel->getAnmMtx(i));
			}
			mSpecialModel->calcWeightEnvelopeMtx();
		} else {
			emarioActor->calcAnm();
#if !defined(VERSION_GMSJ01)
			animSound();
#endif
			for (u16 i = 0;
			     i < mModel->getModel()->getModelData()->getJointNum(); ++i) {
				MTXCopy(mModel->getModel()->getAnmMtx(i),
				        emarioModel->getAnmMtx(i));
			}
			emarioModel->calcWeightEnvelopeMtx();
			mBrushModel->setBaseTRMtx(emarioModel->getAnmMtx(mJointIdHandL));
			mBrushModel->calc();

			if (isDispStamp()) {
				Mtx trMtx;
				TRotation3f rotationMtx;
				MTXScale(trMtx, mBrushScaleupDuringDrawing,
				         mBrushScaleupDuringDrawing,
				         mBrushScaleupDuringDrawing);
				MsMtxSetRotRPH(rotationMtx, 0.0f, 180.0f, 0.0f);
				MTXConcat(mModel->getModel()->getBaseTRMtx(), trMtx, trMtx);
				MTXConcat(trMtx, rotationMtx, trMtx);
				mStampActor->getModel()->setBaseTRMtx(trMtx);
				mStampActor->calcAnm();
			}
		}

		mAttackRadius = 800.0f;
		mAttackHeight = 150.0f;
		mDamageRadius = 60.0f;
		mDamageHeight = 40.0f;
		calcEntryRadius();
		if (mWaterEffectTimer > 0) {
			--mWaterEffectTimer;
		} else {
			mWaterEffectTimer = 0;
		}
	}

	if (cue & CUE_CALC_VIEW) {
		calcView(graphics);
		if (checkEMFlag(EM_FLAG_DISP_PENCIL)) {
			unk390->entryDrawShadow();
			gpQuestionManager->request(mPosition, 50.0f);
		}

		if (mSpecialModel != nullptr) {
			mSpecialModel->viewCalc();
		} else {
			emarioActor->viewCalc();
			mBrushModel->viewCalc();
			if (isDispStamp()) {
				mStampActor->viewCalc();
			}
		}
	}

	if (cue & CUE_ENTRY) {
		if (mSpecialModel == nullptr) {
			if (mWaterEffectTimer > 0) {
				SMS_AddDamageFogEffect(
				    mEMario->getMActor()->getModel()->getModelData(), mPosition,
				    graphics);
			} else {
				SMS_ResetDamageFogEffect(
				    mEMario->getMActor()->getModel()->getModelData());
			}
			if (isDispStamp()) {
				gpPollution->stampModel(mStampActor->getModel());
			}
		}

		if (checkEMFlag(EM_FLAG_DISP_PENCIL)) {
			if (mSpecialModel == nullptr) {
				emarioActor->entry();
				mBrushModel->entry();
			} else {
				mSpecialModel->entry();
			}
		}
	}

	if (cue & CUE_DRAW) {
		if (mTrembleModelEffect != nullptr) {
			mTrembleModelEffect->movement();
		}

		BOOL doDraw = TRUE;
		if (!(unk114 & UNK114_FLAG_VISIBLE))
			doDraw = FALSE;

		if (mInvincibilityFrames > 0 && !(mInvincibilityFrames & 4))
			doDraw = FALSE;

		if (checkFlag(MARIO_FLAG_UNK4))
			doDraw = FALSE;

		if (mEMDoing == EM_DOING_HIDE)
			doDraw = FALSE;

		if (mFreezeTimer > 0 && !(mFreezeTimer & 4))
			doDraw = FALSE;

		if (doDraw == TRUE && mTrembleModelEffect != nullptr) {
			j3dSys.setUnk4C(J3DMaterialMode_All);
			unk394->draw();
			unk398->draw();
		}

		if ((mEMFlags & EM_FLAG_DISP_HP_METER) && mWaterHitTimer > 0) {
			drawHPMeter(graphics->getViewMtx());
		}
	}
}
