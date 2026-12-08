#ifndef MOVE_BG_MAP_OBJ_TRAP_HPP
#define MOVE_BG_MAP_OBJ_TRAP_HPP

#include "MoveBG/MapObjBase.hpp"

class TLampTrapSpike;

class TLampTrapSpikeHit : public THitActor {
public:
	TLampTrapSpikeHit(TLampTrapSpike* owner, const char* name);

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);

private:
	/* 0x68 */ TLampTrapSpike* mOwner;
};

class TLampTrapSpike : public TMapObjBase {
public:
	TLampTrapSpike(const char* name = "トゲランプ");

	virtual void loadAfter();
	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void control();
	virtual void initMapObj();

	enum SpikeState {
		STATE_RAISING               = 0,
		STATE_LOWERING              = 1,
		STATE_RAISED                = 2,
		STATE_LOWERED               = 3,
		STATE_PREPARING_TO_RAISE    = 4,
		STATE_REVERSING_PREPARATION = 5,
	};

	int getSpikeState() const { return mSpikeState; }

public:
	/* 0x138 */ int mSpikeState;
	/* 0x13C */ int mSpikeStateTimer;
	/* 0x140 */ TLampTrapSpikeHit* mHitObj;
};

class TLampTrapIron;

class TLampTrapIronHit : public THitActor {
public:
	TLampTrapIronHit(TLampTrapIron* owner, const char* name);

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);

private:
	/* 0x68 */ TLampTrapIron* mOwner;
};

class TLampTrapIron : public TMapObjBase {
public:
	TLampTrapIron(const char* name = "鉄板ランプ");

	virtual void loadAfter();
	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void control();
	virtual void initMapObj();

	static u32 mHitPointMax;
	static u32 mFireTimerMax;

	int getHitPoints() const { return mHitPoints; }

public:
	/* 0x138 */ TLampTrapIronHit* mHitObj;
	/* 0x13C */ int mHitPoints;
	/* 0x140 */ int mCooldownTimer;
};

#endif
