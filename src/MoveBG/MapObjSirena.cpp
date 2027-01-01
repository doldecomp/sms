#include <MoveBG/MapObjSirena.hpp>
#include <Enemy/Conductor.hpp>
#include <Enemy/Telesa.hpp>
#include <MoveBG/ItemManager.hpp>
#include <JSystem/JMath.hpp>
#include <Strategic/Strategy.hpp>
#include <dolphin/mtx.h>
#include <string.h>
#include <Map/Map.hpp>
#include <MSound/MSound.hpp>
#include <MSound/SoundEffects.hpp>
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <MSound/BackgroundMusic.hpp>
#include <Player/MarioAccess.hpp>
#include <M3DUtil/MActorAnm.hpp>
#include <M3DUtil/MActorData.hpp>
#include <M3DUtil/MActor.hpp>
#include <Map/MapCollisionEntry.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/PacketUtil.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <Strategic/ObjModel.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DJoint.hpp>
#include <JSystem/J3D/J3DGraphBase/J3DSys.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <System/Application.hpp>
#include <System/MarDirector.hpp>
#include <System/MarioGamePad.hpp>
#include <Player/Mario.hpp>
#include <math.h>
#include <stdlib.h>

static TSirenaRollMapObj* gpCurObject;

BOOL TRouletteSw::receiveMessage(THitActor* sender, u32 message)
{
	if (message == HIT_MESSAGE_HIP_DROP) {
		unk6C = 1;
		return 1;
	}
	return 0;
}

void TRouletteSw::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);
	unk68->switchStop();
}

TRoulette::TRoulette(const char* name)
    : TMapObjBase(name)
    , unk138(500.0f)
    , unk13C(0.0f)
    , unk140(0)
    , unk141(0)
    , unk142(0)
    , unk144(0.2f)
    , unk150(nullptr)
{
	unk148.r = 0;
	unk148.g = 0;
	unk148.b = 0;
	unk148.a = 255;
	if (SMSGetApplication()->getCurrArea().getStage() == 14
	    && SMSGetMarDirector()->getCurrentScenario() == 1) {
		unk141   = 1;
		unk148.b = 255;
	}
	if (SMSGetApplication()->getCurrArea().getStage() == 56) {
		unk148.b = 255;
		unk142   = 1;
	}
}

void TRoulette::initMapObj()
{
	mPosition.y += 500.0f;
	TMapObjBase::initMapObj();
	for (u16 i = 0; i < getModel()->getModelData()->getMaterialNum(); i++) {
		if (strstr(getModel()->getModelData()->getMaterialName()->getName(i),
		           "_switch")
		    != nullptr) {
			SMS_InitPacket_OneTevColor(getMActor()->getModel(), i, GX_TEVREG0,
			                           &unk148);
		}
	}

	unk150 = new TRouletteSw(this, "ルーレットスイッチ");

	TIdxGroupObj* objGroup = static_cast<TIdxGroupObj*>(
	    JDrama::TNameRefGen::search("オブジェクトグループ"));
	objGroup->getChildren().push_back(unk150);
	f32 attackR = 500.0f;
	f32 attackH = 100.0f;
	if (SMSGetApplication()->getCurrArea().getStage() == 14) {
		attackR = 40.0f;
		attackH = 80.0f;
	}
	unk150->initHitActor(ACTOR_TYPE_CASINORULET, 2, HIT_CATEGORY_PLAYER,
	                     attackR, attackH, attackR, attackH);
	unk150->offHitFilter(HIT_FILTER_NO_COLLISION);
}

void TRoulette::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TMapObjBase::perform(cue, graphics);
	unk150->perform(cue, graphics);
}

void TRoulette::moveObject()
{
	TLiveActor::moveObject();
	if (unk142 != 0)
		mRotation.y += unk13C;

	if (unk141 != 0 && unk140 != 0) {
		gpMarioOriginal->getGamePad()->onNeutralMarioKey();
		gpMarioOriginal->getGamePad()->invalidate(5);
		SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_RLT_DOWN, &mPosition,
		                                0, nullptr, 0, 4);
		mPosition.y -= 1.0f;
	}

	MtxPtr jnt  = getMActor()->getModel()->getAnmMtx(1);
	f32 switchY = mPosition.y - 100.0f;
	unk150->mPosition.set(jnt[0][3], switchY, jnt[2][3]);
}

void TRoulette::calcRootMatrix()
{
	J3DModel* model = getModel();
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	model->setBaseScale(mScaling);
}

void TRoulette::setRollSp(f32 sp)
{
	unk13C        = sp;
	unk148.r      = 0;
	unk148.g      = 0;
	unk148.b      = 255;
	unk150->unk6C = 0;
}

void TRoulette::switchStop()
{
	if (unk150->unk6C != 0) {
		if (SMS_GetMarioPos().y < 20.0f + SMS_GetMarioGrLevel()
		    && unk13C != 0.0f) {
			unk150->unk6C = 0;
			unk13C        = 0.0f;
			unk148.r      = 0;
			unk148.g      = 0;
			unk148.b      = 0;
			SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_RLT_STOP,
			                                &mPosition, 0, nullptr, 0, 4);
		}
		if (unk150->unk6C != 0 && unk141 != 0) {
			unk150->unk6C = 0;
			unk148.r      = 0;
			unk148.g      = 0;
			unk148.b      = 0;
			SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_RLT_STOP,
			                                &mPosition, 0, nullptr, 0, 4);
			unk140 = 1;
		}
	}
}

static int partsRollCallback(J3DNode* node, int flag)
{
	if (flag == 0) {
		if (gpCurObject == nullptr)
			return 1;
		u16 jntNo     = ((J3DJoint*)node)->getJntNo();
		MtxPtr jntMtx = gpCurObject->getModel()->getAnmMtx(jntNo);

		TPosition3f local_4C;
		local_4C.setTrans(0.0f, 0.0f, 0.0f);
		const JGeometry::TVec3<f32>& scaling = gpCurObject->mScaling;
		local_4C.setScale(scaling.x, scaling.y, scaling.z);

		Mtx local_1C;
		MsMtxSetRotRPH(local_1C, gpCurObject->getRollAngX(jntNo - 1),
		               gpCurObject->getRollAngY(jntNo - 1),
		               gpCurObject->getRollAngZ(jntNo - 1));
		MTXConcat(jntMtx, local_1C, jntMtx);
		MTXConcat(jntMtx, local_4C, jntMtx);
		MTXConcat(J3DSys::mCurrentMtx, local_1C, J3DSys::mCurrentMtx);
		MTXConcat(J3DSys::mCurrentMtx, local_4C, J3DSys::mCurrentMtx);
	}
	return 1;
}

TSirenaRollMapObj::TSirenaRollMapObj(const char* name)
    : TMapObjBase(name)
    , unk138(nullptr)
    , unk13C(nullptr)
    , unk148(0)
    , unk14C(0.0f)
    , unk150(0.0f)
    , unk154(1.0f)
    , unk158(10.0f)
    , unk15C(0.1f)
    , unk160(0.2f)
    , unk164(1)
{
	gpCurObject = nullptr;
}

TSlotDrum::TSlotDrum(const char* name)
    : TSirenaRollMapObj(name)
    , unk194(false)
{
}

void TSlotDrum::initMapObj()
{
	unk148 = 3;
	unk14C = 400.0f;
	unk150 = mPosition.y;
	unk194 = false;
	unk154 = 2.0f;
	unk158 = 10.0f;
	unk15C = 0.1f;
	unk160 = 0.5f;
	unk164 = 0;
	unk168 = 90;
	unk138 = new f32[unk148];
	unk13C = new f32[unk148];
	for (int i = 0; i < unk148; ++i) {
		unk138[i] = 0.0f;
		unk13C[i] = 90.0f * (i + 1);
		unk188[i] = 0.0f;
	}

	TMapObjBase::initMapObj();

	for (u8 i = 0; i < getModel()->getModelData()->getJointNum(); ++i)
		; // assert?

	for (int i = 1; i <= unk148; ++i)
		mMActor->setJointCallback(i, partsRollCallback);

	unk140 = getDamageRadius() / 3.0f;
	unk144 = getDamageHeight();
	initNeonMatColor();
}

void TSlotDrum::initNeonMatColor()
{
	const char* matNames[3] = { "_NEON_C", "_NEON_B", "_NEON_A" };
	for (int i = 0; i < 3; i++) {
		unk170[i].r = 120;
		unk170[i].g = 230;
		unk170[i].b = 255;
		unk170[i].a = 255;
		SMS_InitPacket_OneTevColor(
		    getMActor()->getModel(),
		    getModel()->getModelData()->getMaterialName()->getIndex(
		        matNames[i]),
		    GX_TEVREG0, &unk170[i]);
	}
}

void TSlotDrum::moveObject()
{
	TLiveActor::moveObject();
	mPosition.y = unk150 + unk14C;
	for (int i = 0; i < unk148; ++i) {
		if (unk138[i] != 0.0f) {
			unk188[i] += fabsf(unk138[i]);
#if defined(VERSION_GMSJ01)
			if (unk188[i] > 360.0f / (f32)unk168) {
#else
			if (unk188[i] >= (f32)unk168) {
#endif
				unk188[i] = 0.0f;
				switch (i) {
				case 0:
					SMSGetMSound()->startSoundActor(
					    MSD_SE_OBJ_SLOT_INC_L, &mPosition, 0, nullptr, 0, 4);
					break;
				case 1:
					SMSGetMSound()->startSoundActor(
					    MSD_SE_OBJ_SLOT_INC_C, &mPosition, 0, nullptr, 0, 4);
					break;
				case 2:
					SMSGetMSound()->startSoundActor(
					    MSD_SE_OBJ_SLOT_INC_R, &mPosition, 0, nullptr, 0, 4);
					break;
				}
			}
			if (fabsf(unk138[i]) > unk160) {
				unk13C[i] += unk138[i];
				if (unk138[i] > 0.0f)
					unk138[i] -= unk15C;
				else
					unk138[i] += unk15C;
				if (unk13C[i] >= 360.0f)
					unk13C[i] -= 360.0f;
				if (unk13C[i] <= 0.0f)
					unk13C[i] += 360.0f;
			} else {
				unk13C[i] += unk138[i];
				if (unk13C[i] >= 360.0f)
					unk13C[i] -= 360.0f;
				if (unk13C[i] <= 0.0f)
					unk13C[i] += 360.0f;
				if ((int)fabsf(unk13C[i]) % unk168 == 0) {
					unk138[i] = 0.0f;
#if !defined(VERSION_GMSJ01)
					if (unk188[i] != 0.0f) {
						switch (i) {
						case 0:
							SMSGetMSound()->startSoundActor(
							    MSD_SE_OBJ_SLOT_INC_L, &mPosition, 0, nullptr,
							    0, 4);
							break;
						case 1:
							SMSGetMSound()->startSoundActor(
							    MSD_SE_OBJ_SLOT_INC_C, &mPosition, 0, nullptr,
							    0, 4);
							break;
						case 2:
							SMSGetMSound()->startSoundActor(
							    MSD_SE_OBJ_SLOT_INC_R, &mPosition, 0, nullptr,
							    0, 4);
							break;
						}
						unk188[i] = 0.0f;
					}
#endif
					if (unk13C[i] < (f32)unk168) {
						unk170[i].r = 255;
						unk170[i].g = 255;
						unk170[i].b = 70;
						SMSGetMSound()->startSoundActor(
						    MSD_SE_SY_COLLECT_DELIGHT, &mPosition, 0, nullptr,
						    0, 4);
					} else {
						unk170[i].r = 120;
						unk170[i].g = 230;
						unk170[i].b = 255;
					}
					if (unk13C[i] < (f32)unk168 || unk13C[i] >= 360.0f) {
						for (int j = 0; j < unk148; ++j) {
							if (i == j)
								continue;
							if (unk138[j] != 0.0f
							    || (unk13C[j] >= (f32)unk168
							        && unk13C[j] < 360.0f))
								return;
						}
						MSBgm::startBGM(MSD_BGM_FANFARE_CASINO);
						unk194 = true;
					}
				}
			}
		}
	}
}

void TSlotDrum::calcRootMatrix()
{
	gpCurObject     = this;
	J3DModel* model = getModel();
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, mPosition.y - unk14C,
	               mPosition.z, mRotation.x, mRotation.y, mRotation.z);
	model->setBaseScale(mScaling);
}

u32 TSlotDrum::touchWater(THitActor* water)
{
	if (unk194)
		return 1;
	if (fabsf(mPosition.x - water->mPosition.x) < 150.0f) {
		f32 halfDepth = 0.6f * unk140;
		int idx;
		if (water->mPosition.z < mPosition.z - halfDepth) {
			idx = 2;
			if (mRotation.y < 0.0f)
				idx = 0;
		} else if (water->mPosition.z > mPosition.z + halfDepth) {
			idx = 0;
			if (mRotation.y < 0.0f)
				idx = 2;
		} else {
			idx = 1;
		}
		unk164 = 1;
		unk138[idx] += unk154 * unk164;
		if (fabsf(unk138[idx]) > unk158)
			unk138[idx] = unk158 * unk164;
		return 1;
	}
	return 0;
}

TItemSlotDrum::TItemSlotDrum(const char* name)
    : TSlotDrum(name)
    , unk198(0)
    , unk1A4(0)
    , unk1A8(5.0f)
{
	for (int i = 0; i < 3; ++i) {
		unk19C[i] = false;
		unk19F[i] = true;
	}
	unk1A2 = true;
}

void TItemSlotDrum::loadAfter()
{
	TMapObjBase::loadAfter();
	for (int i = 0; i < 6; ++i)
		TMapObjBaseManager::newAndRegisterObj("coin");
}

void TItemSlotDrum::moveObject()
{
	TLiveActor::moveObject();
	mPosition.y = unk150 + unk14C;

	if (unk1A4 > 0) {
		unk1A4++;
		if (unk1A4 > 160) {
			unk1A4 = 0;

			TMsRange<s32> indexRange(0, 2);
			s32 firstDrum     = indexRange.rand();
			unk19C[firstDrum] = true;

			TMsRange<f32> resultRange(0.0f, 100.0f);
			f32 v = resultRange.rand();
			if (v < unk1A8 && unk1A8 > 10.0f)
				unk198 = 0;
			else if (v < 30.0f)
				unk198 = 2;
			else if (v < 60.0f)
				unk198 = 3;
			else
				unk198 = 1;
			unk1A8 += 2.0f;
		}
	}

	for (int i = 0; i < unk148; ++i) {
		if (unk19C[i] && unk198 == getForcastResult(i)) {
			unk19C[i] = false;
			unk19F[i] = false;
		}
		if (unk138[i] != 0.0f) {
			if (fabsf(unk138[i]) > unk160) {
				unk13C[i] += unk138[i];
				if (unk19F[i] == false) {
					if (unk138[i] > 0.0f)
						unk138[i] -= unk15C;
					else
						unk138[i] += unk15C;
				}
				if (unk13C[i] >= 360.0f)
					unk13C[i] -= 360.0f;
				if (unk13C[i] <= 0.0f)
					unk13C[i] += 360.0f;
			} else {
				unk13C[i] += unk138[i];
				if (unk13C[i] >= 360.0f)
					unk13C[i] -= 360.0f;
				if (unk13C[i] <= 0.0f)
					unk13C[i] += 360.0f;
				if (!unk19F[i] && (int)fabsf(unk13C[i]) % unk168 == 0) {
					unk13C[i] = (f32)(unk168 * (int)(unk13C[i] / (f32)unk168));
					unk138[i] = 0.0f;
					SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_SLT_STOP,
					                                &mPosition, 0, nullptr, 0,
					                                4);
					bool allStopped = true;
					for (int k = 0; k < 3; ++k)
						if (unk138[k] != 0.0f)
							allStopped = false;
					if (allStopped) {
						unk1A2 = true;
						generateItem();
					}
					for (int j = 0; j < unk148; ++j) {
						if (unk19F[j]) {
							if (TMsRange<f32>(0.0f, 1.0f).rand() <= 0.9f)
								unk19C[j] = true;
							else
								unk19F[j] = false;
						}
					}
					if (unk13C[i] < (f32)unk168) {
						unk170[i].r = 255;
						unk170[i].g = 255;
						unk170[i].b = 70;
						SMSGetMSound()->startSoundActor(
						    MSD_SE_SY_COLLECT_DELIGHT, &mPosition, 0, nullptr,
						    0, 4);
					} else {
						unk170[i].r = 120;
						unk170[i].g = 230;
						unk170[i].b = 255;
					}
				}
			}
		}
	}
}

void TItemSlotDrum::calcRootMatrix()
{
	gpCurObject = this;
	u8 spinning = 0;
	for (int i = 0; i < 3; ++i) {
		if (0.0f != unk138[i])
			spinning = 1;
	}
	if (spinning)
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_SLOT_SPIN, &mPosition, 0,
		                                nullptr, 0, 4);
	J3DModel* model = getModel();
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, mPosition.y - unk14C,
	               mPosition.z, mRotation.x, mRotation.y, mRotation.z);
	model->setBaseScale(mScaling);
}

u32 TItemSlotDrum::touchWater(THitActor* water)
{
	if (unk194 || !unk1A2)
		return 1;

	TMsRange<s32> stopRange(100, 150);
	unk1A4 = stopRange.rand();

	for (int i = 0; i < unk148; ++i) {
		unk19F[i] = true;
		unk19C[i] = false;

		TMsRange<f32> speedRange(0.5f, 0.8f);
		unk138[i] = unk158 * speedRange.rand();
	}
	unk1A2 = false;

	return 1;
}

void TItemSlotDrum::generateItem()
{
	if (getSlotResult() == 0) {
		MSBgm::startBGM(MSD_BGM_FANFARE_CASINO);
		unk194 = true;
		return;
	}
	if (getSlotResult() == 1) {
		TTelesa* item = (TTelesa*)gpConductor->makeOneEnemyAppear(
		    mPosition, "テレサマネージャー", TConductor::RECYCLE_OFFSCREEN);
		if (item != nullptr) {
			TRotation3f rotation;
			MsMtxSetRotY(rotation, mRotation.y);
			JGeometry::TVec3<f32> off(0.0f, -350.0f, 300.0f);
			MTXMultVec(rotation, &off, &off);
			item->mPosition += off;
			item->initItemAttacker(this);
		}
		return;
	}
	if (getSlotResult() != -1) {
		int count  = 1;
		f32 spread = 0.0f;
		if (getSlotResult() == 2) {
			count  = 3;
			spread = 20.0f;
		}
		for (int i = 0; i < count; ++i) {
			TRotation3f rotation;
			MsMtxSetRotY(rotation, spread * (f32)i + (mRotation.y - spread));
			JGeometry::TVec3<f32> off(0.0f, -350.0f, 200.0f);
			MTXMultVec(rotation, &off, &off);
			TMapObjBase* item = gpItemManager->makeObjAppear(
			    mPosition.x + off.x, mPosition.y, mPosition.z + off.z,
			    ACTOR_TYPE_COIN, false);
			if (item != nullptr) {
				item->mPosition += off;
				MsVECNormalize(&off, &off);
				item->setVelocityAndFlag10(12.0f * off.x,
				                           TMsRange<f32>(5.0f, 10.0f).rand(),
				                           12.0f * off.z);
			}
		}
	} else {
		SMSGetMSound()->startSoundActor(MSD_SE_SY_NOT_COLLECT, &mPosition, 0,
		                                nullptr, 0, 4);
	}
}

int TItemSlotDrum::getSlotResult()
{
	int result = getDrumResult(0);
	for (int i = 1; i < 3; ++i)
		if (result != getDrumResult(i))
			return -1;

	return result;
}

int TItemSlotDrum::getDrumResult(int i)
{
	f32 angle = unk13C[i];
	return getResultFromAng(angle);
}

int TItemSlotDrum::getForcastResult(int idx)
{
	f32 angle = unk13C[idx];
	f32 speed = unk138[idx];
#if !defined(VERSION_GMSJ01)
	int i = 0;
#endif
	for (;;) {
		if (fabsf(speed) > unk160) {
			angle += speed;
			if (speed > 0.0f)
				speed -= unk15C;
			else
				speed += unk15C;
			if (angle >= 360.0f)
				angle -= 360.0f;
			if (angle <= 0.0f)
				angle += 360.0f;
		} else {
			angle += speed;
			if (angle >= 360.0f)
				angle -= 360.0f;
			if (angle <= 0.0f)
				angle += 360.0f;
			if ((int)fabsf(angle) % unk168 == 0) {
#if !defined(VERSION_GMSJ01)
				angle = (int)(angle / unk168) * unk168;
#endif
				break;
			}
		}
#if !defined(VERSION_GMSJ01)
		if (++i > 10000)
			break;
#endif
	}
#if defined(VERSION_GMSJ01)
	angle = (int)(angle / unk168) * unk168;
#endif
	return getResultFromAng(angle);
}

int TItemSlotDrum::getResultFromAng(f32 ang)
{
	if (ang < 89.0f)
		return 0;
	if (ang < 179.0f)
		return 1;
	if (ang < 269.0f)
		return 2;
	return 3;
}

TCasinoPanelGate::TCasinoPanelGate(const char* name)
    : TSirenaRollMapObj(name)
    , mMapCollisionWarp(nullptr)
    , unk16C(false)
    , unk16D(false)
{
}

void TCasinoPanelGate::initMapObj()
{
	unk148 = 16;
	unk14C = 410.0f;
	unk150 = mPosition.y;
	unk154 = 4.0f;
	unk158 = 15.0f;
	unk15C = 0.2f;
	unk160 = 1.0f;
	unk164 = 0;
	unk138 = new f32[unk148];
	unk13C = new f32[unk148];
	for (int i = 0; i < unk148; ++i) {
		unk138[i] = 0.0f;
		unk13C[i] = 0.0f;
	}
	TMapObjBase::initMapObj();
	for (u16 i = 1; i <= unk148; ++i)
		mMActor->setJointCallback(i, partsRollCallback);
}

void TCasinoPanelGate::moveObject()
{
	TLiveActor::moveObject();
	mPosition.y = unk150 - unk14C;
	if (unk16D) {
		J3DFrameCtrl* fc = mMActor->getFrameCtrl(ANM_TYPE_BCK);
		if (fc->getFrame() < (f32)fc->getEnd() - 8.0f) {
			SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_PANELPUZZLE_OPEN, 0,
			                                   nullptr, 0);
		}

		if (unk16C == 0 && fc->checkPass((f32)fc->getEnd() - 2.0f)) {
			unk16C = 1;
			SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_CLEAR_SIGN_BIG, 0,
			                                   nullptr, 0);
		}
	} else {
		bool allOpen = true;
		for (int i = 0; i < unk148; ++i) {
			if (unk138[i] == 0.0f) {
				if (unk13C[i] < 180.0f)
					allOpen = false;
			} else {
				allOpen = false;
				if (fabsf(unk138[i]) > unk160) {
					unk13C[i] += unk138[i];
					if (unk138[i] > 0.0f)
						unk138[i] -= unk15C;
					else
						unk138[i] += unk15C;
					bool wrapped = false;
					if (unk13C[i] >= 360.0f) {
						unk13C[i] -= 360.0f;
						wrapped = true;
					}
					if (unk13C[i] <= 0.0f) {
						unk13C[i] += 360.0f;
						wrapped = true;
					}
					if (wrapped)
						SMSGetMSound()->startSoundActorWithInfo(
						    MSD_SE_OBJ_PANELPUZZLE_WIND, &mPosition, nullptr,
						    fabsf(unk138[i]), 0, 0, nullptr, 0, 4);
				} else {
					unk13C[i] += unk138[i];
					bool wrapped = false;
					if (unk13C[i] >= 360.0f) {
						unk13C[i] -= 360.0f;
						wrapped = true;
					}
					if (unk13C[i] <= 0.0f) {
						unk13C[i] += 360.0f;
						wrapped = true;
					}
					if (wrapped)
						SMSGetMSound()->startSoundActorWithInfo(
						    MSD_SE_OBJ_PANELPUZZLE_WIND, &mPosition, nullptr,
						    fabsf(unk138[i]), 0, 0, nullptr, 0, 4);
					if ((int)fabsf(unk13C[i]) % 180 == 0) {
						if (unk13C[i] < 180.0f || unk13C[i] >= 360.0f) {
							unk13C[i] = 0.0f;
						} else {
							unk13C[i] = 180.0f;
						}
						unk138[i] = 0.0f;
					}
				}
			}
		}
		if (allOpen) {
			unk16D = true;
			mMActor->setBck("pazul");
			MSBgm::startBGM(MSD_BGM_FANFARE_CASINO);
			SMSGetMSound()->startSoundActor(MSD_SE_SY_COLLECT_DELIGHT,
			                                &mPosition, 0, nullptr, 0, 4);
			removeMapCollision();
		}
	}
}

void TCasinoPanelGate::calcRootMatrix()
{
	gpCurObject     = this;
	J3DModel* model = getModel();
	MsMtxSetXYZRPH(model->getBaseTRMtx(), mPosition.x, mPosition.y + unk14C,
	               mPosition.z, mRotation.x, mRotation.y, mRotation.z);
	model->setBaseScale(mScaling);
	unk140 = 0.25f * getDamageRadius();
	unk144 = 0.25f * getDamageHeight();
}

u32 TCasinoPanelGate::touchWater(THitActor* water)
{
	if (unk16D)
		return 1;
	if (fabsf(mPosition.z - water->mPosition.z) < 50.0f) {
		unk164 = 1;
		int idx;
		if (water->mPosition.y > mPosition.y + unk144 * 3.0f) {
			if (water->mPosition.x < mPosition.x - unk140)
				idx = 12;
			else if (water->mPosition.x < mPosition.x)
				idx = 13;
			else if (water->mPosition.x > mPosition.x + unk140)
				idx = 15;
			else
				idx = 14;
			if (water->mPosition.y < mPosition.y + unk144 * 3.5f)
				unk164 = -1;
		} else if (water->mPosition.y > mPosition.y + unk144 * 2.0f) {
			if (water->mPosition.x < mPosition.x - unk140)
				idx = 8;
			else if (water->mPosition.x < mPosition.x)
				idx = 9;
			else if (water->mPosition.x > mPosition.x + unk140)
				idx = 11;
			else
				idx = 10;
			if (water->mPosition.y < mPosition.y + unk144 * 2.5f)
				unk164 = -1;
		} else if (water->mPosition.y > mPosition.y + unk144) {
			if (water->mPosition.x < mPosition.x - unk140)
				idx = 4;
			else if (water->mPosition.x < mPosition.x)
				idx = 5;
			else if (water->mPosition.x > mPosition.x + unk140)
				idx = 7;
			else
				idx = 6;
			if (water->mPosition.y < mPosition.y + unk144 * 1.5f)
				unk164 = -1;
		} else {
			if (water->mPosition.x < mPosition.x - unk140)
				idx = 0;
			else if (water->mPosition.x < mPosition.x)
				idx = 1;
			else if (water->mPosition.x > mPosition.x + unk140)
				idx = 3;
			else
				idx = 2;
			if (water->mPosition.y < mPosition.y + unk144 * 0.5f)
				unk164 = -1;
		}
		unk138[idx] += unk154 * unk164;
		if (fabsf(unk138[idx]) > unk158)
			unk138[idx] = unk158 * unk164;
		return 1;
	}
	return 0;
}

TDonchou::TDonchou(const char* name)
    : TMapObjBase(name)
    , unk138(nullptr)
    , unk13C(0)
    , unk140(0.0f)
    , unk14C(0)
{
}

void TDonchou::initMapObj()
{
	unk140 = 0.0f;
	unk13C = 0;
	unk148 = nullptr;
	unk144 = nullptr;
	TMapObjBase::initMapObj();
	getModel();
	Mtx mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, 2.0f * unk140 + mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	unk138 = new TMapCollisionWarp();
	unk138->init("/mapObj/Donchou", 0, this);
	unk138->setUpMtx(mtx);
}

void TDonchou::loadAfter()
{
	TMapObjBase::loadAfter();
	if (SMSGetApplication()->getCurrArea().getStage() == 14
	    && SMSGetMarDirector()->getCurrentScenario() == 0) {
		unk144
		    = static_cast<TSlotDrum*>(JDrama::TNameRefGen::search("srotdram"));
		unk148 = static_cast<TItemSlotDrum*>(
		    JDrama::TNameRefGen::search("itemsrotdram"));
	}
}

void TDonchou::calcRootMatrix()
{
	J3DModel* model = getModel();
	TRotation3f mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, mPosition.y + unk140, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	model->setBaseTRMtx(mtx);
	model->setBaseScale(mScaling);
	mtx.ref(1, 3) += unk140;
	if (unk144 != nullptr && unk144->unk194 && unk148->unk194)
		unk13C = 1;
	if (unk13C != 0) {
#if defined(VERSION_GMSJ01)
		unk14C++;
#else
		if (!SMSGetMarDirector()->isTalkModeNow())
			unk14C++;
#endif
		if (unk14C > VERSION_SELECT(100, GMSP01(20))) {
			if (mMActor->checkCurAnm("donchou", ANM_TYPE_BCK)) {
				if (mMActor->curAnmEndsNext(ANM_TYPE_BCK, nullptr))
					unk138->remove();
			} else {
				SMSGetMSound()->startSoundActor(MSD_SE_SY_DONCHO_OPEN,
				                                &mPosition, 0, nullptr, 0, 4);
				mMActor->setBck("donchou");
				TMarDirector* director = SMSGetMarDirector();
				director->fireStartDemoCamera("どん帳カメラ", &mPosition, -1,
				                              0.0f, true, nullptr, 0, nullptr,
				                              JDrama::TFlagT<u16>());
				J3DFrameCtrl* fc = mMActor->getFrameCtrl(ANM_TYPE_BCK);
				fc->setRate(0.5f * fc->getRate());
			}
#if defined(VERSION_GMSJ01)
		}
#else
		} else if (!SMSGetMarDirector()->isTalkModeNow()) {
			gpMarioOriginal->mGamePad->onNeutralMarioKey();
			gpMarioOriginal->mGamePad->mDisabledFrames = 5;
		}
#endif
	}
}

u32 TDonchou::touchWater(THitActor* water)
{
	if (fabsf(mPosition.z - water->mPosition.z) < 50.0f)
		return 1;
	return 0;
}

TCloset::TCloset(const char* name)
    : TSirenaRollMapObj(name)
    , mMapCollisionWarp(nullptr)
    , unk16C(false)
    , unk16D(0)
{
}

void TCloset::initMapObj()
{
	unk148 = 4;
	unk14C = 0.0f;
	unk150 = mPosition.y;
	unk154 = 2.5f;
	unk158 = 8.0f;
	unk15C = 0.1f;
	unk160 = 0.5f;
	unk164 = 0;
	unk16C = false;
	unk16D = 0;
	unk138 = new f32[unk148];
	unk13C = new f32[unk148];
	for (int i = 0; i < unk148; ++i) {
		unk138[i] = 0.0f;
		unk13C[i] = 180.0f;
	}
	TMapObjBase::initMapObj();
	for (int i = 1; i <= unk148; ++i)
		mMActor->setJointCallback(i, partsRollCallback);
	unk140 = 0.25f * getDamageRadius();
	unk144 = getDamageHeight();
	getModel();
	Mtx mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, 2.0f * unk14C + mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	mMapCollisionWarp = new TMapCollisionWarp();
	mMapCollisionWarp->init("/mapObj/Closet", 0, this);
	mMapCollisionWarp->setUpMtx(mtx);
	initAnmSound();
}

void TCloset::moveObject()
{
	TLiveActor::moveObject();
	if (unk16C != 0 && !mMActor->checkCurAnm("closetopen", ANM_TYPE_BCK)) {
		unk16D++;
		if (unk16D == 60) {
			mMActor->setBck("closetopen");
			setAnmSound("/scene/mapObj/closetopen.bas");
		}
	} else {
		for (int i = 0; i < unk148; ++i) {
			if (unk138[i] != 0.0f) {
				if (fabsf(unk138[i]) > unk160) {
					unk13C[i] += unk138[i];
					if (unk138[i] > 0.0f)
						unk138[i] -= unk15C;
					else
						unk138[i] += unk15C;
					bool wrapped = false;
					if (unk13C[i] >= 360.0f) {
						unk13C[i] -= 360.0f;
						wrapped = true;
					}
					if (unk13C[i] <= 0.0f) {
						unk13C[i] += 360.0f;
						wrapped = true;
					}
					if (wrapped)
						SMSGetMSound()->startSoundActorWithInfo(
						    MSD_SE_OBJ_TEL_CLOSET_ROLL, &mPosition, nullptr,
						    fabsf(unk138[i]), 0, 0, nullptr, 0, 4);
				} else {
					unk13C[i] += unk138[i];
					bool wrapped = false;
					if (unk13C[i] >= 360.0f) {
						unk13C[i] -= 360.0f;
						wrapped = true;
					}
					if (unk13C[i] <= 0.0f) {
						unk13C[i] += 360.0f;
						wrapped = true;
					}
					if (wrapped)
						SMSGetMSound()->startSoundActorWithInfo(
						    MSD_SE_OBJ_TEL_CLOSET_ROLL, &mPosition, nullptr,
						    fabsf(unk138[i]), 0, 0, nullptr, 0, 4);
					if ((int)fabsf(unk13C[i]) % 180 == 0) {
						unk138[i] = 0.0f;
						if (unk13C[i] <= 180.0f || unk13C[i] >= 360.0f) {
							for (int j = 0; j < unk148; ++j) {
								if (i == j)
									continue;
								if (unk138[j] != 0.0f
								    || (unk13C[j] >= 180.0f
								        && unk13C[j] < 360.0f))
									return;
							}
							unk16C = 1;
							SMSGetMSound()->startSoundSystemSE(
							    MSD_SE_SY_CLEAR_SIGN_BIG, 0, nullptr, 0);
						}
					}
				}
			}
		}
	}
}

void TCloset::calcRootMatrix()
{
	gpCurObject     = this;
	J3DModel* model = getModel();
	TRotation3f mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, mPosition.y + unk14C, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	model->setBaseTRMtx(mtx);
	model->setBaseScale(mScaling);
	mtx.ref(1, 3) += unk14C;
	if (unk16C != 0 && mMActor->checkCurAnm("closetopen", ANM_TYPE_BCK)) {
		const BOOL openingEnds = mMActor->curAnmEndsNext();
		if (openingEnds)
			mMapCollisionWarp->remove();
	}
}

u32 TCloset::touchWater(THitActor* water)
{
	if (unk16C != 0)
		return 0;
	if (fabsf(mPosition.x - water->mPosition.x) < 50.0f) {
		int idx;
		if (water->mPosition.z < mPosition.z - 1.1f * unk140) {
			idx = 0;
			if (mRotation.y < 0.0f)
				idx = 3;
		} else if (water->mPosition.z < mPosition.z) {
			idx = 1;
			if (mRotation.y < 0.0f)
				idx = 2;
		} else if (water->mPosition.z < mPosition.z + 1.1f * unk140) {
			idx = 2;
			if (mRotation.y < 0.0f)
				idx = 1;
		} else {
			idx = 3;
			if (mRotation.y < 0.0f)
				idx = 0;
		}
		unk164 = 1;
		unk138[idx] += unk154 * unk164;
		if (fabsf(unk138[idx]) > unk158)
			unk138[idx] = unk158 * unk164;
		return 1;
	}
	return 0;
}

TSakuCasino::TSakuCasino(const char* name)
    : TMapObjBase(name)
    , unk138(nullptr)
    , unk13C(0)
    , unk140(0.0f)
    , unk144(nullptr)
{
}

void TSakuCasino::initMapObj()
{
	unk140 = 0.0f;
	unk13C = 0;
	TMapObjBase::initMapObj();
	getModel();
	Mtx mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, 2.0f * unk140 + mPosition.y, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	unk138 = new TMapCollisionWarp();
	unk138->init("/mapObj/SakuCasino", 0, this);
	unk138->setUpMtx(mtx);
}

void TSakuCasino::loadAfter()
{
	TMapObjBase::loadAfter();
	unk144
	    = static_cast<TCasinoPanelGate*>(JDrama::TNameRefGen::search("pazul"));
}

void TSakuCasino::calcRootMatrix()
{
	J3DModel* model = getModel();
	TRotation3f mtx;
	MsMtxSetXYZRPH(mtx, mPosition.x, mPosition.y + unk140, mPosition.z,
	               mRotation.x, mRotation.y, mRotation.z);
	model->setBaseTRMtx(mtx);
	model->setBaseScale(mScaling);
	mtx.ref(1, 3) += unk140;
	if (unk144 != nullptr && unk144->unk16D != 0) {
		unk13C = 1;
		unk138->remove();
	}
	if (unk13C != 0) {
		unk140 -= 1.0f;
		mScaling.y *= 0.99f;
	}
}

void TSirenabossWall::initMapObj()
{
	TMapObjBase::initMapObj();
	mMActor->offMakeDL();
	MActorAnmData* anmData = mMActorKeeper->getMActorAnmData();
	mMultiBtk              = new TMultiBtk(3, getModel()->getModelData());
	for (int i = 0; i <= 2; ++i)
		mMultiBtk->setNthData(i, anmData->getBtkAnmData()->getAnmPtr(i));
}

void TSirenabossWall::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM)
		mMultiBtk->update();
	TMapObjBase::perform(cue, graphics);
}

void TSirenabossWall::drawObject(JDrama::TGraphics* graphics)
{
	mMActor->getModel()->entry();
}

u32 TSirenabossWall::getSDLModelFlag() const { return 0; }

void TSirenaCasinoRoof::initMapObj()
{
	TMapObjBase::initMapObj();
	mMActor->offMakeDL();
	MActorAnmData* anmData = mMActorKeeper->getMActorAnmData();
	mMultiBtk              = new TMultiBtk(3, getModel()->getModelData());
	for (int i = 0; i <= 2; ++i)
		mMultiBtk->setNthData(i, anmData->getBtkAnmData()->getAnmPtr(i));

	mMActor->setBrk("casino_lighting");
}

void TSirenaCasinoRoof::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM)
		mMultiBtk->update();
	TMapObjBase::perform(cue, graphics);
}

u32 TSirenaCasinoRoof::getSDLModelFlag() const { return 0; }

void TWarpAreaActor::perform(u32 cue, JDrama::TGraphics* graphics)
{
	THitActor::perform(cue, graphics);
	if (cue & CUE_MOVE) {
		if (getColNum() != 0) {
			if (SMS_GetMarioSpeedY() > 0.0f && unk68 != -1)
				gpMap->changeModel(unk68);

			if (SMS_GetMarioSpeedY() < 0.0f && unk6A != -1)
				gpMap->changeModel(unk6A);
		}
	}
}

void TWarpAreaActor::load(JSUMemoryInputStream& stream)
{
	THitActor::load(stream);
	u32 v;
	stream >> v;
	unk68 = v;
	stream >> v;
	unk6A = v;
	initHitActor(ACTOR_TYPE_WARP_AREA_ACTOR, 1, HIT_CATEGORY_PLAYER,
	             100.0f * mScaling.x, 100.0f * mScaling.y, 0.0f, 0.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
	gpConductor->registerOtherObj(this);
}

TWarpAreaActor::TWarpAreaActor(const char* name)
    : THitActor(name)
    , unk68(-1)
    , unk6A(-1)
{
}

u32 TChestRevolve::touchWater(THitActor* actor)
{
	bool canRevolve = isState(STATE_NORMAL);
	if (canRevolve) {
		mState = STATE_REVOLVING;
		startAnim(1);
		setUpMapCollision(1);
	}
	return 1;
}

void TChestRevolve::control()
{
	TMapObjBase::control();
	switch (mState) {
	case STATE_NORMAL:
		break;
	case STATE_REVOLVING:
		if (animIsFinished()) {
			mState = STATE_NORMAL;
			setUpMapCollision(0);
		}
		break;
	}
}

BOOL TPanelRevolve::receiveMessage(THitActor* sender, u32 message)
{
	if (isState(STATE_NORMAL)) {
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_PANEL_ROLL, &mPosition, 0,
		                                nullptr, 0, 4);
		mState = STATE_REVOLVING;
		startAnim(1);
		removeMapCollision();
	}
	return TRUE;
}

void TPanelRevolve::touchPlayer(THitActor* actor)
{
	if (!marioHipAttack())
		return;

	bool canRevolve = isState(STATE_NORMAL);
	if (canRevolve) {
		SMSGetMSound()->startSoundActor(MSD_SE_OBJ_PANEL_ROLL, &mPosition, 0,
		                                nullptr, 0, 4);
		mState = STATE_REVOLVING;
		startAnim(1);
		removeMapCollision();
	}
}

void TPanelRevolve::control()
{
	TMapObjBase::control();
	switch (mState) {
	case STATE_NORMAL:
		break;
	case STATE_REVOLVING:
		if (animIsFinished()) {
			mState = STATE_NORMAL;
			setUpCurrentMapCollision();
		}
		break;
	}
}

void TPictureTelesa::afterFinishedAnim()
{
	TWaterHitPictureHideObj::afterFinishedAnim();
	if (isActorType(ACTOR_TYPE_PICTURE_TERESA)) {
		SMSGetMSound()->startSoundSystemSE(MSD_SE_SY_CLEAR_SIGN_BIG, 0, nullptr,
		                                   0);
		SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_V_LAUGH2, &mPosition,
		                                0, nullptr, 0, 4);
	}
}

void TPictureTelesa::touchActor(THitActor* actor)
{
	TWaterHitPictureHideObj::touchActor(actor);
	if (isActorType(ACTOR_TYPE_PICTURE_TERESA) && !unk174
	    && isState(STATE_FINISHED) && !isStateTimerEngaged()) {
		if (actor->mPosition.distance(mPosition) < 200.0f) {
			startStateTimer(60);
			SMSGetMSound()->startSoundActor(MSD_SE_BS_TELESA_DISAPPEAR,
			                                &mPosition, 0, nullptr, 0, 4);
			unk174 = true;
		}
	}
}

void TPictureTelesa::control()
{
	TWaterHitPictureHideObj::control();
	if (unk174 && getColNum() == 0)
		unk174 = false;
}
