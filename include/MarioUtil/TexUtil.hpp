#ifndef MARIO_UTIL_TEX_UTIL_HPP
#define MARIO_UTIL_TEX_UTIL_HPP

#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTexture.hpp>
#include <dolphin/os.h>

// Fabricated: single-texture form of SMS_ChangeTextureAll
inline void SMS_ChangeTexture(J3DModelData* modelData, u16 index,
                              const ResTIMG& timg)
{
	J3DTexture* tex = modelData->getTexture();
	tex->setResTIMG(index, timg);
	DCFlushRange(modelData->getTexture()->getResTIMG(index), sizeof(ResTIMG));
}

void SMS_ChangeTextureAll(J3DModelData* param_1, const char* param_2,
                          const ResTIMG& param_3);

#endif
