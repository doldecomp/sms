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
	if (actor != nullptr) {
		J3DFrameCtrl* ctrl;
		if (bck) {
			ctrl = actor->getFrameCtrl(ANM_TYPE_BCK);
			if (ctrl != nullptr)
				ctrl->setFrame(frame);
		}
		if (btp) {
			ctrl = actor->getFrameCtrl(ANM_TYPE_BTP);
			if (ctrl != nullptr)
				ctrl->setFrame(frame);
		}
	}
}

// A negative one frame count selects the blend length shared by all NPCs.
inline void TNpcParts::initPartsMotionBlend_(int part, int lod, s32 frame)
{
	if (frame == -1)
		frame = TBaseNPC::mPtrSaveNormal->mMotionBlendFrame.get();
	MActor* actor = unk0[lod][part]->getMActor();
	if (actor->getAnmBck() != nullptr)
		actor->getAnmBck()->initSimpleMotionBlend(frame);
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

	const s16* colorIndices = &param_2->color.r;
	for (int i = 0; i < 12; ++i) {
		if (initInfo->mPartsModelData[i] == nullptr || !(param_1 & (1 << i)))
			continue;

		s16 colorIndex
		    = colorIndices[initInfo->mPartsModelData[i]->mPaletteIndexChannel];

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

			int jointIndex;
			if (strcmp(initInfo->mPartsModelData[i]->mAttachJointNames[j],
			           cNpcPartsNameRootJoint)
			    == 0)
				jointIndex = -1;
			else
				jointIndex = unk60->getActorKeeper()
				                 ->getMActor(j)
				                 ->getModel()
				                 ->getModelData()
				                 ->getJointName()
				                 ->getIndex(initInfo->mPartsModelData[i]
				                                ->mAttachJointNames[j]);

			TNPCManager* manager    = (TNPCManager*)unk60->getManager();
			SDLModelData* modelData = manager->getPartsSDLModelData(puVar3);
			unk0[j][i] = new TSharedParts(unk60, jointIndex, modelData, 3);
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
						initPartsMotionBlend_(i, j);
						break;
					}
				}
				break;

			case ACTOR_TYPE_NPC_MARE_MB:
				if (j == 0 && i == 9)
					initPartsMotionBlend_(i, j, 20);
				break;

			case ACTOR_TYPE_NPC_MARE_WB:
				if (j == 0 && i == 10)
					initPartsMotionBlend_(i, j);
				break;
			}

			for (int k = 0; k < 3; ++k) {
				if (initInfo->mPartsModelData[i]
				        ->mColorChanges[k]
				        .mColorChangeByLod[j]
				    != nullptr)
					SMS_InitChangeNpcColor(unk0[j][i]->getMActor(),
					                       initInfo->mPartsModelData[i]
					                           ->mColorChanges[k]
					                           .mColorChangeByLod[j],
					                       colorIndex, pollutionColor);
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
	f32 modelChoice = iVar2 * MsRandF();
	int iVar3       = (int)modelChoice;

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

// fabricated
static inline bool IsPeachPartsVisible(const TBaseNPC* host, int part)
{
	bool result = true;
	if (host->checkUnk1D8(TBaseNPC::UNK1D8_FLAG_UNK4)) {
		switch (part) {
		case 1:
		case 2:
		case 4:
			result = false;
			break;
		}
	} else if (host->checkUnk1D8(TBaseNPC::UNK1D8_FLAG_UNK1)) {
		switch (part) {
		case 1:
		case 2:
			result = false;
			break;
		}
	} else {
		switch (part) {
		case 4:
		case 5:
		case 6:
			result = false;
			break;
		}
	}
	return result;
}

// fabricated
static inline void CalcJellyFishEffectMtx(const TBaseNPC* host,
                                          TSharedParts** slot, int part)
{
	if (host->isJellyFishMare() && part == 11) {
		MActor* mactor = (*slot)->getMActor();
		Mtx44 mtx;
		SMS_GetLightPerspectiveForEffectMtx(mtx);
		J3DModelData* data = mactor->getModel()->getModelData();
		int starglowMatIdx = data->getMaterialName()->getIndex("_starglow1");
		int matNum         = data->getMaterialNum();
		for (u16 i = 0; i < matNum; ++i) {
			if (i != starglowMatIdx) {
				J3DMaterial* mat = data->getMaterialNodePointer(i);
				mat->getTexGenBlock()->getTexMtx(0)->setEffectMtx(mtx);
			}
		}
	}
}

void TNpcParts::partsPerform(u32 cue, JDrama::TGraphics* param_2)
{
	int i = 0;

	TSharedParts** it = unk0[unk60->getLodAnm()->getCurrentLod()];

	for (; i < 12; ++i, ++it) {
		if (*it == nullptr)
			continue;

		if (unk60->getActorType() == ACTOR_TYPE_NPC_PEACH) {
			if (!IsPeachPartsVisible(unk60, i))
				continue;
		}

		if (cue & CUE_CALC_ANIM)
			CalcJellyFishEffectMtx(unk60, it, i);

		(*it)->perform(cue, param_2);
	}
}
