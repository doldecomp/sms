#ifndef JDR_DISPLAY_HPP
#define JDR_DISPLAY_HPP

#include <dolphin/gx/GXStruct.h>
#include <JSystem/JUtility/JUTColor.hpp>
#include <JSystem/JDrama/JDRFlag.hpp>

namespace JDrama {

class TVideo;

class TDisplay {
public:
	enum {
		FLAG_NO_CLEAR_COLOR     = 0x1,
		FLAG_NO_CLEAR_ALPHA     = 0x2,
		FLAG_NO_CLEAR_Z         = 0x4,
		FLAG_PIXEL_FMT_RGBA6    = 0x8,
		FLAG_DITHER             = 0x10,
		FLAG_VFILTER            = 0x20,
		FLAG_COPY_ON_END_RENDER = 0x40,
	};

	TDisplay(u16, void*, void*, const GXRenderModeObj&);

	virtual void startRendering();
	virtual void endRendering();

	void* getCurrentFrameBuffer() { return unk4[unkC]; }
	const GXRenderModeObj& getRenderMode() const { return unk10; }
	GXRenderModeObj& getRenderMode() { return unk10; }
	GXFBClamp getFBClamp() const { return unk54; }
	JUtility::TColor getClearColor() const { return mFrameBufferClearColor; }
	u32 getClearZ() const { return mFrameBufferClearZ; }
	TVideo* getVideo() { return unk60; }
	TFlagT<u16>& getFlags() { return unk64; }

public:
	/* 0x4 */ void* unk4[2];
	/* 0xC */ u16 unkC;

	/* 0x10 */ GXRenderModeObj unk10;
	/* 0x4C */ u16 unk4C;
	/* 0x50 */ GXGamma unk50;
	/* 0x54 */ GXFBClamp unk54;
	/* 0x58 */ JUtility::TColor mFrameBufferClearColor;
	/* 0x5C */ u32 mFrameBufferClearZ;
	/* 0x60 */ TVideo* unk60;
	/* 0x64 */ TFlagT<u16> unk64; // TODO: TFlagT?
};

} // namespace JDrama

#endif
