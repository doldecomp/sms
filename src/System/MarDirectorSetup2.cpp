#include <System/MarDirector.hpp>
#include <System/Application.hpp>
#include <System/MarioGamePad.hpp>
#include <System/DrawSyncManager.hpp>
#include <System/TalkCursor.hpp>
#include <System/MSoundMainSide.hpp>
#include <System/PerformList.hpp>
#include <System/StageEventInfo.hpp>
#include <Map/PollutionManager.hpp>
#include <Map/MapEventSink.hpp>
#include <Player/Mario.hpp>
#include <Camera/SunMgr.hpp>
#include <GC2D/GCConsole2.hpp>
#include <GC2D/ScrnFader.hpp>
#include <GC2D/PauseMenu2.hpp>
#include <GC2D/Guide.hpp>
#include <GC2D/CardLoad.hpp>
#include <GC2D/Talk2D2.hpp>
#include <GC2D/SunGlass.hpp>
#include <THPPlayer/THPPlayer.h>
#include <MSound/MSound.hpp>
#include <MoveBG/MapObjDolpic.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JKernel/JKRMemArchive.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>

// rogue includes
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <Map/MapCollisionEntry.hpp>

class JPAEmitterManager;

extern JPAEmitterManager* gpEmitterManager4D2;

void TMarDirector::setup2()
{
	unkBC = static_cast<TNameRefAryT<TStageEventInfo>*>(
	    JDrama::TNameRefGen::search("イベントテーブル"));
	if (unkBC) {
		u16 i = 0;
		for (TStageEventInfo* it = unkBC->begin(); it != unkBC->end();
		     ++i, ++it) {
			TMapObjBase* obj = static_cast<TMapObjBase*>(
			    JDrama::TNameRefGen::search(it->unk14));
			if (obj) {
				obj->setEventId(i);
				it->unk28 = obj;
			}
		}
	}

	static_cast<TMario*>(JDrama::TNameRefGen::search("マリオ"))
	    ->setGamePad(mGamePads[0]);
	static_cast<CPolarSubCamera*>(JDrama::TNameRefGen::search("camera 1"))
	    ->setGamePad(mGamePads[0]);

	unk84 = static_cast<TTalkCursor*>(
	    JDrama::TNameRefGen::search("会話カーソル"));

	mConsole = static_cast<TGCConsole2*>(
	    JDrama::TNameRefGen::search("GCコンソール"));

	mConsole->getPerformFlags() = CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW;

	unkDC = static_cast<TShineFader*>(
	    JDrama::TNameRefGen::search("シャインフェーダー"));

	unkDC->mFrameRate = 120.0f;
	unkDC->setColor(JUtility::TColor(0xD2, 0xD2, 0xD2, 0xFF));

	unkE0 = static_cast<TSunGlass*>(
	    JDrama::TNameRefGen::search("サングラスフェーダ"));
	mGuide = static_cast<TGuide*>(JDrama::TNameRefGen::search("ガイド画面"));
	unkAC  = static_cast<TPauseMenu2*>(
        JDrama::TNameRefGen::search("ポーズメニュー"));
	unkAC->mGamePad = mGamePads[0];
	unkB0 = static_cast<TTalk2D2*>(JDrama::TNameRefGen::search("会話表示"));
	unkB0->unk24C = mGamePads[0];
	mCardLoad
	    = static_cast<TCardLoad*>(JDrama::TNameRefGen::search("データロード"));

	mCardLoad->mGamePad = mGamePads[0];
	mGuide->mGamePad    = mGamePads[0];

	mGamePads[0]->getFlags() = 0;
	if (mStage == 15) {
		unkAC->getPerformFlags() = CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW;
		unkB0->getPerformFlags() = CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW;
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_NO_B);
	} else {
		mCardLoad->getPerformFlags() = CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW;
	}

	unk254 = static_cast<TDemoCannon*>(JDrama::TNameRefGen::search("デモ砲台"));

	TDrawSyncManager::smInstance->setCallback(1, 0x7D, 0x7D, gpSunMgr);
	TDrawSyncManager::smInstance->setCallback(2, 0x7E, 0x91,
	                                          &gpPollution->getCounterLayer());
	TDrawSyncManager::smInstance->setCallback(3, 0x92, 0xA5,
	                                          &gpPollution->getCounterObj());
	TDrawSyncManager::smInstance->setCallback(4, 0x7C, 0x7C, gpMarioOriginal);

	SMSGetMSound()->setCameraInfo(&gpCamera->unk124, gpCamera->unk13C,
	                              gpCamera->unk1EC, 0);

	unk258 = MSStage::init(getCurrentStage(), getCurrentScenario());

	JDrama::TGraphics graphics;
	graphics.unk0 = 0;
	mPerformListDrawInit->perform(CUE_ALL, &graphics);
	mPerformListPollutionCountObj->perform(CUE_ALL, &graphics);
	GXSetDrawDone();
	GXWaitDrawDone();

	TMapEventSinkInPollution* sinkInPollutionEvent;

	sinkInPollutionEvent = static_cast<TMapEventSinkInPollution*>(
	    JDrama::TNameRefGen::search("イベント（地形沈む）"));

	if (!sinkInPollutionEvent) {
		sinkInPollutionEvent = static_cast<TMapEventSinkInPollution*>(
		    JDrama::TNameRefGen::search("イベント（地形沈む再汚染）"));
		if (!sinkInPollutionEvent) {
			sinkInPollutionEvent = static_cast<TMapEventSinkInPollution*>(
			    JDrama::TNameRefGen::search("イベント（地形沈むビアンコ）"));
		}
	}

	if (sinkInPollutionEvent)
		sinkInPollutionEvent->initBuriedBuilding();
}

TMarDirector::~TMarDirector()
{
	SMSGetMSound()->exitStage();
	const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
	if (curArea.getStage() == 15) {
		if (JKRMemArchive* arch
		    = (JKRMemArchive*)JKRFileLoader::getVolume("option"))
			arch->unmountFixed();
	}

	if (JKRMemArchive* arch
	    = (JKRMemArchive*)JKRFileLoader::getVolume("game_6"))
		arch->unmountFixed();

	if (JKRMemArchive* arch = (JKRMemArchive*)JKRFileLoader::getVolume("guide"))
		arch->unmountFixed();

	if (JKRMemArchive* arch = (JKRMemArchive*)JKRFileLoader::getVolume("yoshi"))
		arch->unmountFixed();

	if (JKRMemArchive* arch = (JKRMemArchive*)JKRFileLoader::getVolume("scene"))
		arch->unmountFixed();

	mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_NO_B);
	if (mStage == 1 || (mStage == 0 && mScenario == 0)) {
		THPPlayerStop();
		THPPlayerClose();
		THPPlayerQuit();
	}

	TDrawSyncManager::smInstance->setCallback(1, 0, 0, nullptr);
	TDrawSyncManager::smInstance->setCallback(2, 0, 0, nullptr);
	TDrawSyncManager::smInstance->setCallback(3, 0, 0, nullptr);
	TDrawSyncManager::smInstance->setCallback(4, 0, 0, nullptr);
	gpEmitterManager4D2           = nullptr;
	JDrama::TNameRefGen::instance = nullptr;
	gpMarDirector                 = nullptr;
}
