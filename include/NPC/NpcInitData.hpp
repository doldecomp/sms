#ifndef NPC_INIT_DATA_HPP
#define NPC_INIT_DATA_HPP

#include <dolphin/gx/GXStruct.h>

enum EnumNpcColorMode {
	NPC_COLOR_MATERIAL   = 0,
	NPC_COLOR_TEV_REG0   = 1,
	NPC_COLOR_TEV_REG1_2 = 2,
};

struct TColorChangeInfo {
	/* 0x0 */ EnumNpcColorMode mColorMode;
	/* 0x4 */ const char* mMaterialName;
	/* 0x8 */ const GXColorS10* mPrimaryPalette;
	/* 0xC */ const GXColorS10* mSecondaryPalette;
};

// fabricated
struct TNpcTakeData {
	/* 0x0 */ const char* mModelPath;
	/* 0x4 */ const char* mOffsetJointName;
};

// fabricated
struct TNpcModelDataEntry {
	/* 0x0 */ const TColorChangeInfo* mColorChangeByLod[2];
};

// fabricated
struct TNpcModelData {
	/* 0x0 */ const char* mAttachJointNames[2];
	/* 0x8 */ const char* mModelFileNames[2];
	/* 0x10 */ TNpcModelDataEntry mColorChanges[3];
	/* 0x28 */ s16 mPaletteIndexChannel;
	/* 0x2A */ bool mUsePollutionMaterial;
	/* 0x2B */ bool mUseSharedMaterial;
};

struct TNpcInitInfo {
	/* 0x0 */ const TNpcTakeData* mCarryOffsetData;
	/* 0x4 */ const TNpcModelData* mPartsModelData[12];
	/* 0x34 */ const TColorChangeInfo* mBodyAndClothColorChanges[2][2];
	/* 0x44 */ f32 mAttackRadius;
	/* 0x48 */ f32 mAttackHeight;
	/* 0x4C */ f32 mDamageRadius;
	/* 0x50 */ f32 mDamageHeight;
};

const TNpcInitInfo* SMSGetNpcInitData(u32 idx);

#endif
