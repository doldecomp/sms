#ifndef ENEMY_ENEMY_MANAGER_HPP
#define ENEMY_ENEMY_MANAGER_HPP

#include <Strategic/LiveManager.hpp>
#include <Enemy/Enemy.hpp>

class J3DModelData;
class TSpineEnemy;
class MActor;

class TSharedMActorSet {
public:
	TSharedMActorSet()
	    : unk0(nullptr)
	    , unk4(0)
	    , unk8(0)
	{
	}

	void init(MActorAnmData*, J3DModelData*, const char*, int);
	void calcAnm();
	void setScale(const JGeometry::TVec3<f32>&);

	// fabricated
	MActor* getMActor(int idx) { return unk0[idx % unk4]; }
	int getIdx() const { return unk8; }

public:
	/* 0x0 */ MActor** unk0;
	/* 0x4 */ int unk4;
	/* 0x8 */ int unk8;
};

class TEnemyManager : public TLiveManager {
public:
	TEnemyManager(const char* name = "エネミーマネージャ基底型");

	virtual ~TEnemyManager();
	virtual void load(JSUMemoryInputStream& stream);
	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual TSpineEnemy* createEnemyInstance();
	virtual void clipEnemies(JDrama::TGraphics*);
	virtual void restoreDrawBuffer(u32) { }
	virtual void createEnemies(int);
	virtual void changeDrawBuffer(u32) { }

	TSpineEnemy* createEnemy();
	void createSharedMActorSet(const char**);
	TSharedMActorSet* getSharedMActorSet(int);
	void setSharedFlags();
	void updateAnmSoundShared();
	void copyFromShared();
	void performShared(u32, JDrama::TGraphics*);
	TSpineEnemy* getNearestEnemy(const JGeometry::TVec3<f32>&);
	TSpineEnemy* getDeadEnemy();
	TSpineEnemy* getFarOutEnemy();
	void killChildren();
	void killChildrenWithin(const JGeometry::TVec3<f32>& position, f32 radius);
	void killOtherEnemies();
	int countLivingEnemy() const;
	void createCopyAnmMtx(int);
	bool copyAnmMtx(TSpineEnemy*);

	// fabricated
	TSpineEnemyParams* getSaveParam() const { return mParams; }
	TSpineEnemy* getObj(int i) { return (TSpineEnemy*)TLiveManager::getObj(i); }
	const TSpineEnemy* getObj(int i) const
	{
		return (const TSpineEnemy*)TLiveManager::getObj(i);
	}
	int getSharedSetNum() const { return mSharedMActorSetNum; }

	int getActiveObjNum() const
	{
		if (!mParams)
			return getObjNum();

		int n = mParams->mSLActiveEnemyNum.get();
		return n > getObjNum() ? getObjNum() : n;
	}

	int getUnk4C() const { return unk4C; }

	static bool mIsCopyAnmMtx;

protected:
	/* 0x38 */ TSpineEnemyParams* mParams;
	/* 0x3C */ f32 mViewClipRadius;
	/* 0x40 */ TSharedMActorSet* mSharedMActorSets;
	/* 0x44 */ s32 mSharedMActorSetNum;
	/* 0x48 */ TPosition3f** unk48;
	/* 0x4C */ s32 unk4C;
	/* 0x50 */ int unk50;
};

#endif
