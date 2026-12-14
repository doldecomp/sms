#include <Player/MarioCap.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTexture.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <System/MarDirector.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>

// rogue includes needed for matching sinit & bss
#include <System/Application.hpp>
#include <M3DUtil/M3UModelMario.hpp>

TMarioCap::TMarioCap(TMario* mario)
{
	// Unused stack space
	// volatile u32 padding[51];
	mMario = mario;

	J3DModelData* maCap1ModelData = J3DModelLoaderDataBase::load(
	    JKRFileLoader::getGlbResource("/mario/bmd/ma_cap1.bmd"),
	    J3DMLF_MaterialPEFull | (16 << J3DMLF_TevStageNumShift));
	// Might be an inlined function?
	maCap1ModelData->getTexture()->setResTIMG(0, *mMario->getModel()
	                                                  ->getModel()
	                                                  ->getModelData()
	                                                  ->getTexture()
	                                                  ->getResTIMG(0));
	DCFlushRange(maCap1ModelData->getTexture()->getResTIMG(0), sizeof(ResTIMG));
	unk10[0] = new J3DModel(maCap1ModelData, 0, 1);

	J3DModelData* maCap3ModelData = J3DModelLoaderDataBase::load(
	    JKRFileLoader::getGlbResource("/mario/bmd/ma_cap3.bmd"),
	    J3DMLF_MaterialPEFull | (16 << J3DMLF_TevStageNumShift));
	// I could see this being an inlined
	maCap3ModelData->getTexture()->setResTIMG(0, *mMario->getModel()
	                                                  ->getModel()
	                                                  ->getModelData()
	                                                  ->getTexture()
	                                                  ->getResTIMG(0));
	DCFlushRange(maCap3ModelData->getTexture()->getResTIMG(0), sizeof(ResTIMG));
	unk10[1] = new J3DModel(maCap3ModelData, 0, 1);

	if (mMario->getBodyPollutionTex() != 0) {
		for (int i = 0; i < 2; ++i) {
			SMS_ChangeTextureAll(unk10[i]->getModelData(), cDirtyTexName,
			                     *mMario->getBodyPollutionTex());
			SMS_MakeDLAndLock(unk10[i]);
		}
	}

	J3DModelData* diverHelmModelData = J3DModelLoaderDataBase::load(
	    JKRFileLoader::getGlbResource("/mario/watergun2/body/diver_helm.bmd"),
	    J3DMLF_MaterialPEFull | (16 << J3DMLF_TevStageNumShift));
	unk10[2] = new J3DModel(diverHelmModelData, 0, 1);

	J3DModelData* maGlass1 = J3DModelLoaderDataBase::load(
	    JKRFileLoader::getGlbResource("/mario/bmd/ma_glass1.bmd"),
	    J3DMLF_MaterialPEFull | (16 << J3DMLF_TevStageNumShift));
	unk10[3] = new J3DModel(maGlass1, 0, 1);

	// Mmmh, nintendo plz? I hope this is forgotten and not a check to crash the
	// game if it is missing this bone
	unk10[2]->getModelData()->getJointName()->getIndex("null_airtube");
	MtxPtr mtx
	    = mMario->getModel()->getModel()->getAnmMtx(mMario->getJointIdMHead());

	unk10[0]->setBaseTRMtx(mtx);
	unk10[0]->calc();
	unk10[1]->setBaseTRMtx(mtx);
	unk10[1]->calc();
	unk10[2]->setBaseTRMtx(
	    mMario->mModel->getModel()->getAnmMtx(mMario->getJointIdHead()));
	unk10[2]->calc();

	unk20 = new TMultiMtxEffect;
	unk24 = new TMultiMtxEffect;

	unk20->init(1);
	u16* boneIds1 = new u16[1];
	boneIds1[0]   = 1;
	unk20->setBoneIDs(boneIds1);
	u8* mtxTypes1 = new u8[1];
	mtxTypes1[0]  = TMTX_EFFECT_TIME_LAG;
	unk20->setMtxEffectType(mtxTypes1);
	unk20->setup(unk10[0], "Mario/MarioCap");

	unk24->init(1);
	u16* boneIds2 = new u16[1];
	boneIds2[0]   = 1;
	unk24->setBoneIDs(boneIds2);
	u8* mtxTypes2 = new u8[1];
	mtxTypes2[0]  = TMTX_EFFECT_TIME_LAG;
	unk24->setMtxEffectType(mtxTypes2);
	unk24->setup(unk10[1], "Mario/MarioCap");

	unk4 = E_CAP_MODEL_HAT;

	unkC = unk10[0];

	int thingIdx    = 0;
	unk30[thingIdx] = new TTrembleModelEffect;
	unk30[thingIdx]->init(unk10[thingIdx]);
	unk34 = 4.0f;

	for (int idx = 0; idx < 2; idx++) {
		for (u16 matIdx = 0;
		     matIdx < unk10[idx]->getModelData()->getMaterialNum(); matIdx++) {
			SMS_InitPacket_OneTevKColorAndFog(unk10[idx], matIdx, GX_KCOLOR0,
			                                  nullptr);
		}
	}
}

void TMarioCap::createMirrorCap()
{
	for (int i = 0; i < 2; ++i) {
		unk28[i] = new TMirrorActor("マリオ帽子in鏡");
		unk28[i]->init(unk10[i], TMirrorActor::MIRROR_ACTOR_FLAG_MARIO);
	}
}

void TMarioCap::addDirty()
{
	for (u16 i = 0; i < unkC->getModelData()->getMaterialNum(); ++i) {
		J3DGXColor* color
		    = unkC->getModelData()->getMaterialNodePointer(i)->getTevKColor(0);
		color->color.a = mMario->mDirty;
	}
}

void TMarioCap::perform(u32 cue, JDrama::TGraphics* graphics)
{
	// Unused stack space
	// volatile u32 padding[42];

	if ((cue & CUE_CALC_ANIM) != 0) {
		if (mMario->getAnimationId() == TMario::ANIM_DEMO_GATE_OUT_GET2) {
			J3DFrameCtrl& frameCtrl = mMario->getMotionFrameCtrl();
			if (frameCtrl.getFrame() < 157.0f) {
				unkC = unk10[1];
				unk10[0]->getModelData()->onFlag1OnAllShapes();
				unk10[1]->getModelData()->offFlag1OnAllShapes();
			} else {
				unkC = unk10[0];
				unk10[0]->getModelData()->offFlag1OnAllShapes();
				unk10[1]->getModelData()->onFlag1OnAllShapes();
			}
		} else if (isModelActive(E_CAP_MODEL_HAT)) {
			unkC = unk10[0];
			unk10[0]->getModelData()->offFlag1OnAllShapes();
			unk10[1]->getModelData()->onFlag1OnAllShapes();

			bool doTremble = false;

			f32 distance = (mMario->mPosition - mMario->mPrevPosition).length();
			if (mMario->getStatus() == MARIO_STATUS_SURF && distance > 20.0f)
				doTremble = true;

			if (mMario->getStatus() == MARIO_STATUS_SURF_JUMP)
				doTremble = true;

			if (mMario->getStatus() == MARIO_STATUS_SURF_FALL)
				doTremble = true;

			if (mMario->checkStatusType(MARIO_STATUS_FLAG_JUMPING)
			    && distance > 20.0f)
				doTremble = true;

			if (mMario->getStatus() == MARIO_STATUS_DIVE)
				doTremble = false;

			if (doTremble == true) {
				unk30[0]->clash(unk34);
			} else {
				unk30[0]->clash(0.0f);
			}
		} else {

			unkC = unk10[1];
			unk10[0]->getModelData()->onFlag1OnAllShapes();
			unk10[1]->getModelData()->offFlag1OnAllShapes();
		}

		if (mMario->checkFlag(MARIO_FLAG_HELMET_FLW_CAMERA)) {
			setModelActive(E_CAP_MODEL_HELMET);
		}

		if (isModelActive(E_CAP_MODEL_HELMET))
			unk10[2]->getModelData()->offFlag1OnAllShapes();
		else
			unk10[2]->getModelData()->onFlag1OnAllShapes();

		if (isModelActive(E_CAP_MODEL_SUNGLASSES)) {
			unk10[3]->calc();
		}
		unkC->calc();
		unk10[2]->calc();

		addDirty();
	}

	if ((cue & CUE_CALC_VIEW) != 0) {
		unkC->viewCalc();
		// Likely inline
		if (isModelActive(E_CAP_MODEL_HELMET)) {
			unk10[2]->viewCalc();
		}
		if (isModelActive(E_CAP_MODEL_SUNGLASSES)) {
			unk10[3]->viewCalc();
		}
	}

	if ((cue & CUE_ENTRY) != 0) {
		unkC->entry();
		if (isModelActive(2)) {
			unk10[2]->entry();
		}
		if (isModelActive(4)) {
			unk10[3]->entry();
		}
	}

	if ((cue & CUE_UNK10000000) != 0 && isModelActive(E_CAP_MODEL_HAT)) {
		unk30[0]->movement();
	}
}

void TMarioCap::mtxEffectShow()
{
	unk20->flagOn(0x1);
	unk24->flagOn(0x1);
}

void TMarioCap::mtxEffectHide()
{
	unk20->flagOff(0x1);
	unk24->flagOff(0x1);
}
