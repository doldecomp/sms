#include <JSystem/JDrama/JDRFrmGXSet.hpp>

using namespace JDrama;

void TFrmGXSet::perform(u32 cue, TGraphics* graphics)
{
	if (cue & CUE_DRAW) {
		graphics->mFrameBuffer = unk10->getCurrentFrameBuffer();
		graphics->mRenderMode  = unk10->getRenderMode();

		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_NO_CLEAR_COLOR,
		    unk10->getFlags().check(TDisplay::FLAG_NO_CLEAR_COLOR));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_NO_CLEAR_ALPHA,
		    unk10->getFlags().check(TDisplay::FLAG_NO_CLEAR_ALPHA));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_NO_CLEAR_Z,
		    unk10->getFlags().check(TDisplay::FLAG_NO_CLEAR_Z));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_PIXEL_FMT_RGBA6,
		    unk10->getFlags().check(TDisplay::FLAG_PIXEL_FMT_RGBA6));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_DITHER,
		    unk10->getFlags().check(TDisplay::FLAG_DITHER));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_VFILTER,
		    unk10->getFlags().check(TDisplay::FLAG_VFILTER));
		graphics->getUnkFC().setBit(
		    TDisplay::FLAG_COPY_ON_END_RENDER,
		    unk10->getFlags().check(TDisplay::FLAG_COPY_ON_END_RENDER));

		graphics->mFBClamp    = unk10->getFBClamp();
		graphics->mClearColor = unk10->getClearColor();
		graphics->mClearZ     = unk10->getClearZ();
	}

	if (cue & CUE_DRAW_STAGE_END) {
		// no-op
	}
}
