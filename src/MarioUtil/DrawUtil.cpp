#include "MarioUtil/RandomUtil.hpp"
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <Player/MarioAccess.hpp>
#include <Camera/SunMgr.hpp>
#include <Camera/Camera.hpp>
#include <System/MarDirector.hpp>
#include <JSystem/JMath.hpp>
#include <JSystem/J3D/J3DGraphBase/Blocks/J3DPEBlocks.hpp>
#include <Map/JointModel.hpp>
#include <Map/PollutionManager.hpp>
#include <Map/PollutionLayer.hpp>
#include <System/TexCache.hpp>
#include <JSystem/JUtility/JUTTexture.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DShape.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DMaterialAnm.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DTransform.hpp>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os/OSCache.h>
#include <stdlib.h>
#include <M3DUtil/MActorAnm.hpp>

TSilhouette* gpSilhouetteManager;

void TSilhouette::load(JSUMemoryInputStream& stream)
{
	JDrama::TViewObj::load(stream);
	mSilhouetteColor    = (GXColor) { 0, 0x27, 0x77, 0xff };
	mLightColor         = (GXColor) { 0xff, 0xff, 0xff, 0xff };
	unk1C               = 100.0f;
	unk20               = 0.9f;
	gpSilhouetteManager = this;
}

void TSilhouette::loadAfter()
{
	unk10                    = 1;
	mSilhouetteColor         = gpSunMgr->getSilhouetteColor();
	mSilhouetteColor.a       = 0;
	mAttenuationDistances[0] = 30.0f;
	mAttenuationDistances[1] = 650.0f;
	mAttenuationDistances[2] = 1500.0f;

	calcSilhouetteBorder();
	mProjectionScale = 8e-05f;

	if (gpPollution->getJointModelNum() > 0) {
		const ResTIMG* img = gpPollution->getLayer(0)->getPollutionImage();
		mPollutionTexture  = new JUTTexture(img);
	}

	const ResTIMG* mask
	    = (const ResTIMG*)JKRGetResource("/common/timg/H_marukage_xlu_i8.bti");
	mProjectionMaskTexture = new JUTTexture(mask);

	mSilhouetteAlpha   = 0.0f;
	mAlphaApproachRate = 0.01f;
	mOccludedAlpha     = 128.0f;
}

void TSilhouette::setting(MtxPtr view_mtx)
{
	GXColor ambColor = (GXColor) { mSilhouetteColor.r, mSilhouetteColor.g,
		                           mSilhouetteColor.b, 0 };
	GXSetChanAmbColor(GX_COLOR0A0, ambColor);

	GXLightObj lightObj;
	Vec screenMarioPos;
	Vec marioPos = SMS_GetMarioPos();
	MTXMultVec(view_mtx, &marioPos, &screenMarioPos);
	GXInitLightPos(&lightObj, screenMarioPos.x, screenMarioPos.y,
	               screenMarioPos.z);
	GXInitLightAttnK(&lightObj, mAttenuationConstant, mAttenuationLinear,
	                 mAttenuationQuadratic);
	GXInitLightAttnA(&lightObj, 1.0f, 0.0f, 0.0f);
	mLightColor   = mSilhouetteColor;
	mLightColor.a = mSilhouetteAlpha;
	GXInitLightColor(&lightObj, mLightColor);
	GXLoadLightObjImm(&lightObj, GX_LIGHT0);

	GXSetNumChans(1);
	GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_REG, 1, GX_DF_NONE,
	              GX_AF_SPOT);
	GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE,
	              GX_AF_NONE);
	GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
	GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
	GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
	GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
}

void TSilhouette::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		f32 targetAlpha
		    = SMS_CheckMarioFlag(MARIO_FLAG_OCCLUDED) ? mOccludedAlpha : 0.0f;
		mSilhouetteAlpha
		    += mAlphaApproachRate * (targetAlpha - mSilhouetteAlpha);
		mSilhouetteColor.a = mSilhouetteAlpha;
	}

	if (cue & CUE_DRAW) {
		GXSetNumChans(1);
		GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 1,
		              GX_DF_NONE, GX_AF_SPOT);
		GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0,
		              GX_DF_NONE, GX_AF_NONE);
		GXSetChanMatColor(GX_COLOR0A0, mSilhouetteColor);
		MtxPtr viewMtx = graphics->getViewMtx();
		setting(viewMtx);
	}

	if (cue & CUE_DRAW_INIT) {
		GXColor color = mSilhouetteColor;
		color.a       = gpSunMgr->getSilhouetteColor().a;
		GXSetChanMatColor(GX_COLOR0A0, color);
		setting(graphics->getViewMtx());
	}

	if (cue & CUE_SET_PROJECTION && gpPollution->getJointModelNum()) {
		Mtx maskTexMtx;
		Mtx maskFrustumMtx;
		Mtx groundRotationMtx;
		Mtx scaledMarioOffsetMtx;
		Mtx marioOffsetMtx;
		Mtx texCoordOffsetMtx;

		C_MTXLightFrustum(maskFrustumMtx, -1.0f, 1.0f, -1.0f, 1.0f, 10.0f, 0.5f,
		                  0.5f, 0.5f, 0.5f);

		MTXRotRad(groundRotationMtx, 'X', 1.5707964f);

		MTXConcat(maskFrustumMtx, groundRotationMtx, maskTexMtx);

		MTXScale(scaledMarioOffsetMtx, mProjectionScale, mProjectionScale,
		         mProjectionScale);

		MTXTrans(marioOffsetMtx, -SMS_GetMarioPos().x, 0.0f,
		         -SMS_GetMarioPos().z);

		MTXTrans(texCoordOffsetMtx, 0.5f, 0.5f, 0.0f);

		MTXConcat(scaledMarioOffsetMtx, marioOffsetMtx, scaledMarioOffsetMtx);
		MTXConcat(maskTexMtx, scaledMarioOffsetMtx, maskTexMtx);
		MTXConcat(texCoordOffsetMtx, maskTexMtx, maskTexMtx);

		GXLoadTexMtxImm(maskTexMtx, 0x1e, GX_MTX3x4);

		GXSetNumTexGens(2);
		GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3c, 0,
		                  0x7d);
		GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_POS, 0x1e, 0, 0x7d);
		mPollutionTexture->load(GX_TEXMAP0);
		mProjectionMaskTexture->load(GX_TEXMAP1);

		GXSetNumChans(1);
		GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 1, GX_DF_NONE,
		              GX_AF_SPOT);
		GXSetChanCtrl(GX_COLOR1A1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE,
		              GX_AF_NONE);
		GXColor baseColor = mSilhouetteColor;
		GXSetChanMatColor(GX_COLOR0A0, baseColor);
		baseColor.a = 0x40;
		GXSetTevColor(GX_TEVREG0, baseColor);
		GXSetNumTevStages(2);
		GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
		GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC,
		                GX_CC_C0);
		GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1,
		                GX_TEVPREV);
		GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA,
		                GX_CA_A0);
		GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1,
		                GX_TEVPREV);
		GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
		GXSetTevOp(GX_TEVSTAGE1, GX_MODULATE);
		GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
		GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
		               GX_LO_NOOP);
		GXSetZCompLoc(GX_TRUE);
		GXSetZMode(GX_TRUE, GX_GEQUAL, GX_FALSE);
	}
}

void TSilhouette::calcSilhouetteBorder()
{
	f32 atten[3] = { 0.9f, 0.5f, 0.05f };
	f32 dist[3];

	dist[0] = mAttenuationDistances[0];
	dist[1] = mAttenuationDistances[1];
	dist[2] = mAttenuationDistances[2];

	f32 P[2];
	f32 Q[2];
	f32 R[2];
	for (int i = 0; i < 2; ++i) {
		P[i] = atten[i + 1]
		       * (atten[i] * (dist[i] * dist[i] - dist[i + 1] * dist[i + 1]));
		Q[i] = atten[i + 1] * (atten[i] * (dist[i] - dist[i + 1]));
		R[i] = atten[i + 1] - atten[i];
	}

	mAttenuationQuadratic
	    = (R[0] * Q[1] - R[1] * Q[0]) / (P[0] * Q[1] - P[1] * Q[0]);
	mAttenuationLinear   = (R[0] - P[0] * mAttenuationQuadratic) / Q[0];
	mAttenuationConstant = atten[0]
	                       - (dist[0] * dist[0] * mAttenuationQuadratic
	                          + dist[0] * mAttenuationLinear);
}

void TTrembleModelEffect::init(J3DModel* model)
{
	int found = 0;
	unk0      = model;
	unk10     = 0;

	GXVtxAttrFmtList* fmt
	    = model->getModelData()->mVertexData.getVtxAttrFmtList();
	while (fmt->attr != GX_VA_NULL) {
		if (fmt->attr == GX_VA_POS) {
			if (fmt->type == GX_S16) {
				unk8  = 0;
				found = 1;
				unkA  = fmt->frac;
				unkC  = 1 << fmt->frac;
			} else if (fmt->type == GX_F32) {
				unk8  = 0;
				found = 1;
				unk8 |= 2;
				unkA = 0;
				unkC = 1;
			}
			break;
		}
	}

	if (found == 1) {
		unk4  = unk0->getModelData()->getVtxPosArray();
		u32 n = unk0->getModelData()->getVtxNum();
		unk9  = 0;
		switch (unk8 & 2) {
		case 0: {
			unk14     = new JGeometry::TVec3<s16>[n];
			unk18[0]  = new JGeometry::TVec3<s16>[n];
			unk18[1]  = new JGeometry::TVec3<s16>[n];
			unk20     = new JGeometry::TVec3<s16>[n];
			unk24     = 0;
			unk26     = 0;
			void* src = model->getModelData()->getVtxPosArray();
			for (u32 i = 0; i < n; ++i) {
				unk14[i]    = ((JGeometry::TVec3<s16>*)src)[i];
				unk18[0][i] = ((JGeometry::TVec3<s16>*)src)[i];
				unk18[1][i] = ((JGeometry::TVec3<s16>*)src)[i];
				unk20[i].set(0, 0, 0);
			}
			break;
		}
		case 2: {
			unk28     = new JGeometry::TVec3<f32>[n];
			unk2C[0]  = new JGeometry::TVec3<f32>[n];
			unk2C[1]  = new JGeometry::TVec3<f32>[n];
			unk34     = new JGeometry::TVec3<f32>[n];
			unk38     = 0.0f;
			unk3C     = 0.0f;
			void* src = model->getModelData()->getVtxPosArray();
			for (u32 i = 0; i < n; ++i) {
				unk28[i]    = ((JGeometry::TVec3<f32>*)src)[i];
				unk2C[0][i] = ((JGeometry::TVec3<f32>*)src)[i];
				unk2C[1][i] = ((JGeometry::TVec3<f32>*)src)[i];
				unk34[i].set(0.0f, 0.0f, 0.0f);
			}
			break;
		}
		}
	}
}

void TTrembleModelEffect::tremble(f32 magnitude, f32 spring, f32 damping,
                                  int duration)
{
	unk8 |= 1;
	switch (unk8 & 2) {
	case 0: {
		unk26                      = (s16)(spring * unkC);
		unk24                      = (s16)(damping * unkC);
		JGeometry::TVec3<s16>* src = (JGeometry::TVec3<s16>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			unk20[i].x  = (s16)(unkC * (magnitude * (2.0f * MsRandF() - 1.0f)));
			unk20[i].y  = (s16)(unkC * (magnitude * (2.0f * MsRandF() - 1.0f)));
			unk20[i].z  = (s16)(unkC * (magnitude * (2.0f * MsRandF() - 1.0f)));
			unk14[i]    = src[i];
			unk18[0][i] = src[i];
			unk18[1][i] = src[i];
		}
		break;
	}
	case 2: {
		unk3C                      = spring;
		unk38                      = damping;
		JGeometry::TVec3<f32>* src = (JGeometry::TVec3<f32>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			unk34[i].x  = magnitude * (2.0f * MsRandF() - 1.0f);
			unk34[i].y  = magnitude * (2.0f * MsRandF() - 1.0f);
			unk34[i].z  = magnitude * (2.0f * MsRandF() - 1.0f);
			unk28[i]    = src[i];
			unk2C[0][i] = src[i];
			unk2C[1][i] = src[i];
		}
		break;
	}
	}
	unk10 = duration;
	unk8 &= ~4;
}

void TTrembleModelEffect::clash(f32 magnitude)
{
	tremble(magnitude, 0.0f, 0.0f, 0);
	switch (unk8 & 2) {
	case 0:
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			JGeometry::TVec3<s16> t = unk14[i] + unk20[i];
			unk14[i]                = t;
			unk18[0][i]             = t;
			unk18[1][i]             = t;
		}
		break;

	case 2:
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			JGeometry::TVec3<f32> t = unk28[i] + unk34[i];
			unk28[i]                = t;
			unk2C[0][i]             = t;
			unk2C[1][i]             = t;
		}
		break;
	}
	unk8 |= 4;
}

void TTrembleModelEffect::movement()
{
	if (!(unk8 & 1))
		return;

	if ((unk8 & 4) != 4) {
		unk10--;
		if (unk10 <= 0) {
			reset();
			return;
		}
	}

	switch (unk8 & 2) {
	case 0: {
		JGeometry::TVec3<s16>* src = (JGeometry::TVec3<s16>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			JGeometry::TVec3<s16> diff = src[i] - unk14[i];
			unk20[i].x += (s16)((diff.x * unk26) >> unkA);
			unk20[i].y += (s16)((diff.y * unk26) >> unkA);
			unk20[i].z += (s16)((diff.z * unk26) >> unkA);
			unk20[i].x = (s16)((unk24 * unk20[i].x) >> unkA);
			unk20[i].y = (s16)((unk24 * unk20[i].y) >> unkA);
			unk20[i].z = (s16)((unk24 * unk20[i].z) >> unkA);
			unk14[i] += unk20[i];
			unk18[unk9][i] = unk14[i];
		}
		u32 size
		    = unk0->getModelData()->getVtxNum() * sizeof(JGeometry::TVec3<s16>);
		DCFlushRange(unk18[unk9], size);
		unk0->getVertexBuffer()->setVtxPosArrayPointer(0, unk18[unk9]);
		for (int j = 0; j < unk0->getModelData()->getShapeNum(); ++j)
			unk0->getShapePacket(0)->setVtxPos(unk18[unk9]);
		break;
	}
	case 2: {
		JGeometry::TVec3<f32>* src = (JGeometry::TVec3<f32>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); ++i) {
			JGeometry::TVec3<f32> diff = src[i] - unk28[i];
			unk34[i].x += diff.x * unk3C;
			unk34[i].y += diff.y * unk3C;
			unk34[i].z += diff.z * unk3C;
			unk34[i].x = unk38 * unk34[i].x;
			unk34[i].y = unk38 * unk34[i].y;
			unk34[i].z = unk38 * unk34[i].z;
			unk28[i] += unk34[i];
			unk2C[unk9][i] = unk28[i];
		}
		u32 size
		    = unk0->getModelData()->getVtxNum() * sizeof(JGeometry::TVec3<f32>);
		DCFlushRange(unk2C[unk9], size);
		unk0->getVertexBuffer()->setVtxPosArrayPointer(0, unk2C[unk9]);
		for (int j = 0; j < unk0->getModelData()->getShapeNum(); ++j)
			unk0->getShapePacket(0)->setVtxPos(unk2C[unk9]);
		break;
	}
	}

	unk9 = 1 - unk9;
}

void TTrembleModelEffect::reset()
{
	switch (unk8 & 2) {
	case 0: {
		JGeometry::TVec3<s16>* src = (JGeometry::TVec3<s16>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); i++) {
			unk20[i].set(0, 0, 0);
			unk14[i]    = src[i];
			unk18[0][i] = src[i];
			unk18[1][i] = src[i];
		}
		break;
	}
	case 2: {
		JGeometry::TVec3<f32>* src = (JGeometry::TVec3<f32>*)unk4;
		for (u32 i = 0; i < unk0->getModelData()->getVtxNum(); i++) {
			unk34[i].set(0.0f, 0.0f, 0.0f);
			unk28[i]    = src[i];
			unk2C[0][i] = src[i];
			unk2C[1][i] = src[i];
		}
		break;
	}
	}

	unk8 &= ~1;
	GXInvalidateVtxCache();
	unk0->getModelData()->getVertexData().setVtxPosArray(unk4);
	unk0->getVertexBuffer()->setVtxPosArrayPointer(0, unk4);
	unk0->getVertexBuffer()->setVtxPosArrayPointer(1, unk4);
	unk0->getVertexBuffer()->setCurrentVtxPos(unk4);
}

void SMS_AddDamageFogEffect(J3DModelData* model_data,
                            const JGeometry::TVec3<f32>& position,
                            JDrama::TGraphics* graphics)
{
	Vec viewPosition;
	MTXMultVec(graphics->getViewMtx(), position, &viewPosition);

	// The fog band keeps its size while its center moves between two offsets
	// from the model
	f32 radius     = 600.0f;
	f32 baseCenter = -100.0f;
	f32 peakCenter = 200.0f;

	f32 startBase  = baseCenter - radius;
	f32 endBase    = baseCenter + radius;
	f32 startPeak  = peakCenter - radius;
	f32 endPeak    = peakCenter + radius;
	f32 startRange = startPeak - startBase;
	f32 endRange   = endPeak - endBase;

	f32 pulse = JMASSin((s16)(SMSGetMarDirector()->getMoveTickCount() * 0x888));

	for (u16 i = 0; i < model_data->getMaterialNum(); i++) {
		J3DFog* fog
		    = model_data->getMaterialNodePointer(i)->getPEBlock()->getFog();
		J3DFogInfo* info = fog;

		info->mStartZ = -viewPosition.z + startBase + startRange * pulse;
		info->mEndZ   = -viewPosition.z + endBase + endRange * pulse;
		info->mNearZ  = gpCamera->getNear();
		info->mFarZ   = gpCamera->getFar();
	}
}

void SMS_ResetDamageFogEffect(J3DModelData* model_data)
{
	for (u16 i = 0; i < model_data->getMaterialNum(); i++) {
		J3DFog* fog
		    = model_data->getMaterialNodePointer(i)->getPEBlock()->getFog();
		J3DFogInfo* info = fog;

		info->mNearZ  = gpCamera->getNear();
		info->mFarZ   = gpCamera->getFar();
		info->mEndZ   = info->mFarZ;
		info->mStartZ = info->mEndZ - 1.0f;
	}
}

// fabricated
struct Plane {
	f32 nx;
	f32 ny;
	f32 nz;
	f32 offset; // from origin

	// fabricated
	f32 sdf(Vec* local)
	{
		return local->x * nx + local->y * ny + local->z * nz + offset;
	}

	// fabricated
	void set(Vec* normal, Vec* point)
	{
		nx = normal->x;
		ny = normal->y;
		nz = normal->z;
		// project any point on a plane onto it's normal and you get the
		// distance from the origin
		offset = -(normal->x * point->x + normal->y * point->y
		           + normal->z * point->z);
	}

	// fabricated
	void set(Vec* p1, Vec* p2, Vec* p3)
	{
		Vec v1;
		Vec v2;
		Vec normal;

		VECSubtract(p1, p3, &v1);
		VECSubtract(p2, p3, &v2);
		VECCrossProduct(&v1, &v2, &normal);
		MsVECNormalize(&normal, &normal);

		nx = normal.x;
		ny = normal.y;
		nz = normal.z;
		// project any point on a plane onto it's normal and you get the
		// distance from the origin
		offset = -(normal.x * p3->x + normal.y * p3->y + normal.z * p3->z);
	}
};

Plane sViewPlane[6];

static void SetViewFrustumClipCheck(f32 top, f32 bottom, f32 left, f32 right,
                                    f32 near, f32 far)
{
	f32 scale = far / near;

	Vec corner[8];

	corner[0].x = left;
	corner[0].y = top;
	corner[0].z = -near;

	corner[1].x = left * scale;
	corner[1].y = top * scale;
	corner[1].z = -far;

	corner[2].x = right;
	corner[2].y = top;
	corner[2].z = -near;

	corner[3].x = right * scale;
	corner[3].y = top * scale;
	corner[3].z = -far;

	corner[4].x = left;
	corner[4].y = bottom;
	corner[4].z = -near;

	corner[5].x = left * scale;
	corner[5].y = bottom * scale;
	corner[5].z = -far;

	corner[6].x = right;
	corner[6].y = bottom;
	corner[6].z = -near;

	corner[7].x = right * scale;
	corner[7].y = bottom * scale;
	corner[7].z = -far;

	Vec v1;
	Vec v2;
	Vec normal;

	VECSubtract(&corner[1], &corner[0], &v1);
	VECSubtract(&corner[2], &corner[0], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[0].set(&normal, &corner[0]);

	VECSubtract(&corner[6], &corner[4], &v1);
	VECSubtract(&corner[5], &corner[4], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[1].set(&normal, &corner[4]);

	VECSubtract(&corner[4], &corner[0], &v1);
	VECSubtract(&corner[1], &corner[0], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[2].set(&normal, &corner[0]);

	VECSubtract(&corner[3], &corner[2], &v1);
	VECSubtract(&corner[6], &corner[2], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[3].set(&normal, &corner[2]);

	VECSubtract(&corner[2], &corner[0], &v1);
	VECSubtract(&corner[4], &corner[0], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[4].set(&normal, &corner[0]);

	VECSubtract(&corner[3], &corner[7], &v1);
	VECSubtract(&corner[5], &corner[7], &v2);
	VECCrossProduct(&v1, &v2, &normal);
	MsVECNormalize(&normal, &normal);
	sViewPlane[5].set(&normal, &corner[7]);
}

static f32 sKeepViewClipFovy;
static f32 sKeepViewClipAspect;
static f32 sKeepViewClipNear;
static f32 sKeepViewClipFar;

void SetViewFrustumClipCheckPerspective(f32 fovy, f32 aspect, f32 clip_near,
                                        f32 clip_far)
{
	if (fovy != sKeepViewClipFovy || aspect != sKeepViewClipAspect
	    || clip_near != sKeepViewClipNear || clip_far != sKeepViewClipFar) {
		sKeepViewClipFovy   = fovy;
		sKeepViewClipAspect = aspect;
		sKeepViewClipNear   = clip_near;
		sKeepViewClipFar    = clip_far;

		//       E
		//      /|\
		//     / | \
		//    /  |  \
		//   /   |   \
		//  /____|____\
		// L     C     R
		//
		// Vertical slice of camera frustsum, E is the eye, LR is the near
		// plane. LER then is the fovy. LEC is half of it. Tan of LEC is
		// by definition LC/EC, but EC is the near plane dist, so we get
		// what we want -- LC, half the vertical span of the near plane.
		f32 tan          = tanf(fovy * (3.141593f / 180.0f / 2.0f));
		f32 vertHalfSize = clip_near * tan;
		f32 horHalfSize  = vertHalfSize * aspect;
		SetViewFrustumClipCheck(vertHalfSize, -vertHalfSize, -horHalfSize,
		                        horHalfSize, clip_near, clip_far);
	}
}

BOOL ViewFrustumClipCheck(JDrama::TGraphics* gfx, Vec* position, f32 radius)
{
	Vec local_18;
	MTXMultVec(gfx->mViewMtx, position, &local_18);

	for (int i = 0; i < 6; ++i)
		if (-radius > sViewPlane[i].sdf(&local_18))
			return false;

	return true;
}

void ViewFrustumRectClipCheck(JDrama::TGraphics*, Vec*, f32, f32) { }

int SMS_CountPolygonNumInShape(J3DShape* shape)
{
	int sizeTable[4] = {
		/* GX_NONE   */ 0,
		/* GX_DIRECT */ 1,
		/* GX_INDEX8 */ 1,
		/* GX_INDEX16*/ 2,
	};

	int polyNum = 0;
	int vtxSize = 0;
	for (GXVtxDescList* desc = shape->getVtxDesc(); desc->attr != GX_VA_NULL;
	     desc++) {
		vtxSize += sizeTable[desc->type];
	}

	for (u16 i = 0; i < shape->getMtxGroupNum(); i++) {
		u8* dl = shape->getShapeDraw(i)->getDisplayList();
		u8* p  = dl;
		while (p - dl < shape->getShapeDraw(i)->getDisplayListSize()) {
			u8 op = *p;
			if (op == GX_TRIANGLEFAN || op == GX_TRIANGLESTRIP) {
				u16 n      = *(u16*)(p + 1);
				int triNum = n - 2;
				polyNum += triNum;
				p += vtxSize * n;
				p += 3;
			} else {
				break;
			}
		}
	}
	return polyNum;
}

void SMS_CountPolygonNumInModelData(J3DModelData*) { }

void makeCollisionIndexList(u32, JGeometry::TVec3<u16>*) { }

void SMS_CreatePolygonOrderListInShape(J3DShape*, JGeometry::TVec3<u16>*) { }

void SMS_CreatePolygonOrderListInModelData(J3DModelData*,
                                           JGeometry::TVec3<u16>*)
{
}

void SMS_DrawBillboardLine(const JDrama::TGraphics*,
                           const JGeometry::TVec3<f32>*, int, int, f32,
                           const GXColor*)
{
}

void SMS_DrawCube(const JGeometry::TVec3<f32>& param_1,
                  const JGeometry::TVec3<f32>& param_2)
{
	GXBegin(GX_QUADS, GX_VTXFMT0, 24);

	GXPosition3f32(param_1.x, param_1.y, param_1.z);
	GXPosition3f32(param_1.x, param_1.y, param_2.z);
	GXPosition3f32(param_2.x, param_1.y, param_2.z);
	GXPosition3f32(param_2.x, param_1.y, param_1.z);

	GXPosition3f32(param_1.x, param_1.y, param_1.z);
	GXPosition3f32(param_2.x, param_1.y, param_1.z);
	GXPosition3f32(param_2.x, param_2.y, param_1.z);
	GXPosition3f32(param_1.x, param_2.y, param_1.z);

	GXPosition3f32(param_1.x, param_1.y, param_1.z);
	GXPosition3f32(param_1.x, param_2.y, param_1.z);
	GXPosition3f32(param_1.x, param_2.y, param_2.z);
	GXPosition3f32(param_1.x, param_1.y, param_2.z);

	GXPosition3f32(param_2.x, param_2.y, param_2.z);
	GXPosition3f32(param_1.x, param_2.y, param_2.z);
	GXPosition3f32(param_1.x, param_2.y, param_1.z);
	GXPosition3f32(param_2.x, param_2.y, param_1.z);

	GXPosition3f32(param_2.x, param_2.y, param_2.z);
	GXPosition3f32(param_2.x, param_1.y, param_2.z);
	GXPosition3f32(param_1.x, param_1.y, param_2.z);
	GXPosition3f32(param_1.x, param_2.y, param_2.z);

	GXPosition3f32(param_2.x, param_2.y, param_2.z);
	GXPosition3f32(param_2.x, param_2.y, param_1.z);
	GXPosition3f32(param_2.x, param_1.y, param_1.z);
	GXPosition3f32(param_2.x, param_1.y, param_2.z);

	GXEnd();
}

void SMS_SettingDrawShape(J3DModelData* param_1, u16 param_2)
{
	J3DShape* shape = param_1->getShapeNodePointer(param_2);
	GXCallDisplayList(shape->getVcdVatCmd(), J3DShape::kVcdVatDLSize);
	j3dSys.setVtxPos(param_1->getVtxPosArray());
	j3dSys.setVtxNrm(param_1->getVtxNormArray());
	shape->loadVtxArray();
}

void SMS_DrawShape(J3DModelData* param_1, u16 param_2)
{
	J3DShape* shape = param_1->getShapeNodePointer(param_2);
	for (u16 i = 0; i < shape->getMtxGroupNum(); ++i)
		shape->getShapeDraw(i)->draw();
}

void SMS_MakeDLAndLock(J3DModel* param_1)
{
	param_1->prepareShapePackets();
	for (u16 i = 0; i < param_1->getModelData()->getMaterialNum(); ++i) {
		param_1->getModelData()->getMaterialNodePointer(i)->calc(
		    (MtxPtr)j3dDefaultMtx);
	}
	param_1->makeDL();
	param_1->lock();
}

void SMS_DrawInit()
{
	j3dSys.drawInit();
	SMS_ResetTexCacheRegion();
}

void SMS_ShowJoint(J3DMaterial* material, bool visible)
{
	if (visible) {
		for (; material != nullptr; material = material->getNext())
			material->getShape()->show();
	} else {
		for (; material != nullptr; material = material->getNext())
			material->getShape()->hide();
	}
}

void MsWireInit(GXVtxFmt) { }

void MsDrawCube(const JGeometry::TVec3<f32>&, f32, GXColor) { }

void MsDrawAxis(MtxPtr, f32) { }

void SMS_DrawBeamAux(int) { }

void SMS_DrawConeBeam(const JGeometry::TVec3<f32>&,
                      const JGeometry::TVec3<f32>&, f32, int, const GXColor&)
{
}

void SMS_DrawHorzCircle(const JGeometry::TVec3<f32>&, f32, int, const GXColor&)
{
}

void SMS_CalcMatAnmAndMakeDL(J3DModel* model, u16 mat_idx)
{
	J3DMaterial* mat = model->getModelData()->getMaterialNodePointer(mat_idx);

	model->getModelData()
	    ->getMaterialNodePointer(mat_idx)
	    ->getMaterialAnm()
	    ->calc(mat);
	j3dSys.setMatPacket(model->getMatPacket(mat_idx));
	mat->makeDisplayList();
}

void SMS_CopyMaterialToSort(J3DMaterial* material, J3DModel* model, u16 mat_idx)
{
	J3DMaterial* mat = model->getModelData()->mMaterials[mat_idx];
	u32 materialID   = material->getMaterialID();
	mat->setMaterialID(materialID);
	model->getMatPacket(mat_idx)->setMaterialID(materialID);
	mat->setTexNo(0, material->getTevBlock()->getTexNo(0));
}

void SMS_UnifyMaterial(J3DModel* param_1)
{
	J3DModelData* modelData = param_1->getModelData();
	J3DMaterial* unifier = param_1->getModelData()->getMaterialNodePointer(0);
	for (u16 i = 0; i < modelData->getMaterialNum(); ++i) {
		SMS_CopyMaterialToSort(unifier, param_1, i);
	}
}
