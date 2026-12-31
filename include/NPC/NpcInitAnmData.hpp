#ifndef NPC_INIT_ANM_DATA_HPP
#define NPC_INIT_ANM_DATA_HPP

#include <M3DUtil/LodAnm.hpp>

// fabricated
struct TNpcInitAnmInfo {
	/* 0x0 */ const TLodAnmIndex* mLodAnmIndexTable;
	/* 0x4 */ const TAnmBtpMapping* mIndividualBtp;
};

const TNpcInitAnmInfo* SMSGetNpcInitAnmData(u32 index);

#endif
