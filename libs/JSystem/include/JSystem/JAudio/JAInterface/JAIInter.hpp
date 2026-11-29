#ifndef JAIINTER_HPP
#define JAIINTER_HPP

#include <dolphin/types.h>
#include <dolphin/dvd.h>
#include <JSystem/JAudio/JASystem/JASDSPInterface.hpp>
#include <JSystem/JAudio/JASystem/JASDSPChannel.hpp>

namespace JAInter {
namespace StreamLib {
	void stop();
	void setOutputMode(u32 mode);
	void setPauseFlag(u8 flag);
	void clearPauseFlag(u8 flag);
	u8 getPlayingFlag();
	void setVolume(f32 volume);
	void setPitch(f32 pitch);
	void setPan(f32 pan);
	void setPrepareFlag(u8 flag);
	void start(char* filename, u32 mode, void* param);
	void Play_DirectPCM(JASystem::TDSPChannel* channel, s16* buffer,
	                    u16 buffer_sample_count, u32 playback_sample_count);
	void init(bool mode);
	u32 getNeedBufferSize();
	void allocBuffer(void* buffer, s32 size);
	void deallocBuffer();
	bool checkBufferStatus();
	void setBufferMode(bool mode);
	void sync(s32 param);
	void Hvqm_SetAudioDmaBuffers(u32 buffers);
	u8 getPrepareFlag();
	void setDecodedBufferBlocks(u32 blocks);
	void LoopInit();
	u32 Get_DirectPCM_LoopRemain(JASystem::DSPInterface::DSPBuffer* buffer);
	u32 Get_DirectPCM_Counter(JASystem::DSPInterface::DSPBuffer* buffer);
	u32 Get_DirectPCM_Remain(JASystem::DSPInterface::DSPBuffer* buffer);
} // namespace StreamLib
} // namespace JAInter

#endif // JAIINTER_HPP
