#include <NPC/NpcEvent.hpp>
#include <stdio.h>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <System/MarDirector.hpp>
#include <System/FlagManager.hpp>
#include <Strategic/Spine.hpp>
#include <MoveBG/ItemManager.hpp>
#include <MoveBG/MapObjHide.hpp>
#include <MSound/MSound.hpp>
#include <NPC/NpcBase.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/Mario.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

extern const TNerveBase<TLiveActor>* NerveGetByIndex(int index);

int TNpcEvent::mDownSunflowerNum = 0;

static void IsNpcFlagOn_(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num,
                         u32 flag)
{
	interp->verifyArgNum(1, &arg_num);
	TBaseNPC* npc = (TBaseNPC*)interp->pop().getDataInt();
	int result    = 0;
	if (npc->checkLiveFlag(flag))
		result = 1;
	interp->push(result);
}

static void CheckNerve4Npc_(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num,
                            bool param_3)
{
	interp->verifyArgNum(2, &arg_num);
	int nerveId                         = interp->pop().getDataInt();
	TBaseNPC* npc                       = (TBaseNPC*)interp->pop().getDataInt();
	int result                          = 0;
	const TNerveBase<TLiveActor>* nerve = NerveGetByIndex(nerveId);
	if (param_3) {
		if (npc->getLatestNerve() == nerve)
			result = 1;
	} else {
		if (npc->getCurrentNerve() == nerve)
			result = 1;
	}
	interp->push(result);
}

static void evGetAddressFromViewObjName(TSpcTypedInterp<TEventWatcher>* interp,
                                        u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	const char* name = interp->pop().getDataString();
	interp->push((int)JDrama::TNameRefGen::search(name));
}

static void evCheckCurNerve4Npc(TSpcTypedInterp<TEventWatcher>* interp,
                                u32 arg_num)
{
	CheckNerve4Npc_(interp, arg_num, false);
}

static void evCheckLatestNerve4Npc(TSpcTypedInterp<TEventWatcher>* interp,
                                   u32 arg_num)
{
	CheckNerve4Npc_(interp, arg_num, true);
}

static void evIsNpcSinkBottom(TSpcTypedInterp<TEventWatcher>* interp,
                              u32 arg_num)
{
	IsNpcFlagOn_(interp, arg_num, TBaseNPC::LIVE_FLAG_SINK_BOTTOM);
}

static void evIsGameModeNormal(TSpcTypedInterp<TEventWatcher>* interp,
                               u32 arg_num)
{
	interp->verifyArgNum(0, &arg_num);
	int result = 0;
	if (SMSGetMarDirector()->getGameMode() == TMarDirector::GAME_MODE_NORMAL)
		result = 1;
	interp->push(result);
}

static void ev__ForceStartTalk(TSpcTypedInterp<TEventWatcher>* interp,
                               u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);

	int result = 0;

	if (!SMSGetMarDirector()->isTalkOrDemoModeNow()
	    && SMS_IsMarioTouchGround4cm()
	    && !gpMarioOriginal->checkStatusType(MARIO_STATUS_FLAG_JUMPING)) {
		TBaseNPC* npc = (TBaseNPC*)interp->pop().getDataInt();
		SMSGetMarDirector()->setTalkingNPC(npc);
		SMSGetMarDirector()->setNextGameMode(
		    TMarDirector::GAME_MODE_TALK_START);

		result = 1;
	} else {
		interp->pop();
	}

	interp->push(result);
}

static void ev__ForceStartTalkExceptNpc(TSpcTypedInterp<TEventWatcher>* interp,
                                        u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	int result = 0;

	// The argument is read, but the talk always uses the dummy NPC.
	TSpcSlice arg = interp->pop();
	int value     = arg.getDataInt();

	if (!SMSGetMarDirector()->isTalkOrDemoModeNow()
	    && SMS_IsMarioTouchGround4cm()
	    && !gpMarioOriginal->checkStatusType(MARIO_STATUS_FLAG_JUMPING)) {

		TBaseNPC* dummyNpc = static_cast<TBaseNPC*>(
		    JDrama::TNameRefGen::search("ダミーＮＰＣ"));

		if (dummyNpc) {
			SMSGetMarDirector()->setTalkingNPC(dummyNpc);
			SMSGetMarDirector()->setNextGameMode(
			    TMarDirector::GAME_MODE_TALK_START);

			result = 1;
		}
	}
	interp->push(result);
}

static void evConnectDummyNpc(TSpcTypedInterp<TEventWatcher>* interp,
                              u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);

	int result = 0;

	TBaseNPC* dummyNpc
	    = static_cast<TBaseNPC*>(JDrama::TNameRefGen::search("ダミーＮＰＣ"));
	if (dummyNpc != nullptr) {
		const JDrama::TActor* actor
		    = (const JDrama::TActor*)interp->pop().getDataInt();
		dummyNpc->setDummyConnectActor(actor);
		result = 1;
	} else {
		interp->pop();
	}

	interp->push(result);
}

static void evOnTalkToDummyNpc(TSpcTypedInterp<TEventWatcher>* interp,
                               u32 arg_num)
{
	interp->verifyArgNum(0, &arg_num);
	TBaseNPC* dummyNpc
	    = static_cast<TBaseNPC*>(JDrama::TNameRefGen::search("ダミーＮＰＣ"));
	if (dummyNpc != nullptr) {
		dummyNpc->offLiveFlag(LIVE_FLAG_DEAD);
		dummyNpc->offLiveFlag(TBaseNPC::LIVE_FLAG_TALK_REQUESTED);
		dummyNpc->mTalkForbidCount = 120;
	}

	interp->push();
}

static void evSetNpcBalloonMessage(TSpcTypedInterp<TEventWatcher>* interp,
                                   u32 arg_num)
{
	interp->verifyArgNum(3, &arg_num);
	int fVar1     = interp->pop().getDataInt();
	int fVar2     = interp->pop().getDataInt();
	TBaseNPC* npc = (TBaseNPC*)interp->pop().getDataInt();
	npc->setBalloonMessage(fVar2, fVar1);
	interp->push();
}

static void evSetNpcTalkForbidCount(TSpcTypedInterp<TEventWatcher>* interp,
                                    u32 arg_num)
{
	interp->verifyArgNum(2, &arg_num);
	u16 count             = interp->pop().getDataInt();
	TBaseNPC* npc         = (TBaseNPC*)interp->pop().getDataInt();
	npc->mTalkForbidCount = count;
	interp->push();
}

static void evNpcDanceOn(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	TBaseNPC* npc = (TBaseNPC*)interp->pop().getDataInt();
	npc->npcDanceIn();
	interp->push();
}

static void evNpcDanceOffHappyOn(TSpcTypedInterp<TEventWatcher>* interp,
                                 u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	TBaseNPC* npc = (TBaseNPC*)interp->pop().getDataInt();
	npc->offActionFlag(TBaseNPC::NPC_ACTION_DANCE);
	npc->npcHappyIn(2);
	interp->push();
}

static void evResetFruitNum(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	TFruitBasketEvent* basket = (TFruitBasketEvent*)interp->pop().getDataInt();
	basket->reset();
	interp->push();
}

static void evGetFruitNum(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num)
{
	interp->verifyArgNum(2, &arg_num);
	s32 fruitType             = interp->pop().getDataInt();
	TFruitBasketEvent* basket = (TFruitBasketEvent*)interp->pop().getDataInt();

	int fruitIdx = 0;
	switch (fruitType) {
	case 0:
		fruitIdx = 0;
		break;

	case 1:
		fruitIdx = 4;
		break;

	case 2:
		fruitIdx = 3;
		break;

	case 3:
		fruitIdx = 1;
		break;
	}

	int num = basket->getFruitNum(fruitIdx);
	interp->push(num);
}

static void evSetFruitType(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num)
{
	interp->verifyArgNum(3, &arg_num);
	s32 enabled               = interp->pop().getDataInt();
	s32 fruitType             = interp->pop().getDataInt();
	TFruitBasketEvent* basket = (TFruitBasketEvent*)interp->pop().getDataInt();

	if (enabled != 0) {
		u32 actorType;
		switch (fruitType) {
		case 0:
			actorType = ACTOR_TYPE_FRUIT_BANANA;
			break;

		case 1:
			actorType = ACTOR_TYPE_FRUIT_COCONUT;
			break;

		case 2:
			actorType = ACTOR_TYPE_FRUIT_PINE;
			break;

		case 3:
			actorType = ACTOR_TYPE_FRUIT_DURIAN;
			break;
		}
		basket->unk150 = actorType;
	} else {
		basket->unk150 = 0;
	}
	interp->push();
}

static void evFireStartDemoCamera(TSpcTypedInterp<TEventWatcher>* interp,
                                  u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	const char* cameraName = interp->pop().getDataString();
	SMSGetMarDirector()->fireStartDemoCamera(cameraName, nullptr, -1, 0.0f,
	                                         true, nullptr, 0, nullptr,
	                                         JDrama::TFlagT<u16>(0));
	interp->push();
}

static void evIsDemoMode(TSpcTypedInterp<TEventWatcher>* interp, u32 arg_num)
{
	interp->verifyArgNum(0, &arg_num);
	int result = 0;
	if (SMSGetMarDirector()->isDemoModeNow())
		result = 1;
	interp->push(result);
}

static void evCheckMonteClear(TSpcTypedInterp<TEventWatcher>* interp,
                              u32 arg_num)
{
	interp->verifyArgNum(1, &arg_num);
	int fVar1 = interp->pop().getDataInt();

	char buffer[32];
	snprintf(buffer, 32, "モンテ%d", fVar1);
	TBaseNPC* npc = static_cast<TBaseNPC*>(JDrama::TNameRefGen::search(buffer));

	int b;
	if (!npc->checkLiveFlag(TBaseNPC::LIVE_FLAG_SINKING) && npc->isClean())
		b = true;
	else
		b = false;

	interp->push(b);
}

void TNpcEvent::initNpcBuiltin(TSpcTypedBinary<TEventWatcher>* param_1)
{
	// clang-format off
  param_1->bindSystemDataToSymbol("getAddressFromViewObjName", (u32)&evGetAddressFromViewObjName);
  param_1->bindSystemDataToSymbol("checkCurNerve4Npc", (u32)&evCheckCurNerve4Npc);
  param_1->bindSystemDataToSymbol("checkLatestNerve4Npc", (u32)&evCheckLatestNerve4Npc);
  param_1->bindSystemDataToSymbol("isNpcSinkBottom", (u32)&evIsNpcSinkBottom);
  param_1->bindSystemDataToSymbol("isGameModeNormal", (u32)&evIsGameModeNormal);
  param_1->bindSystemDataToSymbol("__forceStartTalk", (u32)&ev__ForceStartTalk);
  param_1->bindSystemDataToSymbol("__forceStartTalkExceptNpc", (u32)&ev__ForceStartTalkExceptNpc);
  param_1->bindSystemDataToSymbol("connectDummyNpc", (u32)&evConnectDummyNpc);
  param_1->bindSystemDataToSymbol("onTalkToDummyNpc", (u32)&evOnTalkToDummyNpc);
  param_1->bindSystemDataToSymbol("setNpcBalloonMessage", (u32)&evSetNpcBalloonMessage);
  param_1->bindSystemDataToSymbol("setNpcTalkForbidCount", (u32)&evSetNpcTalkForbidCount);
  param_1->bindSystemDataToSymbol("npcDanceOn", (u32)&evNpcDanceOn);
  param_1->bindSystemDataToSymbol("npcDanceOffHappyOn", (u32)&evNpcDanceOffHappyOn);
  param_1->bindSystemDataToSymbol("resetFruitNum", (u32)&evResetFruitNum);
  param_1->bindSystemDataToSymbol("getFruitNum", (u32)&evGetFruitNum);
  param_1->bindSystemDataToSymbol("setFruitType", (u32)&evSetFruitType);
  param_1->bindSystemDataToSymbol("fireStartDemoCamera", (u32)&evFireStartDemoCamera);
  param_1->bindSystemDataToSymbol("isDemoMode", (u32)&evIsDemoMode);
  param_1->bindSystemDataToSymbol("checkMonteClear", (u32)&evCheckMonteClear);
	// clang-format on
}

void TNpcEvent::initDownSunflowerNum()
{
	if (TFlagManager::getInstance()->getBool(MSF_SUNFLOWERS_LEFT_TO_RESCUE))
		mDownSunflowerNum = 5;
	else
		mDownSunflowerNum = 0;
}

static s32 ReviveSunflowerCallBack(uintptr_t param_1, u32 param_2)
{
	if (param_2 == 0) {
		TBaseNPC* sunflower = (TBaseNPC*)param_1;
		sunflower->sunflowerReviveIn();
		u32 sound = MSD_SE_NPC_MONTE_C_CLEANUP;
		if (TNpcEvent::mDownSunflowerNum == 0)
			sound = MSD_SE_SY_PROBLEM_SOLVED;
		if (SMSGetMSound()->gateCheck(sound))
			MSoundSESystem::MSoundSE::startSoundNpcActor(
			    sound, &sunflower->mPosition, 0, nullptr, 0, 4);
	}

	return 1;
}

void TNpcEvent::reviveOneSunflower()
{
	if (mDownSunflowerNum > 0) {
		static const char* sCameraNames[] = {
			"ひまわりカメラ0", "ひまわりカメラ1", "ひまわりカメラ2",
			"ひまわりカメラ3", "ひまわりカメラ4",
		};

		static const char* sViewObjName = "ひまわり";

		int idx = 5 - mDownSunflowerNum;
		char buffer[0x40];
		snprintf(buffer, sizeof(buffer), "%s%d", sViewObjName, idx);
		JDrama::TNameRef* ref = JDrama::TNameRefGen::search(buffer);
		--mDownSunflowerNum;

		TBaseNPC* npc                         = static_cast<TBaseNPC*>(ref);
		const JGeometry::TVec3<f32>* position = &npc->unk1B8;
		SMSGetMarDirector()->fireStartDemoCamera(
		    sCameraNames[idx], position, -1, 0.0f, true,
		    &ReviveSunflowerCallBack, (uintptr_t)npc, nullptr,
		    JDrama::TFlagT<u16>());

		if (mDownSunflowerNum == 0) {
			gpItemManager->makeShineAppearWithDemo(
			    "ひまわり用シャイン", "ひまわりシャインカメラ", position->x,
			    position->y + 500.0f, position->z);
			TFlagManager::getInstance()->setBool(false,
			                                     MSF_SUNFLOWERS_LEFT_TO_RESCUE);
		}
	}
}
