#include <NPC/NpcParts.hpp>
#include <JSystem/J3D/J3DGraphBase/Components/J3DGXColorS10.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTexture.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DShape.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/SharedParts.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <MarioUtil/MtxUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <M3DUtil/MActor.hpp>
#include <NPC/NpcColor.hpp>
#include <NPC/NpcInitData.hpp>
#include <NPC/NpcBase.hpp>
#include <NPC/NpcManager.hpp>

// TODO: figure out the odr violations with this symbol
const char* cNpcPartsNameRootJoint = "__ROOT_JOINT__";
const char* cPeachPartsTextureName = "H_peach_main_dummy";
const char* cPeachHostTextureName  = "H_peach_main_s3tc";

void SetMActorAnmFrame(MActor* actor, f32 frame, bool bck, bool btp)
{
	if (!actor)
		return;

	if (bck) {
		J3DFrameCtrl* ctrl = actor->getFrameCtrl(ANM_TYPE_BCK);
		if (ctrl)
			ctrl->setFrame(frame);
	}
	if (btp) {
		J3DFrameCtrl* ctrl = actor->getFrameCtrl(ANM_TYPE_BTP);
		if (ctrl)
			ctrl->setFrame(frame);
	}
}

TNpcParts::TNpcParts(u32 param_1, const J3DGXColorS10* param_2,
                     TBaseNPC* param_3)
    : unk60(param_3)
{
	const TNpcInitInfo* initInfo
	    = SMSGetNpcInitData(unk60->getActorType() - ACTOR_TYPE_NPC_MONTE_M);

	TSharedParts** it = unk0[0];
	for (int i = 0; i < sizeof(unk0) / sizeof(unk0[0][0]); ++i)
		*it++ = nullptr;

	for (int i = 0; i < 12; ++i) {
		if (initInfo->mPartsModelData[i] == nullptr || !(param_1 & (1 << i)))
			continue;

		u32 param3
		    = (&param_2->color
		            .r)[initInfo->mPartsModelData[i]->mPaletteIndexChannel];

		const GXColor* pollutionColor = nullptr;
		if (initInfo->mPartsModelData[i]->mUsePollutionMaterial)
			pollutionColor = unk60->getPtrInitPollutionColor();

		for (int j = 0; j < 2; ++j) {
			if (j >= unk60->getManager()->getModelDataNum())
				break;

			const char* puVar3
			    = initInfo->mPartsModelData[i]->mModelFileNames[j];
			if (puVar3 == nullptr)
				continue;

			int iVar6
			    = strcmp(initInfo->mPartsModelData[i]->mAttachJointNames[j],
			             cNpcPartsNameRootJoint)
			              == 0
			          ? -1
			          : unk60->mMActorKeeper->getMActor(j)
			                ->getModel()
			                ->getModelData()
			                ->getJointName()
			                ->getIndex(initInfo->mPartsModelData[i]
			                               ->mAttachJointNames[j]);

			TNPCManager* manager    = (TNPCManager*)unk60->getManager();
			SDLModelData* modelData = manager->getPartsSDLModelData(puVar3);
			unk0[j][i] = new TSharedParts(unk60, iVar6, modelData, 3);
			if (initInfo->mPartsModelData[i]->mUseSharedMaterial)
				SMS_UnifyMaterial(unk0[j][i]->getMActor()->getModel());

			switch (unk60->getActorType()) {
			case ACTOR_TYPE_NPC_PEACH:
				if (j != 0 || (i != 3 && i != 4)) {
					TSharedParts* parts = unk0[j][i];

					J3DModelData* pJVar17
					    = parts->getMActor()->getModel()->getModelData();
					J3DModelData* pJVar15 = unk60->getModel()->getModelData();

					int uVar9 = pJVar15->getTextureName()->getIndex(
					    cPeachHostTextureName);
					SMS_ChangeTextureAll(
					    pJVar17, cPeachPartsTextureName,
					    *pJVar15->getTexture()->getResTIMG(uVar9));
					parts->getMActor()->initDL();
				}

				if (j == 0) {
					switch (i) {
					case 0:
					case 3:
					case 4:
						int iVar6 = -1;
						if (iVar6 == -1)
							iVar6 = TBaseNPC::mPtrSaveNormal->mMotionBlendFrame
							            .get();
						unk0[j][i]->getMActor()->initBckSimpleMotionBlend(
						    iVar6);
						break;
					}
				}
				break;

			case ACTOR_TYPE_NPC_MARE_MB:
				if (j == 0 && i == 9)
					unk0[j][i]->getMActor()->initBckSimpleMotionBlend(20);
				break;

			case ACTOR_TYPE_NPC_MARE_WB:
				if (j == 0 && i == 10) {
					int iVar6 = -1;
					if (iVar6 == -1)
						iVar6
						    = TBaseNPC::mPtrSaveNormal->mMotionBlendFrame.get();
					unk0[j][i]->getMActor()->initBckSimpleMotionBlend(iVar6);
				}
				break;
			}

			for (int k = 0; k < 3; ++k) {
				const TColorChangeInfo* ccInfo = initInfo->mPartsModelData[i]
				                                     ->mColorChanges[k]
				                                     .mColorChangeByLod[j];
				if (ccInfo != nullptr)
					SMS_InitChangeNpcColor(unk0[j][i]->getMActor(), ccInfo,
					                       param3, pollutionColor);
			}

			if (pollutionColor != nullptr) {
				J3DModel* pJVar18     = unk0[j][i]->getMActor()->getModel();
				J3DModelData* pJVar15 = pJVar18->getModelData();
				u16 matNum            = pJVar15->getMaterialNum();
				for (u16 k = 0; k < matNum; ++k) {
					int shapeIdx = pJVar15->getMaterialNodePointer(k)
					                   ->getShape()
					                   ->getIndex();
					if (!pJVar18->getShapePacket(shapeIdx)->getUserArea()) {
						SMS_InitPacket_OneTevKColor(pJVar18, k, GX_KCOLOR0,
						                            pollutionColor);
					}
				}
			}

			unk0[j][i]->getMActor()->setLightType(LIGHT_TYPE_OBJECT);
		}
	}
}

void TNpcParts::addJellyFishParts(f32 param_1)
{
	TSharedParts** slot = &unk0[0][11];

	int iVar2 = gpMareJellyFishManager->getModelDataKeeper()->getModelDataNum();
	int iVar3 = MsRandF() * iVar2;

	SDLModelData* data
	    = gpMareJellyFishManager->getModelDataKeeper()->getNthData(iVar3);

	SDLModel* model = new SDLModel(data, 0, 1);
	MActor* actor   = new MActor(gpMareJellyFishManager->getMActorAnmData());
	actor->setModel(model, 0);

	*slot = new TSharedParts(unk60, -1, actor);

	actor->setBckFromIndex(0);
	actor->setBrkFromIndex(iVar3);
	actor->getFrameCtrl(ANM_TYPE_BCK)->setFrame(param_1);
	actor->getFrameCtrl(ANM_TYPE_BRK)->setFrame(param_1);
	actor->setLightType(LIGHT_TYPE_INDIRECT);
}

void TNpcParts::setPartsAnmFrame(f32 param_1)
{
	switch (unk60->getActorType()) {
	case ACTOR_TYPE_NPC_MARE_MB:
		SetMActorAnmFrame(getPartsMActor(9, 0), param_1, true, false);
		break;
	case ACTOR_TYPE_NPC_MARE_WB:
		SetMActorAnmFrame(getPartsMActor(10, 0), param_1, true, true);
		break;
	case ACTOR_TYPE_NPC_PEACH:
		SetMActorAnmFrame(getPartsMActor(0, 0), param_1, true, false);
		SetMActorAnmFrame(getPartsMActor(3, 0), param_1, true, false);
		SetMActorAnmFrame(getPartsMActor(4, 0), param_1, true, false);
		break;
	}
}

MActor* TNpcParts::getPartsMActor(int param_1, int param_2)
{
	MActor* result = nullptr;
	if (unk0[param_2][param_1])
		result = unk0[param_2][param_1]->getMActor();
	return result;
}

void TNpcParts::partsFrameUpdate()
{
	int i = 0;

	TSharedParts** it = unk0[unk60->getLodAnm()->getCurrentLod()];

	for (; i < 12; i++, ++it)
		if (*it)
			(*it)->getMActor()->frameUpdate();
}

void TNpcParts::partsPerform(u32 cue, JDrama::TGraphics* param_2)
{
	int i = 0;

	TSharedParts** it = unk0[unk60->getLodAnm()->getCurrentLod()];

	for (; i < 12; ++i, ++it) {
		if (*it == nullptr)
			continue;

		if (unk60->getActorType() == ACTOR_TYPE_NPC_PEACH) {
			// Peach stuff
			bool r4 = true;
			if (unk60->checkUnk1D8(TBaseNPC::UNK1D8_FLAG_UNK4)) {
				switch (i) {
				case 1:
				case 2:
				case 4:
					r4 = false;
					break;
				}
			} else if (unk60->checkUnk1D8(TBaseNPC::UNK1D8_FLAG_UNK1)) {
				switch (i) {
				case 1:
				case 2:
					r4 = false;
					break;
				}
			} else {
				switch (i) {
				case 4:
				case 5:
				case 6:
					r4 = false;
					break;
				}
			}

			if (!r4)
				continue;
		}

		if (cue & CUE_CALC_ANIM) {
			if (unk60->isJellyFishMare() && i == 11) {
				MActor* mactor = (*it)->getMActor();
				Mtx44 mtx;
				SMS_GetLightPerspectiveForEffectMtx(mtx);
				J3DModelData* data = mactor->getModel()->getModelData();
				int starglowMatIdx
				    = data->getMaterialName()->getIndex("_starglow1");
				int matNum = data->getMaterialNum();
				for (u16 j = 0; j < matNum; ++j) {
					if (j != starglowMatIdx)
						data->getMaterialNodePointer(j)
						    ->getTexGenBlock()
						    ->getTexMtx(0)
						    ->setEffectMtx(mtx);
				}
			}
		}

		(*it)->perform(cue, param_2);
	}
}
