#include <MSound/MAnmSound.hpp>
#include <MSound/MSHandle.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

MAnmSound::MAnmSound(MSound* sound) { mData = nullptr; }

void MAnmSound::initAnmSound(void* anim_data, u32 playback_direction, f32 frame)
{
	initActorAnimSound(anim_data, playback_direction, frame);
}

void MAnmSound::animeLoop(Vec* position, f32 frame, f32 speed, u32 ground_no,
                          u8 camera_idx)
{
	if (mData != nullptr)
		setAnimSoundVec(JAIBasic::getInterface(), position, frame, speed,
		                ground_no, camera_idx);
}

#if !defined(VERSION_GMSJ01)
void MAnmSound::startAnimSound(void* interface, u32 sound_id,
                               JAISoundHandle* out_handle, JAIActor* actor,
                               u8 camera_idx)
{
	if (MSGMSound->gateCheck(sound_id)) {
		MSoundSESystem::MSoundSE::startSoundActorInner(sound_id, out_handle,
		                                               actor, 0, camera_idx);
	}
}

void MAnmSound::setSpeedModifySound(JAISound* sound,
                                    JAIAnimeFrameSoundData* frame_data,
                                    f32 speed)
{
	if (MSound::getSwitch(sound->getID(), MSSeSwBit_AnimeSpeed,
	                      MSSeSwBit_AnimeSpeedShift))
		JAIAnimeSound::setSpeedModifySound(sound, frame_data, speed);
}
#endif

#if defined(VERSION_GMSJ01)
void MAnmSound::startAnimSound(void* interface, u32 sound_id,
                               JAISoundHandle* out_handle, JAIActor* actor,
                               u8 camera_idx)
#else
void MAnmSoundMario::startAnimSound(void* interface, u32 sound_id,
                                    JAISoundHandle* out_handle, JAIActor* actor,
                                    u8 camera_idx)
#endif
{
	if (MSGMSound->gateCheck(sound_id)) {
		u32 category = MSGMSound->getSoundCategory(sound_id);
		switch (category) {
		case MSoundCategory_Fludd:
			if ((actor->mGroundNumber & MSGroundNumberFlag_NoFludd)
			    == MSGroundNumberFlag_NoFludd)
				return;
			break;

		case MSoundCategory_MarioVoice:
			MSGMSound->startMarioVoice(
			    sound_id,
			    (actor->mGroundNumber & MSGroundNumberFlag_HealthMask)
			        >> MSGroundNumberFlag_HealthShift,
			    (actor->mGroundNumber & MSGroundNumberFlag_VoiceStatusMask)
			        >> MSGroundNumberFlag_VoiceStatusShift);
			return;
		}

		MSoundSESystem::MSoundSE::startSoundActorInner(sound_id, out_handle,
		                                               actor, 0, camera_idx);
	}
}

#if defined(VERSION_GMSJ01)
void MAnmSound::setSpeedModifySound(JAISound* sound,
                                    JAIAnimeFrameSoundData* frame_data,
                                    f32 speed)
{
	if (MSound::getSwitch(sound->getID(), MSSeSwBit_AnimeSpeed,
	                      MSSeSwBit_AnimeSpeedShift))
		JAIAnimeSound::setSpeedModifySound(sound, frame_data, speed);
}
#endif

f32 MSMarioPosVolume::getDistFromMario(const Vec& pos)
{
	if (MSGMSound->cameraLooksAtMario())
		return MSGMSound->getPlayerDistance(&pos, 0);
	return 0.0f;
}

void MAnmSoundNPC::startAnimSound(void* interface, u32 sound_id,
                                  JAISound** out_handle, JAIActor* actor,
                                  u8 camera_idx)
{
	if (MSGMSound->gateCheck(sound_id)) {
		JAIAnimeSoundData* animData = mData;

		u32 playbackFlags = animData->mEntries[mDataCounter].unk10 & 0xFFFF0000;
		if (playbackFlags) {
			if (playbackFlags & 0xFF000000) {
				u32 loopInterval
				    = (animData->mEntries[mDataCounter].unk10 >> 24) + 1;
				if (mLoopCount != 0) {
					// Probably still wrong? Maybe a modulo inline or something?
					u32 loopOffset = mLoopOffset % loopInterval;
					if ((mLoopCount + loopOffset) % loopInterval != 0)
						return;
				}
			}

			if (playbackFlags & 0xFF0000) {
				u8 randomWeight = animData->mEntries[mDataCounter].unk10 >> 16;
				if (JAIConst::random.get_uint8(randomWeight + 1))
					return;
			}
		}

		if (MSoundSESystem::MSoundSE::checkMonoSound(sound_id, actor)) {
			MSoundSESystem::MSoundSE::startSoundActorInner(
			    sound_id, out_handle, actor, 0, camera_idx);

			if (*out_handle != nullptr
			    && !(animData->mEntries[mDataCounter].unk10 & 0x8000)) {

				f32 volume = 1.0f;

				f32 distance
				    = MSMarioPosVolume::getDistFromMario(*actor->mTranslation);

				if (distance != 0.0f)
					volume = MSHandle::calcVolume(
					    distance, 2000.0f, 600.0f,
					    animData->mEntries[mDataCounter].unk10 >> 12 & 7, 8);

				(*out_handle)->setSeInterVolume(0, volume, 0, 0);
			}
		}
	}
}
