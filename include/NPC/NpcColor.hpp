#ifndef NPC_NPC_COLOR_HPP
#define NPC_NPC_COLOR_HPP

#include <NPC/NpcInitData.hpp>

class MActor;

void SMS_InitChangeNpcColor(const MActor* actor,
                            const TColorChangeInfo* color_change,
                            s16 palette_index, const GXColor* pollution_color);

#endif
