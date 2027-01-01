#include <GC2D/MessageLoader.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JSupport/JSUMemoryInputStream.hpp>

TMessageLoader::TMessageLoader()
    : unk0(0)
    , unk4(0)
{
}

TMessageLoader::TMessageLoader(const char* param_1)
    : unk0(0)
    , unk4(0)
{
	loadMessageData(param_1);
}

u32 TMessageLoader::loadMessageData(const char* param_1)
{
	u8* res = (u8*)JKRGetResource(param_1);
	if (!res)
		return -1;

	u32 a, b;
	readHeader(&a, &b, res);
	unk4 = parseBlock(a, b, res + 0x20);
	if (!unk4)
		return -1;

	return unk2;
}

void TMessageLoader::readHeader(u32* a, u32* b, void* header)
{
	*a = *(u32*)((u8*)header + 0x8) * 32;
	*b = *(u32*)((u8*)header + 0xC);
}

void* TMessageLoader::parseBlock(u32 param_1, u32 param_2, void* param_3)
{
	int local_74;
	int local_70;
	JSUMemoryInputStream local_5c(param_3, param_1);

	void* result;

	for (int i = 0; i < param_2; ++i) {
		local_5c.read(&local_74, 4);

		switch (local_74) {
		case 'INF1': {
			local_70 = readInfoBlock(local_5c.getCurrent());
			local_5c.skip(4);
			break;
		}

		case 'DAT1':
			local_5c.read(&local_70, 4);
			result = local_5c.getCurrent();
			break;

		case 'STR1':
			local_70 = 0;
			break;

		default:
			local_70 = 0;
			break;
		}

		local_5c.skip(local_70 - 8);
	}

	return result;
}

JMSMesgEntry* TMessageLoader::getMessageEntry(u32 param_1)
{
	JMSMesgEntry* result;
	if (u16(param_1) >= unk0)
		result = nullptr;
	else
		result = &unk8[param_1];

	return result;
}

int TMessageLoader::readInfoBlock(void* data)
{
	int* block = (int*)data;
	int length = *block++;
	u16 recordSize;
	JSUMemoryInputStream local_38(block, length - 8);
	local_38.read(&unk0, 2);
	local_38.read(&recordSize, 2);
	unk2 = local_38.readU16();
	local_38.skip(2);

	for (int i = 0; i < unk0; ++i)
		local_38.read(&unk8[i], sizeof(JMSMesgEntry));

	return length;
}
