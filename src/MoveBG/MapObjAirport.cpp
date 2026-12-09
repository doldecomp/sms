#include <MoveBG/MapObjAirport.hpp>
#include <MoveBG/ItemManager.hpp>
#include <Map/PollutionManager.hpp>
#include <Enemy/GateKeeper.hpp>
#include <Camera/CameraShake.hpp>
#include <System/MarDirector.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#if !defined(VERSION_GMSJ01)
#include <MSound/MSound.hpp>
#include <MSound/SoundEffects.hpp>
#endif

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <M3DUtil/MActorAnm.hpp>

void TAirportPool::appear() { }

TAirportPool::TAirportPool(const char* name)
    : TPool(name)
{
}

void TAirportSwitch::breaking()
{
	if (animIsFinished())
		unk148->appear();
}

void TAirportSwitch::loadAfter()
{
	TMapObjGeneral::loadAfter();
	unk148 = static_cast<TAirportPool*>(
	    JDrama::TNameRefGen::search("AirportPool"));
}

TAirportSwitch::TAirportSwitch(const char* name)
    : TMapObjGeneral(name)
    , unk148(nullptr)
{
}

void TAirportEventSink::finishControl()
{
	gpPollution->getCounterLayer().pushJointObjStampTask(
	    0, 0, getPollutionObj(mRaisingBuildingIdx));
	gpItemManager->makeShineAppearWithDemoOffset(
	    "シャイン（落書き用）", "落書きシャインカメラ", 0.0f, 0.0f, 0.0f);
	gpPollution->offLayer(0);

	TMapEventSinkInPollutionReset::finishControl();
}

bool TAirportEventSink::control()
{
	if (mDemoTimer == mDemoDuration - 300)
		gpPollution->offLayer(0);

	if (mDemoTimer > mRiseEndDelay)
		gpCameraShake->keepShake(CAM_SHAKE_MODE_UNK5, 0.1);

	return TMapEventSinkInPollutionReset::control();
}

// TODO: this is all fake, need to analyze a bunch of similar functions together
// and figure out the real inlines
inline TPollutionManager* getPollution() { return gpPollution; }

bool TAirportEventSink::watch()
{
	if (!mIsBuildingRecovered[0] && unk6C->checkLiveFlag(LIVE_FLAG_DEAD)) {
		mRaisingBuildingIdx    = 0;
		TMarDirector* director = SMSGetMarDirector();

		director->fireStartDemoCamera("空港坂上げカメラ", &unk6C->mPosition, -1,
		                              0.0f, true, nullptr, 0, nullptr,
		                              JDrama::TFlagT<u16>(0));
		getPollution()->getLayer(0)->startDecay();
#if !defined(VERSION_GMSJ01)
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_CLEAR_SIGN_BIG, 0, nullptr,
		                                   0);
#endif
		return true;
	}

	return false;
}

void TAirportEventSink::loadAfter()
{
	TMapEventSinkInPollutionReset::loadAfter();

	unk6C = static_cast<TGateKeeperBase*>(
	    JDrama::TNameRefGen::search("ゲートキーパー（ビアンコ）"));
	mDemoDuration      = 720;
	mRiseStartDelay    = 480;
	mRiseEndDelay      = 60;
	mSinkDepthOverride = 200.0f;
}

TAirportEventSink::TAirportEventSink(const char* name)
    : TMapEventSinkInPollutionReset(name)
    , unk64(0)
    , unk68(360)
{
}
