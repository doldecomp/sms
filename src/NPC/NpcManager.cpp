#include <NPC/NpcManager.hpp>
#include <stdio.h>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DMaterialAttach.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <M3DUtil/MActorData.hpp>
#include <M3DUtil/SDLModel.hpp>
#include <MarioUtil/ScreenUtil.hpp>
#include <MarioUtil/TexUtil.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <Strategic/ObjManager.hpp>
#include <Strategic/ObjModel.hpp>
#include <System/MarDirector.hpp>
#include <Enemy/Conductor.hpp>
#include <Camera/Camera.hpp>
#include <Camera/CubeManagerBase.hpp>
#include <NPC/NpcBase.hpp>
#include <NPC/NpcInitData.hpp>
#include <NPC/NpcSave.hpp>

// rogue
static const char dummy[] = "__ROOT_JOINT__";

extern bool isNowInbetween__15CPolarSubCameraCFv(const CPolarSubCamera*);

TModelDataKeeper* TMonteMBaseManager::mStaticCommonKeeper;
TModelDataKeeper* TMonteWBaseManager::mStaticCommonKeeper;
TModelDataKeeper* TMareMBaseManager::mStaticCommonKeeper;
TModelDataKeeper* TMareWBaseManager::mStaticCommonKeeper;
J3DMaterialTable* TMareBaseManager::mStaticBmtNormal;
J3DMaterialTable* TMareBaseManager::mStaticBmtPollution;

TMareJellyFishManager* gpMareJellyFishManager;

const char* cDummyPollutionTexName   = "H_ma_rak_dummy";
const char* cRealPollutionTexName    = "/scene/map/pollution/H_ma_rak.bti";
const char* cMonteMDummyStrawTexName = "I_mom_mino_dummyI4";
const char* cMonteWDummyStrawTexName = "I_mow_mino_dummyI4";
const char* cMonteMRealStrawTexName = "/scene/monteMCommon/I_mom_mino_rgba.bti";
const char* cMonteWRealStrawTexName = "/scene/monteWCommon/I_mow_mino_rgba.bti";
const char* cScreenTexViewObjName   = "スクリーンテクスチャ";
const char* cJellyFishDummyScreenTexName = "dummy_8x8i4";
const char* cJellyFishDummyTexName       = "J_jellyFish_dummy";
const char* cJellyFishRealTexName        = "/scene/mareJellyFish/J_kurage.bti";
const char* cMonteMCommonVolumeName      = "/scene/monteMCommon";
const char* cMonteWCommonVolumeName      = "/scene/monteWCommon";
const char* cMareMCommonVolumeName       = "/scene/mareM";
const char* cMareWCommonVolumeName       = "/scene/mareW";
const char* cMareCommonNormalBmtName     = "/scene/mareCommon/mare.bmt";
const char* cMareCommonPollutionBmtName  = "/scene/mareCommon/mare_yogore.bmt";

void TBoardNpcManager::clipActors(JDrama::TGraphics* graphics)
{
	clipActorsAux(graphics, gpConductor->getCondParams().mEnemyFarClip.get(),
	              200.0f);
}

void TBoardNpcManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "boardNpc.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

TMareJellyFishManager::TMareJellyFishManager(const char* name)
    : TObjManager(name)
{
	gpMareJellyFishManager = this;
}

void TMareJellyFishManager::perform(u32 cue, JDrama::TGraphics* graphics) { }

void TMareJellyFishManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "jellyFish_A.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "jellyFish_B.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "jellyFish_C.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "jellyFish_D.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "jellyFish_E.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ "jellyFish_F.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_MaterialUseIndirect
		      | J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	const ResTIMG* realTex
	    = (const ResTIMG*)JKRFileLoader::getGlbResource(cJellyFishRealTexName);
	TScreenTexture* screenTex = static_cast<TScreenTexture*>(
	    JDrama::TNameRefGen::search(cScreenTexViewObjName));
	const ResTIMG* screenTexInfo = screenTex->getTexture()->getTexInfo();

	J3DModelData* modelData;
	int modelDataNum = getModelDataKeeper()->getModelDataNum();
	for (int i = 0; i < modelDataNum; ++i) {
		modelData = getModelDataKeeper()->getNthData(i)->getModelData();
		SMS_ChangeTextureAll(modelData, cJellyFishDummyTexName, *realTex);
		SMS_ChangeTextureAll(modelData, cJellyFishDummyScreenTexName,
		                     *screenTexInfo);
	}
}

TNPCManager::TNPCManager(const char* name)
    : TEnemyManager(name)
{
	unk54 = 350.0f;
	unk58 = nullptr;
	unk5C = nullptr;
	unk60 = nullptr;

	u8 area                   = SMSGetMarDirector()->getCurrentStage();
	TNpcSaveStageFarClip* ptr = gpConductor->getNpcParams()->unk0;

	switch (area) {
	case 0:
		unk58 = &ptr->mSLFarAirport.get();
		break;
	case 1:
		unk58 = &ptr->mSLFarDolpicTown.get();
		break;
	case 2:
		unk58 = &ptr->mSLFarBiancoHills.get();
		break;
	case 3:
		unk58 = &ptr->mSLFarRiccoHarbor.get();
		break;
	case 4:
		unk58 = &ptr->mSLFarMammaBeach.get();
		break;
	case 5:
		unk58 = &ptr->mSLFarPinnaBeach.get();
		break;
	case 13:
		unk58 = &ptr->mSLFarPinnaParco.get();
		break;
	case 6:
		unk58 = &ptr->mSLFarSirenaBeach.get();
		break;
	case 7:
		unk58 = &ptr->mSLFarHotelDelfino.get();
		break;
	case 9:
		unk58 = &ptr->mSLFarMareVillage.get();
		break;
	case 8:
		unk58 = &ptr->mSLFarMonteVillage.get();
		break;
	case 10:
		unk58 = &ptr->mSLFarCoronaMountain.get();
		break;

	default:
		unk58 = &ptr->mSLFarOthers.get();
		break;
	}
}

void TNPCManager::load(JSUMemoryInputStream& stream)
{
	TEnemyManager::load(stream);
	mViewClipRadius = 250.0f;
}

void TNPCManager::makePartsModelData_(u32 npc_type, u32 flags,
                                      TModelDataKeeper* keeper)
{
	const TNpcInitInfo* initInfo = SMSGetNpcInitData(npc_type);
	u32 loadFlags;

	for (int i = 0; i < 12; ++i) {
		const TNpcModelData* modelData = initInfo->mPartsModelData[i];
		if (modelData == nullptr)
			continue;

		loadFlags = flags;
		if (modelData->mUsePollutionMaterial) {
			loadFlags &= ~(7 << J3DMLF_TevStageNumShift);
			loadFlags |= 16 << J3DMLF_TevStageNumShift;
		}

		for (int j = 0; j < 2; ++j) {
			if (modelData->mModelFileNames[j] == nullptr)
				continue;

			char path[0x100];
			snprintf(path, sizeof(path), "%s/%s", keeper->getFolder(),
			         modelData->mModelFileNames[j]);
			if (JKRGetResource(path) == nullptr)
				continue;

			SDLModelData* sdlModel = keeper->createAndKeepData(
			    modelData->mModelFileNames[j], loadFlags);

			if (modelData->mUseSharedMaterial) {
				J3DMaterialTable* bmt
				    = getBmt_(modelData->mUsePollutionMaterial);
				if (bmt != nullptr) {
					sdlModel->getModelData()->setMaterialTable(
					    bmt, J3DMatCopyFlag_All);
				}
			}

			if (modelData->mUsePollutionMaterial)
				changeTextureToPollution_(sdlModel->getModelData());
		}
	}
}

void TNPCManager::makeCommonPartsModelDataKeeper_(u32 npc_type,
                                                  const char* folder,
                                                  TModelDataKeeper** keeper_ptr)
{
	unk5C = *keeper_ptr;
	if (unk5C == nullptr) {
		unk5C       = new TModelDataKeeper(folder);
		*keeper_ptr = unk5C;
		makePartsModelData_(npc_type,
		                    J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		                        | (1 << J3DMLF_TevStageNumShift),
		                    unk5C);
	}
}

void TNPCManager::makeOriginalPartsModelDataKeeper_(u32 param_1, u32 param_2)
{
	// TODO: fakematch?
	TModelDataKeeper* keeper = new TModelDataKeeper(unk1C->getFolder());

	unk60 = keeper;
	makePartsModelData_(param_1, param_2, unk60);
}

void TNPCManager::changeTextureToPollution_(J3DModelData* model)
{
	const ResTIMG* pollutionTex
	    = (const ResTIMG*)JKRFileLoader::getGlbResource(cRealPollutionTexName);

	if (pollutionTex != nullptr) {
		SMS_ChangeTextureAll(model, cDummyPollutionTexName, *pollutionTex);
	}
}

void TMonteMBaseManager::changeTextureToStraw_(J3DModelData* model)
{
	ResTIMG* strawTex
	    = (ResTIMG*)JKRFileLoader::getGlbResource(cMonteMRealStrawTexName);
	SMS_ChangeTextureAll(model, cMonteMDummyStrawTexName, *strawTex);
}

void TMonteWBaseManager::changeTextureToStraw_(J3DModelData* model)
{
	ResTIMG* strawTex
	    = (ResTIMG*)JKRFileLoader::getGlbResource(cMonteWRealStrawTexName);
	SMS_ChangeTextureAll(model, cMonteWDummyStrawTexName, *strawTex);
}

J3DMaterialTable* TNPCManager::getBmt_(bool) { return nullptr; }

SDLModelData* TNPCManager::getPartsSDLModelData(const char* name) const
{
	SDLModelData* result = nullptr;

	if (unk5C != nullptr)
		result = unk5C->getDataByName(name);

	if (result == nullptr && unk60 != nullptr)
		result = unk60->getDataByName(name);

	return result;
}

void TNPCManager::clipEnemies(JDrama::TGraphics* graphics)
{
	f32 nearClip = unk54;
	f32 farClip  = *unk58;

	if (SMSGetMarDirector()->getCurrentStage() == 1) {
		if (gpCamera->isDemoCamera()
		    || gpCamera->mMode == CAMERA_MODE_UNDER_GROUND
		    || (gpCamera->mPrevMode == CAMERA_MODE_UNDER_GROUND
		        && (gpCamera->isNowInbetween()
		            || gpCamera->mMode == CAMERA_MODE_JUMP_CODE)))
			if (farClip < 15000.0f)
				farClip = 15000.0f;
	}

	SetViewFrustumClipCheckPerspective(gpCamera->mFovy, gpCamera->mAspect,
	                                   nearClip, farClip);

	for (int i = 0, e = mObjNum; i < e; ++i) {
		TBaseNPC* actor = (TBaseNPC*)unk18[i];

		JGeometry::TVec3<f32> checkPos = actor->mPosition;
		checkPos.y += 75.0f;

		if (actor->checkLiveFlag(LIVE_FLAG_ENABLE_FAST_CUBE_CULLING)
		    && SMS_IsInOtherFastCube(checkPos)) {
			actor->onLiveFlag(LIVE_FLAG_CLIPPED_OUT);
			continue;
		}

		if (ViewFrustumClipCheck(graphics, &actor->mPosition,
		                         mViewClipRadius)) {
			actor->offLiveFlag(LIVE_FLAG_CLIPPED_OUT);
		} else {
			actor->onLiveFlag(LIVE_FLAG_CLIPPED_OUT);
		}
	}
}

void TNPCManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_ENTRY) {
		for (int i = 0, e = mObjNum; i < e; ++i) {
			TBaseNPC* npc = (TBaseNPC*)unk18[i];
			npc->onLiveFlag(TBaseNPC::LIVE_FLAG_RENDER_ENTRY_SKIPPED);
		}
	}

	TEnemyManager::perform(cue, graphics);
}

TMonteMBaseManager::TMonteMBaseManager(const char* name)
    : TNPCManager(name)
{
	makeCommonPartsModelDataKeeper_(0, cMonteMCommonVolumeName,
	                                &mStaticCommonKeeper);
}

TMonteWBaseManager::TMonteWBaseManager(const char* name)
    : TNPCManager(name)
{
	makeCommonPartsModelDataKeeper_(0x9, cMonteWCommonVolumeName,
	                                &mStaticCommonKeeper);
}

TMareMBaseManager::TMareMBaseManager(const char* name)
    : TMareBaseManager(name)
{
	makeCommonPartsModelDataKeeper_(0xD, cMareMCommonVolumeName,
	                                &mStaticCommonKeeper);
}

TMareWBaseManager::TMareWBaseManager(const char* name)
    : TMareBaseManager(name)
{
	makeCommonPartsModelDataKeeper_(0x12, cMareWCommonVolumeName,
	                                &mStaticCommonKeeper);
}

TMareBaseManager::TMareBaseManager(const char* name)
    : TNPCManager(name)
{
	if (mStaticBmtNormal == nullptr) {
		mStaticBmtNormal = J3DModelLoaderDataBase::loadMaterialTable(
		    JKRGetResource(cMareCommonNormalBmtName));
	}

	if (mStaticBmtPollution == nullptr) {
		mStaticBmtPollution = J3DModelLoaderDataBase::loadMaterialTable(
		    JKRGetResource(cMareCommonPollutionBmtName));
	}
}

J3DMaterialTable* TMareBaseManager::getBmt_(bool pollution)
{
	if (pollution)
		return mStaticBmtPollution;

	return mStaticBmtNormal;
}

void TMonteMBaseManager::createAnmData()
{
	MActorAnmData* anmData = new MActorAnmData;
	anmData->init(cMonteMCommonVolumeName, nullptr);
	unk20 = anmData;
}

void TMonteWBaseManager::createAnmData()
{
	MActorAnmData* anmData = new MActorAnmData;
	anmData->init(cMonteWCommonVolumeName, nullptr);
	unk20 = anmData;
}

void TMonteMSpecialManager::createAnmData() { TObjManager::createAnmData(); }

void TMonteWSpecialManager::createAnmData() { TObjManager::createAnmData(); }

void TMonteMFManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x6, 0x10210000);
}

void TMonteMGManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x7, 0x10210000);
}

void TMonteMHManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x8, 0x10210000);
}

void TMonteWCManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0xC, 0x10210000);
}

void TMareMAManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0xE, 0x10210000);
}

void TMareMBManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0xF, 0x10210000);
}

void TMareMCManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x10, 0x10210000);
}

void TMareMDManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x11, 0x10210000);
}

void TMareWAManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x13, 0x10210000);
}

void TMareWBManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x14, 0x10210000);
}

void TKinopioManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x15, 0x10210000);
}

void TKinojiiManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x16, 0x10010000);
}

void TPeachManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x17, 0x10010000);
}

void TRaccoonDogManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	makeOriginalPartsModelDataKeeper_(0x18, 0x10210000);
}

void TSunflowerLManager::load(JSUMemoryInputStream& stream)
{
	TNPCManager::load(stream);
	mViewClipRadius = 500.0f;
}
void TMonteMManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mom_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMAManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momA_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMBManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momB_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMCManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momC_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMDManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momD_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMEManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momE_model.bmd",
		  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

void TMonteMFManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mom_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/monteM");

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMGManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momC_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/monteMC");

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteMHManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "momA_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/monteMA");

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteWManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mow_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteWAManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mowA_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteWBManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mowB_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMonteWCManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mow_model.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/monteW");

	changeTextureToStraw_(getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMareMBaseManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mareM.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/mareM");

	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TMareWBaseManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "mareW.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArrayBase(entry, "/scene/mareW");

	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TKinopioManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "kinopio_body.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (16 << J3DMLF_TevStageNumShift),
		  1 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);

	changeTextureToPollution_(
	    getModelDataKeeper()->getNthData(0)->getModelData());
}

void TKinojiiManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "kinoji_body.bmd",
		  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

void TPeachManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "peach_model.bmd",
		  J3DMLF_MaterialPEFull | (1 << J3DMLF_TevStageNumShift), 0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

void TRaccoonDogManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "tanuki.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (1 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

void TSunflowerLManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "sunflower.bmd",
		  J3DMLF_MaterialPEFull | (2 << J3DMLF_TevStageNumShift), 0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}

void TSunflowerSManager::createModelData()
{
	static const TModelDataLoadEntry entry[] = {
		{ "sunflower_s.bmd",
		  J3DMLF_MaterialPEFull | J3DMLF_UseUniqueMaterials
		      | (2 << J3DMLF_TevStageNumShift),
		  0 },
		{ nullptr, 0, 0 },
	};

	createModelDataArray(entry);
}
