#ifndef JPA_EMITTER_HPP
#define JPA_EMITTER_HPP

#include <JSystem/JParticle/JPADraw.hpp>
#include <JSystem/JParticle/JPACallback.hpp>
#include <JSystem/JParticle/JPAField.hpp>
#include <JSystem/JParticle/JPAMath.hpp>
#include <JSystem/JMath.hpp>
#include <JSystem/JGeometry.hpp>
#include <JSystem/JSupport/JSUList.hpp>
#include <stdint.h>

class JPAEmitterManager;
class JPADataBlockLinkInfo;

typedef JPACallBackBase<JPABaseEmitter*> JPAEmitterCallBack;
typedef JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*> JPAParticleCallBack;

// name fabricated
// Represents various state & parameters of the emitter that is
// currently being processed. Made this way because they couldn't
// be bothered to thread a context throughout the entire library.
class JPAEmitterInfo {
public:
	JPAEmitterInfo()
	    : unk8(0)
	{
	}

public:
	/* 0x0 */ JPABaseEmitter* mCurrentEmitter;
	/* 0x4 */ JPAFieldManager* mCurrentFieldManager;
	/* 0x8 */ JMath::TRandom_fast_ unk8;
	/* 0xC */ JGeometry::TVec3<f32> unkC;
	/* 0x18 */ JGeometry::TVec3<f32> unk18;
	/* 0x24 */ JGeometry::TVec3<f32> unk24;
	/* 0x30 */ JGeometry::TVec3<f32> unk30;
	/* 0x3C */ JGeometry::TVec3<f32> unk3C;
	/* 0x48 */ JGeometry::TVec3<f32> mEmitterAxisX;
	/* 0x54 */ JGeometry::TVec3<f32> mEmitterAxisY;
	/* 0x60 */ JGeometry::TVec3<f32> mEmitterAxisZ;
	/* 0x6C */ TPosition3f unk6C;
	/* 0x9C */ TPosition3f unk9C;
	/* 0xCC */ TPosition3f unkCC;
	/* 0xFC */ TPosition3f unkFC;
	/* 0x12C */ TPosition3f unk12C;
	/* 0x15C */ f32 mFovy;
	/* 0x160 */ f32 mAspect;
	/* 0x164 */ u32 mEmitCount;
	/* 0x168 */ u32 mVolumeEmitIdx;
	/* 0x16C */ int mSphereParticlesEmittedForCurrentLayer;
	/* 0x170 */ int mSphereParticlesInCurrentLayer;
	/* 0x174 */ s16 mSphereCurrentPitch;
	/* 0x176 */ s16 mSphereCurrentYaw;
	/* 0x178 */ s16 mSpherePitchStep;
	/* 0x17A */ s16 mSphereYawStep;
	/* 0x17C */ bool mHemisphereFlipFlop;
	/* 0x17D */ char unk17D[2];
	/* 0x17F */ bool mChildrenAffectedByFields;
};

JPAEmitterInfo* JPAGetEmitterInfoPtr();

class JPADataBlock;
class JPABaseParticle;

struct JPAFrameManager {
public:
	JPAFrameManager()
	    : mFrame(0.0f)
	    , unk4(1.0f)
	{
	}

	f32 getFrame() const { return mFrame; }
	void setFrame(f32 frame) { mFrame = frame; }
	void incFrame()
	{
		mFrame += unk4;
		if (mFrame < 0.0f)
			mFrame = 0.0f;
	}

private:
	/* 0x0 */ f32 mFrame;
	/* 0x4 */ f32 unk4;
};

class JPABaseEmitter {
public:
	JPABaseEmitter();

	f32 getFovy();
	f32 getAspect();

	JPAParticle* newParticle();
	void deleteBaseParticle(JPABaseParticle*, JSUList<JPABaseParticle>*);
	void deleteParticle(JPABaseParticle*);
	void deleteAllParticle();
	void createChildParticle(JPABaseParticle*);
	void getEmitterGlobalTranslation(JGeometry::TVec3<f32>&);
	void calcEmitterGlobalParams();
	void loadBaseEmitterBlock(JPADataBlock*);
	void executeBeforeCallBack();
	void executeAfterCallBack();
	void drawEmitterCallBack();
	JPABaseParticle* createParticle();
	void calcCurrentRateTimerStep();
	int calcCreateParticle();
	bool checkStartFrame();
	bool checkMaxFrame();
	void doParticle();
	void doChildParticle();
	f32 getKeyValue(f32, u16, f32*);
	void calcKeyFrameAnime();
	void calc();
	void setGlobalRMatrix(MtxPtr);
	void setGlobalRTMatrix(MtxPtr);
	void setGlobalSRTMatrix(MtxPtr);
	void getPivotX();
	void getPivotY();

	// from tww
	JSULink<JPABaseEmitter>* getLinkBufferPtr() { return &unk0; }
	u8 getGroupID() { return mGroupId; }
	JSUList<JPABaseParticle>* getParticleList() { return &mParticleList; }
	JSUList<JPABaseParticle>* getChildParticleList()
	{
		return &mChildParticleList;
	}

	void getGlobalParticleScale(JGeometry::TVec3<f32>& out) const
	{
		out.set(mGlobalParticleScale);
	}
	void setGlobalParticleScale(const JGeometry::TVec3<f32>& scale)
	{
		mGlobalParticleScale.set(scale);
	}

	JGeometry::TVec3<f32>& getGlobalDynamicsScale()
	{
		return mGlobalDynamicsScale;
	}
	void setGlobalDynamicsScale(const JGeometry::TVec3<f32>& scale)
	{
		mGlobalDynamicsScale.set(scale);
	}

	void setGlobalScale(const JGeometry::TVec3<f32>& scale)
	{
		mGlobalDynamicsScale.set(scale);
		mGlobalParticleScale.set(scale);
	}

	JGeometry::TVec3<f32>& getGlobalTranslation() { return mGlobalTranslation; }
	void setGlobalTranslation(f32 x, f32 y, f32 z)
	{
		mGlobalTranslation.set(x, y, z);
	}
	void setGlobalTranslation(const JGeometry::TVec3<f32>& trans)
	{
		mGlobalTranslation.set(trans);
	}

	f32 getRate() const { return mChildSpawnRate; }
	void setRate(f32 rate) { mChildSpawnRate = rate; }

	void setFieldList(JSUList<JPABaseField>* list)
	{
		mFieldManager.unkC = list;
	}

	void setEmitterCallBackPtr(JPAEmitterCallBack* cb) { unk110 = cb; }
	void setParticleCallBackPtr(JPAParticleCallBack* cb) { unk114 = cb; }
	uintptr_t getUserWork() { return unk120; }
	void setUserWork(uintptr_t work) { unk120 = work; }

	void setEmitterTranslation(const JGeometry::TVec3<f32>& trans)
	{
		mTrans.set(trans);
	}
	void setEmitterScale(const JGeometry::TVec3<f32>& scale)
	{
		mScale.set(scale);
	}

	f32 getRandomF() { return mRng.get_ufloat_1(); }
	f32 getRandomRF() { return mRng.get_ufloat_1() * 2.0f - 1.0f; }
	f32 getRandomSF() { return mRng.get_ufloat_1() - 0.5f; }
	// TODO: wrong!
	s32 getRandomSS() { return (mRng.get_bit32() & 0xffff) - 0x8000; }
	// TODO: fake!
	s16 getRandomRS()
	{
		s32 angle = mRng.get() & 0x7fff;
		return angle - 0x4000;
	}
	JPADataBlockLinkInfo* getEmitterDataBlockInfoPtr() const
	{
		return mEmitterDataBlockInfo;
	}

	// fabricated
	JPAFieldManager* getFieldManager() { return &mFieldManager; }
	bool doParticleCreateChildren() { return mParticlesCreateChildren; }

	void setRotation(s16 x, s16 y, s16 z)
	{
		unk16C.x = x;
		unk16C.y = y;
		unk16C.z = z;
		JPAGetXYZRotateMtx(unk16C.x, unk16C.y, unk16C.z, mGlobalRotation);
	}

	void setRotation(const JGeometry::TVec3<s16>& rot)
	{
		setRotation(rot.x, rot.y, rot.z);
	}

	void setRotation(const JGeometry::TVec3<f32>& rot)
	{
		unk16C.set(rot);
		JPAGetXYZRotateMtx(unk16C.x, unk16C.y, unk16C.z, mGlobalRotation);
	}

	void setGlobalAlpha(u8 alpha) { mGlobalPrmColor.a = alpha; }
	u8 getGlobalAlpha() const { return mGlobalPrmColor.a; }

	void getBasePrmColor(GXColor& color) const
	{
		color.r = mGlobalPrmColor.r;
		color.g = mGlobalPrmColor.g;
		color.b = mGlobalPrmColor.b;
		color.a = mGlobalPrmColor.a;
	}
	void getBaseEnvColor(GXColor& color) const
	{
		color.r = unk184.r;
		color.g = unk184.g;
		color.b = unk184.b;
		color.a = 0xff;
	}

	void setGlobalPrmColor(u8 r, u8 g, u8 b)
	{
		mGlobalPrmColor.r = r;
		mGlobalPrmColor.g = g;
		mGlobalPrmColor.b = b;
	}

	void setGlobalEnvColor(u8 r, u8 g, u8 b)
	{
		unk184.r = r;
		unk184.g = g;
		unk184.b = b;
	}

	void setLifeTime(s16 lifetime) { mBaseLifetime = lifetime; }

	// Status stuff is taken from TP
	enum {
		STATUS_STOP_EMIT       = 0x1,
		STATUS_STOP_CALC       = 0x2,
		STATUS_STOP_DRAW       = 0x4,
		STATUS_ENABLE_DELETE   = 0x8,
		STATUS_FIRST_EMIT      = 0x10,
		STATUS_EMIT_NEXT_FRAME = 0x20,
		STATUS_IMMORTAL        = 0x40,
	};
	void initStatus(u32 status) { mStatus = status; }
	void setStatus(u32 status) { mStatus |= status; }
	void clearStatus(u32 status) { mStatus &= ~status; }
	bool checkStatus(u32 flag) const { return mStatus & flag ? true : false; }

	void stopCreateParticle() { setStatus(STATUS_STOP_EMIT); }
	void playCreateParticle() { clearStatus(STATUS_STOP_EMIT); }
	void stopCalcEmitter() { setStatus(STATUS_STOP_CALC); }
	void playCalcEmitter() { clearStatus(STATUS_STOP_CALC); }
	bool isDraw() { return !checkStatus(STATUS_STOP_DRAW); }
	void draw(MtxPtr cameraMtxPtr) { mDraw.draw(cameraMtxPtr); }

	void stopDrawParticle() { setStatus(STATUS_STOP_DRAW); }
	void playDrawParticle() { clearStatus(STATUS_STOP_DRAW); }

	bool isContinuousParticle() { return mMaxFrame == 0 ? true : false; }

	void becomeImmortalEmitter() { setStatus(STATUS_IMMORTAL); }
	void becomeContinuousParticle() { mMaxFrame = 0; }
	void becomeInvalidEmitter()
	{
		// NOTE: different from TP so may be wrong.
		mMaxFrame = -1;
		stopCreateParticle();
	}

	void quitImmortalEmitter() { clearStatus(STATUS_IMMORTAL); }

	u32 getParticleNumber() const
	{
		return mParticleList.getNumLinks() + mChildParticleList.getNumLinks();
	}
	bool isEnableDeleteEmitter() const
	{
		return checkStatus(STATUS_ENABLE_DELETE) && getParticleNumber() == 0;
	}

	bool checkFlag(u32 flag) const { return mEmitFlags & flag ? true : false; }

	// fabricated
	JPADraw* getDraw() { return &mDraw; }
	f32 getFrame() { return unk10.getFrame(); }

public:
	enum {
		EMIT_FLAG_FIXED_DENSITY        = 0x1,
		EMIT_FLAG_FIXED_INTERVAL       = 0x2,
		EMIT_FLAG_INHERIT_SCALE        = 0x4,
		EMIT_FLAG_FOLLOW_EMITTER       = 0x8,
		EMIT_FLAG_FOLLOW_EMITTER_CHILD = 0x10,
	};

	enum {
		VOLUME_TYPE_CUBE,
		VOLUME_TYPE_SPHERE,
		VOLUME_TYPE_CYLINDER,
		VOLUME_TYPE_TORUS,
		VOLUME_TYPE_POINT,
		VOLUME_TYPE_CIRCLE,
		VOLUME_TYPE_LINE,
	};

	/* 0x0 */ JSULink<JPABaseEmitter> unk0;
	/* 0x10 */ JPAFrameManager unk10;
	/* 0x18 */ JPAFrameManager unk18;
	/* 0x20 */ JPAFieldManager mFieldManager;
	/* 0x30 */ JPADraw mDraw;
	/* 0xF4 */ JSUList<JPABaseParticle> mParticleList;
	/* 0x100 */ JSUList<JPABaseParticle> mChildParticleList;
	/* 0x10C */ JPAEmitterManager* mManager;
	/* 0x110 */ JPAEmitterCallBack* unk110;
	/* 0x114 */ JPAParticleCallBack* unk114;
	/* 0x118 */ JPADataBlockLinkInfo* mEmitterDataBlockInfo;
	/* 0x11C */ u32 mStatus;
	/* 0x120 */ uintptr_t unk120;
	/* 0x124 */ TPosition3f mGlobalRotation;

	/* 0x154 */ JGeometry::TVec3<f32> mGlobalDynamicsScale;
	/* 0x160 */ JGeometry::TVec3<f32> mGlobalTranslation;
	/* 0x16C */ JGeometry::TVec3<s16> unk16C;
	/* 0x172 */ bool mParticlesCreateChildren;
	/* 0x173 */ u8 mGroupId;
	/* 0x174 */ JGeometry::TVec3<f32> mGlobalParticleScale;
	/* 0x180 */ GXColor mGlobalPrmColor;
	/* 0x184 */ GXColor unk184;
	/* 0x188 */ u32 mEmitFlags;
	/* 0x18C */ u32 mKeyAnmTypeMask;

	/* 0x190 */ JGeometry::TVec3<f32> mScale;
	/* 0x19C */ JGeometry::TVec3<f32> mTrans;
	/* 0x1A8 */ S16Vec mRot;
	/* 0x1AE */ u8 mVolumeType;   //< See VOLUME_TYPE_
	/* 0x1AF */ u8 mEmitInterval; //< In frames, 0 = every frame
	/* 0x1B0 */ f32 mChildSpawnRate;
	/* 0x1B4 */ f32 mChildSpawnRateVariance;
	/* 0x1B8 */ f32 mChildSpawnTimer;
	/* 0x1BC */ f32 mEmitTimer;
	/* 0x1C0 */ f32 mEmitRate;
	/* 0x1C4 */ f32 unk1C4;
	/* 0x1C4 */ f32 unk1C8;
	/* 0x1CC */ f32 unk1CC;
	/* 0x1D0 */ f32 mBaseAirResistance;
	/* 0x1D4 */ f32 mAirResistanceVariance;
	/* 0x1D8 */ f32 mBaseWeight;
	/* 0x1DC */ f32 mWeightRandomScale;
	/* 0x1E0 */ f32 mLifetimeRandomScale;
	/* 0x1E4 */ f32 unk1E4;
	/* 0x1E8 */ s32 mMaxFrame;
	/* 0x1EC */ s16 mStartFrame;
	/* 0x1EE */ s16 mBaseLifetime;
	/* 0x1F0 */ u16 mVolumeSize;
	/// Layers for sphere, or number of particles for circle/line
	/* 0x1F2 */ u16 mVolumeSubdivision;
	/* 0x1F4 */ f32 mVolumeYawSweep;
	/* 0x1F8 */ f32 mVolumeMinRadius;
	/* 0x1FC */ f32 unk1FC;
	/* 0x200 */ f32 unk200;
	/* 0x200 */ f32 unk204;
	/* 0x208 */ f32 unk208;
	/* 0x20C */ f32 unk20C;
	/* 0x210 */ JGeometry::TVec3<f32> mEmitterDirection;
	/* 0x21C */ JMath::TRandom_fast_ mRng;
};

#endif
