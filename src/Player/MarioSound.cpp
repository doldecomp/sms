#include <Player/Mario.hpp>
#include <Player/NozzleTrigger.hpp>
#include <Player/Yoshi.hpp>
#include <Map/PollutionLayer.hpp>
#include <M3DUtil/M3UModelMario.hpp>
#include <Map/MapData.hpp>
#include <System/Application.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

void TMario::startVoiceYoshi(u32 voice)
{
	SMSGetMSound()->startMarioVoice(voice, 1, MSVoiceStatus_Yoshi);
}

// TODO: fake!! use a real inline!
static void startForceJumpSound2(Vec* param_1, u32 param_2, f32 param_3,
                                 u32 param_4)
{
	SMSGetMSound()->startForceJumpSound(param_1, param_2, param_3, param_4);
}

void TMario::soundMovement()
{
	bool hasShineHolder = true;
	u32 curStatus       = mStatus;

	if (SMSGetMSound()->mSeGateMask & MSSeGate_Continuous)
		mSoundValues.mContinuousSoundDisabled = false;
	else
		mSoundValues.mContinuousSoundDisabled = true;

	if (onYoshi()) {
		if (mWaterGun->isEmitting()
		    && mWaterGun->getCurrentNozzle()->getUnk378() > 0.0f) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_YV_WATER, &mYoshi->mTranslation, 0, nullptr, 0, 4);
		}

		if (curStatus & MARIO_STATUS_FLAG_SLIPPING) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_MA_SLIP, &mYoshi->mTranslation, 0, nullptr, 0, 4);
			if (curStatus == MARIO_STATUS_SLIP_FORE
			    && mSoundValues.mPrevStatus != MARIO_STATUS_SLIP_FORE) {
				SMSGetMSound()->startSoundActor(
				    MSD_SE_YV_FUNBARI, &mYoshi->mTranslation, 0, nullptr, 0, 4);
			}
		} else if (mSoundValues.mPrevStatus == MARIO_STATUS_SLIP_FORE) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_YV_PURU_PURU2, &mYoshi->mTranslation, 0, nullptr, 0, 4);
		}

		if ((curStatus & MARIO_STATUS_FLAG_JUMPING)
		    && !(mSoundValues.mPrevStatus & MARIO_STATUS_FLAG_JUMPING)) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_YV_JUMP1, &mYoshi->mTranslation, 0, nullptr, 0, 4);
		}

		if (curStatus == MARIO_STATUS_HIP_DROP
		    && mSoundValues.mPrevStatus != MARIO_STATUS_HIP_DROP) {
			SMSGetMSound()->startSoundActor(MSD_SE_YV_PURU_POWERFUL,
			                                &mYoshi->mTranslation, 0, nullptr,
			                                0, 4);
		}

		if (curStatus == MARIO_STATUS_HIP_ATTACK_END
		    && mSoundValues.mPrevStatus == MARIO_STATUS_HIP_DROP) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_YO_HIP_ATTACK, &mYoshi->mTranslation, 0, nullptr, 0, 4);
		}

		if (mSoundValues.mPrevStatus != MARIO_STATUS_HIP_DROP) {
			BOOL inputBit   = !!(mInput & INPUT_OFF_GROUND);
			BOOL prevInpBit = !!(mSoundValues.mPrevInput & INPUT_OFF_GROUND);

			if (inputBit != 0 && prevInpBit == 0)
				mSoundValues.mYoshiAirborneTimer = 0;
			if (inputBit != 0)
				mSoundValues.mYoshiAirborneTimer += 1;

			u8 unk20 = mSoundValues.mYoshiLandingSoundTimer;
			if (unk20 != 0) {
				mSoundValues.mYoshiLandingSoundTimer = unk20 - 1;
				u8 unk20New = mSoundValues.mYoshiLandingSoundTimer;
				if (unk20New == 0) {
					if (inputBit == 0) {
						SMSGetMSound()->startSoundActor(MSD_SE_MA_BOUND,
						                                &mYoshi->mTranslation,
						                                0, nullptr, 0, 4);
					}
				} else if (unk20New == 4) {
					if (inputBit == 0) {
						SMSGetMSound()->startSoundActor(MSD_SE_MA_BOUND,
						                                &mYoshi->mTranslation,
						                                0, nullptr, 0, 4);
						startVoiceYoshi(MSD_SE_YV_PURU_PURU2);
					}
					mSoundValues.mYoshiLandingSoundTimer = 0;
				}
			}

			if (inputBit == 0 && prevInpBit != 0) {
				if (mSoundValues.mYoshiAirborneTimer > 120 && mVel.y < -74.0f)
					mSoundValues.mYoshiLandingSoundTimer = 8;
				else
					mSoundValues.mYoshiLandingSoundTimer = 4;
			}
		}
	} else {
		BOOL isRotJump = (mStatus == MARIO_STATUS_LEFT_ROTATE_JUMP)
		                 | (mStatus == MARIO_STATUS_RIGHT_ROTATE_JUMP);

		if (isRotJump) {
			if (mSoundValues.mSoundEventFlags
			    & MARIO_SOUND_EVENT_SPIN_JUMP_VOICE_READY) {
				if (!onYoshi())
					SMSGetMSound()->startMarioVoice(MSD_SE_MV24_JUMP_SPECIAL_01,
					                                mHealth, getVoiceStatus());

				mSoundValues.mSoundEventFlags
				    ^= MARIO_SOUND_EVENT_SPIN_JUMP_VOICE_READY;
			}
		} else {
			mSoundValues.mSoundEventFlags
			    |= MARIO_SOUND_EVENT_SPIN_JUMP_VOICE_READY;
		}

		if (isRotJump) {
			mSoundValues.mSpinJumpTimer += 1;
			if (mSoundValues.mSpinJumpTimer == 10)
				SMSGetMSound()->startSoundActor(MSD_SE_MA_ROLL_JUMP, &mPosition,
				                                0, nullptr, 0, 4);
		} else {
			mSoundValues.mSpinJumpTimer = 0;
		}

		if (mStatus == MARIO_STATUS_FORCE_JUMP
		    && mSoundValues.mPrevFinalStatus != MARIO_STATUS_FORCE_JUMP) {
			if (mGroundPlane != nullptr
			    && mGroundPlane->getActor() != nullptr) {
				startForceJumpSound2(&mPosition, mSoundFlags, 0.0f,
				                     mGroundPlane->getData());
			}
		}

		u8 surfType    = 0;
		u32 prevStatus = mSoundValues.mPrevStatus;
		if (prevStatus == MARIO_STATUS_TAKE)
			surfType = 1;
		if (prevStatus == MARIO_STATUS_PUTTING)
			surfType = 2;

		if (surfType != 0) {
			TTakeActor* held = mHeldObject;
			if (held != nullptr) {
				switch (held->mActorType) {
				case ACTOR_TYPE_FRUIT_COCONUT:
				case ACTOR_TYPE_FRUIT_PAPAYA:
				case ACTOR_TYPE_FRUIT_PINE:
				case ACTOR_TYPE_FRUIT_DURIAN:
				case ACTOR_TYPE_FRUIT_BANANA:
				case ACTOR_TYPE_RED_PEPPER:
				case ACTOR_TYPE_FRUIT_COVER_PINE:
					if (surfType == 1) {
						if (mSoundValues.mSoundEventFlags
						    & MARIO_SOUND_EVENT_TAKE_PUT_READY) {
							SMSGetMSound()->startSoundActor(
							    MSD_SE_MA_TAKE_DRIAN, &mPosition, 0, nullptr, 0,
							    4);
							mSoundValues.mSoundEventFlags
							    ^= MARIO_SOUND_EVENT_TAKE_PUT_READY;
						}
					} else if (mSoundValues.mSoundEventFlags
					           & MARIO_SOUND_EVENT_TAKE_PUT_READY) {
						SMSGetMSound()->startSoundActor(
						    MSD_SE_MA_PUT_DRIAN, &mPosition, 0, nullptr, 0, 4);
						mSoundValues.mSoundEventFlags
						    ^= MARIO_SOUND_EVENT_TAKE_PUT_READY;
					}
					break;
				case ACTOR_TYPE_PLANT_FLOWER:
				case ACTOR_TYPE_WOOD_BARREL:
				case ACTOR_TYPE_BARREL_FLOAT:
				case ACTOR_TYPE_BARREL_OIL:
				case ACTOR_TYPE_DRUM_CAN:
				case ACTOR_TYPE_FOOTBALL:
				case ACTOR_TYPE_FOOTBALL_GOAL:
					if (surfType == 1) {
						if (mSoundValues.mSoundEventFlags
						    & MARIO_SOUND_EVENT_TAKE_PUT_READY) {
							SMSGetMSound()->startSoundActor(
							    MSD_SE_MA_TAKE_BARREL, &mPosition, 0, nullptr,
							    0, 4);
							mSoundValues.mSoundEventFlags
							    ^= MARIO_SOUND_EVENT_TAKE_PUT_READY;
						}
					} else if (mSoundValues.mSoundEventFlags
					           & MARIO_SOUND_EVENT_TAKE_PUT_READY) {
						SMSGetMSound()->startSoundActor(
						    MSD_SE_MA_PUT_BARREL, &mPosition, 0, nullptr, 0, 4);
						mSoundValues.mSoundEventFlags
						    ^= MARIO_SOUND_EVENT_TAKE_PUT_READY;
					}
					break;
				}
			}
		} else {
			mSoundValues.mSoundEventFlags |= MARIO_SOUND_EVENT_TAKE_PUT_READY;
		}

		if (mStatus == MARIO_STATUS_FOOT_DOWN) {
			if (mSoundValues.mSoundEventFlags
			    & MARIO_SOUND_EVENT_FOOT_DOWN_READY) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_UMARI, &mPosition, 0,
				                                nullptr, 0, 4);
				mSoundValues.mSoundEventFlags
				    ^= MARIO_SOUND_EVENT_FOOT_DOWN_READY;
			}
		} else {
			mSoundValues.mSoundEventFlags |= MARIO_SOUND_EVENT_FOOT_DOWN_READY;
		}

		if (mStatus == MARIO_STATUS_FOOT_DOWN
		    && mSoundValues.mPrevStatus != MARIO_STATUS_FOOT_DOWN) {
			if (!onYoshi())
				SMSGetMSound()->startMarioVoice(MSD_SE_MV03_DAMAGE_LITLE_01,
				                                mHealth, getVoiceStatus());
			SMSGetMSound()->stopMarioVoice(getVoiceStatus(),
			                               MSVoiceStatus_Mario);
		}

		BOOL doVoice = mSoundValues.mPrevStatus == MARIO_STATUS_THROWN_DOWN
		               && (!(mInput & INPUT_OFF_GROUND)
		                   && (mSoundValues.mPrevInput & INPUT_OFF_GROUND));

		if (mSoundValues.mThrownDownVoiceCooldown != 0)
			mSoundValues.mThrownDownVoiceCooldown -= 1;

		if (doVoice) {
			SMSGetMSound()->startSoundActor(MSD_SE_MA_FALL_AFTER, &mPosition, 0,
			                                nullptr, 0, 4);
			if (mSoundValues.mThrownDownVoiceCooldown == 0) {
				if (!onYoshi())
					SMSGetMSound()->startMarioVoice(MSD_SE_MV03_DAMAGE_LITLE_01,
					                                mHealth, getVoiceStatus());

				mSoundValues.mThrownDownVoiceCooldown = 180;
			}
		}

		if (curStatus == MARIO_STATUS_THROWN_DOWN)
			mSoundValues.mThrownDownTimer += 1;
		else
			mSoundValues.mThrownDownTimer = 0;

		switch (mSoundValues.mLastCollisionActorType) {
		case ACTOR_TYPE_POI_HANA:
			if (mSoundValues.mThrownDownTimer == 60 && !onYoshi())
				SMSGetMSound()->startMarioVoice(MSD_SE_MV10B_CRY_JUMP_01,
				                                mHealth, getVoiceStatus());
			break;
		case ACTOR_TYPE_BOSS_HANACHAN_HEAD:
		case ACTOR_TYPE_BOSS_HANACHAN_BODY:
		default:
			if (mSoundValues.mThrownDownTimer == 30 && !onYoshi())
				SMSGetMSound()->startMarioVoice(MSD_SE_MV25A_JUMP_HUGE_01,
				                                mHealth, getVoiceStatus());
			break;
		}

		if (mColCount != 0) {
			if (mCollisions[0] != nullptr) {
				mSoundValues.mCollisionSoundTimer = 4;
				mSoundValues.mLastCollisionActorType
				    = mCollisions[0]->getActorType();
				if (mCollisions[0]->isHitCategory(HIT_CATEGORY_NPC))
					mSoundValues.mCollisionSoundType = 1;
				else
					mSoundValues.mCollisionSoundType = 2;
			}
		} else {
			if (mSoundValues.mCollisionSoundTimer != 0)
				mSoundValues.mCollisionSoundTimer -= 1;
			if (mSoundValues.mCollisionSoundTimer == 0)
				mSoundValues.mCollisionSoundType = 0;
		}

		if (mStatus & MARIO_STATUS_FLAG_UNK20000) {
			BOOL isDownLike
			    = (u32)(mStatus == MARIO_STATUS_CATCH_DOWN)
			      | (u32)(mStatus == MARIO_STATUS_JUMP_SHORT_BACK_DOWN)
			      | (u32)(mStatus == MARIO_STATUS_JUMP_BACK_DOWN);

			if (mSoundValues.mPrevStatus == MARIO_STATUS_RUN
			    && curStatus == MARIO_STATUS_SHORT_BACK_DOWN
			    && (mSoundValues.mSoundEventFlags
			        & MARIO_SOUND_EVENT_IMPACT_SOUND_READY)
			    && !onYoshi())
				SMSGetMSound()->startMarioVoice(MSD_SE_MV03_DAMAGE_LITLE_01,
				                                mHealth, getVoiceStatus());

			if (isDownLike) {
				if ((mSoundValues.mSoundEventFlags
				     & MARIO_SOUND_EVENT_IMPACT_SOUND_READY)
				    && !onYoshi())
					SMSGetMSound()->startMarioVoice(MSD_SE_MV03_DAMAGE_LITLE_01,
					                                mHealth, getVoiceStatus());

				switch (mSoundValues.mCollisionSoundType) {
				case 0:
					if (isDownLike) {
						if (mSoundValues.mSoundEventFlags
						    & MARIO_SOUND_EVENT_IMPACT_SOUND_READY) {
							SMSGetMSound()->startSoundActor(
							    MSD_SE_MA_WALL_COL_HEAD, &mPosition, 0, nullptr,
							    0, 4);
							mSoundValues.mSoundEventFlags
							    ^= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
						}
					} else {
						mSoundValues.mSoundEventFlags
						    |= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
					}
					break;

				case 1:
					if (isDownLike) {
						if (mSoundValues.mSoundEventFlags
						    & MARIO_SOUND_EVENT_IMPACT_SOUND_READY) {
							SMSGetMSound()->startSoundActor(
							    MSD_SE_MA_WALL_COL_CMN_S, &mPosition, 0,
							    nullptr, 0, 4);
							mSoundValues.mSoundEventFlags
							    ^= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
						}
					} else {
						mSoundValues.mSoundEventFlags
						    |= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
					}
					break;

				case 2:
					if (isDownLike) {
						if (mSoundValues.mSoundEventFlags
						    & MARIO_SOUND_EVENT_IMPACT_SOUND_READY) {
							SMSGetMSound()->startSoundActor(
							    MSD_SE_MA_WALL_COL_CMN_H, &mPosition, 0,
							    nullptr, 0, 4);
							mSoundValues.mSoundEventFlags
							    ^= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
						}
					} else {
						mSoundValues.mSoundEventFlags
						    |= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
					}
					break;
				}
			}
		} else {
			mSoundValues.mSoundEventFlags
			    |= MARIO_SOUND_EVENT_IMPACT_SOUND_READY;
		}

		if ((mInput & INPUT_R_PRESSED) && mWaterGun->getCurrentWater() == 0) {
			SMSGetMSound()->startSoundActor(MSD_SE_PO_ACTION_ON_EMPTY,
			                                &mPosition, 0, nullptr, 0, 4);
		}

		const TWaterGun* gun = mWaterGun;
		s32 pressureScale    = (s32)(100.0f * gun->getHouseProgress());

		if (mSoundValues.mPrevFluddHousePercent == 0 && (u8)pressureScale != 0)
			SMSGetMSound()->startSoundActor(MSD_SE_PO_HAND_OFF, &mPosition, 0,
			                                nullptr, 0, 4);

		if (mSoundValues.mPrevFluddHousePercent == 18 && (u8)pressureScale == 19
		    && gun->getCurrentNozzleType() == 0)
			SMSGetMSound()->startSoundActor(MSD_SE_PO_NOZZLE_OFF, &mPosition, 0,
			                                nullptr, 0, 4);

		if (mSoundValues.mPrevFluddHousePercent == 49
		    && (u8)pressureScale == 50)
			SMSGetMSound()->startSoundActor(MSD_SE_PO_DOWN_OFF, &mPosition, 0,
			                                nullptr, 0, 4);

		mSoundValues.mPrevFluddHousePercent = (u8)pressureScale;

		if (isWearingCap()) {
			if (!(mSoundValues.mSoundEventFlags
			      & MARIO_SOUND_EVENT_PREV_WEARING_CAP))
				SMSGetMSound()->startSoundActor(MSD_SE_MA_HAT_STOLEN,
				                                &mPosition, 0, nullptr, 0, 4);

			mSoundValues.mSoundEventFlags |= MARIO_SOUND_EVENT_PREV_WEARING_CAP;
		} else {
			if (mSoundValues.mSoundEventFlags
			    & MARIO_SOUND_EVENT_PREV_WEARING_CAP)
				SMSGetMSound()->startSoundActor(MSD_SE_MA_TAKE_HAT, &mPosition,
				                                0, nullptr, 0, 4);

			if (mSoundValues.mSoundEventFlags
			    & MARIO_SOUND_EVENT_PREV_WEARING_CAP)
				mSoundValues.mSoundEventFlags
				    ^= MARIO_SOUND_EVENT_PREV_WEARING_CAP;
		}

		if (curStatus == MARIO_STATUS_PULLING
		    || curStatus == MARIO_STATUS_OIL_PULLING
		    || curStatus == MARIO_STATUS_PULL_JUMP) {
			u32 prevSt = mSoundValues.mPrevStatus;
			if (prevSt != MARIO_STATUS_PULLING
			    && prevSt != MARIO_STATUS_OIL_PULLING
			    && prevSt != MARIO_STATUS_PULL_JUMP) {
				if (mHealth > 2) {
					if (!onYoshi())
						SMSGetMSound()->startMarioVoice(
						    MSD_SE_MV15_EXERT_INST_01, mHealth,
						    getVoiceStatus());
				} else if (!onYoshi()) {
					SMSGetMSound()->startMarioVoice(MSD_SE_MV34_ACTION_T_01,
					                                mHealth, getVoiceStatus());
				}
				mSoundValues.mExertVoiceCooldown = 120;
			} else if (curStatus == MARIO_STATUS_PULL_JUMP
			           && prevSt != MARIO_STATUS_PULL_JUMP) {
				if (mHealth > 2) {
					if (!onYoshi())
						SMSGetMSound()->startMarioVoice(
						    MSD_SE_MA_VO_JUMP_SMALL_0, mHealth,
						    getVoiceStatus());
				} else if (!onYoshi()) {
					SMSGetMSound()->startMarioVoice(MSD_SE_MV41_JUMP_T_03,
					                                mHealth, getVoiceStatus());
				}
			}
		}

		if (mSoundValues.mExertVoiceCooldown != 0)
			mSoundValues.mExertVoiceCooldown -= 1;

		if (mHeldObject != nullptr && (curStatus & MARIO_STATUS_FLAG_RUNNING)
		    && mSoundValues.mExertVoiceCooldown == 0
		    && !mSoundValues.mContinuousSoundDisabled && !onYoshi())
			SMSGetMSound()->startMarioVoice(MSD_SE_MV16_EXERT_CONT_01, mHealth,
			                                getVoiceStatus());

		if (mGroundPlane != nullptr) {
			if (mGroundPlane->isWaterSurface() || mGroundPlane->isSea())
				hasShineHolder = false;
			else
				hasShineHolder = true;
		}

		if (curStatus & MARIO_STATUS_FLAG_SURFING) {
			if (!(mSoundValues.mPrevStatus & MARIO_STATUS_FLAG_SURFING)) {
				mSoundValues.mSurfStartTimer = 30;
				if (mSoundValues.mSoundEventFlags & MARIO_SOUND_EVENT_UNK200)
					mSoundValues.mSoundEventFlags ^= MARIO_SOUND_EVENT_UNK200;
			}
			if (mSoundValues.mSurfStartTimer != 0) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_SURF_TAME, &mPosition,
				                                0, nullptr, 0, 4);
				mSoundValues.mSurfStartTimer -= 1;
				if (mSoundValues.mSurfStartTimer == 0)
					SMSGetMSound()->startSoundActor(MSD_SE_MA_SURF_START_ACCEL,
					                                &mPosition, 0, nullptr, 0,
					                                4);
			}
			SMSGetMSound()->startSoundActorWithInfo(
			    MSD_SE_MA_SURF_AIR, &mPosition, nullptr, mForwardVel, 0, 0,
			    nullptr, 0, 4);

		} else {
			mSoundValues.mSurfStartTimer = 0;
			mSoundValues.mSoundEventFlags |= MARIO_SOUND_EVENT_UNK200;
		}

		switch (curStatus) {
		case MARIO_STATUS_JUMP_BACK_DOWN:
			break;
		case MARIO_STATUS_SURF:
			mSoundValues.mSoundEventFlags |= MARIO_SOUND_EVENT_SURF_JUMP_READY;
			if (mSoundValues.mPrevStatus == MARIO_STATUS_SURF_JUMP) {
				if (!hasShineHolder) {
					SMSGetMSound()->startSoundActor(
					    MSD_SE_MA_SURF_JUMP, &mPosition, 0, nullptr, 0, 4);
				}
			} else {
				u32 sfx = hasShineHolder ? MSD_SE_MA_SURF_SLIP
				                         : MSD_SE_MA_SURF_WATER;
				if (mSoundValues.mSurfStartTimer == 0) {
					SMSGetMSound()->startSoundActorWithInfo(
					    sfx, &mPosition, nullptr, mForwardVel, 0, 0, nullptr, 0,
					    4);
				}
			}
			break;

		case MARIO_STATUS_SURF_JUMP:
			if (!hasShineHolder
			    && (mSoundValues.mSoundEventFlags
			        & MARIO_SOUND_EVENT_SURF_JUMP_READY)) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_SURF_JUMP, &mPosition,
				                                0, nullptr, 0, 4);
				mSoundValues.mSoundEventFlags
				    ^= MARIO_SOUND_EVENT_SURF_JUMP_READY;
			}
			break;
		}

		if (checkFlag(MARIO_FLAG_VISIBLE)) {
			if (curStatus == MARIO_STATUS_FORCE_JUMP
			    && mSoundValues.mPrevStatus != MARIO_STATUS_FORCE_JUMP) {
				if (mHealth > 2) {
					if (!onYoshi())
						SMSGetMSound()->startMarioVoice(
						    MSD_SE_MV24_JUMP_SPECIAL_01, mHealth,
						    getVoiceStatus());
				} else if (!onYoshi()) {
					SMSGetMSound()->startMarioVoice(MSD_SE_MV42_JUMP_HUGE_T_02,
					                                mHealth, getVoiceStatus());
				}
			}
		} else if (curStatus == MARIO_STATUS_FORCE_JUMP
		           && mSoundValues.mPrevStatus != MARIO_STATUS_FORCE_JUMP
		           && SMSGetApplication()->getCurrArea().getStage() == 2) {
			SMSGetMSound()->startSoundActor(MSD_SE_MA_ROPE_JUMP_C, &mPosition,
			                                0, nullptr, 0, 4);
			if (mHealth > 2) {
				if (!onYoshi())
					SMSGetMSound()->startMarioVoice(MSD_SE_MV24_JUMP_SPECIAL_01,
					                                mHealth, getVoiceStatus());
			} else if (!onYoshi()) {
				SMSGetMSound()->startMarioVoice(MSD_SE_MV42_JUMP_HUGE_T_02,
				                                mHealth, getVoiceStatus());
			}
		}

		if ((mSoundValues.mPrevStatus & MARIO_STATUS_FLAG_JUMPING)
		    && curStatus == MARIO_STATUS_HANGING) {
			if (mHealth > 2) {
				if (!onYoshi())
					SMSGetMSound()->startMarioVoice(MSD_SE_MV15_EXERT_INST_02,
					                                mHealth, getVoiceStatus());
			} else if (!onYoshi()) {
				SMSGetMSound()->startMarioVoice(MSD_SE_MV34_ACTION_T_02,
				                                mHealth, getVoiceStatus());
			}
		}

		if (mSoundValues.mPrevStatus != MARIO_STATUS_TAKEN
		    && curStatus == MARIO_STATUS_TAKEN && !onYoshi()) {
			SMSGetMSound()->startMarioVoice(MSD_SE_MV06_DAMAGE_WATER_01,
			                                mHealth, getVoiceStatus());
		}

		if (mSoundValues.mPrevStatus == MARIO_STATUS_LAND_SLIP
		    && curStatus == MARIO_STATUS_LANDING && !onYoshi()) {
			SMSGetMSound()->startMarioVoice(MSD_SE_MV_UNTEI_03, mHealth,
			                                getVoiceStatus());
		}

		u32 prev500_2 = mSoundValues.mPrevStatus;
		if (prev500_2 & MARIO_STATUS_FLAG_JUMPING) {
			switch (curStatus) {
			case MARIO_STATUS_WIRE_HANGING:
			case MARIO_STATUS_WIRE_WAIT_TO_HANG:
			case MARIO_STATUS_WIRE_S_WAIT_TO_HANG:
			case MARIO_STATUS_WIRE_RETURN:
				if (mHealth > 2) {
					if (!onYoshi())
						SMSGetMSound()->startMarioVoice(
						    MSD_SE_MV15_EXERT_INST_02, mHealth,
						    getVoiceStatus());
				} else if (!onYoshi()) {
					SMSGetMSound()->startMarioVoice(MSD_SE_MV33_T_05, mHealth,
					                                getVoiceStatus());
				}
				break;
			case MARIO_STATUS_WIRE_WAIT:
			case MARIO_STATUS_WIRE_S_WAIT:
			case MARIO_STATUS_WIRE_WAIT_TO_S_WAIT_L:
			case MARIO_STATUS_WIRE_WAIT_TO_S_WAIT_R:
				if ((u32)(prev500_2 - MARIO_STATUS_WIRE_JUMP) > 1) {
					if (mHealth > 2) {
						if (!onYoshi())
							SMSGetMSound()->startMarioVoice(
							    MSD_SE_MV15_EXERT_INST_01, mHealth,
							    getVoiceStatus());
					} else if (!onYoshi()) {
						SMSGetMSound()->startMarioVoice(
						    MSD_SE_MV33_T_06, mHealth, getVoiceStatus());
					}
				}
				break;
			}
		}

		if ((curStatus == MARIO_STATUS_SLIP_FORE
		     || curStatus == MARIO_STATUS_SLIP_BACK)
		    && !mSoundValues.mContinuousSoundDisabled && !isRunningInWater()) {
			SMSGetMSound()->startSoundActor(MSD_SE_MA_SLIP, &mPosition, 0,
			                                nullptr, 0, 4);
		}

		if (mSoundValues.mPrevStatus == MARIO_STATUS_HIP_DROP
		    && curStatus != MARIO_STATUS_HIP_DROP) {
			if (!(curStatus & MARIO_STATUS_FLAG_UNK20000)
			    && !(curStatus & MARIO_STATUS_FLAG_RELEASING_OBJECT)) {
				SMSGetMSound()->startSoundActor(MSD_SE_MA_HIP_ATTACK,
				                                &mPosition, 0, nullptr, 0, 4);
			}
		} else if (curStatus == MARIO_STATUS_KICK_ROOF_ROLL_DOWN
		           && mSoundValues.mPrevStatus == MARIO_STATUS_HIP_DROP) {
			SMSGetMSound()->startSoundActor(MSD_SE_MA_HIP_ATTACK, &mPosition, 0,
			                                nullptr, 0, 4);
		}

		u32 statLo = mStatus & MARIO_STATUS_TYPE_AND_ID_MASK;
		if (statLo >= (MARIO_STATUS_WIRE_WAIT & MARIO_STATUS_TYPE_AND_ID_MASK)
		    && statLo <= (MARIO_STATUS_WIRE_S_WAIT_TO_WAIT_L
		                  & MARIO_STATUS_TYPE_AND_ID_MASK)
		    && mStatus != MARIO_STATUS_WIRE_ROLLING) {
			if (mWireBounceVelPrev > 0.0f && mWireBounceVel <= 0.0f) {
				SMSGetMSound()->startSoundActorWithInfo(
				    MSD_SE_OBJ_ROPE_CLEAK_A, &mWireStartPos, nullptr, mWireSag,
				    0, 0, nullptr, 0, 4);
				mWireSfxTimer    = mWireSfxDelay;
				mWireQueuedSfxID = MSD_SE_OBJ_ROPE_CLEAK_A;
			}
			if (mWireBounceVelPrev < 0.0f && mWireBounceVel >= 0.0f) {
				SMSGetMSound()->startSoundActorWithInfo(
				    MSD_SE_OBJ_ROPE_CLEAK_B, &mWireStartPos, nullptr, mWireSag,
				    0, 0, nullptr, 0, 4);
				mWireSfxTimer    = mWireSfxDelay;
				mWireQueuedSfxID = MSD_SE_OBJ_ROPE_CLEAK_B;
			}
		}

		if (mWireSfxTimer != 0) {
			mWireSfxTimer -= 1;
			if (mWireSfxTimer == 0) {
				SMSGetMSound()->startSoundActorWithInfo(
				    mWireQueuedSfxID, &mWireEndPos, nullptr, mWireSag, 0, 0,
				    nullptr, 0, 4);
			}
		}

		if (mStatus == MARIO_STATUS_WARP_IN && mStatusState == 0
		    && mStatusTimer == 1)
			SMSGetMSound()->startSoundActor(MSD_SE_MA_WARP, &mPosition, 0,
			                                nullptr, 0, 4);

		if (mStatus == MARIO_STATUS_ELECTRIC_DAMAGE && mStatusState == 0)
			SMSGetMSound()->startSoundActor(MSD_SE_MA_DAMAGE_ELEC, &mPosition,
			                                0, nullptr, 0, 4);
	}

	mSoundValues.mPrevFinalStatus = mStatus;
	mSoundValues.mPrevStatus      = curStatus;
	mSoundValues.mPrevInput       = mInput;
	mSoundValues.unk10            = unk78;
}

void TMario::animSound()
{
	mSoundFlags = mGroundPlane->getSoundMaterial();

	BOOL dirty = checkFlag(MARIO_FLAG_DIRTY);
	if (dirty) {
		if (mPollutionTypeStandingOn == POLLUTION_TYPE_SINK
		    && mSinkTimer >= mGraffitoParams.mSinkTime.get()
		                         * mGraffitoParams.mSinkDmgDepth.get())
			mSoundFlags |= MSoundSurfaceCode_DirtySinking;
		else
			mSoundFlags |= MSoundSurfaceCode_Dirty;
	} else {
		BOOL recentlyLeftWater = checkFlag(MARIO_FLAG_RECENTLY_LEFT_WATER);
		if (recentlyLeftWater || mGroundPlane->isWetGround()) {
			mSoundFlags |= MSoundSurfaceCode_Wet;
		}

		BOOL inWater = checkFlag(MARIO_FLAG_IN_ANY_WATER);
		if (inWater) {
			f32 depth = mWaterHeight - mPosition.y;
			if (depth > 30.0f)
				mSoundFlags |= MSoundSurfaceCode_DeepWater;
			else
				mSoundFlags |= MSoundSurfaceCode_ShallowWater;
		}
	}

	BOOL sinking = isSinking();
	if (sinking) {
		f32 sinkY = -(mSinkTimer / mGraffitoParams.mSinkTime.get())
		            * mGraffitoParams.mSinkHeight.get();
		if (sinkY > 30.0f)
			mSoundFlags |= MSoundSurfaceCode_DeepSinking;
		else
			mSoundFlags |= MSoundSurfaceCode_ShallowSinking;
	}

	BOOL onWire = isOnWire();
	if (onWire)
		mSoundFlags |= MSoundGroundCode_Wire;

	BOOL hasFludd = checkFlag(MARIO_FLAG_HAS_FLUDD);
	if (hasFludd)
		mSoundFlags |= 0x0;
	else
		mSoundFlags |= MSGroundNumberFlag_NoFludd;

	if (mPlayerType == PLAYER_TYPE_SHADOW_MARIO)
		mSoundFlags |= MSVoiceStatus_KageMario
		               << MSGroundNumberFlag_VoiceStatusShift;
	else if (mPlayerType == PLAYER_TYPE_MONTE_MAN)
		mSoundFlags |= MSVoiceStatus_MonteMan
		               << MSGroundNumberFlag_VoiceStatusShift;

	mSoundFlags += mHealth * (1 << MSGroundNumberFlag_HealthShift);

	if (!onYoshi()) {
		mAnmSound->animeLoop(&mPosition, getCurrentFrame(0),
		                     mModel->getFrameCtrl(0).getRate(), mSoundFlags, 4);
	}
}

void TMario::soundHitBound() { }

void TMario::soundTorocco()
{
	f32 len = getToroccoOffset().length();
	SMSGetMSound()->startSoundActorWithInfo(MSD_SE_OBJ_JET_COASTER, &mPosition,
	                                        nullptr, len, 0, 0, nullptr, 0, 4);
}

u8 TMario::getVoiceStatus()
{
	if (onYoshi())
		return MSVoiceStatus_Yoshi;

	switch (mPlayerType) {
	case PLAYER_TYPE_SHADOW_MARIO:
		return MSVoiceStatus_KageMario;
	case PLAYER_TYPE_MONTE_MAN:
		return MSVoiceStatus_MonteMan;
	}

	return MSVoiceStatus_Mario;
}

u32 TMario::startVoice(u32 param_1)
{
	if (onYoshi())
		return 0;

	return SMSGetMSound()->startMarioVoice(param_1, mHealth, getVoiceStatus());
}

u32 TMario::startVoiceIfNoVoice(u32 param_1)
{
	if (SMSGetMSound()->getMarioVoiceID(MSVoiceStatus_Mario) == -1)
		return startVoice(param_1);

	return 0;
}

void TMario::stopVoice()
{
	SMSGetMSound()->stopMarioVoice(getVoiceStatus(), MSVoiceStatus_Mario);
}

void TMario::startSoundActor(u32 param_1)
{
	SMSGetMSound()->startSoundActor(param_1, &mPosition, 0, nullptr, 0, 4);
}

TMarioSoundValues::TMarioSoundValues()
{
	mPrevStatus              = MARIO_STATUS_NONE;
	mSoundEventFlags         = MARIO_SOUND_EVENT_DEFAULT;
	mPrevFinalStatus         = MARIO_STATUS_NONE;
	mPrevInput               = 0;
	unk10                    = 0;
	mLastCollisionActorType  = 0;
	mContinuousSoundDisabled = false;
	mYoshiAirborneTimer      = 0;
	mYoshiLandingSoundTimer  = 0;
	mSpinJumpTimer           = 0;
	mThrownDownVoiceCooldown = 0;
	mThrownDownTimer         = 0;
	mLastCollisionActorType  = 0;
	mCollisionSoundTimer     = 0;
	mPrevFluddHousePercent   = 1;
	mExertVoiceCooldown      = 0;
	mSurfStartTimer          = 0;
}
