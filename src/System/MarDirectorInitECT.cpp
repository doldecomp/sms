#include <System/MarDirector.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/PerformList.hpp>
#include <System/RenderModeObj.hpp>
#include <System/Resolution.hpp>
#include <Map/MapMirror.hpp>
#include <Map/PollutionManager.hpp>
#include <Map/BathWaterManager.hpp>
#include <Camera/LensGlow.hpp>
#include <Camera/LensFlare.hpp>
#include <JSystem/JDrama/JDRViewport.hpp>
#include <JSystem/JDrama/JDRCamera.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JDrama/JDREfbCtrl.hpp>

// rogue includes
#include <M3DUtil/MActorAnm.hpp>

void TMarDirector::initECTGft(
    TPerformList* param_1, TPerformList* param_2,
    JDrama::TViewObjPtrListT<JDrama::TViewObj>* perf_event_group,
    JDrama::TViewObjPtrListT<JDrama::TViewObj>* scene)
{
	if (gpPollution->getJointModelNum() == 0) {
		TBathWaterManager* bathtubWater = static_cast<TBathWaterManager*>(
		    JDrama::TNameRefGen::search("バスタブの水"));
		if (bathtubWater)
			param_2->push_back(bathtubWater->getPreprocessor(), CUE_DRAW);

		return;
	}

	JDrama::TViewObjPtrListT<JDrama::TViewObj>* graffitiGroup
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("落書きグループ"));
	JDrama::TViewObj* drawInit = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("SMS Draw Init"));

	JDrama::TEfbCtrlTex* graffitiEfbTex
	    = new JDrama::TEfbCtrlTex("graffito check");
	scene->insert(graffitiEfbTex);

	JDrama::TRect rect;
	rect.set(0, 0, 0x200, 0x200);
	graffitiEfbTex->setSrcRect(rect);
	param_1->push_back(graffitiEfbTex, CUE_DRAW_INIT);

	param_1->push_back(new JDrama::TViewport(rect, "graffito"), CUE_DRAW);
	JDrama::TOrthoProj* ortho
	    = new JDrama::TOrthoProj(-1.0f, 1.0f, 0.0f, 512.0f, 0.0f, 512.0f);
	param_1->push_back(ortho, CUE_SET_PROJECTION);
	param_1->push_back(drawInit, CUE_DRAW);
	param_1->push_back(graffitiGroup, CUE_UNK1000000);
	param_1->push_back(graffitiEfbTex, CUE_DRAW);

	for (int i = 0; i < gpPollution->getJointModelNum(); ++i) {
		JDrama::TEfbCtrlTex* efbTex = new JDrama::TEfbCtrlTex("graffito");
		scene->insert(efbTex);

		const ResTIMG* img = gpPollution->getLayer(i)->getPollutionImage();

		efbTex->setImgPtr((u8*)img + img->imageDataOffset);
		JDrama::TSize size(img->width, img->height);
		efbTex->setDstSize(size);
		efbTex->setTexFmt(GX_CTF_R8);
		JDrama::TRect rect;
		rect.set(0, 0, size.mWidth, size.mHeight);
		efbTex->setSrcRect(rect);

		param_2->push_back(efbTex, CUE_DRAW_INIT);
		param_2->push_back(new JDrama::TViewport(rect, "graffito"), CUE_DRAW);
		JDrama::TOrthoProj* ortho = new JDrama::TOrthoProj(
		    -1.0f, 1.0f, 0.0f, img->height, 0.0f, img->width);
		param_2->push_back(ortho, CUE_SET_PROJECTION);
		param_2->push_back(drawInit, CUE_DRAW);
		param_2->push_back(graffitiGroup, (i << CUE_OFFSET_POLLUTION_LAYER)
		                                      | CUE_SEMITRANSPARENT_PRIO_2
		                                      | CUE_DRAW);
		param_2->push_back(efbTex, CUE_DRAW);
	}
}

JDrama::TViewObj* TMarDirector::initECTMir(
    TPerformList* param_1,
    JDrama::TViewObjPtrListT<JDrama::TViewObj, JDrama::TViewObj>* param_2)
{
	JDrama::TEfbCtrlTex* mirrorTex = static_cast<JDrama::TEfbCtrlTex*>(
	    JDrama::TNameRefGen::search("鏡描画ステージ"));

	mirrorTex->unk20.set(JDrama::TEfbCtrl::EFB_FLAG_PIXEL_FMT_RGBA6
	                     | JDrama::TEfbCtrl::EFB_FLAG_VFILTER
	                     | JDrama::TEfbCtrl::EFB_FLAG_NO_ALPHA_UPDATE);
	mirrorTex->mVFilter = SMSVFilter_flicker;

	TMirrorCamera* mirrorCam
	    = static_cast<TMirrorCamera*>(JDrama::TNameRefGen::search("鏡カメラ"));

	const GXTexObj& obj = mirrorCam->getFrameBufferTexObj();
	mirrorTex->setTexAttb(obj);
	JDrama::TRect rect(0, 0, GXGetTexObjWidth(&obj), GXGetTexObjHeight(&obj));
	mirrorTex->setSrcRect(rect);

	return mirrorTex;
}

extern void marker();

void TMarDirector::initECDisp(
    TPerformList* param_1,
    JDrama::TViewObjPtrListT<JDrama::TViewObj, JDrama::TViewObj>*
        perf_event_group,
    JDrama::TViewObjPtrListT<JDrama::TViewObj, JDrama::TViewObj>* scene)
{
	JDrama::TEfbCtrlDisp* stageDisp = new JDrama::TEfbCtrlDisp("stageDisp");
	stageDisp->JDrama::TEfbCtrl::setSrcRect(JDrama::TRect(
	    0, 0, (u16)SMSGetGameRenderWidth(), (u16)SMSGetGameRenderHeight()));
	scene->insert(stageDisp);

	JDrama::TNameRef* root
	    = JDrama::TNameRefGen::getInstance()->getRootNameRef();
	JDrama::TViewObj* composite3
	    = static_cast<JDrama::TViewObj*>(root->search("合成3"));
	JDrama::TViewObj* specularSheen = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("スペキュラシーン"));

	const char* glowName  = "太陽遮蔽物グロー";
	const char* flareName = "レンズフレア";

	TLensGlow* lensGlow       = nullptr;
	TLensFlare* lensFlare     = nullptr;
	JDrama::TOrthoProj* ortho = nullptr;

	if (JDrama::TNameRefGen::search("太陽モデル")) {
		lensGlow = new TLensGlow(false, glowName);
		scene->insert(lensGlow);
		lensFlare = new TLensFlare(flareName);
		scene->insert(lensFlare);
	} else if (JDrama::TNameRefGen::search("夕日モデル")) {
		lensGlow = new TLensGlow(true, glowName);
		scene->insert(lensGlow);
		lensFlare = new TLensFlare(flareName);
		scene->insert(lensFlare);
	}

	if (specularSheen || lensFlare || lensGlow) {
		f32 w = (u16)SMSGetGameRenderWidth() / 2;
		f32 h = (u16)SMSGetGameRenderHeight() / 2;
		ortho = new JDrama::TOrthoProj(-1.0f, 1.0f, h, -h, -w, w);
	}

	JDrama::TOrthoProj* ortho2 = new JDrama::TOrthoProj(
	    10.0f, 300000.0f, 0.0f, (u16)SMSGetGameRenderHeight(), 0.0f,
	    (u16)SMSGetGameRenderWidth());

	param_1->push_back(stageDisp, CUE_DRAW_INIT);
	param_1->push_back(
	    new JDrama::TViewport(SMSGetRederRect_Game(), "Screen 2D"), CUE_DRAW);
	param_1->push_back(ortho2, CUE_SET_PROJECTION);
	param_1->push_back(composite3, CUE_DRAW);

	JDrama::TViewObj* setViewMtx = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("J3D System Set View Mtx"));
	JDrama::TViewObj* drawInit = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("SMS Draw Init"));
	JDrama::TDrawBufObj* drawBufLensFlare = static_cast<JDrama::TDrawBufObj*>(
	    JDrama::TNameRefGen::search("DrawBuf LensFlare"));
	JDrama::TCamera* camera1 = static_cast<JDrama::TCamera*>(
	    JDrama::TNameRefGen::search("camera 1"));

	if (specularSheen || lensFlare || lensGlow) {
		param_1->push_back(ortho, CUE_SET_PROJECTION);
		param_1->push_back(setViewMtx, CUE_CALC_VIEW);
		param_1->push_back(drawBufLensFlare,
		                   CUE_SET_DRAW_BUFFER | CUE_DRAW_INIT);
		if (specularSheen)
			param_1->push_back(specularSheen, CUE_CALC_VIEW | CUE_ENTRY);
		if (lensGlow)
			param_1->push_back(lensGlow, CUE_CALC_VIEW | CUE_ENTRY);
		param_1->push_back(drawInit, CUE_DRAW);
		param_1->push_back(drawBufLensFlare, CUE_DRAW);
		if (lensFlare) {
			param_1->push_back(camera1, CUE_SET_PROJECTION);
			param_1->push_back(setViewMtx, CUE_CALC_VIEW);
			param_1->push_back(drawBufLensFlare, CUE_DRAW_INIT);
			param_1->push_back(lensFlare, CUE_CALC_VIEW | CUE_ENTRY);
			param_1->push_back(drawInit, CUE_DRAW);
			param_1->push_back(drawBufLensFlare, CUE_DRAW);
		}
	}

	JDrama::TCamera* drawBufChrOpa = static_cast<JDrama::TCamera*>(
	    JDrama::TNameRefGen::search("DrawBuf ChrOpa"));
	JDrama::TCamera* drawBufChrXlu = static_cast<JDrama::TCamera*>(
	    JDrama::TNameRefGen::search("DrawBuf ChrXlu"));

	param_1->push_back(camera1, CUE_SET_PROJECTION);
	param_1->push_back(setViewMtx, CUE_CALC_VIEW);
	param_1->push_back(drawBufChrOpa, CUE_SET_DRAW_BUFFER | CUE_DRAW_INIT);
	param_1->push_back(drawBufChrXlu, CUE_SET_DRAW_BUFFER | CUE_DRAW_INIT);
	param_1->push_back("会話カーソル", CUE_CALC_VIEW | CUE_ENTRY);
	param_1->push_back("ターゲット矢印", CUE_CALC_VIEW | CUE_ENTRY);
	param_1->push_back(drawInit, CUE_DRAW);
	param_1->push_back(drawBufChrOpa, CUE_DRAW);
	param_1->push_back(drawBufChrXlu, CUE_DRAW);

	JDrama::TOrthoProj* ortho3 = new JDrama::TOrthoProj(
	    -1.0f, 1.0f, 0.0f, (u16)SMSGetGameRenderHeight(), 0.0f,
	    (u16)SMSGetGameRenderWidth());
	param_1->push_back(ortho3, CUE_SET_PROJECTION);

	JDrama::TViewObj* group2D2 = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("Group 2D 2"));
	param_1->push_back(group2D2, CUE_DRAW);

	JDrama::TOrthoProj* ortho4
	    = new JDrama::TOrthoProj(-500.0f, 500.0f, 16.0f, 464.0f, 0.0f, 600.0f);
	param_1->push_back(ortho4, CUE_SET_PROJECTION);

	JDrama::TViewObj* group2D = static_cast<JDrama::TViewObj*>(
	    JDrama::TNameRefGen::search("Group 2D"));
	param_1->push_back(group2D, CUE_DRAW);

	param_1->push_back(ortho4, CUE_SET_PROJECTION);
	JDrama::TViewObj* guide
	    = static_cast<JDrama::TViewObj*>(JDrama::TNameRefGen::search("Guide"));
	param_1->push_back(guide, CUE_DRAW);
	param_1->push_back(stageDisp, CUE_DRAW);
}

extern JPAEmitterManager* gpEmitterManager4D2;

void TMarDirector::setupPerformList_console()
{
	JDrama::TViewObjPtrListT<JDrama::TViewObj>* list
	    = static_cast<JDrama::TViewObjPtrListT<JDrama::TViewObj>*>(
	        JDrama::TNameRefGen::search("Group 2D"));

	list->insert(new TEmitterViewObj(gpEmitterManager4D2));

	mPerformListConsole->push_back(list, CUE_MOVE | CUE_CALC_ANIM);
	mPerformListConsole->push_back("Group 2D 2", CUE_MOVE | CUE_CALC_ANIM);
	mPerformListConsole->push_back("Guide", CUE_MOVE | CUE_CALC_ANIM);
}
