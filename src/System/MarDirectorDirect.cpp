#include <System/MarDirector.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JDrama/JDRCamera.hpp>
#include <System/Application.hpp>
#include <System/MSoundMainSide.hpp>
#include <System/MarioGamePad.hpp>
#include <System/PerformList.hpp>
#include <System/StageUtil.hpp>
#include <System/FlagManager.hpp>
#include <System/CardManager.hpp>
#include <Player/Mario.hpp>
#include <Player/WaterGun.hpp>
#include <Strategic/ObjHitCheck.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <THPPlayer/THPPlayer.h>
#include <GC2D/GCConsole2.hpp>
#include <GC2D/ConsoleStr.hpp>
#include <GC2D/ScrnFader.hpp>
#include <GC2D/PauseMenu2.hpp>
#include <GC2D/CardSave.hpp>
#include <GC2D/Guide.hpp>
#include <GC2D/SunGlass.hpp>
#include <GC2D/Talk2D2.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/MarioPositionObj.hpp>
#include <MoveBG/Item.hpp>
#include <MoveBG/MapObjDolpic.hpp>
#include <NPC/NpcBase.hpp>
#include <dolphin/gx.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <Map/MapCollisionEntry.hpp>

extern OSThread gSetupThread;

int TMarDirector::direct()
{
	int dt = 600 / (int)SMSGetVSyncTimesPerSec();

	if (!mSetupDone) {
		if (!OSIsThreadTerminated(&gSetupThread))
			return 0;

		void* local_40;
		OSJoinThread(&gSetupThread, &local_40);
		if (local_40)
			return 4;

		setupObjects();
		mSetupDone = true;
	}

	u32 desiredAppState = TApplication::APP_STATE_DEFAULT;

	JDrama::TGraphics local_140;

	u8 prevSeGateMask = SMSGetMSound()->getSeGateMask();
	mPendingSimulationTime += dt;

	int i = 0;
	for (;;) {
		if (!checkFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK)) {
			++i;
			if (i == 1)
				onFlag(DIRECTOR_FLAG_FIRST_SIMULATION_TICK);
			mPendingSimulationTime -= 5;
			if (mPendingSimulationTime < 5)
				onFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK);

			// inline?
			u32 blacklistedCues = 0;
			u8 seGateMask       = prevSeGateMask;
			if (checkFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK)) {
				if (unk258)
					unk258->stageLoop();
			} else {
				blacklistedCues |= CUE_CALC_ANIM;
				seGateMask &= ~MSSeGate_Continuous;
			}
			SMSGetMSound()->mSeGateMask = seGateMask;

			switch (mState) {
			case STATE_PAUSE_MENU:
			case STATE_CARD_SAVE:
			case STATE_UNK12:
				blacklistedCues |= CUE_CALC_ANIM;
				blacklistedCues |= CUE_MOVE;
				break;

			case STATE_GUIDE:
				blacklistedCues |= CUE_CALC_ANIM;
				blacklistedCues |= CUE_MOVE;
				break;
			}

			if (!(blacklistedCues & CUE_MOVE))
				++mMoveTickCount;
			++mTickCount;
			if (checkFlag(DIRECTOR_FLAG_FIRST_SIMULATION_TICK)) {
				if (mState == STATE_UNK4 || mState == STATE_UNK7)
					SMSRumbleMgr->update();
			} else {
				for (int i = 0; i < 4; ++i) {
					TMarioGamePad* pad = mGamePads[i];
					pad->resetButtons();

					mGamePads[i]->updateMeaning();
					mGamePads[i]->getFlags().off(TMarioGamePad::PAD_FLAG_0x40);
				}
			}

			local_140.unk0 = getSimulationTickFlags().get();

			// inline
			bool bVar1 = true;
			if ((mMoveTickCount & 1) || (mMoveTickCount & 2))
				bVar1 = false;

			if (bVar1)
				gpObjHitCheck->checkActorsHit();
			else
				gpObjHitCheck->clearHitNum();

			u32 movementCue = ~blacklistedCues;
			if (mMoveTickCount & 1)
				movementCue &= ~CUE_MOVEMENT_GATE_A;
			if (mMoveTickCount & 2)
				movementCue &= ~CUE_MOVEMENT_GATE_B;
			if (checkDemoFlag(DEMO_FLAG_SHINE_GET_STOP_THE_WORLD))
				mPerformListShineMovement->perform(movementCue, &local_140);
			else
				mPerformListMovement->perform(movementCue, &local_140);

			u32 someCue = 0;
			if (!checkFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK))
				someCue |= CUE_CALC_ANIM;
			u32 consoleCue = ~someCue;
			mPerformListConsole->perform(consoleCue, &local_140);
			movement();
			if (!(blacklistedCues & CUE_CALC_ANIM)) {
				if (checkDemoFlag(DEMO_FLAG_SHINE_GET_STOP_THE_WORLD))
					mPerformListShineCalcAnim->perform(~blacklistedCues,
					                                   &local_140);
				else
					mPerformListCalcAnim->perform(~blacklistedCues, &local_140);
			}

			if (checkFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK)) {
				local_140.unk0 = 0;
				mPerformListPreEntry->perform(CUE_ALL, &local_140);
				break;
			}
		} else {
			local_140.unk0 = 0;
			mPerformListDrawInit->perform(CUE_ALL, &local_140);
			mPerformListPollutionCountObj->perform(CUE_ALL, &local_140);
			mPerformListPollutionCountLayer->perform(CUE_ALL, &local_140);
			mPerformListGX->perform(CUE_ALL, &local_140);
			if ((gpSilhouetteManager->mSilhouetteAlpha > 0.0f ? true : false)
			    || gpCamera->unk2C8 != -1) {
				mPerformListSilhouette->perform(CUE_ALL, &local_140);
			}
			mPerformListGXPost->perform(CUE_ALL, &local_140);
			GXInvalidateTexAll();
		}
		desiredAppState = changeState();
		offFlag(DIRECTOR_FLAG_LAST_SIMULATION_TICK
		        | DIRECTOR_FLAG_FIRST_SIMULATION_TICK);
	}

	SMSGetMSound()->mSeGateMask = prevSeGateMask;
	return desiredAppState;
}

static void decideNextStage()
{
	const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
	TGameSequence local_3C;

	switch (SMS_getShineStage(curArea.getStage())) {
	case 0:
		local_3C.set(1, 0xff, JDrama::TFlagT<u16>());
		break;
	case 1:
	case 2:
	default:
		local_3C.set(1, 0xff, JDrama::TFlagT<u16>());
		break;
	}
	SMSGetApplication()->setNextArea(local_3C);
}

static void decideNextStageOfMiss()
{
	const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
	if (SMS_isExMap() || curArea.getStage() == 0 || curArea.getStage() == 60)
		SMSGetApplication()->getNextArea().set(curArea.getStage(), 0, 0);
	else
		decideNextStage();
}

static bool checkDefeatShadowMarioAll()
{
	static u8 stages[] = { 0x6, 0x10, 0x1A, 0x24, 0x2E, 0x38, 0x42 };

	for (int i = 0; i < 7; ++i)
		if (!TFlagManager::getInstance()->getShineFlag(stages[i]))
			return false;

	return true;
}

static int decideNextScenario(u8 param_1)
{
	int result = 0;
	switch (param_1) {
	case 1:
		if (TFlagManager::getInstance()->getBool(MSF_CORONA_VISITED)) {
			result = 2;
		} else if (checkDefeatShadowMarioAll()) {
			result = 9;
		} else if (TFlagManager::getInstance()->getBool(
		               MSF_BOWSER_BOAT_CUTSCENE_TRIGGERED)) {
			result = 8;
		} else if (TFlagManager::getInstance()->getBool(
		               MSF_M_PAINTED_ON_BOATHOUSE)
		           && TFlagManager::getInstance()->getBool(
		               MSF_M_PAINTED_ON_LIGHTHOUSE)) {
			if (TFlagManager::getInstance()->getFlag(MSF_SHINE_COUNT) >= 10)
				result = 7;
			else
				result = 6;
		} else if (TFlagManager::getInstance()->getBool(
		               MSF_M_PAINTED_ON_STATUE)) {
			result = 5;
		} else if (TFlagManager::getInstance()->getBool(
		               MSF_BIANCO_POLLUTED_PIRANHA_DEFEATED)) {
			result = 1;
		} else {
			result = 0;
		}
		break;
	}
	return result;
}

int TMarDirector::changeState()
{
	int desiredAppState = TApplication::APP_STATE_DEFAULT;
	u8 nextState        = mState;
	switch (mState) {
	case STATE_UNK0:
		switch (SMSGetApplication()->getCurrArea().getStage()) {
		case 0xf:
			nextState = STATE_UNK4;
			onTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
			break;

		case 0x2:
		case 0x3:
		case 0x4:
		case 0x5:
		case 0x6:
		case 0x8:
		case 0x9:
		case 0x34:
			nextState = STATE_UNK1;
			onTransitionFlag(TRANSITION_FLAG_GO_BANNER_PENDING
			                 | TRANSITION_FLAG_SCENARIO_NAME_BANNER_PENDING);
			break;

		case 1:
			if (checkDemoFlag(DEMO_FLAG_CAMERA_DEMO_ON_START)) {
				nextState = STATE_UNK1;
				onTransitionFlag(
				    TRANSITION_FLAG_GO_BANNER_PENDING
				    | TRANSITION_FLAG_SCENARIO_NAME_BANNER_PENDING);
			} else {
				nextState = STATE_UNK2;
			}
			break;

		default:
			if (JKRGetResource("/scene/map/camera/startcamera.bck")) {
				nextState = STATE_UNK1;
				onTransitionFlag(TRANSITION_FLAG_GO_BANNER_PENDING
				                 | TRANSITION_FLAG_OPENING_WIPE_PENDING);
			} else {
				nextState = STATE_UNK4;
			}
			break;
		}
		break;

	case STATE_UNK1: {
		TConsoleStr* str;
		if (checkDemoFlag(DEMO_FLAG_CAMERA_DEMO_WIPE_STARTED)) {
			str = getConsole()->unk94;
			if (str->mScenarioDemoState
			    == TConsoleStr::SCENARIO_DEMO_TITLE_CLOSED) {
				nextState = STATE_UNK3;
				offDemoFlag(DEMO_FLAG_CAMERA_DEMO_WIPE_STARTED);
			}
		} else {
			const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
			str                          = getConsole()->unk94;
			f32 iVar2 = gpCamera->getRestDemoFrames() / 120.0f;
			if (iVar2 <= str->getWipeCloseTime()
			    || ((curArea.getStage() != 1 || curArea.getScenario() != 1)
			        && (curArea.getStage() != 1 || curArea.getScenario() != 9)
			        && mGamePads[0]->checkFrameMeaning(
			            TMarioGamePad::MEANING_START
			            | TMarioGamePad::MEANING_MENU_A
			            | TMarioGamePad::MEANING_MENU_B))) {
				onDemoFlag(DEMO_FLAG_CAMERA_DEMO_WIPE_STARTED);
				getConsole()->unk94->startCloseWipe(
				    checkTransitionFlag(TRANSITION_FLAG_OPENING_WIPE_PENDING)
				    != FALSE);
				offTransitionFlag(TRANSITION_FLAG_OPENING_WIPE_PENDING);
			}
		}
		break;
	}

	case STATE_UNK3:
		if (SMSGetApplication()->getCurrArea().getStage() == 1) {
			if (getConsole()->unk94->mScenarioDemoState
			    == TConsoleStr::SCENARIO_DEMO_WIPER_OPENED)
				nextState = STATE_UNK2;
		} else if (getConsole()->unk94->mScenarioDemoState
		               == TConsoleStr::SCENARIO_DEMO_WIPER_OPENED
		           && !gpMarioOriginal->checkStatusType(
		               MARIO_STATUS_FLAG_DEMO)) {
			nextState = STATE_UNK4;
		}
		break;

	case STATE_UNK2:
		if (!unkE0->unk26
		    && !gpMarioOriginal->checkStatusType(MARIO_STATUS_FLAG_DEMO))
			nextState = STATE_UNK4;
		break;

	case STATE_UNK4:
		nextState = updateGameMode();
		break;

	case STATE_PAUSE_MENU:
		switch (unkAC->getNextState()) {
		case 0:
			nextState = STATE_UNK4;
			break;
		case 1:
			unkE4     = TSMSFader::WIPE_CORNER_CIRCLES_OUT;
			nextState = STATE_UNK12;
			unkB4     = TApplication::APP_STATE_DONE;
			break;
		case 5:
			decideNextStage();
			mFlags &= ~DIRECTOR_FLAG_MOVIE_PENDING;
			moveStage();
			unkE4     = TSMSFader::WIPE_CIRCLE_OUT;
			nextState = STATE_UNK9;
			break;
		}
		break;

	case STATE_GUIDE:
		if (mGuide->unkC4 && SMSGetApplication()->getFader()->isFullyFadedIn())
			nextState = STATE_UNK4;
		break;

	case STATE_CARD_SAVE: {
		switch (unkAC->mCardSave->getNextState()) {
		case 0:
			if (unk261 == TCardSave::PURPOSE_GAME_OVER) {
				TFlagManager::getInstance()->restore();
				TFlagManager::getInstance()->setBool(true, MSF_UNK30001);
				if (!TFlagManager::getInstance()->getFlag(MSF_SHINE_COUNT)) {
					SMSGetApplication()->getNextArea().set(0, 0, 0);
				} else {
					SMSGetApplication()->getNextArea().set(1, 0xff, 0);
				}
				mFlags &= ~DIRECTOR_FLAG_MOVIE_PENDING;
				moveStage();
				SMSGetApplication()->getFader()->setFadeStatus(
				    TSMSFader::FADE_STATUS_FULLY_FADED_OUT);
				desiredAppState = TApplication::APP_STATE_GAMEPLAY;
			} else {
				nextState = STATE_UNK4;
			}
			break;
		case 1:
			if (unk261 == TCardSave::PURPOSE_GAME_OVER) {
				SMSGetApplication()->getFader()->setFadeStatus(
				    TSMSFader::FADE_STATUS_FULLY_FADED_OUT);
				desiredAppState = TApplication::APP_STATE_DONE;
			} else {
				unkE4     = TSMSFader::WIPE_CORNER_CIRCLES_OUT;
				nextState = STATE_UNK12;
				unkB4     = TApplication::APP_STATE_DONE;
			}
			break;
		}
		break;
	}

	case STATE_UNK7:
		if (SMSGetApplication()->getFader()->isFullyFadedOut()
		    && (MSBgm::getHandle(2) == 0 || mTickCount - unk60 >= 1200)) {
			if (TFlagManager::getInstance()->getFlag(MSF_LIFE_COUNT) >= 0) {
				TFlagManager::getInstance()->setBool(
				    true, MSF_LOST_LIFE_IN_PREV_STAGE);
				decideNextStageOfMiss();
				mFlags &= ~DIRECTOR_FLAG_MOVIE_PENDING;
				moveStage();
				unkE4 = TSMSFader::WIPE_FADE_OUT;
				SMSGetApplication()->getFader()->setColor(
				    JUtility::TColor(0, 0, 0, 0xff));
				nextState = STATE_UNK12;
			} else {
				SMSGetApplication()->getFader()->startWipe(
				    TSMSFader::WIPE_FADE_IN, 0.3f, 0.0f);
				SMSGetApplication()->getFader()->setColor(
				    JUtility::TColor(0, 0, 0, 0xff));
				unk261    = TCardSave::PURPOSE_GAME_OVER;
				nextState = STATE_CARD_SAVE;
				getConsole()->startDisappearStar();
				getConsole()->startDisappearCoin();
			}
		}
		break;

	case STATE_UNK9:
	case STATE_UNK12:
		if (SMSGetApplication()->getFader()->isFullyFadedOut()
		    && SMSGetMSound()->checkWaveOnAram(MS_WAVE_DEFAULT))
			desiredAppState = unkB4;
		break;
	}

	if (mGamePads[0]->isSomethingPushed()
	    && gpCardManager->getLastStatus() != CARD_RESULT_BUSY
	    && (mFlags & DIRECTOR_FLAG_LAST_SIMULATION_TICK)
	    && !checkTransitionFlag(TRANSITION_FLAG_RESET_HANDLED)) {
		nextState = STATE_UNK12;
		onTransitionFlag(TRANSITION_FLAG_RESET_HANDLED);
		unkE4 = TSMSFader::WIPE_CORNER_CIRCLES_OUT;
		unkB4 = TApplication::APP_STATE_DONE;
	}

	if (nextState != mState) {
		currentStateFinalize(nextState);
		nextStateInitialize(nextState);
		mState = nextState;
	}

	return desiredAppState;
}

void TMarDirector::currentStateFinalize(u8 next_state)
{
	switch (mState) {
	case STATE_UNK0:
		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Group 2D"))
		    ->getPerformFlags()
		    .off(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Guide"))
		    ->getPerformFlags()
		    .on(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);

		SMSGetApplication()->getFader()->startWipe(unkE4, 0.4f, 0.0f);
		SMSRumbleMgr->reset();
		if (SMSGetApplication()->getCurrArea().getStage() == 1)
			THPPlayerPlay();
		break;

	case STATE_UNK1:
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		gpCamera->endDemoCamera();
		getConsole()->unk94->startOpenWipe();
		MSMainProc::endStageEntranceDemo(
		    SMSGetApplication()->getCurrArea().getStage(),
		    SMSGetApplication()->getCurrArea().getScenario());
		break;

	case STATE_UNK4:
		if (mGameMode == GAME_MODE_NORMAL)
			OSStopStopwatch(&unkE8);
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_GAME_INPUT);
		break;

	case STATE_PAUSE_MENU:
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		SMSRumbleMgr->finishPause();
		if (SMSGetApplication()->getCurrArea().getStage() == 1)
			THPPlayerPlay();
		break;

	case STATE_GUIDE:
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		SMSRumbleMgr->finishPause();

		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Group 2D"))
		    ->getPerformFlags()
		    .off(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Guide"))
		    ->getPerformFlags()
		    .on(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);

		SMSSwitch2DArchive("guide", gArBkConsole);
		if (SMSGetApplication()->getCurrArea().getStage() == 1)
			THPPlayerPlay();
		break;

	case STATE_CARD_SAVE:
		mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		SMSRumbleMgr->finishPause();
		if (SMSGetApplication()->getCurrArea().getStage() == 1)
			THPPlayerPlay();
		switch (unk261) {
		case TCardSave::PURPOSE_ROCKET_NOZZLE_GET:
			getConsole()->startAppearBalloon(0xE0048, true);
			break;

		case TCardSave::PURPOSE_TURBO_NOZZLE_GET:
			getConsole()->startAppearBalloon(0xE0049, true);
			break;
		}
		break;
	}
}

void TMarDirector::setMario()
{
	bool cVar4 = false;
	if (TFlagManager::getInstance()->getBool(MSF_GOT_SHINE_IN_PREV_STAGE)) {
		TFlagManager::getInstance()->setBool(false,
		                                     MSF_GOT_SHINE_IN_PREV_STAGE);
		cVar4 = true;
	}

	u8 uVar10 = mMarioPosIdx;

	TMarioPositionObj* marioSetPosition = static_cast<TMarioPositionObj*>(
	    JDrama::TNameRefGen::search("マリオセット位置"));
	if (!marioSetPosition || marioSetPosition->unkD0 == 0)
		uVar10 = 0;

	switch (unkD1) {
	case 1: {
		f32 fVar1 = 0.0f;

		const JGeometry::TVec3<f32>* pos = nullptr;

		if (uVar10) {
			fVar1 = marioSetPosition->getUnk70(uVar10 - 1).y;
			pos   = &marioSetPosition->getUnk10(uVar10 - 1);
		}
		gpMarioOriginal->rollingStart(pos, fVar1);
	} break;

	case 2: {
		int iVar9 = 0;
		switch (
		    SMS_getShineStage(SMSGetApplication()->getPrevArea().getStage())) {
		case 5:
		case 6:
		case 7:
			iVar9 = 1;
			break;
		case 8:
			iVar9 = 2;
			break;
		}
		f32 fVar1 = 0.0f;

		const JGeometry::TVec3<f32>* pos = nullptr;

		if (uVar10) {
			fVar1 = marioSetPosition->getUnk70(uVar10 - 1).y;
			pos   = &marioSetPosition->getUnk10(uVar10 - 1);
		}
		gpMarioOriginal->returnStart(pos, fVar1, cVar4, iVar9);
	} break;

	case 4:
		gpMarioOriginal->toroccoStart();
		break;

	case 0:
	default: {
		const JGeometry::TVec3<f32>* pos = nullptr;
		if (uVar10)
			pos = &marioSetPosition->getUnk10(uVar10 - 1);
		gpMarioOriginal->waitingStart(pos, 0.0f);
	} break;
	}

	TMario* mario                = gpMarioOriginal;
	const TGameSequence& curArea = SMSGetApplication()->getCurrArea();
	if (mario->checkFlag(MARIO_FLAG_HAS_FLUDD)) {
		switch (curArea.getStage()) {
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 8:
		case 9:
		case 0x10:
		case 0x2C:
		case 0x34:
		case 0x39:
			break;

		case 0x3C:
			mario->getWaterGun()->changeNozzle(TWaterGun::Rocket, true);
			break;

		default: {
			mario->getWaterGun()->changeNozzle(
			    (TWaterGun::TNozzleType)TFlagManager::getInstance()->getFlag(
			        MSF_SECONDARY_NOZZLE),
			    true);
			gpMarioOriginal->getWaterGun()->changeNozzle(TWaterGun::Spray,
			                                             true);
		} break;
		}
	}

	u8 uVar6 = SMS_getShineIDofExStage(curArea.getStage());
	if (uVar6 != 0xff && TFlagManager::getInstance()->getShineFlag(uVar6) == 0)
		gpMarioOriginal->offFlag(MARIO_FLAG_HAS_FLUDD);
}

void TMarDirector::nextStateInitialize(u8 next_state)
{
	const TGameSequence& currSeq = SMSGetApplication()->getCurrArea();

	switch (next_state) {
	case STATE_UNK1: {
		const char* demoName = "startcamera";
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		unk68 = 0;
		if (currSeq.getStage() == 1
		    && checkDemoFlag(DEMO_FLAG_CAMERA_DEMO_ON_START)) {
			if (currSeq.getScenario() == 8) {
				switch (TFlagManager::getInstance()->getFlag(
				    MSF_SHADOW_MARIO_EVENT)) {
				case 0:
					if (TFlagManager::getInstance()->getFlag(MSF_SHINE_COUNT)
					    >= 0x14)
						demoName = "mareopen_startcamera";
					break;
				case 1:
					demoName = "yoshi_startcamera";
					break;
				case 2:
					demoName = "turbo_startcamera";
					break;
				case 3:
					demoName = "rocket_startcamera";
					break;
				}
			} else {
				if (TFlagManager::getInstance()->getBool(
				        MSF_RICCO_UNLOCKABLE)) {
					demoName = "sinkricco";
				} else {
					if (TFlagManager::getInstance()->getBool(
					        MSF_GELATO_UNLOCKABLE))
						demoName = "sinkmamma";
				}
			}
		}
		gpCamera->startDemoCamera(demoName, nullptr, -1, 0.0f, true);
		bool showScenario
		    = checkTransitionFlag(TRANSITION_FLAG_SCENARIO_NAME_BANNER_PENDING);
		if (showScenario) {
			getConsole()->unk94->startAppearScenario();
			offTransitionFlag(TRANSITION_FLAG_SCENARIO_NAME_BANNER_PENDING);
		}
		MSMainProc::startStageEntranceDemo(currSeq.getStage(),
		                                   currSeq.getScenario());
		break;
	}

	case STATE_UNK3: {
		unk68 = 0;
		bool startStage
		    = !checkTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		if (startStage) {
			MSMainProc::startStageBGM(currSeq.getStage(),
			                          currSeq.getScenario());
			setMario();
			onTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		}
		break;
	}

	case STATE_UNK2: {
		bool startStage
		    = !checkTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		if (startStage) {
			MSMainProc::startStageBGM(currSeq.getStage(),
			                          currSeq.getScenario());
			setMario();
			onTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		}
		if (mStage != 0xf)
			getConsole()->getPerformFlags().off(CUE_MOVE | CUE_CALC_ANIM
			                                    | CUE_DRAW);
		break;
	}

	case STATE_UNK4: {
		if (mState <= STATE_UNK3 && mStage != 0xf)
			getConsole()->getPerformFlags().off(CUE_MOVE | CUE_CALC_ANIM
			                                    | CUE_DRAW);
		bool showGo = checkTransitionFlag(TRANSITION_FLAG_GO_BANNER_PENDING);
		if (showGo) {
			getConsole()->unk94->startAppearGo();
			offTransitionFlag(TRANSITION_FLAG_GO_BANNER_PENDING);
		}
		bool startStage
		    = !checkTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		if (startStage) {
			MSMainProc::startStageBGM(currSeq.getStage(),
			                          currSeq.getScenario());
			setMario();
			onTransitionFlag(TRANSITION_FLAG_STAGE_BGM_STARTED);
		}
		bool startTimer = isGameplayModeNow();
		if (startTimer)
			OSStartStopwatch(&unkE8);
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_GAME_INPUT);
		break;
	}

	case STATE_UNK12:
		if (currSeq.getStage() == 1)
			THPPlayerStop();
	// !!!fallthrough!!!
	case STATE_UNK9: {
		SMSGetApplication()->getFader()->startWipe(unkE4, 0.4f, 0.0f);
		if (unkE4 == TSMSFader::WIPE_SPIRAL_OUT)
			SMSGetMSound()->startSoundSystemSE(MSD_SE_MA_INTO_DOKAN, 0, nullptr,
			                                   0);
		SMSGetMSound()->fadeOutAllSound(SMSGetVSyncTimesPerSec() * 0.4f);
		SMSRumbleMgr->reset();
		for (int i = 0; i < 4; ++i)
			JUTGamePad::CRumble::stopMotor(mGamePads[i]->mPortNum);
		break;
	}

	case STATE_PAUSE_MENU:
		if (currSeq.getStage() == 1)
			THPPlayerPause();
		SMSRumbleMgr->startPause();
		unkAC->setDrawStart();
		for (int i = 0; i < 4; ++i)
			JUTGamePad::CRumble::stopMotor(mGamePads[i]->mPortNum);
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		break;

	case STATE_GUIDE:
		if (currSeq.getStage() == 1)
			THPPlayerPause();
		SMSRumbleMgr->startPause();
		for (int i = 0; i < 4; ++i)
			JUTGamePad::CRumble::stopMotor(mGamePads[i]->mPortNum);
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Group 2D"))
		    ->getPerformFlags()
		    .on(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
		static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Guide"))
		    ->getPerformFlags()
		    .off(CUE_MOVE | CUE_CALC_ANIM | CUE_DRAW);
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_WIPE_IN, 0, nullptr, 0);
		SMSGetApplication()->getFader()->startWipe(
		    TSMSFader::WIPE_TWISTING_TILES_OUT, 1.0f, 0.0f);
		mGuide->setup(nullptr);
		mGuide->startMoveCursor();
		break;

	case STATE_CARD_SAVE:
		if (currSeq.getStage() == 1)
			THPPlayerPause();
		SMSRumbleMgr->startPause();
		unkAC->mCardSave->init(unk261);
		for (int i = 0; i < 4; ++i)
			JUTGamePad::CRumble::stopMotor(mGamePads[i]->mPortNum);
		mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_MENU_INPUT);
		break;

	case STATE_UNK7:
		SMSGetMarDirector()->getConsole()->unk94->startAppearMiss();
		TFlagManager::getInstance()->decFlag(MSF_LIFE_COUNT, 1);
		unk60 = mTickCount;
		SMSGetApplication()->getFader()->setColor(
		    JUtility::TColor(0, 0, 0, 0xff));
		if (TFlagManager::getInstance()->getFlag(MSF_LIFE_COUNT) >= 0) {
			MSBgm::startBGM(MSD_BGM_MISS);
			if (checkDemoFlag(DEMO_FLAG_HELL_DEAD))
				SMSGetApplication()->getFader()->startWipe(
				    TSMSFader::WIPE_CIRCLE_OUT, 0.0f, 2.0f);
			else
				SMSGetApplication()->getFader()->startWipe(
				    TSMSFader::WIPE_CURVED_SWEEP_OUT, 0.0f, 2.2f);
		} else {
			MSBgm::startBGM(MSD_BGM_GAMEOVER);
			SMSGetApplication()->getFader()->startWipe(
			    TSMSFader::WIPE_GAME_OVER, 0.0f, 2.0f);
		}
		break;
	}
}

u8 TMarDirector::updateGameMode()
{
	u8 r29 = mState;

	switch (mGameMode) {
	case GAME_MODE_NORMAL:
		if (!checkFlag(~(DIRECTOR_FLAG_SHINE_TAKEN
		                 | DIRECTOR_FLAG_LAST_SIMULATION_TICK
		                 | DIRECTOR_FLAG_FIRST_SIMULATION_TICK))) {
			if (SMS_CheckMarioFlag(MARIO_FLAG_GAME_OVER)) {
				mFlags |= DIRECTOR_FLAG_GAME_OVER_PENDING;
				break;
			}

			if (mStage != 15) {
				if (mGamePads[0]->testTrigger(0x10)) {
					r29 = STATE_GUIDE;
					break;
				}

				if (mGamePads[0]->checkFrameMeaning(
				        TMarioGamePad::MEANING_START)) {
					if (gpMarioOriginal->checkActionThing3()) {
						r29 = STATE_PAUSE_MENU;
						break;
					}

					SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_NOT_COLLECT, 0,
					                                   nullptr, 0);
				}
			}
		} else {
			if (checkFlag(DIRECTOR_FLAG_GAME_OVER_PENDING)) {
				offFlag(DIRECTOR_FLAG_GAME_OVER_PENDING);
				r29 = STATE_UNK7;
				TFlagManager::getInstance()->setFlag(MSF_GOLD_COIN_COUNT, 0);
				break;
			}

			if (checkFlag(DIRECTOR_FLAG_SHINE_GET_PENDING)) {
				offFlag(DIRECTOR_FLAG_SHINE_GET_PENDING);
				mNextGameMode = GAME_MODE_INNER_DEMO;

				TGCConsole2* console = SMSGetMarDirector()->getConsole();
				console->unk94->startAppearShineGet();
				console->unk47 = 1;
				MSBgm::startBGM(MSD_BGM_GET_SHINE);
				TFlagManager::getInstance()->setBool(
				    true, MSF_GOT_SHINE_IN_PREV_STAGE);
				TFlagManager::getInstance()->setShineFlag(unk25C->getEventId());
				f32 fVar3     = unkDC->mFrameRate;
				f32 fadeInSec = 1.0f;
				unkDC->registFadeout(fadeInSec * fVar3, fVar3 * 5.3333333f);
				onFlag(DIRECTOR_FLAG_SHINE_TAKEN
				       | DIRECTOR_FLAG_CARD_SAVE_PENDING
				       | DIRECTOR_FLAG_STAGE_TRANSITION_PENDING);
				unk261 = TCardSave::PURPOSE_SHINE_GET;
				decideNextStage();
				break;
			}

			if (checkFlag(DIRECTOR_FLAG_DEMO_PENDING)) {
				mNextGameMode = GAME_MODE_INNER_DEMO;
				break;
			}

			if (checkFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING)) {
				offFlag(DIRECTOR_FLAG_CARD_SAVE_PENDING);
				r29 = STATE_CARD_SAVE;
				break;
			}

			if (checkFlag(DIRECTOR_FLAG_GATE_DEMO_STAGE_TRANSITION_PENDING)) {
				offFlag(DIRECTOR_FLAG_GATE_DEMO_STAGE_TRANSITION_PENDING);
				onFlag(DIRECTOR_FLAG_STAGE_TRANSITION_PENDING);
				mNextGameMode = GAME_MODE_INNER_DEMO;
				const TGameSequence& nextArea
				    = SMSGetApplication()->getNextArea();
				if (nextArea.getStage() == 5) {
					fireStartDemoCamera("hodai_dpt_pinna1", nullptr, -1, 0.0f,
					                    false, nullptr, 0, nullptr, 0);
					if (unk254 != nullptr)
						unk254->startDemo();
					break;
				}

				if (nextArea.getStage() == 6) {
					fireStartDemoCamera("camera_sirena_gate_in", nullptr, -1,
					                    0.0f, false, nullptr, 0, nullptr, 0);
					break;
				}

				if (nextArea.getStage() == 8) {
					fireStartDemoCamera("camera_monte_gate_in", nullptr, -1,
					                    0.0f, false, nullptr, 0, nullptr, 0);
					break;
				}

				break;
			}

			if (checkFlag(DIRECTOR_FLAG_ACTOR_DEMO_STAGE_TRANSITION_PENDING)) {
				offFlag(DIRECTOR_FLAG_ACTOR_DEMO_STAGE_TRANSITION_PENDING);
				onFlag(DIRECTOR_FLAG_STAGE_TRANSITION_PENDING);
				mNextGameMode = GAME_MODE_INNER_DEMO;
				fireStartDemoCamera(nullptr, nullptr, -1, 0.0f, false, nullptr,
				                    0, mGateDemoActor, 1);
				break;
			}

			if (checkFlag(DIRECTOR_FLAG_STAGE_TRANSITION_PENDING)) {
				moveStage();
				r29 = STATE_UNK9;
				break;
			}
		}
		break;

	case GAME_MODE_TALK:
		if (checkFlag(DIRECTOR_FLAG_DEMO_PENDING)) {
			mNextGameMode = GAME_MODE_TALKING_DEMO;
		} else {
			if (unkB0->unk248 == 0)
				mNextGameMode = GAME_MODE_NORMAL;
		}
		break;

	case GAME_MODE_INNER_DEMO:
	case GAME_MODE_TALKING_DEMO: {
		bool bVar5  = false;
		bool uVar15 = 0;
		if (checkFlag(DIRECTOR_FLAG_END_DEMO_PENDING)) {
			uVar15 = 1;
			bVar5  = true;
			offFlag(DIRECTOR_FLAG_END_DEMO_PENDING);
		} else {
			if (!gpCamera->getRestDemoFrames()) {
				if (!MSBgm::getHandle(2) || mTickCount - unk60 >= 720) {
					bVar5  = true;
					uVar15 = mDemoQueue[mDemoQueueHead].unk10;
				}
			}
		}

		if (bVar5) {
			u32 prev = mDemoQueueHead++;
			mDemoQueueHead &= 0x7;
			TDemoInfo* info = &mDemoQueue[prev];
			if (mDemoQueueHead != mDemoQueueTail) {
				gpCamera->endDemoCamera();
				if (info->unk14 != nullptr)
					(*info->unk14)(info->unk18, 1);

				TDemoInfo* next = &mDemoQueue[mDemoQueueHead];
				gpCamera->startDemoCamera(next->unk0, next->unk4, next->unk8,
				                          next->unkC, next->unk10);
				if (next->unk14 != nullptr)
					(*next->unk14)(next->unk18, 0);
			} else {
				offFlag(DIRECTOR_FLAG_DEMO_PENDING);
				mNextGameMode = mGameMode == GAME_MODE_TALKING_DEMO
				                    ? GAME_MODE_TALK
				                    : GAME_MODE_NORMAL;
				if (uVar15 != 0)
					gpCamera->endDemoCamera();
				if (info->unk14 != nullptr)
					(*info->unk14)(info->unk18, 1);
			}
		}
	} break;
	}

	if (mDemoQueueHead == mDemoQueueTail)
		offFlag(DIRECTOR_FLAG_DEMO_PENDING);

	mPrevGameMode = mGameMode;

	if (mGameMode != mNextGameMode) {
		switch (mGameMode) {
		case GAME_MODE_TALK:
			if (mNextGameMode == GAME_MODE_NORMAL) {
				mTalkingNPC = 0;
				unkA4       = 0;
				mGamePads[0]->getFlags().off(
				    TMarioGamePad::PAD_FLAG_TALK_SELECT);
				OSStartStopwatch(&unkE8);
			}
			break;

		case GAME_MODE_INNER_DEMO:
		case GAME_MODE_TALKING_DEMO:
			if (mGameMode == GAME_MODE_TALKING_DEMO)
				MSMainProc::fromTalkingCameraDemo(mGameMode
				                                  == GAME_MODE_TALKING_DEMO);
			else
				MSMainProc::fromInnerCameraDemo();
			mGamePads[0]->getFlags().off(TMarioGamePad::PAD_FLAG_NO_INPUT);
			OSStartStopwatch(&unkE8);
			break;
		}

		switch (mNextGameMode) {
		case GAME_MODE_NORMAL:
			break;

		case GAME_MODE_TALK_START:
			mTalkingNPC->onLiveFlag(TBaseNPC::LIVE_FLAG_TALK_REQUESTED);
			mTalkingNPC->getPerformFlags().off(CUE_MOVE | CUE_CALC_ANIM);
			mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_TALK_SELECT);
			OSStopStopwatch(&unkE8);
			break;

		case GAME_MODE_TALK:
			if (mGameMode == GAME_MODE_TALK_START)
				unkB0->openTalkWindow(mTalkingNPC);
			break;

		case GAME_MODE_INNER_DEMO:
		case GAME_MODE_TALKING_DEMO:
			if (mNextGameMode == GAME_MODE_TALKING_DEMO)
				MSMainProc::toTalkingCameraDemo();
			else
				MSMainProc::toInnerCameraDemo();
			mGamePads[0]->getFlags().on(TMarioGamePad::PAD_FLAG_NO_INPUT);
			if ((int)mDemoQueue[mDemoQueueHead].unk20.get() == 1) {
				gpCamera->startGateDemoCamera(mDemoQueue[mDemoQueueHead].unk1C);
			} else {
				gpCamera->startDemoCamera(mDemoQueue[mDemoQueueHead].unk0,
				                          mDemoQueue[mDemoQueueHead].unk4,
				                          mDemoQueue[mDemoQueueHead].unk8,
				                          mDemoQueue[mDemoQueueHead].unkC,
				                          mDemoQueue[mDemoQueueHead].unk10);
				if (mDemoQueue[mDemoQueueHead].unk14 != nullptr)
					(*mDemoQueue[mDemoQueueHead].unk14)(
					    mDemoQueue[mDemoQueueHead].unk18, 0);
			}
			OSStopStopwatch(&unkE8);
			unk60 = mTickCount;
			break;
		}

		mGameMode = mNextGameMode;
	}

	if (mTalkFlags & TALK_FLAG_NPC_NEAR_THIS_FRAME) {
		mTalkFlags &= ~TALK_FLAG_NPC_NEAR_THIS_FRAME;
		mTalkFlags |= TALK_FLAG_NPC_NEAR_LAST_FRAME;
	} else {
		mTalkFlags &= ~TALK_FLAG_NPC_NEAR_LAST_FRAME;
	}

	return r29;
}

void TMarDirector::moveStage()
{
	unkB4 = TApplication::APP_STATE_GAMEPLAY;
	unkE4 = TSMSFader::WIPE_FADE_OUT;
	SMSGetApplication()->getFader()->setColor(JUtility::TColor(0, 0, 0, 0xff));

	u8 sVar4 = SMS_getShineStage(SMSGetApplication()->getNextArea().getStage());
	u8 sVar5 = SMS_getShineStage(SMSGetApplication()->getCurrArea().getStage());
	if (sVar4 != sVar5)
		TFlagManager::getInstance()->setFlag(MSF_GOLD_COIN_COUNT, 0);

	TGameSequence& nextArea = SMSGetApplication()->getNextArea();

	if (nextArea.getScenario() == 0xff)
		switch (nextArea.getStage()) {
		case 1:
			unkE4              = TSMSFader::WIPE_CIRCLE_OUT;
			nextArea.mScenario = decideNextScenario(nextArea.getStage());
			TFlagManager::getInstance()->setFlag(MSF_EPISODE, 0);
			break;

		case 13: {
			unkE4     = TSMSFader::WIPE_CIRCLE_OUT;
			u32 thing = 0;
			switch (TFlagManager::getInstance()->getFlag(MSF_EPISODE)) {
			case 0:
				thing = 0;
				break;
			case 2:
				thing = 1;
				break;
			case 4:
				thing = 2;
				break;
			case 5:
				thing = 3;
				break;
			case 6:
				thing = 4;
				break;
			case 7:
				thing = 5;
				break;
			}
			nextArea.mScenario = thing;
			break;
		}

		case 0x3A: {
			unkE4     = TSMSFader::WIPE_CIRCLE_OUT;
			u32 thing = 0;
			switch (TFlagManager::getInstance()->getFlag(MSF_EPISODE)) {
			case 0:
				thing = 1;
				break;
			case 7:
				thing = 0;
				break;
			}
			nextArea.mScenario = thing;
			break;
		}

		case 7: {
			unkE4     = TSMSFader::WIPE_CIRCLE_OUT;
			u32 thing = 0;
			switch (TFlagManager::getInstance()->getFlag(MSF_EPISODE)) {
			case 1:
				thing = 0;
				break;
			case 2:
				thing = 1;
				break;
			case 3:
			case 4:
				thing = 2;
				break;
			case 6:
				thing = 3;
				break;
			case 7:
				thing = 4;
				break;
			}
			nextArea.mScenario = thing;
			break;
		}

		case 14: {
			unkE4     = TSMSFader::WIPE_CIRCLE_OUT;
			u32 thing = 0;
			switch (TFlagManager::getInstance()->getFlag(MSF_EPISODE)) {
			case 3:
				thing = 0;
				break;
			case 4:
				thing = 1;
				break;
			}
			nextArea.mScenario = thing;
			break;
		}

		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 8:
			unkE4 = TSMSFader::WIPE_SPIRAL_OUT;
			unkB4 = TApplication::APP_STATE_TITLE;
			break;

		case 9:
			SMSGetApplication()->getFader()->setColor(
			    JUtility::TColor(0xD2, 0xD2, 0xD2, 0xFF));
			unkB4 = TApplication::APP_STATE_TITLE;
			break;

		case 0x34:
			unkE4              = TSMSFader::WIPE_SPIRAL_OUT;
			nextArea.mScenario = 0;
			TFlagManager::getInstance()->setFlag(MSF_EPISODE, 0);
			break;

		case 0:
			nextArea.mScenario = 0;
			TFlagManager::getInstance()->setFlag(MSF_EPISODE, 0);
			break;

		default:
			unkE4              = TSMSFader::WIPE_CIRCLE_OUT;
			nextArea.mScenario = 0;
			break;
		}

	if (nextArea.getScenario() != 0xff) {
		bool moviePending = checkFlag(DIRECTOR_FLAG_MOVIE_PENDING);
		if (moviePending) {
			unkE4 = TSMSFader::WIPE_FADE_OUT;
			SMSGetApplication()->getFader()->setColor(
			    JUtility::TColor(0, 0, 0, 0xff));
			unkB4 = TApplication::APP_STATE_MOVIE;
		} else {
			unkB4 = TApplication::APP_STATE_GAMEPLAY;
		}
	}

	bool hasFludd = gpMarioOriginal->checkFlag(MARIO_FLAG_HAS_FLUDD);
	if (hasFludd) {
		int nozzle = gpMarioOriginal->getWaterGun()->getSecondNozzleType();
		if (nozzle == TWaterGun::Yoshi)
			nozzle = TWaterGun::Hover;
		TFlagManager::getInstance()->setFlag(MSF_SECONDARY_NOZZLE, nozzle);
	}
}

JStage::TObject* TMarDirector::JSGFindObject(const char* param_1,
                                             JStage::TEObject param_2) const
{
	if (strcmp("cam_int1", param_1) == 0) {
		TMarDirector* casted = const_cast<TMarDirector*>(this);
		JDrama::TCamera* cam = (JDrama::TCamera*)casted->search("camera 1");
		return cam;
	}

	if (strcmp("mario", param_1) == 0) {
		TMarDirector* casted  = const_cast<TMarDirector*>(this);
		JDrama::TActor* mario = (JDrama::TActor*)casted->search("マリオ");
		return mario;
	}

	return JDrama::TDirector::JSGFindObject(param_1, param_2);
}
