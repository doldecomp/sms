#ifndef M3DUTIL_M_ACTOR_DATA_HPP
#define M3DUTIL_M_ACTOR_DATA_HPP

#include <JSystem/JGadget/std-list.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DAnmLoader.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <stdio.h>

class J3DModelData;
class J3DAnmTransformKey;
class J3DAnmColorKey;
class J3DAnmTexPattern;
class J3DAnmTextureSRTKey;
class J3DAnmTevRegKey;
class J3DAnmClusterKey;
class SampleCtrlModelData;

enum {
	/// "Chain Keyframes" -- skeletal animation (softimage|3d terminology)
	ANM_TYPE_BCK = 0,
	/// "cLuster Keyframes" -- morph targets
	ANM_TYPE_BLK = 1,
	/// "Palette Keyframes" -- material color animation
	ANM_TYPE_BPK = 2,
	/// "Texture Pattern" -- simply switches textures
	ANM_TYPE_BTP = 3,
	/// "Texture Keyframes" -- texture SRT animation
	ANM_TYPE_BTK = 4,
	/// "Register Keyframes" -- TEV C/K register animation
	ANM_TYPE_BRK = 5,

	ANM_TYPE_COUNT,
	ANM_TYPE_FIRST = ANM_TYPE_BCK,
};

class MActorAnmDataBase {
public:
	MActorAnmDataBase(int anm_num);

	void sortByFileNameRaw(void** anms);
	void checkLower(const char*);

	// fabricated
	int getAnmNum() const { return mAnmNum; }
	u16 getKeyCode(int i) { return mAnmKeyCodes[i]; }
	void setKeyCode(int i, u16 key) { mAnmKeyCodes[i] = key; }
	const char* getName(int i) { return mAnmNames[i]; }

public:
	/* 0x0 */ int mAnmNum;
	/* 0x4 */ u16* mAnmKeyCodes;
	/* 0x8 */ const char** mAnmNames;
};

template <class T> class MActorAnmDataEach : public MActorAnmDataBase {
public:
	MActorAnmDataEach(int param_1)
	    : MActorAnmDataBase(param_1)
	{
		mAnimations = nullptr;
	}

	// TODO: fake, get rid of it
	void loadAnmPtrArray2(const char* param_1, const char* param_2)
	{
		loadAnmPtrArray(param_1, param_2);
	}

	void loadAnmPtrArray(const char* directory, const char* extension);

	T* getAnmPtr(int idx) const
	{
		if (idx < mAnmNum)
			return static_cast<T*>(mAnimations[idx]);
		return nullptr;
	}

public:
	/* 0xC */ T** mAnimations;
};

template <class T>
void MActorAnmDataEach<T>::loadAnmPtrArray(const char* directory,
                                           const char* extension)
{
	mAnimations = new T*[getAnmNum()];
	for (int i = 0; i < getAnmNum(); ++i) {
		char buf[256];
		if (*getName(i) != '/') {
			char tmp[256];
			snprintf(tmp, 0xff, "%s%s", directory, mAnmNames[i]);
			snprintf(buf, 0xff, "%s%s", tmp, extension);
		} else {
			snprintf(buf, 0xff, "%s%s", mAnmNames[i], extension);
		}
		void* res = JKRGetResource(buf);
		if (res)
			mAnimations[i] = (T*)J3DAnmLoaderDataBase::load(res);
	}

	sortByFileNameRaw((void**)mAnimations);
}

struct MActorSubAnmInfo {
	/* 0x0 */ u16 mJointIdx;
	/* 0x4 */ const char* mPartsName;
};

/**
 * @brief A library of animations shared by multiple MActors.
 */
class MActorAnmData {
public:
	MActorAnmData();
	~MActorAnmData() { }

	void createSampleModelData(J3DModelData*);
	void addFileTable(const char*);
	char* getSimpleName(const char*);
	void addFileNum(const char*);
	void init(const char*, const char**);
	void addIncidentalAnm(const char*, int);
	u32 partsNameToIdx(const char*);

	// fabricated
	s32 getIncidentalAnmNum() { return mIncidentalAnmNum; }
	SampleCtrlModelData* getSampleModelData() { return mSampleModelData; }
	MActorAnmDataEach<J3DAnmTransformKey>* getBckAnmData() { return mBckAnms; }
	MActorAnmDataEach<J3DAnmColorKey>* getBpkAnmData() { return mBpkAnms; }
	MActorAnmDataEach<J3DAnmTexPattern>* getBtpAnmData() { return mBtpAnms; }
	MActorAnmDataEach<J3DAnmTextureSRTKey>* getBtkAnmData() { return mBtkAnms; }
	MActorAnmDataEach<J3DAnmTevRegKey>* getBrkAnmData() { return mBrkAnms; }
	MActorAnmDataEach<J3DAnmClusterKey>* getBlkAnmData() { return mBlkAnms; }

public:
	/* 0x0 */ int mIncidentalAnmNum;
	/* 0x4 */ int mAnmNums[ANM_TYPE_COUNT];
	/* 0x1C */ JGadget::TList<MActorSubAnmInfo> mIncidentalAnms;
	/* 0x2C */ MActorAnmDataEach<J3DAnmTransformKey>* mBckAnms;
	/* 0x30 */ MActorAnmDataEach<J3DAnmColorKey>* mBpkAnms;
	/* 0x34 */ MActorAnmDataEach<J3DAnmTexPattern>* mBtpAnms;
	/* 0x38 */ MActorAnmDataEach<J3DAnmTextureSRTKey>* mBtkAnms;
	/* 0x3C */ MActorAnmDataEach<J3DAnmTevRegKey>* mBrkAnms;
	/* 0x40 */ MActorAnmDataEach<J3DAnmClusterKey>* mBlkAnms;
	/* 0x44 */ u32 unk44;
	/* 0x48 */ SampleCtrlModelData* mSampleModelData;
};

u16 MActorCalcKeyCode(const char* name);

#endif
