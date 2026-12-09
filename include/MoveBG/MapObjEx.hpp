#ifndef MOVE_BG_MAP_OBJ_EX_HPP
#define MOVE_BG_MAP_OBJ_EX_HPP

#include <MoveBG/MapObjHide.hpp>

class TMapObjNail : public THideObjBase {
public:
	virtual BOOL receiveMessage(THitActor* sender, u32 message);

	TMapObjNail(const char* name = "くぎ");

	static f32 mDownHeight;

private:
	/* 0x150 */ s32 mTimesHit;
};

class TJointCoin : public TMapObjBase {
public:
	virtual void loadAfter();
	virtual void control();
	virtual void initMapObj();

	virtual bool nameIsObj(const char* name);
	virtual TMapObjBase* makeObjFromJointName(const char* joint_name,
	                                          u16 joint_idx);
	virtual TMapObjBase* makeObj(const char* obj_name, u16 joint_idx);

	TJointCoin(const char* name = "ジョイントコイン");

protected:
	/* 0x138 */ MActor* mRailMActor;
	/* 0x13C */ s32 mCoinCount;
	/* 0x140 */ TMapObjBase** mCoins;
	/* 0x144 */ u16* mCoinJointIdxs;
};

class TMapObjSteam : public THideObjBase {
public:
	virtual void load(JSUMemoryInputStream& stream);
	virtual void control();

	TMapObjSteam(const char* name = "水蒸気")
	    : THideObjBase(name)
	{
	}
};

#endif
