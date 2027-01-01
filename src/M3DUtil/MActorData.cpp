#include <M3DUtil/MActorData.hpp>
#include <M3DUtil/SampleCtrlModel.hpp>
#include <JSystem/JKernel/JKRFileFinder.hpp>
#include <JSystem/JKernel/JKRHeap.hpp>
#include <M3DUtil/MActorAnm.hpp>

static int to_upper_hack(int c)
{
	if (c >= 'a' && c <= 'z')
		return c + ('A' - 'a');

	return c;
}

static int strcmp_ignore_case(const char* fst, const char* snd)
{
	while (*fst != '\0' && *snd != '\0') {
		if (to_upper_hack(*fst) > to_upper_hack(*snd))
			return -1;

		if (to_upper_hack(*fst) < to_upper_hack(*snd))
			return 1;

		++fst;
		++snd;
	}

	if (to_upper_hack(*fst) > to_upper_hack(*snd))
		return -1;

	if (to_upper_hack(*fst) < to_upper_hack(*snd))
		return 1;

	return 0;
}

void MActorAnmDataBase::checkLower(const char* param_1)
{
	for (int i = 0; i < mAnmNum; ++i) {
		if (strcmp_ignore_case(param_1, mAnmNames[i])) {
			// assert?
		}
	}
}

MActorAnmDataBase::MActorAnmDataBase(int anm_num)
{
	mAnmNum      = anm_num;
	mAnmNames    = new const char*[mAnmNum];
	mAnmKeyCodes = new u16[mAnmNum];
}

void MActorAnmDataBase::sortByFileNameRaw(void** anms)
{
	if (mAnmNum > 1) {
		for (int i = 1; i < mAnmNum; ++i) {
			int j;

			const char* str = mAnmNames[i];
			u16 key         = mAnmKeyCodes[i];
			void* prm       = anms[i];

			for (j = i - 1; j >= 0; --j) {

				if (strcmp_ignore_case(str, mAnmNames[j]) < 0)
					break;

				mAnmNames[j + 1]    = mAnmNames[j];
				mAnmKeyCodes[j + 1] = mAnmKeyCodes[j];
				anms[j + 1]         = anms[j];
			}

			mAnmNames[j + 1]    = str;
			mAnmKeyCodes[j + 1] = key;
			anms[j + 1]         = prm;
		}
	}
}

MActorAnmData::MActorAnmData()
    : mIncidentalAnmNum(0)
{
	mBckAnms = nullptr;
	mBpkAnms = nullptr;
	mBtpAnms = nullptr;
	mBtkAnms = nullptr;
	mBrkAnms = nullptr;
	mBlkAnms = nullptr;

	unk44            = 0;
	mSampleModelData = nullptr;

	for (int i = ANM_TYPE_FIRST; i < ANM_TYPE_COUNT; ++i)
		mAnmNums[i] = 0;
}

u16 MActorCalcKeyCode(const char* name)
{
	u32 result = 0;
	while (*name != '\0') {
		result = *name++ + result * 5;
	}
	return result;
}

u32 MActorAnmData::partsNameToIdx(const char* name)
{
	typedef JGadget::TList<MActorSubAnmInfo>::iterator I;
	u32 idx = 0;
	for (I it = mIncidentalAnms.begin(), e = mIncidentalAnms.end(); it != e;
	     ++idx, ++it)
		if (strcmp((*it).mPartsName, name) == 0)
			return idx;
	return -1;
}

void MActorAnmData::addIncidentalAnm(const char* parts_name, int joint_index)
{
	MActorSubAnmInfo info;
	info.mJointIdx  = joint_index;
	info.mPartsName = parts_name;
	++mIncidentalAnmNum;
	mIncidentalAnms.push_back(info);
}

void MActorAnmData::init(const char* anm_folder, const char** additional_files)
{
	char fullAnmPath[256];
	int fullAnmPathLength;

	if (*anm_folder != '/')
		fullAnmPathLength
		    = snprintf(fullAnmPath, 0xff, "%s%s", "/", anm_folder);
	else
		fullAnmPathLength = snprintf(fullAnmPath, 0xff, "%s", anm_folder);

	if (fullAnmPathLength < 0 || fullAnmPathLength > 254)
		return;

	char anmFolder[256];
	snprintf(anmFolder, 0xff, "%s%s", fullAnmPath, "/");

	JKRFileFinder* fileFinder = JKRFindFirstFile(fullAnmPath);

	JKRFileFinder* finder = fileFinder;
	do {
		addFileNum(finder->mBase.mFileName);
	} while (finder->findNextFile());

	if (additional_files != nullptr)
		for (int i = 0; i == 0 || additional_files[i] != nullptr; ++i)
			addFileNum(additional_files[i]);

	delete fileFinder;

	if (mAnmNums[ANM_TYPE_BCK] > 0)
		mBckAnms
		    = new MActorAnmDataEach<J3DAnmTransformKey>(mAnmNums[ANM_TYPE_BCK]);
	if (mAnmNums[ANM_TYPE_BPK] > 0)
		mBpkAnms
		    = new MActorAnmDataEach<J3DAnmColorKey>(mAnmNums[ANM_TYPE_BPK]);
	if (mAnmNums[ANM_TYPE_BTP] > 0)
		mBtpAnms
		    = new MActorAnmDataEach<J3DAnmTexPattern>(mAnmNums[ANM_TYPE_BTP]);
	if (mAnmNums[ANM_TYPE_BTK] > 0)
		mBtkAnms = new MActorAnmDataEach<J3DAnmTextureSRTKey>(
		    mAnmNums[ANM_TYPE_BTK]);
	if (mAnmNums[ANM_TYPE_BRK] > 0)
		mBrkAnms
		    = new MActorAnmDataEach<J3DAnmTevRegKey>(mAnmNums[ANM_TYPE_BRK]);
	if (mAnmNums[ANM_TYPE_BLK] > 0)
		mBlkAnms
		    = new MActorAnmDataEach<J3DAnmClusterKey>(mAnmNums[ANM_TYPE_BLK]);

	for (int i = ANM_TYPE_FIRST; i < ANM_TYPE_COUNT; ++i)
		mAnmNums[i] = 0;

	fileFinder = JKRFileLoader::findFirstFile(fullAnmPath);
	do {
		strstr(fileFinder->mBase.getFileName(), "#");
		addFileTable(fileFinder->mBase.mFileName);
	} while (fileFinder->findNextFile());

	if (additional_files != nullptr && *additional_files != nullptr) {
		for (int i = 0; i == 0 || additional_files[i] != nullptr; ++i)
			addFileTable(additional_files[i]);
	}

	delete fileFinder;

	if (mBckAnms)
		mBckAnms->loadAnmPtrArray2(anmFolder, ".bck");
	if (mBpkAnms)
		mBpkAnms->loadAnmPtrArray2(anmFolder, ".bpk");
	if (mBtpAnms)
		mBtpAnms->loadAnmPtrArray2(anmFolder, ".btp");
	if (mBtkAnms)
		mBtkAnms->loadAnmPtrArray2(anmFolder, ".btk");
	if (mBrkAnms)
		mBrkAnms->loadAnmPtrArray2(anmFolder, ".brk");
	if (mBlkAnms)
		mBlkAnms->loadAnmPtrArray2(anmFolder, ".blk");
}

void MActorAnmData::addFileNum(const char* name)
{
	if (strstr(name, ".bck"))
		++mAnmNums[ANM_TYPE_BCK];
	if (strstr(name, ".bpk"))
		++mAnmNums[ANM_TYPE_BPK];
	if (strstr(name, ".btp"))
		++mAnmNums[ANM_TYPE_BTP];
	if (strstr(name, ".btk"))
		++mAnmNums[ANM_TYPE_BTK];
	if (strstr(name, ".brk"))
		++mAnmNums[ANM_TYPE_BRK];
	if (strstr(name, ".blk"))
		++mAnmNums[ANM_TYPE_BLK];
}

char* MActorAnmData::getSimpleName(const char* file_name)
{
	u32 length = strlen(file_name) - (strlen(strrchr(file_name, '.')) - 1);
	char* simple_name = new char[length];
	snprintf(simple_name, length, "%s", file_name);
	return simple_name;
}

void MActorAnmData::addFileTable(const char* param_1)
{
	if (strstr(param_1, ".bck") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBckAnms->mAnmNames[mAnmNums[ANM_TYPE_BCK]] = simple_name;
		mBckAnms->setKeyCode(mAnmNums[ANM_TYPE_BCK],
		                     MActorCalcKeyCode(simple_name));
		++mAnmNums[ANM_TYPE_BCK];
	}

	if (strstr(param_1, ".bpk") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBpkAnms->mAnmNames[mAnmNums[ANM_TYPE_BPK]] = simple_name;
		mBpkAnms->setKeyCode(mAnmNums[ANM_TYPE_BPK],
		                     MActorCalcKeyCode(simple_name));
		++mAnmNums[ANM_TYPE_BPK];
	}

	if (strstr(param_1, ".btp") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBtpAnms->mAnmNames[mAnmNums[ANM_TYPE_BTP]] = simple_name;
		mBtpAnms->setKeyCode(mAnmNums[ANM_TYPE_BTP],
		                     MActorCalcKeyCode(simple_name));
		++mAnmNums[ANM_TYPE_BTP];
	}

	if (strstr(param_1, ".btk") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBtkAnms->mAnmNames[mAnmNums[ANM_TYPE_BTK]] = simple_name;
		mBtkAnms->setKeyCode(mAnmNums[ANM_TYPE_BTK],
		                     MActorCalcKeyCode(simple_name));
		++mAnmNums[ANM_TYPE_BTK];
	}

	if (strstr(param_1, ".brk") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBrkAnms->mAnmNames[mAnmNums[ANM_TYPE_BRK]] = simple_name;
		mBrkAnms->setKeyCode(mAnmNums[ANM_TYPE_BRK],
		                     MActorCalcKeyCode(simple_name));
		++mAnmNums[ANM_TYPE_BRK];
	}

	if (strstr(param_1, ".blk") != nullptr) {
		char* simple_name                           = getSimpleName(param_1);
		mBlkAnms->mAnmNames[mAnmNums[ANM_TYPE_BLK]] = simple_name;
		mBlkAnms->mAnmKeyCodes[mAnmNums[ANM_TYPE_BLK]]
		    = MActorCalcKeyCode(simple_name);
		++mAnmNums[ANM_TYPE_BLK];
	}
}

void MActorAnmData::createSampleModelData(J3DModelData* data)
{
	mSampleModelData = new SampleCtrlModelData(data);
}
