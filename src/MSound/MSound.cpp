#include <string.h>
#include <MSound/MSound.hpp>
#include <MSound/MSRandVol.hpp>
#include <MSound/MSHandle.hpp>
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <MSound/MSoundBGM.hpp>
#include <MSound/MSModBgm.hpp>
#include <System/MSoundMainSide.hpp>
#include <JSystem/JAudio/JADebug/JADHioNode.hpp>
#include <JSystem/JAudio/JAInterface/JAIDebug.hpp>
#include <JSystem/JAudio/JAInterface/JAIGlobalParameter.hpp>
#include <JSystem/JAudio/JAInterface/JAIAsnData.hpp>
#include <JSystem/JAudio/JAInterface/JAIConst.hpp>
#include <JSystem/JAudio/JASystem/JASSystemHeap.hpp>
#include <JSystem/JAudio/JASystem/JASWaveBankMgr.hpp>
#include <JSystem/JAudio/JASystem/JASWaveBank.hpp>
#include <JSystem/JAudio/JASystem/JASBasicWaveBank.hpp>
#include <JSystem/JAudio/JASystem/JASSimpleWaveBank.hpp>
#include <JSystem/JAudio/JASystem/JASDvdThread.hpp>
#include <JSystem/JAudio/JASystem/JASDriverIF.hpp>
#include <JSystem/JAudio/JASystem/JASAudioThread.hpp>
#include <JSystem/JAudio/JALibrary/JALSystem.hpp>
#include <math.h>

// rogue
#include <System/Application.hpp>

// TODO: place in correct header
template <class T> static inline T min(T a, T b) { return a < b ? a : b; }
template <class T> static inline T max(T a, T b) { return a < b ? b : a; }

u16 MSSeCallBack::smTrackCategory[32] = {
	(u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1,
	(u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1,
	(u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1,
	(u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1, (u16)-1,
};

u8 MSSeCallBack::smPolifonic[16] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

u16 MSSeCallBack::smWaterFilter;

namespace MSLoadWave {
static bool loadWaveBackword(JASystem::WaveArcLoader::TObject*);
}

bool MSLoadWave::loadWaveBackword(int param_1, int param_2)
{
	JASystem::TWaveBank* bank = JASystem::WaveBankMgr::getWaveBank(param_1);
	if (!bank)
		return false;

	if (bank->getType() == 'BSIC') {
		JASystem::TBasicWaveBank* basicBank = (JASystem::TBasicWaveBank*)bank;

		JASystem::TBasicWaveBank::TWaveGroup* grp
		    = basicBank->getWaveGroup(param_2);

		if (!grp)
			return false;

		if (!loadWaveBackword(grp))
			return false;

		basicBank->incWaveTable(grp);
		return true;
	}

	if (bank->getType() == 'SMPL') {
		JASystem::TSimpleWaveBank* simpleBank
		    = (JASystem::TSimpleWaveBank*)bank;
		return loadWaveBackword(simpleBank);
	}

	return false;
}

namespace MSLoadWave {

static bool loadWaveBackword(JASystem::WaveArcLoader::TObject* obj)
{
	JASystem::Kernel::THeap* heap = obj->getHeap();
	if (!heap)
		return false;

	if (heap->mBase != 0)
		return false;

	char filePath[256];
	strcpy(filePath, JASystem::WaveArcLoader::getCurrentDir());
	strcat(filePath, obj->getWaveArcFileName());
	u32 extent = JASystem::Dvd::checkFileExtend(filePath);
	if (!extent)
		return false;

	JASystem::Kernel::THeap* root = JASystem::WaveArcLoader::getRootHeap();
	// Load backwards: place the archive at the end of the root heap
	u8* address = (u8*)root->getBase() + root->mSize;
	address -= extent;
	if (!heap->selfAlloc(root, extent, (uintptr_t)address))
		return false;

	u32* ptr = obj->getLoadFlagPtr();
	*ptr     = 0;
	if (JASystem::Dvd::loadToAramDvdT(0, filePath, heap->mBase, 0, extent, ptr,
	                                  nullptr)
	    == -1) {
		heap->free();
		return false;
	}

	return true;
}

} // namespace MSLoadWave

void MSSeCallBack::setWaterCameraFir(bool enabled)
{
	if (enabled)
		smWaterFilter = 0x78;
	else
		smWaterFilter = 0;
#if !defined(VERSION_GMSJ01)
	if (MSound::getMSound()->mWaterFirEnabled == true)
		smWaterFilter = 0x78;
#endif
}

u16 MSSeCallBack::setWaterFilter(u16 param_1)
{
	return param_1 > smWaterFilter ? param_1 : smWaterFilter;
}

u16 MSSeCallBack::setParameterSeqSync(JASystem::TTrack* param_1, u16 param_2)
{
	u16 local_26;
	u16 local_28;
	u16 local_2a;
	u16 local_2c;

	switch (param_2) {
	case MSSeqSync_GetTimerInterval:
		return MSound::getMSound()->mTimerSyncValue;

	case MSSeqSync_CountSeVoices:
		for (u16 i = 0; i < 2; ++i) {
			for (u16 j = 0; j < 16; ++j) {
				JASystem::TTrack* pTVar1 = param_1->getChild(i)->getChild(j);
				if (pTVar1 == nullptr)
					break;

				u16 trackIndex = i << 4 | j;
				param_1->getChild(i)->getChild(j)->readPortAppDirect(
				    9, &smTrackCategory[trackIndex]);

				smPolifonic[smTrackCategory[trackIndex]] += 1;
			}
		}

		for (u16 uVar3 = 0; uVar3 < JAIGlobalParameter::getParamSeCategoryMax();
		     ++uVar3) {
			(void)uVar3;
		}
		return 0;

	case MSSeqSync_UpdateWaterFilter: {
		param_1->getParent()->readPortAppDirect(8, &local_26);
		param_1->readPortAppDirect(0xf, &local_28);
		u16 uVar4 = local_26 > smWaterFilter ? local_26 : smWaterFilter;

		if (uVar4 != local_28) {
			param_1->readPortAppDirect(14, &local_2a);
			if (local_2a > uVar4) {
				local_2c = 0xFFEC;
			} else {
				local_2c = 0x14;
			}
			param_1->writePortAppDirect(13, local_2c);
			param_1->writePortAppDirect(15, uVar4);
			local_28 = uVar4;
		} else {
			param_1->readPortAppDirect(13, &local_2c);
		}

		if (local_2c != 0) {
			param_1->readPortAppDirect(14, &local_2a);
			local_2a += local_2c;
			if (local_2a > 0x7FFF || local_2a == 0) {
				local_2c = 0;
				local_2a = 0;
				param_1->writePortAppDirect(13, local_2c);
			} else if (local_28 != 0 && local_2a > local_28) {
				local_2a = local_28;
				local_2c = 0;
				param_1->writePortAppDirect(13, local_2c);
			}

			param_1->writePortAppDirect(14, local_2a);
			return 0x7f - local_2a;
		}

		return 0xff;
	}

	case MSSeqSync_InitWaterFilter: {
		param_1->getParent()->readPortAppDirect(8, &local_26);
		u16 uVar3 = setWaterFilter(local_26);
		param_1->writePortAppDirect(0xe, uVar3);
		param_1->writePortAppDirect(0xf, uVar3);
		return 0x7f - uVar3;
	}

	case MSSeqSync_InitTrack: {
		u16 uVar3 = JAIBasic::setParameterSeqSync(param_1, param_2);

		param_1->setPauseStatus(JASystem::TTrack::PAUSE_SEQUENCE
		                        | JASystem::TTrack::PAUSE_CHANNELS
		                        | JASystem::TTrack::MUTE_SKIP_NOTE_ON);
		if (param_1->getParent()->getChild(15) == param_1)
			param_1->mMute = 1;

		return uVar3;
	}

	case JAISeqSync_UpdateSeParameters:
		break;

	case MSSeqSync_InitTrackAutoMix: {
		u16 uVar3
		    = JAIBasic::setParameterSeqSync(param_1, JAISeqSync_InitTrack);
		param_1->setPanSwitchParent(JASystem::TTrack::MIX_MODE_SOURCE,
		                            JASystem::MIX_PAN);
		param_1->setPanSwitchParent(JASystem::TTrack::MIX_MODE_SOURCE,
		                            JASystem::MIX_FXMIX);
		param_1->setPanSwitchParent(JASystem::TTrack::MIX_MODE_SOURCE,
		                            JASystem::MIX_DOLBY);
		param_1->writeRegDirect(8, 0);
		param_1->writeRegDirect(10, 0);
		param_1->writeRegDirect(11, 0);
		param_1->writeRegDirect(12, 0x7fff);
		JASystem::TTrack* parent = param_1->getParent();
		if (parent != nullptr) {
			parent->setPanSwitchExt(JASystem::TTrack::MIX_MODE_SOURCE,
			                        JASystem::MIX_PAN);
			parent->setPanSwitchExt(JASystem::TTrack::MIX_MODE_SOURCE,
			                        JASystem::MIX_FXMIX);
			parent->setPanSwitchExt(JASystem::TTrack::MIX_MODE_SOURCE,
			                        JASystem::MIX_DOLBY);
			parent->writeRegDirect(8, 0);
			parent->writeRegDirect(10, 0);
			parent->writeRegDirect(11, 0x7fff);
			parent->writeRegDirect(12, 0);
			if (parent->getOuterParam() != nullptr) {
				parent->getOuterParam()->onSwitch(JASystem::TTrack::UPDATE_PAN);
				parent->getOuterParam()->onSwitch(
				    JASystem::TTrack::UPDATE_FXMIX);
				parent->getOuterParam()->onSwitch(
				    JASystem::TTrack::UPDATE_DOLBY);
			}
		}
		param_1->mChannelMgr.mMixConfig[0] = 0xffff;
		return uVar3;
	}

#if defined(VERSION_GMSJ01)
	case MSSeqSync_RequestShineAppearFanfare:
		MSound::getMSound()->requestShineAppearFanfare();
		return 0;
#endif

	case MSSeqSync_GetUkuleleStage: {
		u8 a = MSound::getMSound()->unkCD;
		u8 b = MSound::getMSound()->unkCE;
#if defined(VERSION_GMSJ01)
		if (a == 8 && b == 6)
#else
		if (a == 8 && (b == 6 || b == 1))
#endif
			return 0xffff;
		return MSound::getMSound()->unkCD;
	}

	case MSSeqSync_ToggleUkulele:
		static bool ukuleleFlag = 0;
		ukuleleFlag ^= true;
		return ukuleleFlag;

	case MSSeqSync_GetUkulele:
		return ukuleleFlag;

	// TODO: how to get bge? :(
	case JAISeqSync_WriteSoundScene:
		break;
	}

	return JAIBasic::setParameterSeqSync(param_1, param_2);
}

MSound* MSGMSound  = 0;
JAIBasic* MSGBasic = 0;

MSound* MSound::getMSound() { return MSGMSound; }

JAISound* MSound::makeSound(u32 count)
{
	if (mInterfaceHeap != 0)
		return new (mInterfaceHeap, 0) MSHandle[count];
	else
		return new (JASDram, 0) MSHandle[count];
}

void MSound::setRegisterTrackCallback()
{
	JASystem::TrackMgr::registerTrackCallback(
	    &MSSeCallBack::setParameterSeqSync);
}

void MSound::loadGroupWave(s32 bank_id, s32 group_no)
{
	if (bank_id == 2 && group_no != 0x10) {
		MSLoadWave::loadWaveBackword(bank_id, group_no);
		setSceneSetFinishCallback(bank_id, group_no);
		mWaveGroupNumber[bank_id] = group_no;
	} else if (bank_id == 2 && group_no == 0x10) {
		JASystem::WaveBankMgr::loadWave(bank_id, group_no);
	} else {
		JASystem::WaveBankMgr::loadWave(bank_id, group_no);
		setSceneSetFinishCallback(bank_id, group_no);
		mWaveGroupNumber[bank_id] = group_no;
	}
}

void MSound::cleanUpAramWave(u8 param_1) { }

void MSound::loadWave(MS_SCENE_WAVE wave)
{
	if (wave == -1)
		return;

	u8 hi = wave >> 8;
	u8 lo = wave & 0xff;
	if (wave == 0x210)
		JASystem::WaveBankMgr::loadWave(hi, lo);
	else
		loadSceneWave(hi, lo);
}

void MSound::enterStage(MS_SCENE_WAVE wave, u8 param_2, u8 param3)
{
	unkCD = param_2;
	unkCE = param3;

	if (wave == -1)
		return;

	loadWave(wave);
}

void MSound::exitStage()
{
	for (u8 cat = 0; cat < JAIGlobalParameter::getParamSeCategoryMax(); ++cat)
		if (mData->mSeTable.mSoundMax[cat])
			stopAllSe(cat);

	MSBgm::stopTrackBGMs(7, 0);
	if (unkC4)
		unkC4->stop(0);

	mAudioCameras[0] = JAInullCamera;

	unkAC[0] = JAICamera();
	unkAC[0] = JAInullCamera;
	unkAC[1] = JAICamera();
	unkAC[1] = JAInullCamera;

	unkCD    = 0xff;
	unkCE    = 0xff;
	unkC8[0] = 0;
}

bool MSound::checkWaveOnAram(MS_SCENE_WAVE wave)
{
	u8 hi = wave >> 8;
	u8 lo = wave & 0xff;
	if (wave == 0x210) {
		JASystem::TWaveBank* bank = JASystem::WaveBankMgr::getWaveBank(hi);
		if (!bank)
			return false;

		if (bank->getType() == 'BSIC') {
			JASystem::TBasicWaveBank::TWaveGroup* grp
			    = ((JASystem::TBasicWaveBank*)bank)->getWaveGroup(lo);

			if (!grp)
				return false;

			if (*grp->getLoadFlagPtr())
				return true;
			else
				return false;
		} else if (bank->getType() == 'SMPL') {
			JASystem::TSimpleWaveBank* obj = (JASystem::TSimpleWaveBank*)bank;
			if (*obj->getLoadFlagPtr())
				return true;
			else
				return false;
		} else {
			return false;
		}
	} else {
		return checkSceneWaveOnMemory(hi, lo);
	}
}

bool MSound::checkSeqOnMemory(u32 id) { return false; }

void MSound::setCameraInfo(Vec* param_1, Vec* param_2, MtxPtr param_3,
                           u32 param_4)
{
	if (param_1 == nullptr) {
		mAudioCameras[param_4] = JAInullCamera;
	} else {
		JAIBasic::setCameraInfo(param_1, param_2, param_3, param_4);
	}
}

void MSound::setPlayerInfo(Vec* pos, Vec* prev_pos, MtxPtr view_mtx,
                           bool is_mario)
{
	u8 i = is_mario == 1 ? 0 : 1;
	if (pos == 0) {
		unkAC[i] = JAICamera();
		unkAC[i] = JAInullCamera;
	} else {
		unkAC[i].mPosition     = pos;
		unkAC[i].mPrevPosition = prev_pos;
		unkAC[i].nViewMtx      = view_mtx;
		MSoundSESystem::MSRandPlay::createRandPlayVec(MSD_SE_MV10A_CRY_SHORT_01,
		                                              1);
		MSoundSESystem::MSRandPlay::registerTrans(MSD_SE_MV10A_CRY_SHORT_01,
		                                          pos);
		MSoundSESystem::MSRandPlay::createRandPlayVec(MSD_SE_MV16_EXERT_CONT_01,
		                                              1);
		MSoundSESystem::MSRandPlay::registerTrans(MSD_SE_MV16_EXERT_CONT_01,
		                                          pos);
		MSoundSESystem::MSRandPlay::createRandPlayVec(MSD_SE_MA_WATER_WAIT, 1);
		MSoundSESystem::MSRandPlay::registerTrans(MSD_SE_MA_WATER_WAIT, pos);
	}
}

f32 MSound::getDistFromCamera(Vec* pos)
{
	return JALCalc::getDist(pos, mAudioCameras->mPosition);
}

#if !defined(VERSION_GMSJ01)
f32 MSound::getDistPowFromCamera(const Vec& pos)
{
	const Vec* cam = mAudioCameras->mPosition;
	return powf(pos.x - cam->x, 2.0f) + powf(pos.y - cam->y, 2.0f)
	       + powf(pos.z - cam->z, 2.0f);
}
#endif

MSound::MSound(JKRHeap* param_1, JKRHeap* param_2, u32 param_3, u8* param_4,
               u8* param_5, u32 param_6)
{
	u32 heapSize       = 0x151800;
	u32 aramSize       = param_3;
	JKRSolidHeap* heap = JKRSolidHeap::create(heapSize, param_1, false);
	if (param_2 != nullptr) {
		JAInter::TDebugHeap::currentHeap = param_2;
		JADHioNode::smCurrentHeap        = param_2;
	}
	JAIGlobalParameter::setParamInitDataFileName("/AudioRes/mSound.aaf");
	JAInter::TAsnData::asnFileName = "/AudioRes/mSound.asn";
	JAIGlobalParameter::setParamWavePath("/AudioRes/Banks/");
	JAIGlobalParameter::setParamSequenceArchivesPath("/AudioRes/Seqs/");
	JAIGlobalParameter::setParamStreamPath("/AudioRes/Streams/");
	JAIGlobalParameter::setParamSystemTrackMax(0xb9);
	JAIGlobalParameter::setParamSeqPlayTrackMax(4);
	JAIGlobalParameter::setParamSeqControlBufferMax(8);
	JAIGlobalParameter::setParamSystemRootTrackMax(8);
	JAIGlobalParameter::setParamStayHeapSize(0xf000);
	JAIGlobalParameter::setParamAutoHeapMax(3);
	JAIGlobalParameter::setParamAutoHeapRoomSize(0xa2ff);
	JAIGlobalParameter::setParamStayHeapMax(1);
	JAIGlobalParameter::setParamStreamInsideBufferCut(true);
	JAIGlobalParameter::setParamInputGainDown(0.802);
	JAIGlobalParameter::setParamOutputGainUp(5.0);
	setInitFileLoadSwitch(2);

	if (param_4 != nullptr)
		JAIGlobalParameter::setParamInitDataPointer(param_4);
	if (param_5 != nullptr)
		JAInter::TAsnData::asnData = param_5;

#if defined(VERSION_GMSJ01)
	MSSeCallBack::smWaterFilter = 0;
#endif
	initDriver(heap, aramSize, 1);
	initInterface(1);
	f32 fVar1 = 0.0f;
	for (u8 cat = 0; cat < 16; ++cat) {
		if (mData->mSeTable.mSoundMax[cat] != 0) {
			f32 tmp  = MSHandle::smSeCategory[cat].unk4;
			fVar1    = max(fVar1, tmp);
			u8 uVar2 = min<u8>(MSHandle::smSeCategory[cat].unk8 * 127.0f, 127);
			setSeCategoryVolume(cat, uVar2);
		}
	}

	JAIGlobalParameter::setParamDistanceMax(fVar1);
	JAIGlobalParameter::setParamMinDistanceVolume(0.0f);
	JAIGlobalParameter::setParamMaxVolumeDistance(1200.0f);
	mSeGateMask = MSSeGate_All;
	MSGBasic    = JAIBasic::getInterface();
	MSGMSound   = this;
	JALSystem::init();
	MSoundSESystem::MSoundSE::construct();
	MSBgm::init();
	unk88 = 0;
	unk98 = new MSModBgm;
	unk9C = new MSBgmXFade;

	unk7C = 0;
	unk80 = 0;
#if !defined(VERSION_GMSJ01)
	mLastMarioVoice  = -1;
	mWaterFirEnabled = false;
	MSSeCallBack::setWaterCameraFir(false);
#endif

	for (int i = 0; i < 5; ++i)
		unkC8[i] = 0;

	for (int i = 0; i < 2; ++i)
		unkAC[i] = JAInullCamera;

	unk84           = 0;
	mTimerSyncValue = 0;
	unk8C[0]        = 0;
	unk8C[1]        = 0;
	unkC4           = 0;

	unkCF = 1;
	unkD0 = 1;
	unkCD = 0xFF;
	unkCE = 0xFF;

	unkA0 = 0;
	unkA4 = 0;
}

void MSound::requestShineAppearFanfare() { unkD1 = 1; }

void MSound::mainLoop()
{
	if (unkCF == 0 && mSeGateMask == MSSeGate_None)
		return;

#if defined(VERSION_GMSJ01)
	if (unkD1 == 1) {
		MSBgm::startBGM(MSD_BGM_SHINE_APPEAR);
		unkD1 = 0;
	}
#endif

	if (unkC8[1] != 0) {
		MSMainProc::entranceDemoLoop(unkA4);
		++unkA4;
	}

	for (JSUListIterator<MSSetSound> it
	     = JALList<MSSetSound>::smList.getFirst();
	     it != JALList<MSSetSound>::smList.getEnd(); ++it)
		it.getObject()->frameLoopDyna();

	for (JSUListIterator<MSSetSoundGrp> it
	     = JALList<MSSetSoundGrp>::smList.getFirst();
	     it != JALList<MSSetSoundGrp>::smList.getEnd(); ++it)
		it.getObject()->frameLoopDyna();

	startFrameInterfaceWork();
	unk98->loop();
}

void MSound::startSoundSet(u32 param_1, const Vec* param_2, u32 param_3,
                           f32 param_4, u32 param_5, u32 param_6, u8 param_7)
{
	if (gateCheck(param_1))
		MSSetSound::startSoundSet(param_1, param_2, param_3, param_4, param_5,
		                          param_6, param_7);
}

void MSound::startSoundSetGrp(u32 param_1, const Vec* param_2, u32 param_3,
                              f32 param_4, u32 param_5, u32 param_6, u8 param_7)
{
	if (gateCheck(param_1))
		MSSetSoundGrp::startSoundSetGrp(param_1, param_2, param_3, param_4,
		                                param_5, param_6, param_7);
}

void MSound::initSound()
{
	mSeGateMask |= MSSeGate_OneShot;
	for (u8 cat = 0; cat < 16; ++cat) {
		if (getMSound()->mData->mSeTable.mSoundMax[cat] != 0
		    && JAIBasic::getInterface() != nullptr) {
			JAIBasic::getInterface()->setSeCategoryVolume(
			    cat, min<u8>(MSHandle::smSeCategory[cat].unk8 * 127.0f, 127));
		}
	}

	if (unk7C != nullptr) {
		unk7C->stop(1);
		unk7C = nullptr;
	}

	if (unk80 != nullptr) {
		unk80->stop(1);
		unk80 = nullptr;
	}
}

void MSound::pauseOn(bool param_1)
{
	if (param_1)
		if (gateCheck(MSD_SE_SY_PAUSE_ON))
			MSoundSESystem::MSoundSE::startSoundSystemSE(MSD_SE_SY_PAUSE_ON, 0,
			                                             nullptr, 0);

	for (u8 cat = 0; cat < 16; ++cat)
		if (cat != MSoundCategory_System
		    && getMSound()->mData->mSeTable.mSoundMax[cat] != 0)
			getMSound()->setSeCategoryVolume(cat, 0);

	if (param_1)
		MSBgm::setAllTracksVolume(0.0f, 60);
	else
		MSBgm::setAllTracksVolume(0.0f, 0);
}

void MSound::pauseOff(u8 param_1)
{
	switch (param_1) {
	case 0:
		if (gateCheck(MSD_SE_SY_PAUSE_OFF))
			MSoundSESystem::MSoundSE::startSoundSystemSE(MSD_SE_SY_PAUSE_OFF, 0,
			                                             nullptr, 0);
		// FALLTHROUGH!!!

	case 2:
		for (u8 cat = 0; cat < 16; ++cat) {
			if (cat != MSoundCategory_System
			    && getMSound()->mData->mSeTable.mSoundMax[cat] != 0)
				if (JAIBasic::getInterface() != nullptr) {
					JAIBasic::getInterface()->setSeCategoryVolume(
					    cat, min<u8>(MSHandle::smSeCategory[cat].unk8 * 127.0f,
					                 127));
				}
		}
		MSBgm::setAllTracksVolume(1.0f, 10);
		break;

	case 1:
		if (gateCheck(MSD_SE_SY_DECIDE_COMMON))
			MSoundSESystem::MSoundSE::startSoundSystemSE(
			    MSD_SE_SY_DECIDE_COMMON, 0, nullptr, 0);

		for (u8 cat = 0; cat < 16; ++cat)
			if (getMSound()->mData->mSeTable.mSoundMax[cat] != 0)
				getMSound()->setSeCategoryVolume(cat, 0);

		MSBgm::setAllTracksVolume(0.0f, 15);
		break;
	}
}

void MSound::demoModeIn(u16 param_1, bool param_2)
{
	for (u8 cat = 0; cat < 16; ++cat) {
		if (param_1 >> cat & 1)
			if (getMSound()->mData->mSeTable.mSoundMax[cat] != 0)
				getMSound()->setSeCategoryVolume(cat, 0);
	}

	if (param_2)
		MSBgm::setAllTracksVolume(0.0f, 15);
}

void MSound::demoModeOut(bool param_1)
{
	for (u8 cat = 0; cat < 16; ++cat) {
		if (getMSound()->mData->mSeTable.mSoundMax[cat] != 0)
			if (JAIBasic::getInterface() != nullptr) {
				JAIBasic::getInterface()->setSeCategoryVolume(
				    cat,
				    min<u8>(MSHandle::smSeCategory[cat].unk8 * 127.0f, 127));
			}
	}

	if (param_1)
		MSBgm::setAllTracksVolume(1.0f, 15);
}

void MSound::talkModeIn(bool param_1)
{
	if (param_1 && gateCheck(MSD_SE_SY_TALK_MODE_IN)) {
		MSoundSESystem::MSoundSE::startSoundSystemSE(MSD_SE_SY_TALK_MODE_IN, 0,
		                                             nullptr, 0);
	}

	setCategoryVOLs((1 << MSoundCategory_Enemy) | (1 << MSoundCategory_Water),
	                0.0f);

	MSBgm::setAllTracksVolume(0.6f, 30);
}

void MSound::talkModeOut()
{
	if (gateCheck(MSD_SE_SY_TALK_MODE_OUT)) {
		MSoundSESystem::MSoundSE::startSoundSystemSE(MSD_SE_SY_TALK_MODE_OUT, 0,
		                                             nullptr, 0);
	}

	setCategoryVOLsDefault(0x1ff);

	MSBgm::setAllTracksVolume(1.0f, 15);
}

void MSound::setCategoryVOLsDefault(u16 mask)
{
	for (u8 cat = 0; cat < 16; ++cat) {
		if (getMSound()->mData->mSeTable.mSoundMax[cat] != 0 && mask >> cat & 1)
			if (JAIBasic::getInterface() != nullptr) {
				JAIBasic::getInterface()->setSeCategoryVolume(
				    cat,
				    min<u8>(MSHandle::smSeCategory[cat].unk8 * 127.0f, 127));
			}
	}
}

void MSound::setCategoryVOLs(u16 mask, f32 volume)
{
	u8 level = volume * 127.0f;
	level    = min<u8>(127, level);

	for (u8 cat = 0; cat < 16; ++cat) {
		u16 soundCount = getMSound()->mData->mSeTable.mSoundMax[cat];
		if (soundCount != 0 && (mask >> cat & 1))
			getMSound()->setSeCategoryVolume(cat, level);
	}
}

bool MSound::resetAudioAll(u16 param_1)
{
	if (!unkD0)
		return true;

	f32 dVar2 = JAIGlobalParameter::getParamOutputGainUp();
	if (dVar2 <= 0.002f) {
		JASystem::Driver::setMixerLevel(0.802f, 0.0f);
		JASystem::AudioThread::stop();
		mSeGateMask = MSSeGate_None;
		unkD0       = 0;
		return true;
	}

	f32 fVar3 = dVar2 * std::powf(0.00020000001f, 1.0f / param_1);
	JASystem::Driver::setMixerLevel(0.802f, fVar3);
	JAIGlobalParameter::setParamOutputGainUp(fVar3);
	return false;
}

void MSound::stopAllSeInCategory(u8 param_1, u32 param_2) { }

void MSound::setCategoryAllVolume(u8 category, f32 volume, u32 param_3,
                                  u8 param_4)
{
	JAILinkBuffer* buffer = mData->getLinkBuffer(category);
	JAISound* sound       = buffer->mUsedHead;
#if defined(VERSION_GMSJ01)
	for (; sound != nullptr; sound = sound->getNextSound())
		sound->setVolume(volume, param_3, param_4);
#else
	for (u32 i = 0; sound != nullptr; ++i) {
		if (i >= 100)
			break;
		sound->setVolume(volume, param_3, param_4);
		sound = sound->getNextSound();
	}
#endif
}

void MSound::fadeOutAllSound(u32 fadeout)
{
	mSeGateMask &= MSSeGate_Continuous;

	for (u8 cat = 0; cat < JAIGlobalParameter::getParamSeCategoryMax(); ++cat) {
		if (mData->mSeTable.mSoundMax[cat] != 0
		    && cat != MSoundCategory_System) {
			setCategoryAllVolume(cat, 0.0f, fadeout, 2);
		}
	}

	MSBgm::setAllTracksVolume(0.0f, fadeout);

	if (unkC4)
		unkC4->stop(fadeout);
}

void MSound::stopAllSound()
{
	for (u8 cat = 0; cat < JAIGlobalParameter::getParamSeCategoryMax(); ++cat) {
		if (mData->mSeTable.mSoundMax[cat] != 0)
			JAIBasic::stopAllSe(cat);
	}

	MSBgm::stopTrackBGMs(7, 0);
	if (unkC4)
		unkC4->stop(0);
}

void MSound::setSeExtParameter(JAISound* sound)
{
	if (sound != nullptr) {
		JAISoundInfo* ptr;
		u32 id               = sound->getID();
		JAISoundTable* table = JAIBasic::getInfoPointerFromID(id);
		ptr                  = (JAISoundInfo*)sound->mInfo;
		JAIBasic::getInfoFormat(table, id);
		f32 dVar5 = (ptr->mSwBit & MSSeSwBit_RandomVolumePSlopeMask)
		                ? MSoundSESystem::MSRandVol::getRandomVolumeNormal(
		                      ptr->mSwBit)
		                : 1.0f;
		f32 fVar1 = dVar5 * (ptr->mVolume / 127.0f);
		sound->setVolume(fVar1 > 1.0f ? 1.0f : fVar1, 0, 1);
		sound->setPitch(ptr->mPitch, 0, 1);
	}
}

void MSound::playTimer(u32 time)
{
	if (gateCheck(MSD_SE_SY_TIMER)) {
		MSoundSESystem::MSoundSE::startSoundActorInner(
		    MSD_SE_SY_TIMER, nullptr, (JAIActor*)0xffffffff, 0, 4);

		if (time > 0x7530) {
			mTimerSyncValue = 0x6e;
			return;
		}

		if (time > 0x3A98) {
			mTimerSyncValue = 0x32;
			return;
		}

		if (time > 0x2710) {
			mTimerSyncValue = 0x23;
			return;
		}

		if (time > 0x1388) {
			mTimerSyncValue = 0x19;
			return;
		}

		if (time > 0x7D0) {
			mTimerSyncValue = 10;
			return;
		}

		if (time > 0x3E8) {
			mTimerSyncValue = 3;
			return;
		}

		mTimerSyncValue = 0;
	}
}

// fabricated
static inline u8 getPlayerIndex(u8 voice_status)
{
	return voice_status & MSVoiceStatus_KageMario ? 1 : 0;
}

u32 MSound::startMarioVoice(u32 param_1, s16 param_2, u8 voice_status)
{
	if (((voice_status & MSVoiceStatus_Yoshi) ? true : false) == 1)
		return 0;

	bool voiceIndex = voice_status & 0x02 ? true : false;
	u8 playerIndex  = getPlayerIndex(voice_status);

	bool r3 = 1;

	if (voice_status == MSVoiceStatus_MonteMan) {
		switch (param_1) {
		case MSD_SE_MV21_JUMP_SMALL_01:
		case MSD_SE_MV22_JUMP_MID_01:
		case MSD_SE_MV23_JUMP_LARGE_01:
		case MSD_SE_MV24_JUMP_SPECIAL_01:
		case MSD_SE_MV25A_JUMP_HUGE_01:
			JAIActor local_38(unkAC[playerIndex].mPosition,
			                  unkAC[playerIndex].mPosition,
			                  unkAC[playerIndex].mPosition, 0);
			MSoundSESystem::MSoundSE::startSoundActorInner(
			    MSD_SE_NPC_VA_MTMAN_JUMP1, unk8C + voiceIndex, &local_38, 1, 4);
			return MSD_SE_NPC_VA_MTMAN_JUMP1;
		}

		return -1;
	}

	if (unk8C[voiceIndex] != nullptr) {
		switch (param_1) {
		case MSD_SE_MV27_SPRISE_01:
		case MSD_SE_MV20_JMP_PT_REACT_01:
		case MSD_SE_MV10A_CRY_SHORT_01:
		case MSD_SE_MV07_DAMAGE_REACT_01:
		case MSD_SE_MV26_JUMP_REACT_01:
		case MSD_SE_MV29_SPRISE_REACT_01:
		case MSD_SE_MV28_SPRISE_SMALL_01:
		case MSD_SE_MV30_FRIGHT_01:
			r3 = 0;
			break;
		}

		if (!r3) {
			if (unk8C[0])
				return unk8C[0]->getID();
			return -1;
		}
	}

	switch (param_1) {
	case 0xffff0003:
#if defined(VERSION_GMSJ01)
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
#else
		if (mLastMarioVoice != MSD_SE_MV13_ACTION_SMALL_01
		    && voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
#endif
			param_1 = MSD_SE_MA_VO_JUMP_MID_3;
		if (param_1 + 0x10000 == 3)
			param_1 = MSD_SE_MA_VO_LAND_LOW_4;
		break;

	case MSD_SE_MV16_EXERT_CONT_01:
	case MSD_SE_MV05_DAMAGE_FIRE_01:
	case MSD_SE_MV04_DAMAGE_ELEC_01:
	case MSD_SE_MV06_DAMAGE_WATER_01:
	case MSD_SE_MV10B_CRY_JUMP_01:
	case MSD_SE_MV18_FALL_AFTER_01:
	case MSD_SE_MV25A_WIRE_ROLL_01A:
	case MSD_SE_MV19_JMP_PT_01:
	case MSD_SE_MV25A_WIRE_ROLL_02A:
		break;

	case MSD_SE_MV01_DAMAGE_BIG_01:
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.25f)
			param_1 = MSD_SE_MA_VO_DAMAGE_BIG;
		break;

	case MSD_SE_MV02_DAMAGE_MID_01:
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.25f)
			param_1 = MSD_SE_MA_VO_DAMAGE_SMALL;
		break;

	case MSD_SE_MV03_DAMAGE_LITLE_01:
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.25f)
			param_1 = MSD_SE_MA_VO_DAMAGE_SMALL;
		break;

	case MSD_SE_MV07_DAMAGE_REACT_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV33_T_01;
		break;

	case MSD_SE_MV08A_DOWN_01:
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.15f)
			param_1 = MSD_SE_MA_VO_DEAD;
		break;

	case MSD_SE_MV10A_CRY_SHORT_01:
		if (gateCheck(MSD_SE_MV10A_CRY_SHORT_01))
			MSoundSESystem::MSRandPlay::startSeRandPlay(
			    MSD_SE_MV10A_CRY_SHORT_01, 0);
		if (unk8C[0] != nullptr)
			return unk8C[0]->getID();
		return -1;
		break;

	case MSD_SE_MV12_REACT_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV33_T_01;
		break;

	case MSD_SE_MV13_ACTION_SMALL_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV34_ACTION_T_01;
		break;

	case MSD_SE_MV15_EXERT_INST_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV38_EXERT_INST_T_01;
		break;

	case MSD_SE_MV17_EXERT_REACT_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV34_ACTION_T_01;
		break;

	case MSD_SE_MV21_JUMP_SMALL_01:
		if (param_2 <= 2) {
			param_1 = MSD_SE_MV41_JUMP_T_01;
			break;
		}
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.3f)
			param_1 = MSD_SE_MA_VO_JUMP_SMALL_0;
		break;

	case MSD_SE_MV22_JUMP_MID_01:
		if (param_2 <= 2) {
			param_1 = MSD_SE_MV41_JUMP_T_01;
			break;
		}
#if defined(VERSION_GMSJ01)
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.7f)
#else
		if (mLastMarioVoice != MSD_SE_MV13_ACTION_SMALL_01
		    && voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.7f)
#endif
			param_1 = MSD_SE_MA_VO_JUMP_MID_0;
		break;

	case MSD_SE_MV23_JUMP_LARGE_01:
		if (param_2 <= 2) {
			param_1 = MSD_SE_MV41_JUMP_T_01;
			break;
		}
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
			param_1 = MSD_SE_MA_VO_JUMP_BIG_0;
		break;

	case MSD_SE_MV24_JUMP_SPECIAL_01:
		if (param_2 <= 2) {
			param_1 = MSD_SE_MV41_JUMP_T_01;
			break;
		}
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
			param_1 = MSD_SE_MA_VO_JUMP_SPECIAL_0;
		break;

	case MSD_SE_MV25A_JUMP_HUGE_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV42_JUMP_HUGE_T_01;
		break;

	case MSD_SE_MV26_JUMP_REACT_01:
		if (param_2 <= 2) {
			param_1 = MSD_SE_MV33_T_01;
			break;
		}
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
			param_1 = MSD_SE_MA_VO_LAND_HI_0;
		if (voice_status != MSVoiceStatus_KageMario
		    && JALCalc::getRandom_0_1() < 0.5f)
			param_1 = MSD_SE_MA_VO_LAND_LOW_0;
		break;

	case MSD_SE_MV31_OPEN_DOOR_01:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV46A_OPEN_DOOR_T_01;
		break;

	case (u32)-2:
		if (param_2 <= 2)
			param_1 = MSD_SE_MV46B_NEXT_STG_T_01;
		else
			param_1 = MSD_SE_MV31_OPEN_DOOR_01;
		break;
	}

	JAIActor local_48(unkAC[playerIndex].mPosition,
	                  unkAC[playerIndex].mPosition,
	                  unkAC[playerIndex].mPosition, 0);
	MSoundSESystem::MSoundSE::startSoundActorInner(param_1, unk8C + voiceIndex,
	                                               &local_48, 1, 4);
#if !defined(VERSION_GMSJ01)
	mLastMarioVoice = param_1;
#endif
	if (unk8C[voiceIndex] != nullptr) {
		if (voice_status == MSVoiceStatus_KageMario) {
			unk8C[voiceIndex]->setPortData(11, 1);
			unk8C[voiceIndex]->setPitch(1.2f, 0, 0);
			unk8C[voiceIndex]->setVolume(0.9f, 0, 0);
		} else {
			unk8C[voiceIndex]->setPortData(11, 0);
		}
	}

	u8 activeVoiceIndex = voice_status & 0x02 ? 1 : 0;
	if (unk8C[activeVoiceIndex] != nullptr)
		return unk8C[activeVoiceIndex]->getID();

	return -1;
}

u32 MSound::getMarioVoiceID(u8 voice_status)
{
	u8 voiceIndex = voice_status & 0x02 ? 1 : 0;
	if (unk8C[voiceIndex])
		return unk8C[voiceIndex]->getID();

	return -1;
}

void MSound::stopMarioVoice(u32 id, u8 voice_status)
{
	u8 voiceIndex = voice_status & 0x02 ? 1 : 0;
	if (unk8C[voiceIndex] != nullptr) {
		if (id != 0xffffffff) {
			if (id == unk8C[voiceIndex]->getID())
				unk8C[voiceIndex]->stop(1);
		} else {
			unk8C[voiceIndex]->stop(1);
		}
	}
}

void* MSound::checkMarioVoicePlaying(u8 voice_status)
{
	u8 voiceIndex = voice_status & 0x02 ? 1 : 0;
	return unk8C[voiceIndex];
}

u32 MSound::getWallSound(u32 sound_material, f32 velocity)
{
	if (velocity < 15.0f) {
		if (sound_material == MSoundGroundCode_WallCol)
			return MSD_SE_MA_WALL_COL_VERYSOFT;
		else
			return MSD_SE_MA_WALL_COL_CMN_VS;
	}

	if (velocity < 30.0f) {
		if (sound_material == MSoundGroundCode_WallCol)
			return MSD_SE_MA_WALL_COL_SOFT;
		else
			return MSD_SE_MA_WALL_COL_CMN_S;
	}

	if (sound_material == MSoundGroundCode_WallCol)
		return MSD_SE_MA_WALL_COL_HARD;
	else
		return MSD_SE_MA_WALL_COL_CMN_H;
}

void MSound::startBeeSe(Vec* param_1, u32 param_2)
{
	if (param_2 > 3) {
		JAISound* sound
		    = !gateCheck(MSD_SE_EN_BEE_GROUP)
		          ? nullptr
		          : MSoundSESystem::MSoundSE::startSoundActor(
		                MSD_SE_EN_BEE_GROUP, param_1, 0, nullptr, 0, 4);

		if (sound != nullptr)
			sound->setVolume(JALCalc::linearTransform(param_2, 3.0f, 50.0f,
			                                          0.0f, 1.0f, false),
			                 0, 0);
	}

	if (param_2 > 2) {
		if (gateCheck(MSD_SE_EN_BEE_3))
			MSoundSESystem::MSoundSE::startSoundActor(MSD_SE_EN_BEE_3, param_1,
			                                          0, nullptr, 0, 4);
	} else if (param_2 == 2) {
		if (gateCheck(MSD_SE_EN_BEE_2))
			MSoundSESystem::MSoundSE::startSoundActor(MSD_SE_EN_BEE_2, param_1,
			                                          0, nullptr, 0, 4);
	} else if (param_2 == 1) {
		if (gateCheck(MSD_SE_EN_BEE_1))
			MSoundSESystem::MSoundSE::startSoundActor(MSD_SE_EN_BEE_1, param_1,
			                                          0, nullptr, 0, 4);
	}
}

void MSound::startSoundActorSpecial(u32 id, const Vec* position, f32 param_3,
                                    f32 param_4, u32 ground_no,
                                    JAISoundHandle* out_handle, u32 fade,
                                    u8 camera_idx)
{
	if (gateCheck(id) && !JALSystem::gateCheckFunc(id, param_3)
	    && !JALSystem::gateCheckFunc(id, param_4)) {
		JAIActor actor(position, position, position, ground_no);
		JAISound* sound = MSoundSESystem::MSoundSE::startSoundActorInner(
		    id, out_handle, &actor, fade, camera_idx);
		if (sound != nullptr) {
			switch (id) {
			case MSD_SE_EN_IGAIGA_ROLL:
				f32 local_40 = 1.0f;
				f32 local_44 = 1.0f;
				if (JALSeModData<JALSeModVolFunk>::calc(id, param_3, &local_40))
					sound->setVolume(local_40, 0, 0);
				if (JALSeModDataGrp<JALSeModPitFGrp>::calcGrp(id, param_4,
				                                              &local_44))
					sound->setPitch(local_44, 0, 0);
				break;
			}
		}
	}
}

bool MSound::cameraLooksAtMario()
{
	for (u8 i = 0; i < 5; ++i) {
		u32 i2 = i;
		if (i2 == 0) {
			if (unkC8[i2] == 0)
				return false;
		} else if (unkC8[i2] == 1) {
			return false;
		}
	}

	return true;
}

bool MSound::gateCheck(u32 id)
{
	if (!(mSeGateMask & MSSeGate_Continuous)) {
		u32 tmp = (u8)((id >> 11 & 1) | (id >> 24 & 0xC0));
		if (tmp == 0)
			return false;
	}

	if (!(mSeGateMask & MSSeGate_OneShot)) {
		u32 tmp = (u8)((id >> 11 & 1) | (id >> 24 & 0xC0));
		if (tmp == 1)
			return false;
	}

	return true;
}

u32 MSound::getBstSwitch(u32 sound_id)
{
	JAISoundInfo* info = MSGBasic->getSoundInfoFromID(sound_id);
	if (!info)
		return -1;

	return info->mSwBit;
}

u32 MSound::getSwitch(u32 sound_id, u32 mask, u32 offset)
{
	u32 bstSwitch = getBstSwitch(sound_id);
	return (bstSwitch & mask) >> offset;
}

u32 MSound::getBstPitch(u32 param_1) { return 0; }
