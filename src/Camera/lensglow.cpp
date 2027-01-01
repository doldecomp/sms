#include <Camera/LensGlow.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DMaterialAnm.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DAnmLoader.hpp>
#include <JSystem/JKernel/JKRFileLoader.hpp>
#include <JSystem/JGeometry.hpp>
#include <JSystem/JMath.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <Camera/Camera.hpp>
#include <Camera/CameraMarioData.hpp>
#include <Camera/SunMgr.hpp>
#include <Camera/cameralib.hpp>
#include <Camera/SunModel.hpp>
#include <System/Resolution.hpp>
#include <stdio.h>

#include <System/Application.hpp>

TLensGlow::TLensGlow(bool param_1, const char* name)
    : JDrama::TViewObj(name)
    , unk10(nullptr)
    , unk14(nullptr)
    , unk18(nullptr)
    , unk1C()
    , unk30(nullptr)
    , unk34()
    , unk48(0.0f)
    , unk4C(0.0f)
    , unk50(0.5f)
    , unk54(0.5f)
    , unk58(0.5f)
    , unk5C(-1)
    , unk5D(2)
    , unk68(10.0f)
    , unk6C(10.0f)
    , unk70(0.1f)
    , unk80(0.0f)
    , unk84(0.0f)
    , unk88(0.0f)
    , unk8C(0.0f)
    , unk90(0.1f)
    , unk94(1.5f)
{
	const char* base = cSunVolumeName;
	if (param_1) {
		base  = cSunsetVolumeName;
		unk68 = 15.0f;
		unk6C = 10.0f;
	}

	char buf[0x100];
	snprintf(buf, sizeof(buf), "%s/%s", base, "glow.bmd");
	unk10 = J3DModelLoaderDataBase::load(JKRGetResource(buf),
	                                     J3DMLF_MaterialPEFull
	                                         | (2 << J3DMLF_TevStageNumShift));
	unk14 = new J3DModel(unk10, 0, 1);

	snprintf(buf, sizeof(buf), "%s/%s", base, "glow.btk");
	unk18
	    = (J3DAnmTextureSRTKey*)J3DAnmLoaderDataBase::load(JKRGetResource(buf));
	unk18->searchUpdateMaterialID(unk10);

	snprintf(buf, sizeof(buf), "%s/%s", base, "glow.brk");
	unk30 = (J3DAnmTevRegKey*)J3DAnmLoaderDataBase::load(JKRGetResource(buf));
	unk30->searchUpdateMaterialID(unk10);

	u16 i;
	int matCount = unk10->getMaterialNum();
	for (i = 0; i < matCount; ++i) {
		J3DMaterialAnm* anm = new J3DMaterialAnm;
		unk10->getMaterialNodePointer(i)->change();
		unk10->getMaterialNodePointer(i)->setMaterialAnm(anm);
	}

	unk10->entryTexMtxAnimator(unk18);
	unk10->entryTevRegAnimator(unk30);

	unk1C.init(unk18->getFrameMax());
	unk1C.setRate(SMSGetAnmFrameRate());
	u8 attribute = J3DFrameCtrl::ATTR_LOOP;
	unk1C.setAttribute(attribute);

	unk34.init(unk30->getFrameMax());
	unk34.setRate(SMSGetAnmFrameRate());
	unk34.setAttribute(attribute);

	unk74.x = 500.0f;
	unk74.y = 500.0f;
	unk74.z = 0.0f;
	unk60 = unk64 = unk6C;
}

// fabricated
static inline f32 calcRatio(int start, int end, int value)
{
	return (f32)(value - start) * (1.0f / (f32)(end - start));
}

// fabricated
// Maps an NDC coordinate to a pixel offset from the screen center.
static inline f32 calcScreenOffset(u16 screen_size, f32 ndc_pos)
{
	return ndc_pos * (f32)(screen_size >> 1);
}

// fabricated
inline void TLensGlow::move_()
{
	u8 thing      = gpSunModel->getUnk191();
	f32 dispRatio = gpSunModel->getUnk194();

	if (thing <= unk5D) {
		unk4C = 0.0f;
	} else {
		f32 t   = calcRatio(unk5D, 17, thing);
		f32 lin = CLBLinearInbetween(0.0f, 1.0f, t);
		unk4C   = CLBEaseOutInbetween(0.0f, (f32)unk5C, lin);
	}

	f32 ratio;
	if (unk48 < unk4C) {
		ratio = unk50;
	} else if (dispRatio == 0.0f)
		ratio = unk58;
	else
		ratio = unk54;

	CLBChaseDecrease(&unk48, unk4C, ratio, 0.0f);

	// target scale based on sun model's dispersion
	unk64 = CLBLinearInbetween(unk6C * 0.002f, unk68 * 0.002f, dispRatio);
	CLBChaseDecrease(&unk60, unk64, unk70, 0.0f);

	// Compute base screen-space center
	f32 cx = calcScreenOffset(SMSGetGameRenderWidth(),
	                          gpSunModel->getCenterFPos().x);
	f32 cy = calcScreenOffset(SMSGetGameRenderHeight(),
	                          gpSunModel->getCenterFPos().y);

	if (thing == 0) {
		unk8C = 0.0f;
		unk88 = 0.0f;
	} else {
		if (dispRatio >= 0.5f) {
			unk8C = 0.0f;
			unk88 = 0.0f;
		} else {
			f32 sumX = 0.0f;
			f32 sumY = 0.0f;

			const JGeometry::TVec2<f32>* it2 = gpSunModel->unkF8;
			const bool* it1                  = gpSunModel->unk180;
			for (int i = 0; i < 17; ++i, ++it2, ++it1) {
				if (*it1) {
					sumX += it2->x;
					sumY += it2->y;
				}
			}

			f32 avgx = sumX * (1.0f / (f32)thing);
			f32 avgy = sumY * (1.0f / (f32)thing);

			f32 tx = CLBLinearInbetween(avgx, gpSunModel->getCenterFPos().x,
			                            dispRatio * 2.0f);
			f32 ty = CLBLinearInbetween(avgy, gpSunModel->getCenterFPos().y,
			                            dispRatio * 2.0f);

			u16 w = SMSGetGameRenderWidth();
			u16 h = SMSGetGameRenderHeight();
			unk88 = calcScreenOffset(w, tx) - cx;
			unk8C = calcScreenOffset(h, ty) - cy;
		}
	}

	CLBChaseDecrease(&unk80, unk88, unk90, 0.0f);
	CLBChaseDecrease(&unk84, unk8C, unk90, 0.0f);

	unk74.x = cx + unk80;
	unk74.y = cy + unk84;
}

// fabricated
inline void TLensGlow::updateTevColor_()
{
	u16 i;
	int matCount = unk10->getMaterialNum();
	for (i = 0; i < matCount; ++i) {
		J3DGXColorS10 c;
		c         = *unk10->getMaterialNodePointer(i)->getTevColor(0);
		c.color.a = (s16)unk48;
		unk10->getMaterialNodePointer(i)->setTevColor(0, &c);
	}
}

void TLensGlow::perform(u32 cue, JDrama::TGraphics* graphics)
{
	bool inBounds = false;
	if (gpCameraMario->isMarioIndoor()) {
		inBounds = false;
	} else {
		inBounds = gpSunModel->isInBounds(unk94);
	}

	if (cue & CUE_MOVE)
		move_();

	if (cue & CUE_CALC_ANIM) {
		unk1C.update();
		unk34.update();

		if (inBounds) {
			JGeometry::TVec3<f32> scaleV(unk60, unk60, 1.0f);

			Mtx mtx;
			CLBCalcScaleTranslateMatrix(mtx, scaleV, unk74);
			unk14->setBaseTRMtx(mtx);
			unk14->calc();
		}
	}

	if ((cue & CUE_ENTRY) != 0 && inBounds) {
		updateTevColor_();

		unk18->setFrame(unk1C.getFrame());
		unk30->setFrame(unk34.getFrame());

		unk14->entry();
	}

	if ((cue & CUE_CALC_VIEW) && inBounds) {
		unk14->viewCalc();
	}
}
