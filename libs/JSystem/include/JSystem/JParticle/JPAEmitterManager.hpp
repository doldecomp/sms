#ifndef JPA_EMITTER_MANAGER_HPP
#define JPA_EMITTER_MANAGER_HPP

#include <JSystem/JUtility/JUTAssert.hpp>
#include <JSystem/JSupport/JSUList.hpp>
#include <JSystem/JGeometry.hpp>
#include <JSystem/JParticle/JPACallback.hpp>
#include <dolphin/mtx.h>

class JPADrawInfo {
public:
	JPADrawInfo(MtxPtr cam_mtx, f32 fovy = 45.0f, f32 aspect = 1.218f)
	    : mCameraMtx(cam_mtx)
	    , mFovy(fovy)
	    , mAspect(aspect)
	{
	}

	MtxPtr getCameraMtxPtr() { return mCameraMtx; }
	f32 getFovy() { return mFovy; }
	void setFovy(f32 fovy) { mFovy = fovy; }
	f32 getAspect() { return mAspect; }
	void setAspect(f32 aspect) { mAspect = aspect; }

private:
	MtxPtr mCameraMtx;
	f32 mFovy;
	f32 mAspect;
};

class JPAResourceManager;
class JPADrawInfo;
class JPADataBlock;
class JPABaseEmitter;
class JPABaseParticle;
class JPABaseField;
class JKRHeap;
class JKRSolidHeap;

class JPAEmitterManager {
public:
	JPAEmitterManager(JPAResourceManager* resMgr, s32 ptclNum, s32 emtrNum,
	                  s32 fieldNum, JKRHeap* pParentHeap);
	u32 getEmitterNumber();
	u32 getParticleNumber();
	u32 getFieldNumber();

	void calcBase(u8 group_id);
	void calc();
	void calc(u8 group_id);

	void drawBase(JPADrawInfo* info, u8 group_id);
	void draw(JPADrawInfo* info);
	void draw(MtxPtr cam_mtx);
	void draw(JPADrawInfo* info, u8 group_id);
	void draw(MtxPtr cam_mtx, u8 group_id);

	JPABaseEmitter* createVolumeEmitter(JPADataBlock* block, u8 group_id);
	JPABaseEmitter* createEmitterBase(
	    s32 user_index, u8 group_id, u8 res_mgr_id,
	    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
	    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback);
	JPABaseEmitter* createSimpleEmitterID(
	    const JGeometry::TVec3<f32>& position, s32 user_index, u8 group_id,
	    u8 res_mgr_id, JPACallBackBase<JPABaseEmitter*>* emitterCallback,
	    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback);
	JPABaseEmitter* createSimpleEmitter(
	    const JGeometry::TVec3<f32>& position, s32 user_index,
	    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
	    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback);
	bool createEmitter(
	    const JGeometry::TVec3<f32>& position, s32 user_index,
	    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
	    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback);

	// fabricated
	bool createEmitter(const JGeometry::TVec3<f32>& position, s32 user_index)
	{
		return createEmitter(position, user_index, nullptr, nullptr);
	}

	// from tp
	JPAResourceManager* getResourceManager(u8 res_mgr_id)
	{
		JUT_ASSERT(res_mgr_id < 8);
		return mResourceManagers[res_mgr_id];
	}

	void deleteEmitter(JPABaseEmitter* emitter);
	void forceDeleteEmitter(JPABaseEmitter* emitter);
	void forceDeleteAllEmitter();

public:
	/* 0x0 */ JSUList<JPABaseParticle> mParticleList;
	/* 0xC */ JKRSolidHeap* mParticleHeap;
	/* 0x10 */ u32 mPtclNum;
	/* 0x14 */ JSUList<JPABaseEmitter> mEmitterList;
	/* 0x20 */ JKRSolidHeap* mEmitterHeap;
	/* 0x24 */ u32 mEmtrNum;
	/* 0x28 */ JSUList<JPABaseField> mFieldsList;
	/* 0x34 */ JKRSolidHeap* mFieldsHeap;
	/* 0x38 */ u32 mFieldNum;
	/* 0x3C */ f32 unk3C;
	/* 0x40 */ f32 unk40;
	/* 0x44 */ JSUList<JPABaseEmitter> mActiveEmitters[8];
	/* 0xA4 */ JPAResourceManager* mResourceManagers[8];
	/* 0xC4 */ u32 unkC4;                 // BOOL?
	/* 0xC8 */ JPABaseEmitter* unkC8[32]; // NULL except for [0]
};

#endif
