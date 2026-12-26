#include <MarioUtil/ToolData.hpp>
#include <macros.h>

namespace Koga {

ToolData::ToolData() { mData = nullptr; }

ToolData::~ToolData() { }

BOOL ToolData::Attach(const void* jmapData)
{
	if (!jmapData)
		return FALSE;
	this->mData = (JMapData*)jmapData;
	return TRUE;
}

void ToolData::Detach() { }

u32 ToolData::Hash(const char* key)
{
	u32 stringHash = 0;
	char currentChar;
	while ((currentChar = *key) != 0) {
		key++;
		stringHash = (currentChar + (stringHash << 8)) % 0x1FFFFD9;
	}
	return stringHash;
}

BOOL ToolData::GetValue(int, const char*, u32&) const { }

BOOL ToolData::GetValue(int entryIndex, const char* key, s32& pValueOut) const
{
	s32 itemIndex = SearchItemInfo(key);
	if (itemIndex < 0) {
		return FALSE;
	}
	return getValue(entryIndex, itemIndex, &pValueOut);
}

BOOL ToolData::GetValue(int, const char*, bool&) const { }

BOOL ToolData::GetValue(int entryIndex, const char* key,
                        const char*& pValueOut) const
{
	s32 itemIndex = SearchItemInfo(key);
	if (itemIndex < 0) {
		return FALSE;
	}
	return getValue(entryIndex, itemIndex, &pValueOut);
}

BOOL ToolData::GetValue(int, const char*, f32&) const { }

s32 ToolData::SearchItemInfo(const char* key) const
{
	s32 nFields = mData->mNumFields;
	u32 hash    = Hash(key);
	for (int i = 0; i < nFields; ++i) {
		if (hash == mData->mItems[i].mHash)
			return i;
	}
	return -1;
}

s32 ToolData::FindElement(int, u32, int) const { }

s32 ToolData::FindElement(int, s32, int) const { }

s32 ToolData::FindElement(int, bool, int) const { }

s32 ToolData::FindElement(int, const char*, int) const { }

s32 ToolData::FindElement(int, f32, int) const { }

} // namespace Koga
