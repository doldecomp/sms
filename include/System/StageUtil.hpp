#ifndef SYSTEM_STAGE_UTIL_HPP
#define SYSTEM_STAGE_UTIL_HPP

#include <dolphin/types.h>
#include <System/FlagManager.hpp>
#include <System/MarDirector.hpp>

u8 SMS_getShineIDofExStage(u8);
u8 SMS_getShineStage(u8);
bool SMS_isOptionMap();
bool SMS_isDivingMap();
bool SMS_isMultiPlayerMap();
bool SMS_isExMap();
bool SMS_isExMap(u8); // UNUSED

inline bool SMS_isGetBlueCoin(u32 id)
{
	return TFlagManager::getInstance()->getBlueCoinFlag(
	    SMSGetMarDirector()->getCurrentStage(), id);
}

#endif
