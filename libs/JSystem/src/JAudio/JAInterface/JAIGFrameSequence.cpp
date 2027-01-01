#include <JSystem/JAudio/JAInterface/JAIBasic.hpp>
#include <JSystem/JAudio/JAInterface/JAIGlobalParameter.hpp>
#include <JSystem/JAudio/JAInterface/JAISystemInterface.hpp>
#include <JSystem/JAudio/JAInterface/JAIParameters.hpp>
#include <JSystem/JAudio/JASystem/JASTrackMgr.hpp>
#include <JSystem/JAudio/JASystem/JASCmdStack.hpp>
#include <JSystem/JAudio/JASystem/JASVload.hpp>
#include <math.h>

void JAIBasic::stopSeq(JAISound* param_1)
{
	if (param_1->getSwBit() & JAISeqSwBit_PauseOthers) {
		for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
			JAISound* sound = mData->mSeqTrackInfo[i].mSound;
			if (param_1 != sound && sound) {
				if (sound->mState >= SOUNDSTATE_Started
				    && !(sound->getSwBit() & JAISeqSwBit_NoPause)) {
					sound->setSeqInterVolume(10, 1.0f, 10);
					JASystem::TrackMgr::handleToSeq(
					    sound->getSeqParameter()->mSeqHandle)
					    ->unPauseTrackAll();
				}
			}
		}
	}

	param_1->setMainSoundPPointer(nullptr);
	param_1->getSeqParameter()->mUpdateData = nullptr;
	if (param_1->getStatus() >= SOUNDSTATE_Started) {
		mData->releaseAutoHeapPointer(
		    param_1->getSeqParameter()->mAutoHeapPosition);
	}
	param_1->mState = SOUNDSTATE_Inactive;
	releaseSeqParameterPointer(param_1->getSeqParameter());
	releaseControllerHandle(&mData->mSeqControlBuffer, param_1);
	mData->mSeqTrackInfo[param_1->mTrack].mSound = nullptr;
}

void JAIBasic::checkEntriedSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISeqUpdateData* updateData = &mData->mSeqTrackInfo[i];
		JAISoundHandle& sound        = mData->mSeqTrackInfo[i].mSound;
		u32& requestFlags            = mData->mSeqTrackInfo[i].mRequestFlags;

		if (!sound)
			continue;

		if (!(requestFlags & JAISeqUpdateData::REQUEST_LOAD))
			continue;

		if (updateData->mLoadingFlag)
			return;

		u32 size = JASystem::Vload::checkSize(
		    mSeqArchiveHandle + (sound->mSoundID & JAISoundID_IndexMask));

		u8 pos;
		u8* ptr = (u8*)mData->checkOnMemory(
		    sound->mSoundID & JAISoundID_IndexMask, &pos);

		if (ptr == nullptr) {
			if (sound->checkSwBit(JAISeqSwBit_StayHeap)) {
				ptr = mData->getFreeStayHeapPointer(
				    size, sound->mSoundID & JAISoundID_IndexMask);
				pos                                         = 0xFF;
				sound->getSeqParameter()->mAutoHeapPosition = 0xFF;
				if (ptr == nullptr)
					sound->checkSwBit(JAISeqSwBit_AutoHeap);
			}

			if (ptr == nullptr) {
				if (sound->checkSwBit(JAISeqSwBit_AutoHeap)
				    || !sound->checkSwBit(JAISeqSwBit_StayHeap)) {
					pos = mData->checkUsefulAutoHeapPosition();
					if (pos >= JAIGlobalParameter::autoHeapMax) {
						for (int ii = 0; ii < JAIGlobalParameter::autoHeapMax;
						     ++ii) {
							if (mData->mAutoHeap[ii].mUseOrder == -1)
								continue;

							u32 j;
							for (j = 0; j < JAIGlobalParameter::seqPlayTrackMax;
							     ++j) {
								if (!mData->mSeqTrackInfo[j].mSound)
									continue;
								if (mData->mAutoHeap[ii].mSeqNumber
								    == (u8)mData->mSeqTrackInfo[j]
								           .mSound->getID()) {
									j = JAIGlobalParameter::seqPlayTrackMax;
								}
							}
							if (j == JAIGlobalParameter::seqPlayTrackMax) {
								mData->releaseAutoHeapPointer(ii);
								pos = ii;
							}
						}
						if (pos >= JAIGlobalParameter::autoHeapMax) {
							sound->stop(0);
							return;
						}
					} else if (size >= JAIGlobalParameter::autoHeapRoomSize) {
						sound->stop(0);
						return;
					}

					sound->getSeqParameter()->mAutoHeapPosition = pos;
					ptr = (u8*)mData->getFreeAutoHeapPointer(
					    sound->getSeqParameter()->mAutoHeapPosition,
					    sound->mSoundID & JAISoundID_IndexMask);
				}
			}

			if (!sound->checkSwBit(JAISeqSwBit_SyncLoad)) {
				sound->mState = SOUNDSTATE_Stored;

				s32 param = pos << 8;
				param = (i | ((sound->mSoundID & JAISoundID_IndexMask) << 16))
				        | param;
				u32 seqNumber = sound->mSoundID & JAISoundID_IndexMask;

				mData->setAutoHeapLoadedFlag(pos, 1);
				JASystem::Vload::loadFileAsync(mSeqArchiveHandle + seqNumber,
				                               ptr, 0, size, checkDvdLoadArc,
				                               param);
				updateData->mLoadingFlag = true;
			} else {
				JASystem::Vload::loadFile(
				    mSeqArchiveHandle
				        + (sound->mSoundID & JAISoundID_IndexMask),
				    ptr, 0, size);
				sound->mState = SOUNDSTATE_Prepared;
			}
		} else {
			if (ptr == (u8*)0xFFFFFFFF)
				return;

			JAISound* snd = sound;
			if (pos != 0xFF) {
				mData->getFreeAutoHeapPointer(pos, snd->mSoundID
				                                       & JAISoundID_IndexMask);
			}

			sound->getSeqParameter()->mAutoHeapPosition = pos;

			sound->mState = SOUNDSTATE_Prepared;
		}

		if (ptr != nullptr) {
			updateData->mSeqData = ptr;
			requestFlags ^= JAISeqUpdateData::REQUEST_LOAD;
		} else {
			stopSeq(sound);
		}
	}
}

void JAIBasic::checkPlayingSeqTrack(u32 trackID)
{
	JAISeqUpdateData* updateData = &mData->mSeqTrackInfo[trackID];
	JAISoundHandle& sound        = updateData->mSound;
	if (sound->getSeqParameter()->mPauseMode == 2)
		return;

	u32& requestFlags = updateData->mRequestFlags;

	JAISeqParameter* seqParam = sound->getSeqParameter();
	u32* pendingFlags         = updateData->mTrackPendingFlags;

	for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax + 1; ++j)
		pendingFlags[j] = 0;

	if (requestFlags & JAISeqUpdateData::REQUEST_STOP) {
		JAISound* snd = sound;
		if (snd->mFadeCounter == 0 || snd->mState < SOUNDSTATE_Playing) {
			if (snd->mState >= SOUNDSTATE_Started) {
				JAISystemInterface::stopSeq(seqParam->mSeqHandle);
			}
			sound->clearMainSoundPPointer();
			stopSeq(sound);
			requestFlags = 0;
			return;
		} else {
			snd->setSeqInterVolume(6, 0.0f, snd->mFadeCounter);
			sound->mState = SOUNDSTATE_Stopping;
			requestFlags ^= JAISeqUpdateData::REQUEST_STOP;
		}
	}

	if (sound != nullptr && sound->mActor != 0) {
		u32 s, e;
		u32 i;
		if (sound->mCameraIdx == 4) {
			s = 0;
			e = JAIGlobalParameter::audioCameraMax;
		} else {
			s = sound->mCameraIdx;
			e = sound->mCameraIdx + 1;
		}

		for (i = s; i < e; ++i) {
			JAISound::FabricatedPositionInfo* pi = &sound->unk1C[i];

			pi->mPrevCamSpacePos = pi->mCamSpacePos;
			MTXMultVec(mAudioCameras[i].nViewMtx, (Vec*)sound->mActorTrans,
			           &pi->mCamSpacePos);

			pi->mCameraDistance
			    = std::sqrtf(pi->mCamSpacePos.x * pi->mCamSpacePos.x
			                 + pi->mCamSpacePos.y * pi->mCamSpacePos.y
			                 + pi->mCamSpacePos.z * pi->mCamSpacePos.z);

			sound->setSeqInterVolume(
			    4,
			    (f32)(u8)(127.0f
			              * sound->setDistanceVolumeCommon(
			                  JAIGlobalParameter::distanceMax, 0)),
			    JAIGlobalParameter::distanceParameterMoveTime);

			sound->setSeqInterPan(
			    4, (f32)(u8)sound->setDistancePanCommon(),
			    JAIGlobalParameter::distanceParameterMoveTime);

			sound->setSeqInterPitch(4, sound->setPositionDopplarCommon(0x100),
			                        JAIGlobalParameter::dopplarMoveTime);
		}
	}

	if (sound != nullptr)
		sound->incPlayGameFrameCounter();

	if (requestFlags == 0)
		return;

	u8 envMax = JAIGlobalParameter::seqPlayTrackMax + 12;

	if (requestFlags & JAISeqUpdateData::REQUEST_VOLUME) {
		f32 vol = 1.0f;
		for (u8 j = 0; j < envMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mVolume[j];
			if (seqParam->mVolumeUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mVolumeUpdate ^= 1 << j;
				}
			}
			vol *= mps->mCurrentValue;
		}

		if (updateData->mSeqVolume != vol) {
			updateData->mSeqVolume = vol;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    2, vol);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_VOLUME;
		}

		if (seqParam->mVolumeUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_VOLUME;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_PAN) {
		f32 pan = 0.0f;
		for (u8 j = 0; j < envMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mPan[j];
			if (seqParam->mPanUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mPanUpdate ^= 1 << j;
				}
			}
			pan += mps->mCurrentValue - 0.5f;
		}

		pan += 0.5f;
		if (pan > 1.0f)
			pan = 1.0f;
		else if (pan < 0.0f)
			pan = 0.0f;

		if (updateData->mSeqPan != pan) {
			updateData->mSeqPan = pan;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    4, pan);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_PAN;
		}

		if (seqParam->mPanUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_PAN;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_PITCH) {
		f32 pitch = 1.0f;
		for (u8 j = 0; j < envMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mPitch[j];
			if (seqParam->mPitchUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mPitchUpdate ^= 1 << j;
				}
			}
			pitch *= mps->mCurrentValue;
		}

		if (updateData->mSeqPitch != pitch) {
			updateData->mSeqPitch = pitch;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    3, pitch);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_PITCH;
		}

		if (seqParam->mPitchUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_PITCH;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_FXMIX) {
		f32 fxmix = 0.0f;
		for (u8 j = 0; j < envMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mFxmix[j];
			if (seqParam->mFxmixUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mFxmixUpdate ^= 1 << j;
				}
				fxmix += mps->mCurrentValue;
			}
		}

		if (fxmix > 1.0f)
			fxmix = 1.0f;
		if (updateData->mSeqFxmix != fxmix) {
			updateData->mSeqFxmix = fxmix;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    5, fxmix);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_FXMIX;
		}

		if (seqParam->mFxmixUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_FXMIX;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_DOLBY) {
		f32 dolby = 1.0f;
		for (u8 j = 0; j < envMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mDolby[j];
			if (seqParam->mDolbyUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mDolbyUpdate ^= 1 << j;
				}
				dolby *= mps->mCurrentValue;
			}
		}

		if (updateData->mSeqDolby != dolby) {
			updateData->mSeqDolby = dolby;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    6, dolby);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_DOLBY;
		}

		if (seqParam->mDolbyUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_DOLBY;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TEMPO) {
		if (!mData->moveParameter(&seqParam->mTempo))
			requestFlags ^= JAISeqUpdateData::REQUEST_TEMPO;

		if (updateData->mSeqTempo != seqParam->mTempo.mCurrentValue) {
			updateData->mSeqTempo = seqParam->mTempo.mCurrentValue;
			JAISystemInterface::setSeqPortargsF32(
			    &mData->mSeqTrackInfo[trackID], JAIGlobalParameter::seqTrackMax,
			    9, seqParam->mTempo.mCurrentValue);
			pendingFlags[JAIGlobalParameter::seqTrackMax]
			    |= JASystem::Kernel::TPortArgs::UPDATE_TEMPO;
		}
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_PORT_DATA) {
		for (u8 j = 0; j < 16; ++j) {
			if (seqParam->mPortUpdate & (1 << j))
				if (!mData->moveParameter(&seqParam->mPortData[j]))
					seqParam->mPortUpdate ^= (1 << j);

			u16 readVal;
			JAISystemInterface::readPortApp(seqParam->mSeqHandle, j << 16,
			                                &readVal);
			if (readVal != (u16)seqParam->mPortData[j].mCurrentValue)
				JAISystemInterface::writePortApp(
				    seqParam->mSeqHandle, j << 16,
				    seqParam->mPortData[j].mCurrentValue);
		}
		if (seqParam->mPortUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_PORT_DATA;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_VOLUME) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mTrackVolume[j];
			if (seqParam->mTrackVolumeUpdate & (1 << j)) {
				if (!mData->moveParameter(mps))
					seqParam->mTrackVolumeUpdate ^= 1 << j;

				if (mps->mCurrentValue != updateData->mTrackVolume[j]) {
					updateData->mTrackVolume[j] = mps->mCurrentValue;
					pendingFlags[j]
					    |= JASystem::Kernel::TPortArgs::UPDATE_VOLUME;
					JAISystemInterface::setSeqPortargsF32(
					    &mData->mSeqTrackInfo[trackID], j, 2,
					    mps->mCurrentValue);
				}
			}
		}

		if (seqParam->mTrackVolumeUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_VOLUME;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_MUTE) {
		requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_MUTE;
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			if (seqParam->mMuteBits[j].mEnable == 1
			    && seqParam->mMuteBits[j].mCurrent
			           != seqParam->mMuteBits[j].mTarget) {
				JASystem::TTrack* tt
				    = JAISystemInterface::trackToSeqp(sound, j);
				if (tt != nullptr)
					tt->muteTrack(seqParam->mMuteBits[j].mTarget);
				seqParam->mMuteBits[j].mCurrent
				    = seqParam->mMuteBits[j].mTarget;
			}
		}
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_PAN) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mTrackPan[j];
			if (seqParam->mTrackPanUpdate & (1 << j)) {
				if (!mData->moveParameter(mps))
					seqParam->mTrackPanUpdate ^= 1 << j;

				if (mps->mCurrentValue != updateData->mTrackPan[j]) {
					updateData->mTrackPan[j] = mps->mCurrentValue;
					pendingFlags[j] |= JASystem::Kernel::TPortArgs::UPDATE_PAN;
					JAISystemInterface::setSeqPortargsF32(
					    &mData->mSeqTrackInfo[trackID], j, 4,
					    seqParam->mTrackPan[j].mCurrentValue);
				}
			}
		}

		if (seqParam->mTrackPanUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_PAN;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_PITCH) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mTrackPitch[j];
			if (seqParam->mTrackPitchUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mTrackPitchUpdate ^= 1 << j;
				}
				if (mps->mCurrentValue != updateData->mTrackPitch[j]) {
					updateData->mTrackPitch[j] = mps->mCurrentValue;
					pendingFlags[j]
					    |= JASystem::Kernel::TPortArgs::UPDATE_PITCH;
					JAISystemInterface::setSeqPortargsF32(
					    &mData->mSeqTrackInfo[trackID], j, 3,
					    seqParam->mTrackPitch[j].mCurrentValue);
				}
			}
		}
		if (seqParam->mTrackPitchUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_PITCH;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_FXMIX) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mTrackFxmix[j];
			if (seqParam->mTrackFxmixUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mTrackFxmixUpdate ^= 1 << j;
				}
				if (mps->mCurrentValue != updateData->mTrackFxmix[j]) {
					updateData->mTrackFxmix[j] = mps->mCurrentValue;
					pendingFlags[j]
					    |= JASystem::Kernel::TPortArgs::UPDATE_FXMIX;
					JAISystemInterface::setSeqPortargsF32(
					    &mData->mSeqTrackInfo[trackID], j, 5,
					    seqParam->mTrackFxmix[j].mCurrentValue);
				}
			}
		}

		if (seqParam->mTrackFxmixUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_FXMIX;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_DOLBY) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			JAIMoveParaSet* mps = &seqParam->mTrackDolby[j];
			if (seqParam->mTrackDolbyUpdate & (1 << j)) {
				if (!mData->moveParameter(mps)) {
					seqParam->mTrackDolbyUpdate ^= 1 << j;
				}
				if (mps->mCurrentValue != updateData->mTrackDolby[j]) {
					updateData->mTrackDolby[j] = mps->mCurrentValue;
					pendingFlags[j]
					    |= JASystem::Kernel::TPortArgs::UPDATE_DOLBY;
					JAISystemInterface::setSeqPortargsF32(
					    &mData->mSeqTrackInfo[trackID], j, 6,
					    seqParam->mTrackDolby[j].mCurrentValue);
				}
			}
		}

		if (seqParam->mTrackDolbyUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_DOLBY;
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_INTERRUPT) {
		requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_INTERRUPT;
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			u8* sw = &seqParam->mTrackInterruptSwitch[j];
			if (*sw == 1) {
				pendingFlags[j] |= JASystem::Kernel::TPortArgs::
				    UPDATE_APPLICATION_INTERRUPT;
				JAISystemInterface::setSeqPortargsU32(
				    &mData->mSeqTrackInfo[trackID], j, 8, 1);
				*sw = 0;
			}
		}
	}

	if (requestFlags & JAISeqUpdateData::REQUEST_TRACK_PORT_DATA) {
		for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax; ++j) {
			u16* ports = seqParam->mTrackPortData[j];
			if (seqParam->mTrackPortUpdate & (1 << j)) {
				seqParam->mTrackPortUpdate ^= 1 << j;
				for (u8 k = 0; k < 16; ++k) {
					if (seqParam->mTrackPortDataUpdate[j] & (1 << k)) {
						JAISystemInterface::writePortApp(
						    seqParam->mSeqHandle,
						    sound->getTrackPortRoute(j, k), ports[k]);
						seqParam->mTrackPortDataUpdate[j] ^= 1 << k;
					}
				}
			}
		}

		if (seqParam->mTrackPortUpdate == 0)
			requestFlags ^= JAISeqUpdateData::REQUEST_TRACK_PORT_DATA;
	}
}

void JAIBasic::checkPlayingSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISoundHandle& sound = mData->mSeqTrackInfo[i].mSound;
		if (sound && sound->mState >= SOUNDSTATE_Playing) {
			checkPlayingSeqTrack(i);
			for (u8 j = 0; j < JAIGlobalParameter::seqTrackMax + 1; ++j) {
				if (mData->mSeqTrackInfo[i].mTrackPendingFlags[j] != 0) {
					JAISystemInterface::setSeqPortargsU32(
					    &mData->mSeqTrackInfo[i], j, 1,
					    mData->mSeqTrackInfo[i].mTrackPendingFlags[j]);

					mData->mSeqTrackInfo[i].mTrackCommands[j].mCmd.mQueue
					    = nullptr;
					mData->mSeqTrackInfo[i]
					    .mTrackCommands[j]
					    .mCmd.addPortCmdOnce();
				}
			}
		}
	}
}

void JAIBasic::checkStoppedSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISoundHandle& sound = mData->mSeqTrackInfo[i].mSound;

		if (!sound)
			continue;

		if (sound->mState == SOUNDSTATE_Playing
		    || sound->mState == SOUNDSTATE_Stopping) {
			u8 seqState = JAISystemInterface::checkSeqActiveFlag(
			    sound->getSeqParameter()->mSeqHandle);
			if (seqState == 0) {
				sound->clearMainSoundPPointer();
				stopSeq(sound);
				mData->mSeqTrackInfo[i].mRequestFlags = 0;
			}
		}
	}
}

void JAIBasic::checkStartedSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISoundHandle& sound = mData->mSeqTrackInfo[i].mSound;

		if (!sound)
			continue;

		if (sound->mState == SOUNDSTATE_Started) {
			u8 seqState = JAISystemInterface::checkSeqActiveFlag(
			    sound->getSeqParameter()->mSeqHandle);
			if (seqState != 0) {
				sound->mState = SOUNDSTATE_Playing;
				JAISystemInterface::trackInit(&mData->mSeqTrackInfo[i]);
			}
		}
	}
}

void JAIBasic::checkFadeoutSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISoundHandle& sound = mData->mSeqTrackInfo[i].mSound;

		if (!sound)
			continue;

		if (sound->mState == SOUNDSTATE_Stopping
		    && sound->getSeqInterVolume(6) == 0.0f) {
			JAISystemInterface::stopSeq(sound->getSeqParameter()->mSeqHandle);
			sound->clearMainSoundPPointer();
			stopSeq(sound);
			mData->mSeqTrackInfo[i].mRequestFlags = 0;
		}
	}
}

void JAIBasic::checkReadSeq()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISeqUpdateData* updateData = &mData->mSeqTrackInfo[i];
		JAISoundHandle& sound        = updateData->mSound;
		if (!sound)
			continue;
		if (sound->mState != SOUNDSTATE_Prepared)
			continue;
		if (sound->getSeqParameter()->mWaitSceneSet != 0xffffffff)
			continue;
		if (sound->getSeqParameter()->mUpdateData->mPrepareFlag)
			continue;

		u32 lVar2 = JASystem::Vload::checkSize(
		    mSeqArchiveHandle + (sound->mSoundID & JAISoundID_IndexMask));
		int uVar3 = JAISystemInterface::setSeqData(
		    nullptr, updateData->mSeqData, lVar2,
		    JASystem::Player::SEQ_PLAYMODE_UNK_0);

		sound->getSeqParameter()->mSeqHandle = uVar3;
		sound->getSeqParameter();
		if (sound->getSeqParameter()->mSeqHandle != -1) {
			mData->initSeqTrackInfoParameter(sound->mTrack);
			sound->mState = SOUNDSTATE_Started;
			if (sound->mFadeCounter > 1) {
				sound->setSeqInterVolume(6, 0.0f, 0);
				sound->setSeqInterVolume(6, 1.0f, sound->mFadeCounter);
			}
			if (updateData->mPauseMode != 0) {
				sound->setPauseMode(updateData->mPauseMode,
				                    updateData->mPauseVolume);
				updateData->mSeqVolume = 1.1f;
			}
			setSeExtParameter(sound);
			checkPlayingSeqTrack(i);
			if (sound != nullptr) {
				JAISystemInterface::rootInit(updateData);
				JAISystemInterface::startSeq(
				    sound->getSeqParameter()->mSeqHandle);
			}
		} else {
			JAISound* snd = sound;
			stopSeq(snd);
		}
	}
}

void JAIBasic::checkSeqWave()
{
	for (int i = 0; i < JAIGlobalParameter::seqPlayTrackMax; ++i) {
		JAISeqUpdateData* updateData = &mData->mSeqTrackInfo[i];
		JAISoundHandle& sound        = updateData->mSound;
		if (!sound)
			continue;
		if (!sound->getSeqParameter())
			continue;
		if (sound->getSeqParameter()->mWaitSceneSet == 0xffffffff)
			continue;
		if (mFinishedSceneSet == 0xffffffff)
			continue;

		u32 id          = sound->getSeqParameter()->mWaitSceneSet;
		u32 finished    = mFinishedSceneSet;
		bool exactMatch = finished == id;

		JAISound* snd = sound;
		if (exactMatch || id == 0xff00ff00
		    || ((finished & 0xffff0000) == (id & 0xffff0000) && id == 0xffff)
		    || ((finished & 0xffff) == (id & 0xffff) && id == 0xffff0000)) {
			snd->getSeqParameter()->mWaitSceneSet = 0xffffffff;
		}
	}
}

void JAIBasic::checkDvdLoadArc(u32 param_1)
{
	u8 hi   = param_1 >> 8;
	u8 lo   = param_1 & 0xff;
	u16 hi2 = ((param_1 >> 16) & JAISoundID_IndexMask);
	if (hi != 0xff)
		basic->mData->setAutoHeapLoadedFlag(hi, 0);

	if (lo < 0xFE) {
		JAISound* sound = basic->mData->mSeqTrackInfo[lo].mSound;
		basic->mData->mSeqTrackInfo[lo].mLoadingFlag = false;
		if (sound && sound->mState == SOUNDSTATE_Stored
		    && hi2 == (sound->mSoundID & JAISoundID_IndexMask))
			sound->mState = SOUNDSTATE_Prepared;
		else
			basic->mData->releaseAutoHeapPointer(hi);
	} else if (lo == 0xFE) {
		basic->mData->releaseAutoHeapPointer(hi);
	}
}
