#include <MSound/MSSetSound.hpp>
#include <JSystem/JAudio/JAInterface/JAIConst.hpp>
#include <JSystem/JAudio/JALibrary/JALSystem.hpp>
#include <MSound/MSoundStruct.hpp>
#include <MSound/MSound.hpp>

// rogue
#include <MSound/MSoundBGM.hpp>

MSSetSound* MSSetSound::smSetSound[9];

void MSSetSound::init()
{
	smSetSound[0] = new MSSetSound(
	    MSD_SE_WT_GND, "放水着地音", 2, 7, 6, 4, 184.0f, 1, 22.12f, 150.0f,
	    0.85f, 0.937f, 295.2f, 0, 937.3f, 0xaf, 0.95f, 0.97f, 51.63f, false);

	smSetSound[1]
	    = new MSSetSound(MSD_SE_ERASE_SCRAWL, "落書き消し音", 2, 4, 7, 5,
	                     100.0f, 1, 11.0f, 17000.0f, 0.52f, 0.9f, 221.78f, 0x16,
	                     8000.0f, 0xfa, 0.81f, 1.35f, 153.73f, true);

	smSetSound[2]
	    = new MSSetSound(MSD_SE_HINOKURI_LIQUID_GND, "ヒノクリ汚染着地音", 2, 9,
	                     15, 18, 100.0f, 1, 44.0f, 3.0f, 1.0f, 1.0f, 0.0f, 0xf,
	                     200.0f, 0xb4, 1.0f, 1.0f, 0.0f, false);

	smSetSound[3] = new MSSetSound(MSD_SE_EF_FIRE, "火柱", 2, 9, 15, 18, 100.0f,
	                               1, 44.0f, 3.0f, 1.0f, 1.0f, 0.0f, 0xf,
	                               200.0f, 0xb4, 1.0f, 1.0f, 0.0f, false);

	smSetSound[4] = new MSSetSound(MSD_SE_EF_ELEC, "電気柱", 2, 9, 15, 18,
	                               100.0f, 1, 44.0f, 3.0f, 1.0f, 1.0f, 0.0f,
	                               0xf, 200.0f, 0xb4, 1.0f, 1.0f, 0.0f, false);

	smSetSound[5] = new MSSetSound(MSD_SE_PO_WT_DRY_UP, "水乾燥音", 2, 4, 1, 10,
	                               320.0f, 1, 44.0f, 3.0f, 1.0f, 1.0f, 0.0f,
	                               0xf, 200.0f, 0xb4, 1.0f, 1.0f, 0.0f, false);

	smSetSound[6]
	    = new MSSetSound(MSD_SE_EN_COMMON_W_HIT_OK, "水ヒットマーク", 2, 3, 10,
	                     2, 300.0f, 1, 22.12f, 150.0f, 0.85f, 0.937f, 295.2f, 0,
	                     937.3f, 0xaf, 0.95f, 0.97f, 51.63f, true);

	smSetSound[7]
	    = new MSSetSound(MSD_SE_WT_INTO_WATER, "放水着地音", 2, 7, 6, 4, 184.0f,
	                     1, 22.12f, 150.0f, 0.85f, 0.937f, 295.2f, 0, 937.3f,
	                     0xaf, 0.95f, 0.97f, 51.63f, false);

	smSetSound[8]
	    = new MSSetSound(MSD_SE_BS_MANTA_ATTACK, "マンタ襲撃声", 3, 4, 63, 4,
	                     184.0f, 1, 22.12f, 150.0f, 0.94f, 0.815f, 280.2f, 0,
	                     937.3f, 0xaf, 0.95f, 0.97f, 51.63f, false);
}

bool MSSetSound::startSoundSet(u32 param1, const Vec* param2, u32 param3,
                               f32 param4, u32 param5, u32 param6, u8 param7)
{
	if (!MSGMSound->gateCheck(param1))
		return false;

	MSSetSoundTL<MSSetSound>* which = nullptr;
	switch (param1) {
		// clang-format off
	case MSD_SE_WT_GND: which = smSetSound[0]; break;
    case MSD_SE_ERASE_SCRAWL: which = smSetSound[1]; break;
	case MSD_SE_HINOKURI_LIQUID_GND: which = smSetSound[2]; break;
	case MSD_SE_EF_FIRE: which = smSetSound[3]; break;
	case MSD_SE_EF_ELEC: which = smSetSound[4]; break;
	case MSD_SE_PO_WT_DRY_UP:  which = smSetSound[5]; break;
	case MSD_SE_EN_COMMON_W_HIT_OK: which = smSetSound[6]; break;
	case MSD_SE_WT_INTO_WATER: which = smSetSound[7]; break;
	case MSD_SE_BS_MANTA_ATTACK: which = smSetSound[8]; break;
		// clang-format on
	}

	if (which)
		return which->startSoundSetDyna(param1, param2, param3, param4, param5,
		                                param6, param7, nullptr);

	return false;
}

bool MSSetSoundGrp::startSoundSetGrp(u32 param1, const Vec* param2, u32 param3,
                                     f32 param4, u32 param5, u32 param6,
                                     u8 param7)
{
	if (!MSGMSound->gateCheck(param1))
		return false;

	MSSetSoundGrp* grp = MSSetSoundGrp::searchGroup(param1);

	if (grp)
		return grp->startSoundSetDyna(param1, param2, param3, param4, param5,
		                              param6, param7, grp);

	return false;
}

// Their original include structure was complete nonsense,
// so this shall live here for now to avoid circular includes.
template <typename T>
inline JAISound* MSSetSoundTL<T>::startSound(u32 id, const Vec* pos, f32 dist,
                                             f32 param_4, u32 param_5, u32 fade,
                                             u8 camera_idx)
{
	switch (id) {
	case MSD_SE_ERASE_SCRAWL:
		if (unk5C[unk5A] != nullptr) {
			if ((f32)unk5C[unk5A]->getPlayGameFrameCounter() < (f32)unk3C.get()
			    && dist < unk40.data)
				id = MSD_SE_ERASE_SCRAWL_CONT;
		}
		break;
	case MSD_SE_WT_GND:
		param_4 = MSGMSound->getDistFromCamera((Vec*)pos);
		break;
	}

	const Vec* trans;
	if (unkB9 == 1) {
		unk70[unk59] = *pos;
		trans        = &unk70[unk59];
	} else {
		trans = nullptr;
	}

	if (trans == nullptr)
		trans = pos;

	JAIActor actor(trans, trans, trans, param_5);
	MSoundSESystem::MSoundSE::startSoundActorInner(id, &unk5C[unk59], &actor,
	                                               fade, camera_idx);
	JALSystem::processModFunc(unk5C[unk59], param_4, 0, 3);

	unkAC = *pos;
	unkB8 = 1;

	return unk5C[unk59];
}

// fabricated
template <typename T> inline void MSSetSoundTL<T>::modulateSound(f32 dist)
{
	JAISound* prev = unk5C[unk5A];
	if (prev == nullptr)
		return;

	u32 counter = prev->getPlayGameFrameCounter();

	f32 pitch   = 1.0f;
	f32 volume  = 1.0f;
	f32 maxDist = unk2C.data;
	if ((f32)counter < unk28.data && dist < maxDist) {
		JALCalc::linearTransform(counter, unk1D.data, unk28.data, unk38.data,
		                         0.0f, false);
		volume = JALCalc::linearTransform(counter, unk1D.data, unk28.data,
		                                  unk30.data, 1.0f, false);
		pitch  = JALCalc::linearTransform(counter, unk1D.data, unk28.data, 1.0f,
		                                  unk34.data, false);
	}

	f32 contVolume = 1.0f;
	f32 contPitch  = 1.0f;
	if ((f32)counter < (f32)unk3C.get() && dist < unk40.data) {
		unk58 = 1;
		JALCalc::linearTransform(unk54, 0.0f, unk44.data, 0.0f, unk50.data,
		                         false);
		contVolume = JALCalc::linearTransform(unk54, 0.0f, unk44.data, 1.0f,
		                                      unk48.data, false);
		contPitch  = JALCalc::linearTransform(unk54, 0.0f, unk44.data, 1.0f,
		                                      unk4C.data, false);
	} else {
		unk58 = 0;
		unk54 = 0;
	}

	JAISound* sound = unk5C[unk59];
	sound->setVolume(volume * contVolume, 3, 0);
	sound->setPitch(pitch * contPitch, 3, 0);
}

template <typename T>
bool MSSetSoundTL<T>::startSoundSetDyna(u32 param_1, const Vec* param_2,
                                        u32 param_3, f32 param_4, u32 param_5,
                                        u32 fade, u8 camera_idx,
                                        MSSetSoundGrp* param_8)
{
	if (unkB8 == 1)
		return true;

	f32 dist = JALCalc::getDist(&unkAC, (Vec*)param_2);

	if (unk5C[unk5A] == nullptr) {
		startSound(param_1, param_2, dist, param_4, param_5, fade, camera_idx);
	} else {
		if (!checkInterval(dist, param_8))
			return true;

		if (startSound(param_1, param_2, dist, param_4, param_5, fade,
		               camera_idx)
		    != nullptr) {
			modulateSound(dist);
		} else {
			// Can't be true here, but the original does test it again.
			if (unk5C[unk59] != nullptr)
				unk5C[unk59]->setPortData(13, 1);
			unk58 = 0;
			unk54 = 0;
		}
	}

	unk59 = unk59 == unk1C.get() - 1 ? 0 : unk59 + 1;
	unk5A = unk5A == unk1C.get() - 1 ? 0 : unk5A + 1;
	return true;
}
