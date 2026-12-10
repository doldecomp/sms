#ifndef ENEMY_BOSS_PAKKUN_HPP
#define ENEMY_BOSS_PAKKUN_HPP

#include <Enemy/Enemy.hpp>
#include <Enemy/EnemyManager.hpp>
#include <JSystem/JDrama/JDRViewObj.hpp>
#include <M3DUtil/M3UJoint.hpp>
#include <Strategic/Nerve.hpp>
#include <Strategic/Spine.hpp>

class MActor;
class TAreaCylinderManager;
class TWaterEmitInfo;

class TBossPakkun;
class TBossPakkunMtxCalc;
class TBPHeadHit;
class TBPNavel;
class TBPPolDrop;
class TBPTornado;
class TBPVomit;

DECLARE_NERVE(TNerveBPCannonL, TLiveActor);
DECLARE_NERVE(TNerveBPWaitL, TLiveActor);
DECLARE_NERVE(TNerveBPBreakSleep, TLiveActor);
DECLARE_NERVE(TNerveBPSleep, TLiveActor);
DECLARE_NERVE(TNerveBPFall, TLiveActor);
DECLARE_NERVE(TNerveBPHover, TLiveActor);
DECLARE_NERVE(TNerveBPFlyPivot, TLiveActor);
DECLARE_NERVE(TNerveBPFlyCannon, TLiveActor);
DECLARE_NERVE(TNerveBPTouchDown, TLiveActor);
DECLARE_NERVE(TNerveBPFly, TLiveActor);
DECLARE_NERVE(TNerveBPTakeOff, TLiveActor);
DECLARE_NERVE(TNerveBPDie, TLiveActor);
DECLARE_NERVE(TNerveBPPreDie, TLiveActor);
DECLARE_NERVE(TNerveBPJumpReact, TLiveActor);
DECLARE_NERVE(TNerveBPStompReact, TLiveActor);
DECLARE_NERVE(TNerveBPSwing, TLiveActor);
DECLARE_NERVE(TNerveBPGetUp, TLiveActor);
DECLARE_NERVE(TNerveBPTumbleOut, TLiveActor);
DECLARE_NERVE(TNerveBPTumble, TLiveActor);
DECLARE_NERVE(TNerveBPTumbleIn, TLiveActor);
DECLARE_NERVE(TNerveBPSwallow, TLiveActor);
DECLARE_NERVE(TNerveBPPivot, TLiveActor);
DECLARE_NERVE(TNerveBPTornado, TLiveActor);
DECLARE_NERVE(TNerveBPVomit, TLiveActor);
DECLARE_NERVE(TNerveBPCannon, TLiveActor);
DECLARE_NERVE(TNerveBPWait, TLiveActor);

DECLARE_NERVE(TNervePakkunGenerate, TLiveActor);
DECLARE_NERVE(TNervePakkunStay, TLiveActor);
DECLARE_NERVE(TNervePakkunAppear, TLiveActor);
DECLARE_NERVE(TNervePakkunHide, TLiveActor);
DECLARE_NERVE(TNervePakkunShoot, TLiveActor);
DECLARE_NERVE(TNervePakkunFreeze, TLiveActor);
DECLARE_NERVE(TNerveStayPakkunHide, TLiveActor);
DECLARE_NERVE(TNerveStayPakkunAppear, TLiveActor);

class TBossPakkunParams : public TSpineEnemyParams {
public:
	TBossPakkunParams(const char*);

public:
	/* 0x0A8 */ TParamRT<s32> mSLWaitFrameStg0;
	/* 0x0BC */ TParamRT<s32> mSLWaterMarkLimit;
	/* 0x0D0 */ TParamRT<f32> mSLSwingLength;
	/* 0x0E4 */ TParamRT<f32> mSLPollBallStampScale;
	/* 0x0F8 */ TParamRT<s32> mSLTumbleTime;
	/* 0x10C */ TParamRT<s32> mSLAnmBlendTime0;
	/* 0x120 */ TParamRT<f32> mSLFlySpeed;
	/* 0x134 */ TParamRT<f32> mSLPivotSpeed;
	/* 0x148 */ TParamRT<f32> mSLPivotSpeedAware;
	/* 0x15C */ TParamRT<f32> mSLVomitAnmRate;
	/* 0x170 */ TParamRT<f32> mSLHeadHomingLimit;
	/* 0x184 */ TParamRT<f32> mSLDamageAngle;
	/* 0x198 */ TParamRT<f32> mSLTornadoProp;
	/* 0x1AC */ TParamRT<f32> mSLTornadoSpeed;
	/* 0x1C0 */ TParamRT<f32> mSLTornadoRollSpeed;
	/* 0x1D4 */ TParamRT<f32> mSLTornadoMoveInit;
	/* 0x1E8 */ TParamRT<f32> mSLTornadoMoveInc;
	/* 0x1FC */ TParamRT<f32> mSLTornadoMoveLimit;
	/* 0x210 */ TParamRT<s32> mSLWaterHitTimer;
	/* 0x224 */ TParamRT<s32> mSLHoverTimer;
	/* 0x238 */ TParamRT<f32> mSLPollBallRange;
	/* 0x24C */ TParamRT<f32> mSLPollBallSpeed;
	/* 0x260 */ TParamRT<f32> mSLPollBallFront;
};

class TBossPakkunMtxCalc : public M3UMtxCalcSIAnmBlendQuat {
public:
	TBossPakkunMtxCalc(TBossPakkun*);

	virtual void calc(u16);

	void setAnm(int);
	void joinAnm(int);
	void calcHeadDir(u16);
	void calcBellyScale(u16);

public:
	/* 0x64 */ TBossPakkun* mOwner;
};

class TBossPakkunManager : public TEnemyManager {
public:
	TBossPakkunManager(const char* name, int);

	virtual void load(JSUMemoryInputStream& stream);
	virtual void createModelData();

	void initJParticle();

public:
	/* 0x54 */ int unk54;
};

class TBossPakkun : public TSpineEnemy {
public:
	enum {
		WEAK_POINT_NONE  = 0,
		WEAK_POINT_NAVEL = 1,
		WEAK_POINT_MOUTH = 2,
		WEAK_POINT_FLY   = 3,
	};

	TBossPakkun(const char* name = "ボスパックン");

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void init(TLiveManager* manager);
	virtual void setGroundCollision();
	virtual void kill();
	virtual const char** getBasNameTable() const;

	void flyToCurPathNode(f32, f32);
	void changeBck(int);
	void killSmallEnemies();
	void launchTornado();
	void launchPolDrop();
	void gotTrampleDamage();
	void gotHipDropDamage();
	void gotWaterDamage();
	void gotFlyingDamage();
	BOOL inArea(const JGeometry::TVec3<f32>&);
	void resetWaterMark();
	void startTornadoBlur();
	void ignoreWaterCheck();
	bool is2ndFightNow() const;
	void showMessage(u32);
	void rumblePad(int, const JGeometry::TVec3<f32>&);
	void startBGM();
	BOOL checkMarioRiding();

	TBossPakkunParams* getBossPakkunParams() const
	{
		return static_cast<TBossPakkunParams*>(getSaveParam());
	}
	int getWeakPoint() const { return mWeakPoint; }
	const TNerveBase<TLiveActor>* getLatestNerve() const
	{
		return mSpine->getLatestNerve();
	}

	void showFlyMessage()
	{
		if (is2ndFightNow()) {
			const TNerveBase<TLiveActor>* flyNerve = &TNerveBPFly::theNerve();
			if (mSpine->isNerve(flyNerve))
				showMessage(VERSION_SELECT(0xe0002, GMSP01(2)));
		}
	}

public:
	/* 0x150 */ TBossPakkunMtxCalc* mMtxCalc;
	/* 0x154 */ f32 unk154;
	/* 0x158 */ TBPPolDrop* mPolDrop;
	/* 0x15C */ TBPVomit* mVomit;
	/* 0x160 */ TBPTornado* mTornado;
	/* 0x164 */ TBPHeadHit* mHeadHit;
	/* 0x168 */ TBPNavel* mNavel;
	/* 0x16C */ s8 mWeakPoint;
	/* 0x170 */ s32 unk170;
	/* 0x174 */ s32 unk174;
	/* 0x178 */ s32 unk178;
	/* 0x17C */ s8 unk17C;
	/* 0x180 */ MActor* unk180;
	/* 0x184 */ f32 unk184;
	/* 0x188 */ TAreaCylinderManager* unk188;
	/* 0x18C */ TWaterEmitInfo* unk18C;
	/* 0x190 */ s8 unk190;
	/* 0x194 */ JGeometry::TVec3<f32> unk194;
	/* 0x1A0 */ JGeometry::TVec3<f32> unk1A0;
	/* 0x1AC */ JGeometry::TVec3<f32> unk1AC;
	/* 0x1B8 */ s32 unk1B8;
	/* 0x1BC */ s8 unk1BC;
	/* 0x1C0 */ s32 unk1C0;
	/* 0x1C4 */ s8 unk1C4;
	/* 0x1C8 */ f32 unk1C8;
	/* 0x1CC */ s8 unk1CC;
};

class TBPNavel : public THitActor {
public:
	TBPNavel(TBossPakkun*, const char*);

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);

public:
	/* 0x68 */ TBossPakkun* mOwner;
};

class TBPHeadHit : public THitActor {
public:
	TBPHeadHit(TBossPakkun*, const char*);

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);

	void throwActor(THitActor*);

public:
	/* 0x68 */ TBossPakkun* mOwner;
};

class TBPTornado : public THitActor {
public:
	TBPTornado(TBossPakkun*, const char* name = "<TBPTornado>");

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);

	void launch(const JGeometry::TVec3<f32>&);
	void vanish();

public:
	/* 0x68 */ TBossPakkun* mOwner;
	/* 0x6C */ MActor* mActor;
	/* 0x70 */ JGeometry::TVec3<f32> unk70;
	/* 0x7C */ JGeometry::TVec3<f32> unk7C;
	/* 0x88 */ JGeometry::TVec3<f32> unk88;
	/* 0x94 */ f32 unk94;
	/* 0x98 */ s32 unk98;
};

class TBPVomit : public JDrama::TViewObj {
public:
	TBPVomit(TBossPakkun*, const char* name = "<TBPVomit>");

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);

	void vomitFinished();
	void vomit();

	// fabricated
	void setMActors(MActor* param_1, MActor* param_2)
	{
		unk14 = param_1;
		unk18 = param_2;
	}

public:
	/* 0x10 */ TBossPakkun* mOwner;
	/* 0x14 */ MActor* unk14;
	/* 0x18 */ MActor* unk18;
};

class TBPPolDrop : public THitActor {
public:
	TBPPolDrop(TBossPakkun*, const char* name = "<TBPPolDrop>");

	virtual void perform(u32 cue, JDrama::TGraphics* graphics);

	void launch(const JGeometry::TVec3<f32>&, const JGeometry::TVec3<f32>&);
	void move();
	void drop();

	// fabricated
	void setMActors(MActor* ball, MActor* stamp)
	{
		unk78 = ball;
		unk7C = stamp;
	}

public:
	/* 0x68 */ TBossPakkun* mOwner;
	/* 0x6C */ JGeometry::TVec3<f32> unk6C;
	/* 0x78 */ MActor* unk78;
	/* 0x7C */ MActor* unk7C;
	/* 0x80 */ s32 unk80;
	/* 0x84 */ s32 unk84;
	/* 0x88 */ f32 unk88;
};

#endif
