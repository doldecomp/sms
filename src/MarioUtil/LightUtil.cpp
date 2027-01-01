#include <MarioUtil/LightUtil.hpp>
#include <MarioUtil/DrawUtil.hpp>
#include <MarioUtil/ReinitGX.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JDrama/JDRLighting.hpp>
#include <System/MarDirector.hpp>
#include <Player/MarioAccess.hpp>
#include <stdio.h>
#include <string.h>

// TODO: figure out headers & PCH
static const char dummy1[] = "\0\0\0\0\0\0\0\0\0\0\0";

JDrama::TAmbAry* TLightCommon::mAmbAry;
JDrama::TLightAry* TLightCommon::mLightAry;
Vec* TLightCommon::mLightPos;

TLightWithDBSetManager* gpLightManager;

TLightCommon::TLightCommon(const char* name)
    : JDrama::TViewObj(name)
    , mShininess(0.0f)
    , unk14(1.0f)
    , unk18(1.0f)
    , unk1C(1.0f)
    , mAmbIndex(0)
    , mLightIndex(0)
    , unk28(0)
    , unk41(0)
{
	mAmbAry    = nullptr;
	mLightAry  = nullptr;
	mLightPos  = nullptr;
	mShininess = 50.0f;
}

void TLightCommon::loadAfter()
{
	mAmbAry = static_cast<JDrama::TAmbAry*>(
	    JDrama::TNameRefGen::search("Ambient Group"));
	mLightAry = static_cast<JDrama::TLightAry*>(
	    JDrama::TNameRefGen::search("Light Group"));
	mLightPos  = &mLightAry->getLights()[0].mPosition;
	mShininess = 50.0f;
	for (int i = 0; i < 4; ++i) {
		unk31[i] = mLightAry->getLights()[i + mLightIndex].getColor();
		unk44[i] = mLightAry->getLights()[i + mLightIndex].mPosition;
	}
	for (int i = 0; i < 2; ++i)
		unk29[i] = mAmbAry->getAmbColors()[i + mAmbIndex].getColor();
}

GXColor TLightCommon::getLightColor(int index) const
{
	if (unk28) {
		if (index >= 4)
			index = 0;
		return unk31[index];
	}
	index += mLightIndex;
	GXColor color = mLightAry->getLights()[index].getColor();
	color.a *= unk1C;
	return color;
}

GXColor TLightCommon::getAmbColor(int index) const
{
	if (unk28) {
		if (index >= 2)
			index = 0;
		return unk29[index];
	}
	index += mAmbIndex;
	GXColor color = mAmbAry->getAmbColors()[index].getColor();
	color.a *= unk18;
	return color;
}

Vec* TLightCommon::getLightPosition(int index)
{
	if (unk41) {
		if (index >= 4)
			index = 0;
		return unk44[index];
	}
	index += mLightIndex;
	return &mLightAry->getLights()[index].mPosition;
}

void TLightCommon::setLight(const JDrama::TGraphics* gfx, int index)
{
	ReInitializeGX();
	SMS_DrawInit();
	int lightIndex = index * 2;

	GXLightObj light;
	Vec pos;
	MTXMultVec(gfx->getViewMtx(), getLightPosition(lightIndex), &pos);
	GXInitLightPos(&light, pos.x, pos.y, pos.z);
	GXInitLightColor(&light, getLightColor(lightIndex));
	GXInitLightAttn(&light, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
	GXLoadLightObjImm(&light, GX_LIGHT0);

	gpLightManager->setEffectLight(gfx, &light);

	MTXMultVec(gfx->getViewMtx(), getLightPosition(lightIndex), &pos);
	VECNormalize(&pos, &pos);
	GXInitSpecularDir(&light, -pos.x, -pos.y, -pos.z);
	GXInitLightColor(&light, getLightColor(lightIndex));
	GXInitLightShininess(&light, mShininess);
	GXLoadLightObjImm(&light, GX_LIGHT2);

	GXSetChanAmbColor(GX_COLOR0A0, getAmbColor(index));
}

void TLightCommon::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_DRAW_INIT) {
		ReInitializeGX();
		SMS_DrawInit();
		GXLightObj light;
		GXInitLightPos(&light, getLightPosition(0)->x, getLightPosition(0)->y,
		               getLightPosition(0)->z);
		GXInitLightColor(&light, getLightColor(0));
		GXInitLightAttn(&light, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		GXLoadLightObjImm(&light, GX_LIGHT0);
		GXLoadLightObjImm(&light, GX_LIGHT1);
		GXLoadLightObjImm(&light, GX_LIGHT2);
	}
	if (cue & CUE_LIGHT)
		setLight(graphics, 0);
}

void TLightShadow::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_LIGHT)
		setLight(graphics, 1);
}

void TLightMario::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_LIGHT)
		setLight(graphics, SMS_GetMarioLightID());
}

void TLightMario::setLight(const JDrama::TGraphics* gfx, int index)
{
	ReInitializeGX();
	SMS_DrawInit();
	int lightIndex = index * 2;

	GXLightObj light;
	Vec pos;
	MTXMultVec(gfx->getViewMtx(), getLightPosition(lightIndex), &pos);
	GXInitLightPos(&light, pos.x, pos.y, pos.z);
	GXInitLightColor(&light, getLightColor(lightIndex));
	GXInitLightAttn(&light, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
	GXLoadLightObjImm(&light, GX_LIGHT0);

	gpLightManager->setEffectLight(gfx, &light);

	MTXMultVec(gfx->getViewMtx(), getLightPosition(lightIndex), &pos);
	VECNormalize(&pos, &pos);
	GXInitSpecularDir(&light, -pos.x, -pos.y, -pos.z);
	GXInitLightColor(&light, getLightColor(lightIndex));
	GXInitLightShininess(&light, mShininess);
	GXLoadLightObjImm(&light, GX_LIGHT2);

	GXSetChanAmbColor(GX_COLOR0A0, getAmbColor(index));
}

GXColor TLightMario::getLightColor(int index) const
{
	GXColor color = TLightCommon::getLightColor(index + mLightIndex);
	color.a *= unk14;
	return color;
}

GXColor TLightMario::getAmbColor(int index) const
{
	index += mLightIndex;
	GXColor color = TLightCommon::getAmbColor(index);
	color.a *= unk14;
	return color;
}

TLightDrawBuffer::TLightDrawBuffer(int param_1, u32 param_2, const char* name)
    : JDrama::TViewObj(name)
    , mLight(nullptr)
    , mOpaDrawBufferObject(nullptr)
    , mXluDrawBufferObject(nullptr)
    , unk80(param_1)
{
	snprintf(unk1C, sizeof(unk1C), "%s%s", name, "opa");
	JDrama::TDrawBufObj* opa
	    = new JDrama::TDrawBufObj(J3DMaterialMode_OpaTexEdge, param_2, unk1C);
	mOpaDrawBufferObject = opa;

	snprintf(unk4E, sizeof(unk4E), "%s%s", name, "xlu");
	JDrama::TDrawBufObj* xlu
	    = new JDrama::TDrawBufObj(J3DMaterialMode_Xlu, param_2, unk4E);
	mXluDrawBufferObject = xlu;
}

void TLightDrawBuffer::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_LIGHT)
		mLight->setLight(graphics, unk80);
}

TLightWithDBSet::TLightWithDBSet(int param_1, const char* name)
    : JDrama::TViewObj(name)
{
	unk10 = nullptr;
	unk14 = nullptr;
	unk18 = nullptr;
	unk1C = param_1;
	unk20 = 0;
}

void TLightWithDBSet::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_LIGHT) {
		for (int i = 0; i < unk1C; ++i) {
			unk10[i]->perform(CUE_LIGHT, graphics);
			if (cue & CUE_UNK10000)
				unk10[i]->getOpaDbo()->perform(CUE_DRAW, graphics);
			if (cue & CUE_UNK20000)
				unk10[i]->getXluDbo()->perform(CUE_DRAW, graphics);
		}
	}
	if (cue & CUE_SET_DRAW_BUFFER) {
		for (int i = 0; i < unk1C; ++i) {
			unk10[i]->getOpaDbo()->perform(CUE_SET_DRAW_BUFFER | CUE_DRAW_INIT,
			                               graphics);
			unk10[i]->getXluDbo()->perform(CUE_SET_DRAW_BUFFER | CUE_DRAW_INIT,
			                               graphics);
		}
	}
}

void TLightWithDBSet::addChildGroupObj(
    JDrama::TViewObjPtrListT<JDrama::TViewObj>* list)
{
	if (unk20) {
		for (int j = 0; j < unk1C; ++j) {
			list->insert(unk10[j]->getOpaDbo());
			list->insert(unk10[j]->getXluDbo());
		}
	}
}

void TLightWithDBSet::changeLightDrawBuffer(int param_1)
{
	unk14 = nullptr;
	unk18 = nullptr;
	if (param_1 > unk1C)
		param_1 = 0;

	unk14 = j3dSys.getDrawBuffer(J3DSysDrawBuf_Opa);
	unk18 = j3dSys.getDrawBuffer(J3DSysDrawBuf_Xlu);

	j3dSys.setDrawBuffer(unk10[param_1]->getOpaDbo()->getDrawBuffer(),
	                     J3DSysDrawBuf_Opa);
	j3dSys.setDrawBuffer(unk10[param_1]->getXluDbo()->getDrawBuffer(),
	                     J3DSysDrawBuf_Xlu);
}

void TLightWithDBSet::resetLightDrawBuffer()
{
	if (!unk14)
		return;
	if (!unk18)
		return;

	j3dSys.setDrawBuffer(unk14, J3DSysDrawBuf_Opa);
	j3dSys.setDrawBuffer(unk18, J3DSysDrawBuf_Xlu);
	unk14 = nullptr;
	unk18 = nullptr;
}

void TLightWithDBSet::getOpaDrawBuffer(int) { }

void TLightWithDBSet::getXluDrawBuffer(int) { }

void TLightWithDBSet::getLightDrawBuffer(int) { }

int TLightWithDBSet::getLightIndex(const char* name)
{
	for (int i = 0; i < TLightCommon::mLightAry->getLightNum(); ++i)
		if (strcmp(name, TLightCommon::mLightAry->getLight(i)->getName()) == 0)
			return i;
	return -1;
}

int TLightWithDBSet::getAmbIndex(const char* name)
{
	for (int i = 0; i < TLightCommon::mAmbAry->getAmbNum(); ++i)
		if (strcmp(name, TLightCommon::mAmbAry->getAmb(i)->getName()) == 0)
			return i;
	return -1;
}

void TPlayerLightWithDBSet::makeDrawBuffer()
{
	static const char lightName[] = "太陽（プレイヤー）";
	static const char ambName[]   = "太陽アンビエント（プレイヤー）";

	int lightIndex = getLightIndex(lightName);
	int ambIndex   = getAmbIndex(ambName);
	unk10          = new TLightDrawBuffer*[unk1C];
	for (int i = 0; i < unk1C; ++i) {
		unk10[i] = new TLightDrawBuffer(
		    i, 0x80,
		    TLightCommon::mAmbAry->getAmbColors()[ambIndex + i].getName());
		TLightMario* light = new TLightMario();
		unk10[i]->setLight(light);
		unk10[i]->setAmbIndex(ambIndex);
		unk10[i]->setLightIndex(lightIndex);
		unk10[i]->getLight()->loadAfter();
	}
}

void TObjectLightWithDBSet::makeDrawBuffer()
{
	static const char lightName[] = "太陽（オブジェクト）";
	static const char ambName[]   = "太陽アンビエント（オブジェクト）";

	int lightIndex = getLightIndex(lightName);
	int ambIndex   = getAmbIndex(ambName);
	unk10          = new TLightDrawBuffer*[unk1C];
	for (int i = 0; i < unk1C; ++i) {
		unk10[i] = new TLightDrawBuffer(
		    i, 0x100,
		    TLightCommon::mAmbAry->getAmbColors()[ambIndex + i].getName());
		TLightCommon* light = new TLightCommon();
		unk10[i]->setLight(light);
		unk10[i]->setAmbIndex(ambIndex);
		unk10[i]->setLightIndex(lightIndex);
		unk10[i]->getLight()->loadAfter();
	}
}

void TMapObjectLightWithDBSet::makeDrawBuffer()
{
	static const char lightName[] = "太陽（オブジェクト）";
	static const char ambName[]   = "太陽アンビエント（オブジェクト）";

	int lightIndex = getLightIndex(lightName);
	int ambIndex   = getAmbIndex(ambName);
	static const char* className[]
	    = { "マップオブジェ太陽", "マップオブジェ影" };
	unk10 = new TLightDrawBuffer*[unk1C];
	for (int i = 0; i < unk1C; ++i) {
		unk10[i]            = new TLightDrawBuffer(i, 0x100, className[i]);
		TLightCommon* light = new TLightCommon();
		unk10[i]->setLight(light);
		unk10[i]->setAmbIndex(ambIndex);
		unk10[i]->setLightIndex(lightIndex);
		unk10[i]->getLight()->loadAfter();
	}
}

void TIndirectLightWithDBSet::makeDrawBuffer()
{
	static const char lightName[] = "太陽（オブジェクト）";
	static const char ambName[]   = "太陽アンビエント（オブジェクト）";

	int lightIndex = getLightIndex(lightName);
	int ambIndex   = getAmbIndex(ambName);
	static const char* className[]
	    = { "インダイレクト太陽", "インダイレクト影" };
	unk10 = new TLightDrawBuffer*[unk1C];
	for (int i = 0; i < unk1C; ++i) {
		unk10[i]            = new TLightDrawBuffer(i, 0x100, className[i]);
		TLightCommon* light = new TLightCommon();
		unk10[i]->setLight(light);
		unk10[i]->setAmbIndex(ambIndex);
		unk10[i]->setLightIndex(lightIndex);
		unk10[i]->getLight()->loadAfter();
	}
}

TPlayerLightWithDBSet::TPlayerLightWithDBSet()
    : TLightWithDBSet(2, "プレイヤー用ライト")
{
}

TObjectLightWithDBSet::TObjectLightWithDBSet()
    : TLightWithDBSet(2, "オブジェクト用ライト")
{
}

TMapObjectLightWithDBSet::TMapObjectLightWithDBSet()
    : TLightWithDBSet(2, "マップオブジェクト用ライト")
{
}

TIndirectLightWithDBSet::TIndirectLightWithDBSet()
    : TLightWithDBSet(2, "インダイレクトモデル用ライト")
{
}

TLightWithDBSetManager::TLightWithDBSetManager(const char* name)
    : JDrama::TViewObj(name)
{
	mMarioLight = nullptr;
	mLightSets  = nullptr;
	unk54       = false;
	unk55       = 1;

	mLightSets                       = new TLightWithDBSet*[LIGHT_TYPE_COUNT];
	mLightSets[LIGHT_TYPE_PLAYER]    = new TPlayerLightWithDBSet();
	mLightSets[LIGHT_TYPE_OBJECT]    = new TObjectLightWithDBSet();
	mLightSets[LIGHT_TYPE_MAPOBJECT] = new TMapObjectLightWithDBSet();
	mLightSets[LIGHT_TYPE_INDIRECT]  = new TIndirectLightWithDBSet();

	gpLightManager = this;
	unk48.x        = 0.0f;
	unk48.y        = 0.0f;
	unk48.z        = 0.0f;
	unk28          = 1.0f;
	unk2C          = 100.0f;
	unk30          = 400.0f;
	unk34          = 1000.0f;
	unk38          = 1.80535f;
	unk3C          = -0.012058f;
	unk40          = 0.00003f;
	unk44          = 90.0f;
	calcLightBorder();
}

void TLightWithDBSetManager::loadAfter()
{
	JDrama::TLightAry* group = static_cast<JDrama::TLightAry*>(
	    JDrama::TNameRefGen::search("Light Group"));
	mEffectLightColor = group->getLights()[0].getColor();
	mEffectLightPos   = group->getLights()[0].mPosition;
}

void TLightWithDBSetManager::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_LIGHT) {
		int start;
		int end;
		if (cue & CUE_UNK80000) {
			start = LIGHT_TYPE_INDIRECT;
			end   = LIGHT_TYPE_COUNT;
		} else if (cue & CUE_UNK40000) {
			start = LIGHT_TYPE_MAPOBJECT;
			end   = LIGHT_TYPE_INDIRECT;
		} else {
			start = LIGHT_TYPE_PLAYER;
			end   = LIGHT_TYPE_MAPOBJECT;
		}
		for (int i = start; i < end; ++i)
			if (mLightSets[i]->isEnabled())
				mLightSets[i]->perform(cue, graphics);
	}

	if (cue & CUE_SET_DRAW_BUFFER) {
		for (int i = LIGHT_TYPE_FIRST; i < LIGHT_TYPE_COUNT; ++i)
			if (mLightSets[i]->isEnabled())
				mLightSets[i]->perform(cue, graphics);
	}
}

void TLightWithDBSetManager::addChildGroupObj(
    JDrama::TViewObjPtrListT<JDrama::TViewObj>* list)
{
	for (int i = LIGHT_TYPE_FIRST; i < LIGHT_TYPE_COUNT; ++i)
		mLightSets[i]->addChildGroupObj(list);
}

void TLightWithDBSetManager::makeDrawBuffer()
{
	for (int i = LIGHT_TYPE_FIRST; i < LIGHT_TYPE_COUNT; ++i)
		if (mLightSets[i]->isEnabled())
			mLightSets[i]->makeDrawBuffer();
}

Vec* TLightWithDBSetManager::getLightPos() const
{
	return TLightCommon::mLightPos;
}

void TLightWithDBSetManager::setEffectLight(const JDrama::TGraphics* gfx,
                                            GXLightObj* light)
{
	if (unk54 && unk55) {
		Vec epos;
		MTXMultVec(gfx->getViewMtx(), &mEffectLightPos, &epos);
		GXInitLightPos(light, epos.x, epos.y, epos.z);
		GXInitLightColor(light, getEffectLightColor());
		GXInitLightAttnA(light, 1.0f, 0.0f, 0.0f);
		GXInitLightDistAttn(light, 1000.0f, 0.5f, GX_DA_STEEP);
		GXLoadLightObjImm(light, GX_LIGHT1);
	}
}

GXColor TLightWithDBSetManager::getEffectLightColor() const
{
	GXColor result = mEffectLightColor;
	result.a *= unk28;
	return result;
}

void TLightWithDBSetManager::calcLightBorder()
{
	f32 a[3] = { 0.9f, 0.5f, 0.05f };
	f32 b[3];
	b[0] = unk2C;
	b[1] = unk30;
	b[2] = unk34;

	f32 P[2];
	f32 Q[2];
	f32 R[2];
	for (int i = 0; i < 2; ++i) {
		P[i] = a[i + 1] * (a[i] * (b[i] * b[i] - b[i + 1] * b[i + 1]));
		Q[i] = a[i + 1] * (a[i] * (b[i] - b[i + 1]));
		R[i] = a[i + 1] - a[i];
	}

	unk40 = (R[0] * Q[1] - R[1] * Q[0]) / (P[0] * Q[1] - P[1] * Q[0]);
	unk3C = (R[0] - P[0] * unk40) / Q[0];
	unk38 = a[0] - (unk40 * (b[0] * b[0]) + b[0] * unk3C);
}
