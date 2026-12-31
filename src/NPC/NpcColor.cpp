#include <NPC/NpcColor.hpp>

#include <MarioUtil/PacketUtil.hpp>
#include <M3DUtil/MActor.hpp>

static void InitChangeOneColor_Base(J3DModel* model, u16 mat_idx,
                                    GXTevRegID reg, const GXColorS10* color,
                                    const GXColor* k_color)
{
	if (k_color != nullptr)
		SMS_InitPacket_OneTevColorAndOneTevKColor(model, mat_idx, reg, color,
		                                          k_color);
	else
		SMS_InitPacket_OneTevColor(model, mat_idx, reg, color);
}

static void InitChangeTwoColor_Base(J3DModel* model, u16 mat_idx,
                                    const GXColorS10* color1,
                                    const GXColorS10* color2,
                                    const GXColor* k_color)
{
	if (k_color != nullptr)
		SMS_InitPacket_TwoTevColorAndOneTevKColor(
		    model, mat_idx, GX_TEVREG1, color1, GX_TEVREG2, color2, k_color);
	else
		SMS_InitPacket_TwoTevColor(model, mat_idx, GX_TEVREG1, color1,
		                           GX_TEVREG2, color2);
}

void SMS_InitChangeNpcColor(const MActor* actor,
                            const TColorChangeInfo* color_change,
                            s16 palette_index, const GXColor* pollution_color)
{
	J3DModel* model         = actor->getModel();
	J3DModelData* modelData = model->getModelData();
	s32 matIdx
	    = modelData->getMaterialName()->getIndex(color_change->mMaterialName);
	switch (color_change->mColorMode) {
	case NPC_COLOR_MATERIAL:
		if (color_change->mPrimaryPalette != nullptr) {
			GXColor* matColor = new GXColor;
			matColor->r       = color_change->mPrimaryPalette[palette_index].r;
			matColor->g       = color_change->mPrimaryPalette[palette_index].g;
			matColor->b       = color_change->mPrimaryPalette[palette_index].b;
			matColor->a       = 0xff;
			SMS_InitPacket_MatColor(model, matIdx, GX_COLOR0, matColor);
		}
		break;
	case NPC_COLOR_TEV_REG0:
		if (color_change->mPrimaryPalette != nullptr)
			InitChangeOneColor_Base(
			    model, matIdx, GX_TEVREG0,
			    &color_change->mPrimaryPalette[palette_index], pollution_color);
		break;
	case NPC_COLOR_TEV_REG1_2:
		if (color_change->mPrimaryPalette != nullptr
		    && color_change->mSecondaryPalette != nullptr) {
			InitChangeTwoColor_Base(
			    model, matIdx, &color_change->mPrimaryPalette[palette_index],
			    &color_change->mSecondaryPalette[palette_index],
			    pollution_color);
		} else if (color_change->mPrimaryPalette != nullptr
		           && color_change->mSecondaryPalette == nullptr) {
			InitChangeOneColor_Base(
			    model, matIdx, GX_TEVREG1,
			    &color_change->mPrimaryPalette[palette_index], pollution_color);
		} else if (color_change->mPrimaryPalette == nullptr
		           && color_change->mSecondaryPalette != nullptr) {
			InitChangeOneColor_Base(
			    model, matIdx, GX_TEVREG2,
			    &color_change->mSecondaryPalette[palette_index],
			    pollution_color);
		}
		break;
	}
}
