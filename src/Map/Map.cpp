#include <Map/Map.hpp>
#include <Map/MapCollisionData.hpp>
#include <Map/MapModel.hpp>
#include <Map/MapWarp.hpp>
#include <Map/MapXlu.hpp>
#include <Map/MapCollisionEntry.hpp>
#include <Map/MapStaticObject.hpp>
#include <Map/MapEventMare.hpp>
#include <M3DUtil/MActor.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <MoveBG/MapObjBase.hpp>
#include <MoveBG/MapObjManager.hpp>
#include <MoveBG/MapObjOption.hpp>
#include <MoveBG/MapObjWater.hpp>
#include <MoveBG/MapObjWave.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <System/EmitterViewObj.hpp>
#include <Camera/Camera.hpp>
#include <Camera/CubeManagerBase.hpp>
#include <Player/MarioAccess.hpp>
#include <MSound/MSound.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JDrama/JDRViewObjPtrList.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

TMap* gpMap;

static void initOption()
{
	TMapObjOptionWall* wall = new TMapObjOptionWall("オプション用壁");
	wall->init();
	TMapObjBase::joinToGroup("マップグループ", wall);
}

static void initSirena()
{
	if (SMSGetMarDirector()->getCurrentScenario() != 0)
		TMapObjBase::newAndInitBuildingCollisionWarp(1, nullptr)->setUp();
}

static void initMonte()
{
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("インダイレクトシーン"));

	TMapStaticObj* obj = new TMapStaticObj("水インダイレクト");
	obj->init("SeaIndirect");
	group->getChildren().push_back(obj);

	if (SMSGetMarDirector()->getCurrentScenario() == 0
	    || SMSGetMarDirector()->getCurrentScenario() == 2
	    || SMSGetMarDirector()->getCurrentScenario() == 5
	    || SMSGetMarDirector()->getCurrentScenario() == 6) {
		SMS_LoadParticle("/scene/map/pollution/ms_newfire_b.jpa",
		                 MAP_POLLUTION_MS_NEWFIRE_B);
		SMS_LoadParticle("/scene/map/pollution/ms_newfire_a.jpa",
		                 MAP_POLLUTION_MS_NEWFIRE_A);
	}

	if (SMSGetMarDirector()->getCurrentScenario() == 1
	    || SMSGetMarDirector()->getCurrentScenario() == 3
	    || SMSGetMarDirector()->getCurrentScenario() == 5
	    || SMSGetMarDirector()->getCurrentScenario() == 7) {
		SMS_LoadParticle("/scene/map/map/ms_monte_yuge.jpa",
		                 MAP_MAP_MS_MONTE_YUGE);
	}
}

static void initMare()
{
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("マップグループ"));

	if (SMSGetMarDirector()->getCurrentScenario() == 5) {
		TMapStaticObj* gate = new TMapStaticObj("マーレ５ＥＸゲート");
		gate->init("Mare5ExGate");
		group->getChildren().push_back(gate);
	}

	if (!SMSGetMarDirector()->getCurrentScenario()) {
		SMS_LoadParticle("/scene/map/map/ms_mare_objup_a.jpa",
		                 MAP_MAP_MS_MARE_OBJUP_A);
		SMS_LoadParticle("/scene/map/map/ms_mare_objup_b.jpa",
		                 MAP_MAP_MS_MARE_OBJUP_B);
	}

	if (SMSGetMarDirector()->getCurrentScenario() != 0
	    && SMSGetMarDirector()->getCurrentScenario() != 0) {
		for (int i = 1; i < 8; ++i)
			TMapObjBase::newAndInitBuildingCollisionWarp(i, nullptr)->setUp();
	}

	TMareEventDepressWall* event
	    = new TMareEventDepressWall("イベント（マーレへこむ壁）");
	event->init1stEvent();
	group->getChildren().push_back(event);

	event = new TMareEventDepressWall("イベント（マーレへこむ壁）");
	event->init2ndEvent();
	group->getChildren().push_back(event);

	event = new TMareEventDepressWall("イベント（マーレへこむ壁）");
	event->init3rdEvent();
	group->getChildren().push_back(event);
}

#pragma dont_inline on
static void initPinnaParco()
{
	J3DModel* model = new J3DModel(
	    gpMap->getModelManager()->getJointModel(0)->getModelData(), 0, 1);
	MActor* actor = new MActor(gpMap->getModelManager()->getMActorAnmData());
	actor->setModel(model, 0);
	TMapModelActor* mapModelActor = new TMapModelActor("ピンナ鏡用地形モデル");
	mapModelActor->setActor(actor);
	TMapObjBase::joinToGroup("鏡シーン", mapModelActor);
}
#pragma dont_inline off

static void initPinnaBeach()
{
	SMS_LoadParticle("/scene/mapObj/SandSteam.jpa", MAPOBJ_SANDSTEAM);
}

static void initBianco()
{
	if (SMSGetMarDirector()->getCurrentScenario() != 0) {
		TMapObjBase::newAndInitBuildingCollisionWarp(1, nullptr)->setUp();
		TMapObjBase::newAndInitBuildingCollisionWarp(2, nullptr)->setUp();
	}
}

static void initDolpic()
{
	if (SMSGetMarDirector()->getCurrentScenario() != 5
	    && SMSGetMarDirector()->getCurrentScenario() != 9) {
		TMapObjBase::newAndInitBuildingCollisionWarp(1, nullptr)->setUp();
		TMapObjBase::newAndInitBuildingCollisionWarp(2, nullptr)->setUp();
	}
}

static void initStageCommon()
{
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* group
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("インダイレクトシーン"));
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* mapGroup
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("マップグループ"));

	if (SMSGetMarDirector()->getCurrentStage() == 4
	    || SMSGetMarDirector()->getCurrentStage() == 3
	    || SMSGetMarDirector()->getCurrentStage() == 0xD
	    || SMSGetMarDirector()->getCurrentStage() == 9
	    || SMSGetMarDirector()->getCurrentStage() == 5
	    || SMSGetMarDirector()->getCurrentStage() == 6
	    || SMSGetMarDirector()->getCurrentStage() == 0x14
	    || SMSGetMarDirector()->getCurrentStage() == 0
	    || SMSGetMarDirector()->getCurrentStage() == 1) {
		TMapStaticObj* obj = new TMapStaticObj("波（遠景）");
		obj->init("sea");

		obj = new TMapStaticObj("インダイレクト波");
		obj->init("SeaIndirect");
		group->getChildren().push_back(obj);

		TMapObjWaterFilter* filter
		    = new TMapObjWaterFilter("水中カメラフィルタ");
		filter->init();
		group->getChildren().push_back(filter);

		TMapObjSeaIndirect* sceneIndirect
		    = new TMapObjSeaIndirect("水中カメラインダイレクト");
		sceneIndirect->init();
		group->getChildren().push_back(sceneIndirect);
	}
	if (SMSGetMarDirector()->getCurrentStage() == 2) {
		TMapObjSeaIndirect* sceneIndirect
		    = new TMapObjSeaIndirect("水中カメラインダイレクト");
		sceneIndirect->init();
		group->getChildren().push_back(sceneIndirect);
	}
}

static void initStage()
{
	if (SMSGetMarDirector()->getCurrentScenario() > 9)
		return;

	initStageCommon();

	switch (SMSGetMarDirector()->getCurrentStage()) {
	case 1:
		initDolpic();
		break;
	case 2:
		initBianco();
		break;
	case 9:
		initMare();
		break;
	case 8:
		initMonte();
		break;
	case 6:
		initSirena();
		break;
	case 5:
		initPinnaBeach();
		break;
	case 13:
		initPinnaParco();
		break;
	case 15:
		initOption();
		break;
	}
}

void TMap::updateDelfino()
{
	if (gpCubeArea->getMarioCubeNo() != mWarp->getCurrentModelIndex()) {
		if (gpCubeArea->getMarioCubeNo() != -1)
			mWarp->changeModel(gpCubeArea->getMarioCubeNo());
		else if (SMSGetMarDirector()->getCurrentScenario() != 0)
			mWarp->changeModel(3);
	}
}

void TMap::updateMonte()
{
	if (SMSGetMarDirector()->getCurrentScenario() == 1
	    || SMSGetMarDirector()->getCurrentScenario() == 3
	    || SMSGetMarDirector()->getCurrentScenario() == 5
	    || SMSGetMarDirector()->getCurrentScenario() == 7)
		gpMarioParticleManager->emit(MAP_MAP_MS_MONTE_YUGE,
		                             &gpMapObjManager->getUnk44(), 1, this);
}

static void updateRicco()
{
	static JGeometry::TVec3<f32> pos(1815.0f, 1500.0f, 1550.0f);
	SMSGetMSound()->startSoundActor(MSD_SE_OBJ_FOUNTAIN, &pos, 0, nullptr, 0,
	                                4);
}

void TMap::update()
{
	switch (SMSGetMarDirector()->getCurrentStage()) {
	case 3:
		updateRicco();
		break;

	case 8: // Monte
		updateMonte();
		break;

	case 7:
		updateDelfino();
		break;
	}

	if (!SMSGetMarDirector()->isGameplayModeNow() || gpCamera->isDemoCamera())
		return;

	if (SMSGetMarDirector()->getCurrentStage() == 0x39
	    || SMSGetMarDirector()->getCurrentStage() == 0x10
	    || SMS_CheckMarioFlag(MARIO_FLAG_VISIBLE))
		return;

	f32 height = gpMapObjWave->getHeight(gpCamera->getUnk124().x,
	                                     gpCamera->getUnk124().y,
	                                     gpCamera->getUnk124().z);
	if (height == gpCamera->getUnk124().y || gpCamera->getUnk124().y > height) {
		if (!unk20) {
			unk20 = 1;
			MSSeCallBack::setWaterCameraFir(false);
		}
	} else if (unk20) {
		unk20 = 0;
		MSSeCallBack::setWaterCameraFir(true);
	}
}

TBGCheckData* TMap::getIllegalCheckData()
{
	return &TMapCollisionData::mIllegalCheckData;
}

bool TMap::isInArea(f32 param_1, f32 param_2) const
{
	if (-mCollisionData->mGridExtentX < param_1
	    && param_1 < mCollisionData->mGridExtentX
	    && -mCollisionData->mGridExtentY < param_2
	    && param_2 < mCollisionData->mGridExtentY)
		return true;

	return false;
}

const TBGCheckData* TMap::intersectLine(const JGeometry::TVec3<f32>& param_1,
                                        const JGeometry::TVec3<f32>& param_2,
                                        bool param_3,
                                        JGeometry::TVec3<f32>* param_4) const
{
	return mCollisionData->intersectLine(param_1, param_2, param_3, param_4);
}

bool TMap::isTouchedOneWall(const JGeometry::TVec3<f32>& pos, f32 radius) const
{
	return isTouchedOneWall(pos.x, pos.y, pos.z, radius);
}

bool TMap::isTouchedOneWall(f32 x, f32 y, f32 z, f32 radius) const
{
	return isTouchedOneWallAndMoveXZ(&x, y, &z, radius);
}

bool TMap::isTouchedOneWallAndMoveXZ(f32* x, f32 y, f32* z, f32 radius) const
{
	TBGWallCheckRecord record(*x, y, *z, radius, 1, 0);

	if (isTouchedWallsAndMoveXZ(&record)) {
		*x = record.getCenter().x;
		*z = record.getCenter().z;
		return true;
	} else {
		return false;
	}
}

bool TMap::isTouchedWallsAndMoveXZ(TBGWallCheckRecord* record) const
{
	bool touched = mCollisionData->checkWalls(record) != 0 ? true : false;
	return touched;
}

f32 TMap::checkRoofIgnoreWaterThrough(f32 x, f32 y, f32 z,
                                      const TBGCheckData** result) const
{
	return mCollisionData->checkRoof(
	    x, y, z, TMapCollisionData::IGNORE_WATER_THROUGH, result);
}

f32 TMap::checkRoof(f32 x, f32 y, f32 z, const TBGCheckData** result) const
{
	return mCollisionData->checkRoof(x, y, z, 0, result);
}

f32 TMap::checkRoof(const JGeometry::TVec3<f32>& pos,
                    const TBGCheckData** param_2) const
{
	return mCollisionData->checkRoof(pos.x, pos.y, pos.z, 0, param_2);
}

f32 TMap::checkGroundIgnoreWaterThrough(f32 x, f32 y, f32 z,
                                        const TBGCheckData** result) const
{
	return mCollisionData->checkGround(
	    x, y, z, TMapCollisionData::IGNORE_WATER_THROUGH, result);
}

f32 TMap::checkGroundIgnoreWaterSurface(f32 x, f32 y, f32 z,
                                        const TBGCheckData** result) const
{
	return mCollisionData->checkGround(
	    x, y, z, TMapCollisionData::IGNORE_WATER_SURFACE, result);
}

f32 TMap::checkGroundIgnoreWaterSurface(const JGeometry::TVec3<f32>& pos,
                                        const TBGCheckData** result) const
{
	return mCollisionData->checkGround(
	    pos.x, pos.y, pos.z, TMapCollisionData::IGNORE_WATER_SURFACE, result);
}

f32 TMap::checkGroundExactY(f32 x, f32 y, f32 z,
                            const TBGCheckData** result) const
{
	return mCollisionData->checkGround(x, y - -78.0f, z, 0, result);
}

f32 TMap::checkGroundExactY(const JGeometry::TVec3<f32>& pos,
                            const TBGCheckData** result) const
{
	return mCollisionData->checkGround(pos.x, pos.y - -78.0f, pos.z, 0, result);
}

f32 TMap::checkGround(const JGeometry::TVec3<f32>& pos,
                      const TBGCheckData** result) const
{
	return mCollisionData->checkGround(pos.x, pos.y, pos.z, 0, result);
}

f32 TMap::checkGround(f32 x, f32 y, f32 z, const TBGCheckData** result) const
{
	return mCollisionData->checkGround(x, y, z, 0, result);
}

void TMap::changeModel(s16 param_1) const { mWarp->changeModel(param_1); }

void TMap::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		update();
		mCollisionData->initMoveCollision();
		mWarp->watchToWarp();
	}

	if (cue & CUE_ENTRY) {
		if ((cue & CUE_SEMITRANSPARENT_PRIO_2)) {
			if (!mXlu->changeXluJoint(1))
				return;
		} else if ((cue & CUE_SEMITRANSPARENT_PRIO_1)) {
			if (!mXlu->changeXluJoint(0))
				return;
		} else {
			mXlu->changeNormalJoint();
		}
	}

	if (cue & CUE_DRAW)
		draw(cue, graphics);

	mModelManager->perform(cue, graphics);
}

void TMap::loadAfter()
{
	JDrama::TViewObj::loadAfter();
	initStage();
}

void TMap::load(JSUMemoryInputStream& stream)
{
	JDrama::TViewObj::load(stream);
	mXlu->init(stream);
	mModelManager->init();
	mCollisionData->init(stream);
	mWarp->initModel();
	mWarp->init(stream);
	mModelManager->mCollision->setUp();
}

TMap::TMap(const char* name)
    : JDrama::TViewObj(name)
{
	mCollisionData = new TMapCollisionData;
	mModelManager  = new TMapModelManager("地形モデル管理");
	mWarp          = new TMapWarp;
	mXlu           = new TMapXlu;
	unk20          = 0;

	gpMap = this;
}
