#ifndef JPA_RESOURCE_MANAGER_HPP
#define JPA_RESOURCE_MANAGER_HPP

#include <JSystem/JParticle/JPATexture.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <dolphin/types.h>

class JKRHeap;

class JPATextureResource {
public:
	JPATextureResource(u32 num, JKRHeap* heap);

	int registration(const u8* data, JKRHeap* heap);

	// from TWW
	void load(u16 id, GXTexMapID texMap) { pTexResArray[id]->load(texMap); }
	void loadDefaultTexture(GXTexMapID texMap) { defaultTex.load(texMap); }

	// fabricated
	const ResTIMG* swapImage(const ResTIMG* timg, u32 idx)
	{
		const ResTIMG* old = pTexResArray[idx]->unk8.getTexInfo();
		pTexResArray[idx]->unk8.storeTIMG(timg);
		return old;
	}

public:
	/* 0x0 */ JPADefaultTexture defaultTex;
	/* 0x24 */ u32 registNum;
	/* 0x28 */ u32 maxNum;
	/* 0x2C */ JPATexture** pTexResArray;
};

class JPABaseShape;
class JPAExtraShape;
class JPASweepShape;
class JPAExTexShape;
class JPAKeyFrameAnime;

// TODO: fabricated. Name taken from TWW
class JPADataBlockLinkInfo {
public:
	JPADataBlockLinkInfo()
	    : mBaseEmitterBlock(nullptr)
	    , mBaseShape(nullptr)
	    , mExtraShape(nullptr)
	    , mSweepShape(nullptr)
	    , mExTexShape(nullptr)
	    , mKeyframeAnimations(nullptr)
	    , mFields(nullptr)
	    , mTextureDataBase(nullptr)
	    , mFieldNum(0)
	    , mTextureNum(0)
	    , mKeyframeAnimationNum(0)
	{
	}

	// fabricated, got renamed to getDynamics in TWW due to refactoring of JPA
	JPADataBlock* getBaseEmitterBlock() { return mBaseEmitterBlock; }

	// All real, from TWW.
	JPABaseShape* getBaseShape() { return mBaseShape; }
	JPAExTexShape* getExTexShape() { return mExTexShape; }
	JPAExtraShape* getExtraShape() { return mExtraShape; }
	JPASweepShape* getSweepShape() { return mSweepShape; }

	JPADataBlock** getField() { return mFields; }
	u8 getFieldNum() { return mFieldNum; }

	u16* getTextureDataBase() { return mTextureDataBase; }
	u8 getTextureNum() { return mTextureNum; }

	JPAKeyFrameAnime** getKey() { return mKeyframeAnimations; }
	u8 getKeyNum() { return mKeyframeAnimationNum; }

	/* 0x0 */ JPADataBlock* mBaseEmitterBlock;
	/* 0x4 */ JPABaseShape* mBaseShape;
	/* 0x8 */ JPAExtraShape* mExtraShape;
	/* 0xC */ JPASweepShape* mSweepShape;
	/* 0x10 */ JPAExTexShape* mExTexShape;
	/* 0x14 */ JPAKeyFrameAnime** mKeyframeAnimations;
	/* 0x18 */ JPADataBlock** mFields;
	/* 0x1C */ u16* mTextureDataBase;
	/* 0x20 */ u8 mFieldNum;
	/* 0x21 */ u8 mTextureNum;
	/* 0x22 */ u8 mKeyframeAnimationNum;
};

// TODO: name & usage might be wrong
class JPAEmitterData {
public:
	JPAEmitterData()
	    : unk0(0)
	{
	}

	// inlines from TWW
	void setUserIndex(u16 v) { unk6 = v; }
	u16 getUserIndex() { return unk6; }
	JPADataBlockLinkInfo* getLinkInfo() { return unk0[0]; }

public:
	// You'd THINK that they support multiple emitters here --
	// but no, in SMS, only a single emitter is allowed.
	/* 0x0 */ JPADataBlockLinkInfo** unk0;
	/* 0x4 */ u16 unk4;
	/* 0x6 */ u16 unk6;
};

class JPAEmitterResource {
public:
	JPAEmitterResource(u32 num, JKRHeap* heap);

	int registration(JPAEmitterData* res, u16 userIndex);
	JPAEmitterData* getByUserIndex(u16 userIndex);

public:
	/* 0x0 */ u32 registNum;
	/* 0x4 */ u32 maxNum;
	/* 0x8 */ JPAEmitterData** pEmtrResArray;
};

class JPAResourceManager {
public:
	JPAResourceManager(u32 eArraySize, u32 tArraySize, JKRHeap* heap);

	int load(const char* name, u16 userIndex);
	int load(const void* binData, u16 userIndex);

	JPATextureResource* getTextureResource() { return pTexResMgr; }
	JPAEmitterResource* getEmitterResource() { return pEmtrResMgr; }

public:
	/* 0x0 */ JKRHeap* pHeap;
	/* 0x4 */ JPAEmitterResource* pEmtrResMgr;
	/* 0x8 */ JPATextureResource* pTexResMgr;
};

#endif
