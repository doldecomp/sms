#ifndef JPA_PARTICLE_HPP
#define JPA_PARTICLE_HPP

#include <JSystem/JParticle/JPACallback.hpp>
#include <JSystem/JParticle/JPADraw.hpp>
#include <JSystem/JSupport/JSUList.hpp>
#include <JSystem/JGeometry.hpp>
#include <dolphin/gx/GXStruct.h>

class JPABaseEmitter;

// fabricated
struct JPADrawParams {
	/* 0x0 */ JGeometry::TVec3<f32> unk0;
	/* 0x8 */ f32 unkC;
	/* 0x10 */ f32 mScaleX;
	/* 0x14 */ f32 mScaleY;
	/* 0x18 */ char unk18[8];
	/* 0x20 */ f32 mAlpha;
	/* 0x24 */ f32 unk24;
	/* 0x28 */ s32 unk28;
	/* 0x2C */ GXColor mPrmColor;
	/* 0x30 */ GXColor mEnvColor;
	/* 0x34 */ u16 unk34;
	/* 0x36 */ s16 unk36;
	/* 0x38 */ char unk38[2];
	/* 0x3A */ u16 unk3A;
};

class JPABaseParticle {
public:
	/* 0x0 */ JSULink<JPABaseParticle> unk0;
	/* 0x10 */ u32 unk10;
	/* 0x14 */ JGeometry::TVec3<f32> unk14;
	/* 0x20 */ JGeometry::TVec3<f32> mLocalPosition;
	/* 0x2C */ JGeometry::TVec3<f32> mGlobalPosition;
	/* 0x38 */ JGeometry::TVec3<f32> mVelocity;
	/* 0x44 */ f32 mAge;
	/* 0x48 */ f32 mLifeProgress;
	/* 0x4C */ f32 mLifetime;
	/* 0x50 */ JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* unk50;
	/* 0x54 */ u32 unk54;
	/* 0x58 */ // vt

public:
	JPABaseParticle();
	~JPABaseParticle();

	virtual void init()                     = 0;
	virtual void calcVelocity()             = 0;
	virtual void setVelocity()              = 0;
	virtual bool checkCreateChildParticle() = 0;

	virtual void executeParticleCallBack(JPABaseEmitter*);
	virtual void drawParticleCallBack(JPABaseEmitter*);

	virtual JGeometry::TVec3<f32>& accessFVelVec()             = 0;
	virtual JGeometry::TVec3<f32>& accessFAccVec()             = 0;
	virtual void getBaseVelVec(JGeometry::TVec3<float>&) const = 0;
	virtual JGeometry::TVec3<f32>& accessBaseVelVec()          = 0;
	virtual void setBaseVelVec(const JGeometry::TVec3<float>&) = 0;
	virtual void addBaseVelVec(const JGeometry::TVec3<float>&) = 0;

	virtual f32 getDynamicsWeight() const   = 0;
	virtual f32 getAirResistance() const    = 0;
	virtual f32 getCurrentDragForce() const = 0;
	virtual f32 getDragForce() const        = 0;

	virtual JPADrawParams* getDrawParamPPtr() = 0;
	virtual JPADrawParams* getDrawParamCPtr() = 0;

	virtual f32 getWidth()  = 0;
	virtual f32 getHeight() = 0;

	void initBase();
	void incTimer();
	void initGlobalPosition();
	void calcGlobalPosition();
	void getCurrentPosition(JGeometry::TVec3<float>&);
	f32 getCurrentPositionX();
	f32 getCurrentPositionY();
	f32 getCurrentPositionZ();

	// from TWW
	JSULink<JPABaseParticle>* getLinkBufferPtr() { return &unk0; }
	void getGlobalPosition(JGeometry::TVec3<f32>& out) const
	{
		out.set(mGlobalPosition);
	}
	// fabricated, named after getCurrentPositionX/Y/Z
	f32 getGlobalPositionX() const { return mGlobalPosition.x; }
	f32 getGlobalPositionY() const { return mGlobalPosition.y; }
	f32 getGlobalPositionZ() const { return mGlobalPosition.z; }
	void getLocalPosition(JGeometry::TVec3<f32>& out) const
	{
		out.set(mLocalPosition);
	}
	// fabricated
	const JGeometry::TVec3<f32>& getLocalPosition() const
	{
		return mLocalPosition;
	}
	// fabricated
	const JGeometry::TVec3<f32>& getGlobalPosition() const
	{
		return mGlobalPosition;
	}
	// differs from TWW for some reason???
	void getVelVec(Vec& out) const { out = mVelocity; }

	f32 getLifeTime() const { return mLifeProgress; }

	// From TP
	s32 getAge() const { return mAge; }

	enum {
		FLAG_JUST_BORN      = 0x1,
		FLAG_DELETE         = 0x2,
		FLAG_UNK4           = 0x4,
		FLAG_INVISIBLE      = 0x8,
		FLAG_FOLLOW_EMITTER = 0x20,
		FLAG_IGNORE_FIELDS  = 0x40,
		FLAG_DEAD           = 0x80,
	};

	void setStatus(u32 flag) { unk10 |= flag; }
	void setInvisibleParticleFlag() { setStatus(FLAG_INVISIBLE); }
	void setDeleteParticleFlag() { setStatus(FLAG_DELETE); }

	bool checkStatus(u32 flag) const { return (unk10 & flag) ? true : false; }
	bool isInvisibleParticle() { return checkStatus(FLAG_INVISIBLE); }
};

class JPAParticle : public JPABaseParticle {
public:
	/* 0x5C */ JGeometry::TVec3<f32> mBaseVelocity;
	/* 0x68 */ JGeometry::TVec3<f32> unk68;
	/* 0x74 */ f32 mDynamicsWeight;
	/* 0x78 */ f32 unk78;
	/* 0x7C */ f32 mAirResistance;
	/* 0x80 */ f32 mDragForce;
	/* 0x84 */ f32 mCurrentDragForce;
	/* 0x88 */ JGeometry::TVec3<f32> mFieldVelocity;
	/* 0x94 */ JGeometry::TVec3<f32> mFieldAcceleration;
	/* 0xA0 */ JPADrawParams mDrawParams;

public:
	JPAParticle();
	~JPAParticle();

	virtual void init();
	virtual void calcVelocity();
	virtual void setVelocity();
	virtual bool checkCreateChildParticle();

	virtual f32 getDynamicsWeight() const { return mDynamicsWeight; }
	virtual f32 getAirResistance() const { return mAirResistance; }
	virtual f32 getCurrentDragForce() const { return mCurrentDragForce; }
	virtual f32 getDragForce() const { return mDragForce; }

	virtual JGeometry::TVec3<f32>& accessBaseVelVec() { return mBaseVelocity; }
	virtual void getBaseVelVec(JGeometry::TVec3<float>& out) const
	{
		out.set(mBaseVelocity);
	}
	virtual void setBaseVelVec(const JGeometry::TVec3<float>& v)
	{
		mBaseVelocity.set(v);
	}
	virtual void addBaseVelVec(const JGeometry::TVec3<float>& v)
	{
		mBaseVelocity.add(v);
	}
	virtual JGeometry::TVec3<f32>& accessFAccVec()
	{
		return mFieldAcceleration;
	}
	virtual JGeometry::TVec3<f32>& accessFVelVec() { return mFieldVelocity; }

	virtual JPADrawParams* getDrawParamPPtr() { return &mDrawParams; }
	virtual JPADrawParams* getDrawParamCPtr() { return &mDrawParams; }

	virtual f32 getWidth()
	{
		return mDrawParams.mScaleX * 2.0f * JPADraw::cb.unk4.x;
	}
	virtual f32 getHeight()
	{
		return mDrawParams.mScaleY * 2.0f * JPADraw::cb.unk4.y;
	}
};

#endif
