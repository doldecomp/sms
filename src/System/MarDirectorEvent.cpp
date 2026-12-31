#include <System/MarDirector.hpp>
#include <GC2D/CardSave.hpp>
#include <System/TalkCursor.hpp>
#include <System/MarioGamePad.hpp>
#include <System/FlagManager.hpp>
#include <System/Application.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <MoveBG/Item.hpp>
#include <NPC/NpcBase.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/Mario.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

const char* cCameraBckNameShineGetInside
    = "/common/camera/camera_demo_shine_get_inside";
const char* cCameraBckNameShineGetOutside
    = "/common/camera/camera_demo_shine_get_outside";
const char* cCameraBckNameGate = "/common/camera/camera_demo_gate_in";

void TMarDirector::entryNPC(TBaseNPC* npc) { mNPCList.push_back(npc); }

void isNearMapObj(const JDrama::TActor&, const char*, f32) { }

void is3BarrelNear(const TBaseNPC&) { }

void TMarDirector::getTalkMsgID(TBaseNPC*) { }

void TMarDirector::updateFlag(TBaseNPC*, u32, u32) { }

TBaseNPC* TMarDirector::findNearestTalkNPC()
{
	TBaseNPC* result = nullptr;
	if (gpMarioOriginal->mStatus == MARIO_STATUS_WAIT) {
		f32 bestDist                   = 5000000.0f;
		JGeometry::TVec3<f32> marioPos = SMS_GetMarioPos();
		JGadget::TVector_pointer<TBaseNPC*>::iterator it;

		for (it = mNPCList.begin(); it != mNPCList.end(); ++it) {
			TBaseNPC* npc = *it;
			if (npc->checkLiveFlag(TBaseNPC::LIVE_FLAG_CAN_BE_TAKEN)
			    || !npc->checkLiveFlag(TBaseNPC::LIVE_FLAG_TALKABLE))
				continue;

			f32 dist = (npc->mPosition.x - marioPos.x)
			               * (npc->mPosition.x - marioPos.x)
			           + (npc->mPosition.y - marioPos.y)
			                 * (npc->mPosition.y - marioPos.y)
			           + (npc->mPosition.z - marioPos.z)
			                 * (npc->mPosition.z - marioPos.z);
			if (dist < bestDist) {
				bestDist = dist;
				result   = npc;
			}
		}
	}
	return result;
}

TBaseNPC* TMarDirector::findNearestTakeNPC()
{
	TBaseNPC* result = nullptr;
	JGadget::TVector_pointer<TBaseNPC*>::iterator it;

	for (it = mNPCList.begin(); it != mNPCList.end(); ++it) {
		TBaseNPC* npc = *it;

		if (npc->isNowCanTaken() && gpMarioOriginal->isTakeSituation(npc))
			result = npc;
	}
	return result;
}

void TMarDirector::movement_game()
{
	unk84->associateNPC(nullptr);
	switch (mGameMode) {
	case GAME_MODE_NORMAL:
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_TALK_NPC);
		if (gpMarioOriginal->isHolding() || gpCamera->isLButtonCamera())
			break;

		if (!gpCamera->isDemoCamera()) {
			if (TBaseNPC* takeNpc = findNearestTakeNPC()) {
				unk84->associateNPC(takeNpc);
			} else {
				TBaseNPC* talkNpc = findNearestTalkNPC();
				if (talkNpc != nullptr) {
					mTalkingNPC = talkNpc;
					unk84->associateNPC(talkNpc);
					mGamePads[0]->getFlags().on(
					    TMarioGamePad::PAD_FLAG_TALK_NPC);
					mTalkFlags |= TALK_FLAG_NPC_NEAR_THIS_FRAME;
					if ((mTalkFlags & TALK_FLAG_NPC_NEAR_LAST_FRAME)
					    && (mGamePads[0]->checkFrameMeaning(
					        TMarioGamePad::MEANING_TALK_B)))
						mNextGameMode = GAME_MODE_TALK_START;
				}
			}
		}
		break;
	}
}

void TMarDirector::fireGetBlueCoin(TCoin* coin)
{
	if (!coin)
		return;

	u8 stage = SMSGetApplication()->getCurrArea().getStage();
	TFlagManager::getInstance()->setBlueCoinFlag(stage, coin->getEventId());
	onFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING);
	unk261 = TCardSave::PURPOSE_BLUE_COIN_GET;
	SMSGetMSound()->startSoundActor(MSD_SE_SY_BLUE_COIN_GET, &coin->mPosition,
	                                0, nullptr, 0, 4);
}

void TMarDirector::fireGetNozzle(TItemNozzle* nozzle)
{
	if (!nozzle)
		return;

	u8 stage = SMSGetApplication()->getCurrArea().getStage();
	if (nozzle->isActorType(ACTOR_TYPE_ROCKET_NOZZLE_ITEM)
	    && !TFlagManager::getInstance()->getNozzleRight(stage, 0)) {
		TFlagManager::getInstance()->setNozzleRight(stage, 0);
		onFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING);
		unk261 = TCardSave::PURPOSE_ROCKET_NOZZLE_GET;
	} else if (nozzle->isActorType(ACTOR_TYPE_BACK_NOZZLE_ITEM)
	           && !TFlagManager::getInstance()->getNozzleRight(stage, 1)) {
		TFlagManager::getInstance()->setNozzleRight(stage, 1);
		onFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING);
		unk261 = TCardSave::PURPOSE_TURBO_NOZZLE_GET;
	}
}

void TMarDirector::fireGetStar(TShine* shine)
{
	unk25C = shine;
	onFlag(DIRECTOR_FLAG_SHINE_GET_PENDING);
#if !defined(VERSION_GMSJ01) && !defined(VERSION_GMSE01)
	if (TFlagManager::getInstance()->getShineFlag(unk25C->getEventId()))
		onDemoFlag(DEMO_FLAG_SHINE_ALREADY_COLLECTED);
#endif
	const JGeometry::TVec3<f32>& v = shine->getInitialRotation();
	fireStartDemoCamera(!shine->mIsInside ? cCameraBckNameShineGetOutside
	                                      : cCameraBckNameShineGetInside,
	                    &gpMarioOriginal->mPosition, -1, v.y, false, nullptr, 0,
	                    nullptr, JDrama::TFlagT<u16>(0));
}

void TMarDirector::fireRideYoshi(TYoshi* yoshi)
{
	if (!yoshi)
		return;

	if (SMSGetApplication()->getCurrArea().getStage() == 1
	    && !TFlagManager::getInstance()->getBool(MSF_YOSHI_UNLOCKED)) {
		TFlagManager::getInstance()->setBool(true, MSF_YOSHI_UNLOCKED);
		onFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING);
		unk261 = TCardSave::PURPOSE_YOSHI_UNLOCKED;
	}
}

void TMarDirector::fireDefeatEnemy(TSpineEnemy*) { }

void TMarDirector::fireDemoMovie(u32, TLiveActor*) { }

void TMarDirector::movement()
{
	switch (mState) {
	case STATE_UNK4:
		movement_game();
		break;
	}
}

void TMarDirector::setNextStage(u16 stage, JDrama::TActor* gate_demo_actor)
{
	if (checkFlag(DIRECTOR_FLAG_STAGE_TRANSITION_PENDING))
		return;

	TGameSequence local;
	if (stage >= 0x100) {
		local.mStage    = (stage >> 8) - 1;
		local.mScenario = stage & 0xFF;
	} else {
		local.mStage    = stage;
		local.mScenario = 0xff;
	}
	SMSGetApplication()->setNextArea(local);

	const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
	if (gate_demo_actor) {
		onFlag(DIRECTOR_FLAG_ACTOR_DEMO_STAGE_TRANSITION_PENDING);
		mGateDemoActor = gate_demo_actor;
	} else {
		if ((curArea.getStage() == 1 && local.getStage() == 5)
		    || (curArea.getStage() == 1 && local.getStage() == 6)
		    || (curArea.getStage() == 1 && local.getStage() == 8))
			onFlag(DIRECTOR_FLAG_GATE_DEMO_STAGE_TRANSITION_PENDING);
		else
			onFlag(DIRECTOR_FLAG_STAGE_TRANSITION_PENDING);
	}

	switch (local.getStage()) {
	case 0x37:
		onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
		SMSGetApplication()->setMovie(6);
		break;
	}
}

void TMarDirector::fireStageEvent(TMapObjBase*) { }

void TMarDirector::fireStartDemoCamera(
    const char* param_1, const JGeometry::TVec3<f32>* param_2, s32 param_3,
    f32 param_4, bool param_5, s32 (*param_6)(uintptr_t, u32),
    uintptr_t param_7, JDrama::TActor* param_8, JDrama::TFlagT<u16> param_9)
{
	s32 used = (mDemoQueueTail - mDemoQueueHead) & 7;
	if (used >= 7)
		return;

	onFlag(DIRECTOR_FLAG_DEMO_PENDING);
	mDemoQueue[mDemoQueueTail].unk0  = param_1;
	mDemoQueue[mDemoQueueTail].unk4  = param_2;
	mDemoQueue[mDemoQueueTail].unk8  = param_3;
	mDemoQueue[mDemoQueueTail].unkC  = param_4;
	mDemoQueue[mDemoQueueTail].unk10 = param_5;
	mDemoQueue[mDemoQueueTail].unk14 = param_6;
	mDemoQueue[mDemoQueueTail].unk18 = param_7;
	mDemoQueue[mDemoQueueTail].unk1C = param_8;
	mDemoQueue[mDemoQueueTail].unk20 = param_9;

	mDemoQueueTail += 1;
	mDemoQueueTail &= 7;
}

void TMarDirector::fireEndDemoCamera()
{
	onFlag(DIRECTOR_FLAG_END_DEMO_PENDING);
}

void TMarDirector::fireStreamingMovie(u8 param_1)
{
	switch (param_1) {
	case 0:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0x1, nullptr);
			TFlagManager::getInstance()->setBool(
			    true, MSF_BOWSER_BOAT_CUTSCENE_TRIGGERED);
			TFlagManager::getInstance()->setBool(
			    true, MSF_PEACH_KIDNAP_FMV_WATCHED_SINCE_RESET);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 10:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0x3B, nullptr);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 7:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0xE06, nullptr);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 8:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0xE07, nullptr);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 11:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0x3C, nullptr);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 2:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0x101, nullptr);
			SMSGetApplication()->setMovie(param_1);
		}
		break;

	case 12:
	default:
		if (!checkFlag(DIRECTOR_FLAG_MOVIE_PENDING)) {
			onFlag(DIRECTOR_FLAG_MOVIE_PENDING);
			setNextStage(0xF, nullptr);
			SMSGetApplication()->setMovie((u8)param_1);
		}
		break;
	}
}
