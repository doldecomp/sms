#ifndef MSOUND_HPP
#define MSOUND_HPP

#include <dolphin/types.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <macros.h>

#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JAudio/JASystem/JASTrackMgr.hpp>
#include <JSystem/JAudio/JASystem/JASWaveArcLoader.hpp>
#include <JSystem/JAudio/JAInterface/JAISound.hpp>
#include <JSystem/JAudio/JAInterface/JAIBasic.hpp>
#include <JSystem/JAudio/JAInterface/JAIGlobalParameter.hpp>
#include <MSound/MSSceneWave.hpp>
#include <MSound/MSoundSE.hpp>
#include <MSound/SoundEffects.hpp>
#include <math.h>

class JAIActor;
class JAICamera;
struct JAIAnimeFrameSoundData;
class MSModBgm;
class MSBgmXFade;

// based on values in AudioRes/mSound.asn.
enum MSoundCategory {
	MSoundCategory_Fludd       = 0,
	MSoundCategory_Mario       = 1,
	MSoundCategory_Enemy       = 2,
	MSoundCategory_Object      = 3,
	MSoundCategory_System      = 4,
	MSoundCategory_Environment = 5,
	MSoundCategory_Water       = 6,
	MSoundCategory_MarioVoice  = 7,
	MSoundCategory_Npc         = 8,
	MSoundCategory_Bgm         = 16,
	MSoundCategory_Stream      = 17,
};

enum MSSeSwBit {
	MSSeSwBit_AnimeSpeed                 = 0x00100000,
	MSSeSwBit_AnimeSpeedShift            = 20,
	MSSeSwBit_ModDistanceVolume          = 0x00200000,
	MSSeSwBit_RandomVolumePSlopeMask     = 0x00C00000,
	MSSeSwBit_RandomVolumePSlopeShift    = 22,
	MSSeSwBit_RandomVolumeCSlopeMask     = 0x03000000,
	MSSeSwBit_RandomVolumeCSlopeShift    = 24,
	MSSeSwBit_RandomVolumeAmplitudeMask  = 0x0C000000,
	MSSeSwBit_RandomVolumeAmplitudeShift = 26,
	MSSeSwBit_RandomIDWeightMask         = 0x70000000,
	MSSeSwBit_RandomIDWeightShift        = 28,
	MSSeSwBit_RandomID                   = 0x80000000,
};

// Based on values names in mSound.asn and
// https://smswiki.shoutwiki.com/wiki/Docs/Collision#Collision_Sound
enum MSoundGroundCode {
	MSoundGroundCode_Stone     = 0x00, // MSD_SE_MA_WALK_STONE_L_HEEL
	MSoundGroundCode_StnSnd    = 0x01, // MSD_SE_MA_WALK_STN_SND_LH
	MSoundGroundCode_Marble    = 0x02, // MSD_SE_MA_WALK_MARBLE_L_H
	MSoundGroundCode_SoilSld   = 0x03, // MSD_SE_MA_WALK_SOIL_SLD_LH1
	MSoundGroundCode_Soil      = 0x04, // MSD_SE_MA_WALK_SOIL_LH
	MSoundGroundCode_Sand      = 0x05, // MSD_SE_MA_WALK_SAND_L
	MSoundGroundCode_Gravel    = 0x06, // MSD_SE_MA_WALK_GRAVEL_L
	MSoundGroundCode_WoodBoard = 0x07, // MSD_SE_MA_WALK_WOODBOARD_LH
	MSoundGroundCode_WoodThn   = 0x08, // MSD_SE_MA_WALK_WOOD_THN_LH1
	MSoundGroundCode_Wood      = 0x09, // MSD_SE_MA_WALK_WOOD_LH
	MSoundGroundCode_WoodSq    = 0x0A, // MSD_SE_MA_WALK_WOOD_SQ_LH1
	MSoundGroundCode_MetalNet  = 0x0B, // MSD_SE_MA_WALK_METALNET_LH1
	MSoundGroundCode_MetalVc   = 0x0C, // MSD_SE_MA_WALK_METAL_VC_LH1
	MSoundGroundCode_MetalSl   = 0x0D, // MSD_SE_MA_WALK_METAL_SL_LH1
	MSoundGroundCode_Branch    = 0x0E, // MSD_SE_MA_WALK_BRANCH_L1
	MSoundGroundCode_TallGrass = 0x0F, // MSD_SE_MA_WALK_TALLGRASS_L
	MSoundGroundCode_Lawn      = 0x10, // MSD_SE_MA_WALK_LAWN_L
	MSoundGroundCode_Straw     = 0x11, // MSD_SE_MA_WALK_STRAW_LH1
	MSoundGroundCode_RoofTile  = 0x12, // MSD_SE_MA_WALK_ROOFTILE_LH
	MSoundGroundCode_RoofTotan = 0x13, // MSD_SE_MA_WALK_ROOFTOTAN_LH
	MSoundGroundCode_RoofHood  = 0x14, // MSD_SE_MA_WALK_ROOF_HOOD_L1
	MSoundGroundCode_Wire      = 0x15, // MSD_SE_MA_WALK_WIRE_L1
	MSoundGroundCode_Table     = 0x16, // MSD_SE_MA_WALK_TABLE_LH
	MSoundGroundCode_Bed       = 0x17, // MSD_SE_MA_WALK_BED_LH
	MSoundGroundCode_Carpet    = 0x18, // MSD_SE_MA_WALK_CARPET_LH1
	MSoundGroundCode_Chair     = 0x19, // MSD_SE_MA_WALK_CHAIR_LH1
	MSoundGroundCode_UNK1A     = 0x1A, // (dummy) in all eight footstep slots
	MSoundGroundCode_Glass     = 0x1B, // MSD_SE_MA_WALK_GLASS_LH
	MSoundGroundCode_WallCol   = 0x1C, // MSD_SE_MA_WALL_COL_SOFT (wall impact)
	MSoundGroundCode_StallJump = 0x1D, // MSD_SE_MA_STALL_JUMP (force jump)
	MSoundGroundCode_Kinoko    = 0x1E, // MSD_SE_MA_WALK_KINOKO_L
	MSoundGroundCode_Carpet2   = 0x1F, // MSD_SE_MA_WALK_CARPET2_LH1
};

enum MSoundSurfaceCode {
	MSoundSurfaceCode_None           = 0,
	MSoundSurfaceCode_ShallowWater   = 0x100,
	MSoundSurfaceCode_DeepWater      = 0x200,
	MSoundSurfaceCode_ShallowSinking = 0x300,
	MSoundSurfaceCode_DeepSinking    = 0x400,
	MSoundSurfaceCode_Dirty          = 0x500,
	MSoundSurfaceCode_DirtySinking   = 0x600,
	MSoundSurfaceCode_Wet            = 0x700,
};

enum MSVoiceStatus {
	MSVoiceStatus_Mario     = 0,
	MSVoiceStatus_Yoshi     = 1,
	MSVoiceStatus_KageMario = 2,
	MSVoiceStatus_MonteMan  = 6,
};

enum MSGroundNumberFlag {
	MSGroundNumberFlag_GroundCodeMask   = 0x000000FF,
	MSGroundNumberFlag_SurfaceCodeMask  = 0x00000F00,
	MSGroundNumberFlag_NoFludd          = 0x00001000,
	MSGroundNumberFlag_HealthMask       = 0x0F000000,
	MSGroundNumberFlag_HealthShift      = 24,
	MSGroundNumberFlag_VoiceStatusMask  = 0xF0000000,
	MSGroundNumberFlag_VoiceStatusShift = 28,
};

enum MSBgmSwBit {
	MSBgmSwBit_YoshiPercussion = 0x10000000,
};

enum MSSeGate {
	MSSeGate_None       = 0,
	MSSeGate_Continuous = 1 << 0,
	MSSeGate_OneShot    = 1 << 1,
	MSSeGate_All        = MSSeGate_Continuous | MSSeGate_OneShot,
};

enum MSSeqSyncRequest {
	MSSeqSync_InitTrack                 = 0,
	MSSeqSync_UpdateWaterFilter         = 12,
	MSSeqSync_InitWaterFilter           = 13,
	MSSeqSync_GetTimerInterval          = 15,
	MSSeqSync_CountSeVoices             = 20,
	MSSeqSync_InitTrackAutoMix          = 30,
	MSSeqSync_RequestShineAppearFanfare = 40,
	MSSeqSync_GetUkuleleStage           = 110,
	MSSeqSync_ToggleUkulele             = 120,
	MSSeqSync_GetUkulele                = 121,
};

class MSSeCallBack {
public:
	static u16 setParameterSeqSync(JASystem::TTrack*, u16);
	static u16 setWaterFilter(u16);
	static void setWaterCameraFir(bool);
	static u16 smTrackCategory[];
	static u8 smPolifonic[];
	static u16 smWaterFilter;
};

namespace MSLoadWave {
bool loadWaveBackword(int, int);
}

namespace MSMarioPosVolume {
f32 getDistFromMario(const Vec&);
}

class MSound : public JAIBasic {
public:
	MSound(JKRHeap*, JKRHeap*, u32, u8*, u8*, u32);
	~MSound() { }

	virtual JAISound* makeSound(u32);
	virtual u32 getMapInfoGround(u32) { return 0; }
	virtual void setSeExtParameter(JAISound*);
	virtual void setRegisterTrackCallback();
	virtual void loadGroupWave(s32, s32);

	static MSound* getMSound();

	void initSound();
	void mainLoop();
#if !defined(VERSION_GMSJ01)
	f32 getDistPowFromCamera(const Vec& pos);
#endif
	void exitStage();
	void enterStage(MS_SCENE_WAVE, u8, u8);
	void loadWave(MS_SCENE_WAVE);
	void cleanUpAramWave(u8);
	bool checkWaveOnAram(MS_SCENE_WAVE);
	bool checkSeqOnMemory(u32);

	void stopAllSound();
	void fadeOutAllSound(u32 fadeout);
	void stopAllSeInCategory(u8, u32);
	void setCategoryAllVolume(u8, f32, u32, u8);
	void setCategoryVOLs(u16, f32);
	void setCategoryVOLsDefault(u16);

	void pauseOn(bool);
	void pauseOff(u8);
	void talkModeIn(bool);
	void talkModeOut();
	void demoModeIn(u16, bool);
	void demoModeOut(bool);

	void setPlayerInfo(Vec*, Vec*, MtxPtr, bool);
	void setCameraInfo(Vec*, Vec*, MtxPtr, u32);
	f32 getDistFromCamera(Vec*);
	bool cameraLooksAtMario();

	void startSoundSet(u32, const Vec*, u32, f32, u32, u32, u8);
	void startSoundSetGrp(u32, const Vec*, u32, f32, u32, u32, u8);
	void startSoundActorSpecial(u32 id, const Vec* position, f32, f32,
	                            u32 ground_no, JAISoundHandle* out_handle, u32,
	                            u8);
	void startBeeSe(Vec*, u32);

	u32 startMarioVoice(u32 sound_id, s16 health, u8 voice_status);
	void stopMarioVoice(u32 sound_id, u8 voice_status);
	u32 getMarioVoiceID(u8 voice_status);
	void* checkMarioVoicePlaying(u8 voice_status);

	void playTimer(u32);
	void requestShineAppearFanfare();

	u32 getWallSound(u32, f32);
	u32 getBstPitch(u32);
	static u32 getBstSwitch(u32 sound_id);
	static u32 getSwitch(u32 sound_id, u32 mask, u32 offset);
	bool gateCheck(u32);

	bool resetAudioAll(u16);

	// real
	void startSoundSystemSE(u32 id, u32 param_2, JAISoundHandle* out_handle,
	                        u32 fade)
	{
		if (gateCheck(id))
			MSoundSESystem::MSoundSE::startSoundSystemSE(id, param_2,
			                                             out_handle, fade);
	}

	// fabricated
	u8 getSeGateMask() const { return mSeGateMask; }

	// fabricated
	void setOutputMode(u32 mode)
	{
		JAIGlobalParameter::setParamSoundOutputMode(mode);
	}

	// fabricated and wrong place?
	u32 getSoundCategory(u32 sound_id)
	{
		u32 type     = sound_id >> 30;
		u32 category = (sound_id & 0xF000) >> JAISoundID_CategoryShift;

		if (type == 0)
			return category;

		if (type == 2)
			return MSoundCategory_Bgm;

		if (type == 3)
			return MSoundCategory_Stream;

		return 0xffffffff;
	}

	// fabricated
	f32 getPlayerDistance(const Vec* pos, u8 player_index)
	{
		const Vec* playerPos = unkAC[player_index].mPosition;
		f32 distanceSquared  = std::powf(pos->x - playerPos->x, 2.0f)
		                      + std::powf(pos->y - playerPos->y, 2.0f)
		                      + std::powf(pos->z - playerPos->z, 2.0f);
		return std::sqrtf(distanceSquared);
	}

	// Fabricated, very likely due to real startSoundSystemSE
	void startSoundActor(u32 id, const Vec* position, u32 ground_no,
	                     JAISoundHandle* out_handle, u32 fade, u8 camera_idx)
	{
		if (gateCheck(id))
			MSoundSESystem::MSoundSE::startSoundActor(
			    id, position, ground_no, out_handle, fade, camera_idx);
	}

	// fabricated
	void startFerrisWheelSound(const Vec* position)
	{
		startSoundActor(MSD_SE_OBJ_MAHRE_GATE_LIGHT, position, 0, &unk80, 0, 4);
	}

	void startSoundActorWithInfo(u32 id, const Vec* position, Vec* param_3,
	                             f32 param_4, u32 param_5, u32 ground_no,
	                             JAISoundHandle* out_handle, u32 fade,
	                             u8 camera_idx)
	{
		if (gateCheck(id))
			MSoundSESystem::MSoundSE::startSoundActorWithInfo(
			    id, position, param_3, param_4, param_5, ground_no, out_handle,
			    fade, camera_idx);
	}

	void startSeRandPlay(u32 sound_id, u32 vec_idx)
	{
		if (gateCheck(sound_id))
			MSoundSESystem::MSRandPlay::startSeRandPlay(sound_id, vec_idx);
	}

	void startForceJumpSound(Vec* position, u32 sound_flags, f32 param_3,
	                         u32 param_4)
	{
		u32 id;
		switch (sound_flags & MSGroundNumberFlag_GroundCodeMask) {
		case MSoundGroundCode_Wire:
		case MSoundGroundCode_Bed:
		case MSoundGroundCode_StallJump:
			id = MSD_SE_MA_STALL_JUMP;
			break;

		case MSoundGroundCode_Kinoko:
		default:
			if (param_4 < 0x1770)
				id = MSD_SE_MA_ROPE_JUMP_A;
			else if (param_4 < 0x2EE0)
				id = MSD_SE_MA_ROPE_JUMP_B;
			else
				id = MSD_SE_MA_ROPE_JUMP_C;
			break;
		}

		if (gateCheck(id))
			startSoundActor(id, position, 0, nullptr, 0, 4);
	}

public:
#if !defined(VERSION_GMSJ01)
	/* 0x94 */ u32 mLastMarioVoice;
	/* 0x98 */ bool mWaterFirEnabled;
	/* 0x9A */ u16 mTimerSyncValue;
#else
	/* 0x94 */ u16 mTimerSyncValue;
#endif
	/* 0x98 */ MSModBgm* unk98;
	/* 0x9C */ MSBgmXFade* unk9C;
	/* 0xA0 */ u32 unkA0;
	/* 0xA4 */ u32 unkA4;
	/* 0xA8 */ u8 mSeGateMask;
	/* 0xAC */ JAICamera unkAC[2];
	/* 0xC4 */ JAISound* unkC4;
	/* 0xC8 */ u8 unkC8[5];
	/* 0xCD */ u8 unkCD;
	/* 0xCE */ u8 unkCE;
	/* 0xCF */ u8 unkCF;
	/* 0xD0 */ u8 unkD0;
	/* 0xD1 */ u8 unkD1;
};

extern MSound* MSGMSound;
extern JAIBasic* MSGBasic;
extern MSound* gpMSound;

// real
inline MSound* SMSGetMSound()
{
	ASSERTLINE(__LINE__, gpMSound != NULL);
	return gpMSound;
}

#endif // MSOUND_HPP
