#ifndef MOVE_BG_MAP_OBJ_ITEM_2_HPP
#define MOVE_BG_MAP_OBJ_ITEM_2_HPP

#include <MoveBG/MapObjBase.hpp>

class TMushroom1up : public TMapObjBase {
public:
	enum BehaviorType {
		BEHAVIOR_CHASE_MARIO = 0,
		BEHAVIOR_FLEE_MARIO  = 1,
		BEHAVIOR_STATIONARY  = 2,
	};

	TMushroom1up(int behavior_type, const char* name = "１ＵＰキノコ");

	virtual void load(JSUMemoryInputStream& stream);
	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual void control();
	virtual void makeObjAppeared();
	virtual void initMapObj();
	virtual void touchPlayer(THitActor*);

	// Fabricated
	bool isJustAppeared() const
	{
		if (mIsCollected == FALSE && mTimer < 120)
			return true;
		return false;
	}

public:
	/* 0x138 */ s8 mHasLanded;
	/* 0x139 */ s8 mBehaviorType;
	/* 0x13A */ s8 mIsCollected;
	/* 0x13C */ int mTimer;
};

class TJumpBase : public TMapObjBase {
public:
	enum SpringState {
		STATE_SHRUNK    = 0,
		STATE_SHRINKING = 1,
		STATE_EXPANDING = 2,
		STATE_EXPANDED  = 3,
		STATE_BOUNCING  = 4,
		STATE_THROWN    = 5,
	};

	TJumpBase(const char* name = "移動ジャンプ台");

	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void ensureTakeSituation();
	virtual Mtx* getRootJointMtx() const;
	virtual void calcRootMatrix();
	virtual void control();
	virtual void initMapObj();

public:
	/* 0x138 */ s8 mSpringState;
	/* 0x13C */ u32 mSpringStateTimer;
};

#endif
