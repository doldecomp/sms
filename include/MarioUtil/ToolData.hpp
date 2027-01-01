#ifndef MARIO_UTIL_TOOL_DATA_HPP
#define MARIO_UTIL_TOOL_DATA_HPP
#include <dolphin/types.h>

namespace Koga {
/**
 * @brief ToolData is a class that reads BCSV data. Usage is as follows:
 * Create a ToolData instance, fetch the BCSV data from disk and attach it.
 * One can then call GetValue to retrieve data from the file.
 *
 * The structures and parsing logic are based off the Mario Galaxy decomp's
 * handling of JMap files
 */
class ToolData {
public:
	ToolData();
	virtual ~ToolData(); // if not explicitly defined its not generated ok
	BOOL Attach(const void* bcsvFileData);
	void Detach();

	BOOL GetValue(int, const char*, u32&) const;
	// returns TRUE if the value was found, otherwise FALSE
	BOOL GetValue(int entryIndex, const char* key, s32& pValueOut) const;
	BOOL GetValue(int, const char*, bool&) const;
	// returns TRUE if the value was found, otherwise FALSE
	BOOL GetValue(int entryIndex, const char* key,
	              const char*& pValueOut) const;
	BOOL GetValue(int, const char*, f32&) const;

	s32 FindElement(int, u32, int) const;
	s32 FindElement(int, s32, int) const;
	s32 FindElement(int, bool, int) const;
	s32 FindElement(int, const char*, int) const;
	s32 FindElement(int, f32, int) const;

	inline bool dataExists() const { return !!mData; }

	inline s32 getNumEntries() const { return mData->mNumEntries; }

// JMAP value types, ignored in sunshine
#define JMAP_VALUE_TYPE_LONG       0
#define JMAP_VALUE_TYPE_STRING     1
#define JMAP_VALUE_TYPE_FLOAT      2
#define JMAP_VALUE_TYPE_LONG_2     3
#define JMAP_VALUE_TYPE_SHORT      4
#define JMAP_VALUE_TYPE_BYTE       5
#define JMAP_VALUE_TYPE_STRING_PTR 6
#define JMAP_VALUE_TYPE_NULL       7

	struct JMapItem {
		u32 mHash;     // 0x0
		u32 mMask;     // 0x4
		u16 mOffsData; // 0x8
		u8 mShift;     // 0xA
		u8 mType;      // 0xB
	};

	struct JMapData {
		s32 mNumEntries;         // 0x0
		s32 mNumFields;          // 0x4
		s32 mDataOffset;         // 0x8
		u32 mEntrySize;          // 0xC
		const JMapItem mItems[]; // 0x10
	};

private:
	static u32 Hash(const char* key);
	s32 SearchItemInfo(const char* key) const;

	inline const char* getEntryAddress(const JMapData* pData,
	                                   const s32 dataOffset,
	                                   const int entryIndex) const
	{
		return reinterpret_cast<const char*>(pData) + dataOffset
		       + entryIndex * pData->mEntrySize;
	}

	inline BOOL getValue(const int entryIndex, const int itemIndex,
	                     s32* pValueOut) const
	{
		const JMapItem* item = &mData->mItems[itemIndex];
		const char* valuePtr
		    = getEntryAddress(mData, mData->mDataOffset, entryIndex)
		      + item->mOffsData;
		*pValueOut = *reinterpret_cast<const s32*>(valuePtr);
		return TRUE;
	}

	inline BOOL getValue(const int entryIndex, const int itemIndex,
	                     const char** pValueOut) const
	{
		const JMapItem* item = &mData->mItems[itemIndex];
		*pValueOut = getEntryAddress(mData, mData->mDataOffset, entryIndex)
		             + item->mOffsData;
		return TRUE;
	}

public:
	const JMapData* mData;
};

/**
 * @brief Points at one entry of a ToolData table.
 * Fabricated name: modeled on JMapInfoIter, which does the same job for this
 * format in Mario Galaxy.
 */
class ToolDataIter {
public:
	ToolDataIter(const ToolData* toolData, int index)
	    : mToolData(toolData)
	    , mIndex(index)
	{
	}

	bool isValid() const
	{
		bool result = false;
		if (mToolData && mIndex >= 0)
			result = true;
		return result;
	}

	int getIndex() const { return mIndex; }

	template <class T> BOOL GetValue(const char* key, T& pValueOut) const
	{
		return mToolData->GetValue(mIndex, key, pValueOut);
	}

private:
	const ToolData* mToolData;
	int mIndex;
};
} // namespace Koga
#endif
