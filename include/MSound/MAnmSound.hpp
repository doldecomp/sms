#ifndef MANMSOUND_HPP
#define MANMSOUND_HPP

#include <dolphin/types.h>
#include <dolphin/mtx.h>

#include <JSystem/JAudio/JAInterface/JAIConst.hpp>
#include <JSystem/JAudio/JAInterface/JAISound.hpp>
#include <JSystem/JAudio/JAInterface/JAIAnimation.hpp>
#include <MSound/MSound.hpp>

class JAIActor;
struct JAIAnimeFrameSoundData;

class MAnmSound : public JAIAnimeSound {
public:
	MAnmSound(MSound* sound);

	virtual void startAnimSound(void* interface, u32 sound_id,
	                            JAISoundHandle* out_handle, JAIActor* actor,
	                            u8 camera_idx);

	void animeLoop(Vec* position, f32 frame, f32 speed, u32 ground_no,
	               u8 camera_idx);
	void initAnmSound(void* anim_data, u32 playback_direction, f32 frame);
	void setSpeedModifySound(JAISound* sound,
	                         JAIAnimeFrameSoundData* frame_data, f32 speed);
};

#if !defined(VERSION_GMSJ01)
class MAnmSoundMario : public MAnmSound {
public:
	// fabricated
	MAnmSoundMario(MSound* sound)
	    : MAnmSound(sound)
	{
	}

	virtual void startAnimSound(void* interface, u32 sound_id,
	                            JAISoundHandle* out_handle, JAIActor* actor,
	                            u8 camera_idx);
};
#endif

class MAnmSoundNPC : public MAnmSound {
public:
	MAnmSoundNPC(MSound* sound)
	    : MAnmSound(sound)
	    , mLoopOffset(JAIConst::random.get_uint8(255))
	{
	}

	virtual void startAnimSound(void* interface, u32 sound_id,
	                            JAISound** out_handle, JAIActor* actor,
	                            u8 camera_idx);

private:
	/* 0x98 */ u8 mLoopOffset;
};

#endif // MANMSOUND_HPP
