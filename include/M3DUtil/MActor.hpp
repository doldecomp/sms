#ifndef M3DUTIL_M_ACTOR_HPP
#define M3DUTIL_M_ACTOR_HPP

#include <JSystem/J3D/J3DGraphAnimator/J3DNode.hpp>
#include <JSystem/JDrama/JDRGraphics.hpp>
#include <M3DUtil/MActorAnm.hpp>

class TBGCheckData;
class J3DNode;
class J3DModel;
class MActorAnmData;
class J3DFrameCtrl;
class J3DMtxCalc;

class MActorAnmBase;
class MActorAnmBck;
class MActorAnmBpk;
class MActorAnmBtp;
class MActorAnmBtk;
class MActorAnmBrk;
class MActorAnmBlk;

class MActor {
public:
	MActor(MActorAnmData* anm_data);

	void setMActorAnmData(MActorAnmData* anm_data);
	void setModel(J3DModel* model, u32);

	bool isCurAnmAlreadyEnd(int type);
	BOOL curAnmEndsNext(int type, char* part_name);
	BOOL curSubAnmEndsNext(int);
	void setAnimation(const char* name, int type);
	void initDL();
	void resetDL();
	void initDLByIndex(u16);
	void unlockDLIfNeed();
	void onMakeDL();
	void offMakeDL();
	const char* getCurAnmName(int) const;
	void setJointCallback(int joint_idx, J3DNodeCallBack callback);
	void updateInSubBck();
	void updateOutSubBck();
	void calcAnm();
	void calc();
	void viewCalc();
	void loadSetDeformData(const char*);
	void setLightID(s16 light_id);
	void setLightData(const TBGCheckData*, const JGeometry::TVec3<f32>&);
	void setLightType(int);
	void update();
	void entry();
	void frameUpdate();
	void matAnmFrameUpdate();
	void perform(u32 cue, JDrama::TGraphics* graphics);
	BOOL checkCurAnm(const char* name, int type);
	BOOL checkCurAnmFromIndex(int index, int type);
	bool checkAnmFileExist(const char* name, int type);
	J3DFrameCtrl* getFrameCtrl(int type);
	BOOL checkBckPass(f32 pass_frame);
	int getCurAnmIdx(int type) const;
	void setFrameRate(f32 rate, int type);
	void setBck(const char* name);
	void setBckFromIndex(int index);
	void setSubBckFromIndex(int, int);
	BOOL checkCurBckFromIndex(int);
	void setSubBck(const char*, const char*);
	void setBpk(const char* name);
	void setBpkFromIndex(int index);
	void setBtp(const char* name);
	void setBtpFromIndex(int index);
	void setBtk(const char* name);
	void setBtkFromIndex(int index);
	void setBlk(const char* name);
	void setBlkFromIndex(int index);
	void setBrk(const char* name);
	void setBrkFromIndex(int index);

	void updateIn();
	void updateOut();
	void entryIn();
	void entryOut();
	void updateMatAnm();
	void dumpReport();

	// fabricated
	void resetFrameRate(int type) { setFrameRate(SMSGetAnmFrameRate(), type); }
	MActorAnmBase* getAnmByType(int i) { return mAnmByType[i]; }
	MActorAnmBck* getAnmBck() { return mAnmBck; }
	J3DModel* getModel() const { return mModel; }
	void unmarkUnk40() { unk40 = false; }
	void markUnk40() { unk40 = true; }
	BOOL curAnmEndsNext() { return curAnmEndsNext(ANM_TYPE_BCK, nullptr); }

	// fabricated
	void setBckMtxCalc(J3DMtxCalc* calc)
	{
		MActorAnmBck* bck = getAnmBck();
		if (!bck)
			return;

		bck->setCalc(calc);
	}

	J3DAnmTransform* getBckOldMotionBlendAnmPtr() const
	{
		if (!mAnmBck)
			return nullptr;

		return mAnmBck->getOldMotionBlendAnmPtr();
	}

	void setBckOldMotionBlendAnmPtr(J3DAnmTransform* ptr)
	{
		if (!mAnmBck)
			return;

		mAnmBck->setOldMotionBlendAnmPtr(ptr);
	}

	f32 getBckOldMotionBlendFrame() const
	{
		if (!mAnmBck)
			return 0.0f;

		return mAnmBck->getOldMotionBlendFrame();
	}

	void setBckFrameCtrl(int param_1) { mAnmBck->setFrameCtrl(param_1); }

	void setBckMotionBlendRatio(f32 ratio)
	{
		if (!mAnmBck)
			return;

		mAnmBck->setMotionBlendRatio(ratio);
	}

	f32 getBckMotionBlendRatio()
	{
		if (!mAnmBck)
			return 0.0f;

		return mAnmBck->getMotionBlendRatio();
	}

	void initBckSimpleMotionBlend(int frame)
	{
		if (!mAnmBck)
			return;

		mAnmBck->initSimpleMotionBlend(frame);
	}

	void initBckNormalMotionBlend()
	{
		if (!mAnmBck)
			return;

		mAnmBck->initNormalMotionBlend();
	}

	J3DAnmTransformKey* getCurBckAnmPtr()
	{
		MActorAnmBck* bck = mAnmBck;
		if (!bck)
			return nullptr;

		return bck->getCurAnmPtr();
	}

	void setBck(int index)
	{
		if (!checkCurBckFromIndex(index))
			setBckFromIndex(index);
	}

	void copyBckFrmCtrl(J3DFrameCtrl ctrl) { }

	void copyBtpFrmCtrl(J3DFrameCtrl ctrl) { }

	J3DMtxCalc* getMtxCalc() const { return unk8; }

	int getLightID() const { return mLightId; }

private:
	/* 0x00 */ MActorAnmData* mAnmData;
	/* 0x04 */ J3DModel* mModel;
	/* 0x08 */ J3DMtxCalc* unk8;
	/* 0x0C */ MActorAnmBck* mAnmBck;
	/* 0x10 */ MActorAnmBck** mSubBcks;
	/* 0x14 */ MActorAnmBpk* mAnmBpk;
	/* 0x18 */ MActorAnmBtp* mAnmBtp;
	/* 0x1C */ MActorAnmBtk* mAnmBtk;
	/* 0x20 */ MActorAnmBrk* mAnmBrk;
	/* 0x24 */ MActorAnmBlk* mAnmBlk;
	/* 0x28 */ MActorAnmBase** mAnmByType;
	/* 0x2C */ u16* unk2C;
	/* 0x30 */ u16* unk30;
	/* 0x34 */ int mMaterialNum;
	/* 0x38 */ bool mMakeDl;
	/* 0x39 */ bool unk39;
	/* 0x3C */ int mLightId;
	/* 0x40 */ bool unk40;
	/* 0x44 */ u32 unk44;
};

#endif
