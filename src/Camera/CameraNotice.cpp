#include <Camera/Camera.hpp>
#include <Camera/CameraKindParam.hpp>
#include <Camera/CameraMarioData.hpp>
#include <Camera/camerasave.hpp>
#include <Camera/cameralib.hpp>
#include <Enemy/Conductor.hpp>
#include <Strategic/LiveManager.hpp>
#include <Player/Mario.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/WaterGun.hpp>
#include <System/MarioGamePad.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JMath.hpp>
#include <Enemy/Enemy.hpp>

#include <System/Application.hpp>
static const char* sNoticeActorManagerName[] = {
	"ヒノクリマネージャー",
	"ヒノクリ２マネージャー",
	"ボスパックンマネージャー",
	nullptr,
};

const char* bossGesoViewObjName = "ボスゲッソー";

void CPolarSubCamera::setNoticeInfo()
{
	unk2A0       = new TLiveActor*[0x10];
	mNoticeActor = nullptr;
	unk29C       = 0;

	for (int i = 0; sNoticeActorManagerName[i] != nullptr; ++i) {
		TLiveManager* mgr
		    = gpConductor->getManagerByName(sNoticeActorManagerName[i]);

		if (mgr != nullptr) {
			s32 e = mgr->getObjNum();
			for (int j = 0; j < e; ++unk29C, ++j)
				unk2A0[unk29C] = (TLiveActor*)mgr->getObj(j);
		}
	}

	unk2A8 = static_cast<TLiveActor*>(
	    JDrama::TNameRefGen::search(bossGesoViewObjName));
}

// fabricated
// Whether a world-space point projects to within clipRatio of the screen center
static inline bool isInScreen(const f32 (*projMtx)[4], const f32 (*viewMtx)[4],
                              const Vec& pos, f32 clipRatio)
{
	JGeometry::TVec2<f32> clipPos;
	CLBCalc2DFPos(&clipPos, projMtx, viewMtx, pos, nullptr, false);
	return CLBIsInBounds(clipPos, clipRatio);
}

TLiveActor* CPolarSubCamera::getNoticeActor_()
{
	if (mNoticeActor != nullptr && !mNoticeActor->checkLiveFlag(LIVE_FLAG_DEAD)
	    && !mNoticeActor->checkLiveFlag(LIVE_FLAG_HIDDEN)) {

		if (mNoticeActor->mPosition.squared(SMS_GetMarioPos())
		        < CLBSquared<f32>(mSaveNotice->mOffDist.get())
		    && isInScreen(unk16C, unk1EC, mNoticeActor->mPosition,
		                  mSaveNotice->mOffClipRatio.get()))
			return mNoticeActor;
	}

	TLiveActor* noticeActor = nullptr;
	f32 closestDist2        = CLBSquared<f32>(mSaveNotice->mOnDist.get());

	for (int i = 0; i < unk29C; i++) {
		if (unk2A0[i]->checkLiveFlag(LIVE_FLAG_DEAD)
		    || unk2A0[i]->checkLiveFlag(LIVE_FLAG_HIDDEN))
			continue;

		if (mNoticeActor != nullptr && mNoticeActor == unk2A0[i])
			continue;

		f32 dist2 = unk2A0[i]->mPosition.squared(SMS_GetMarioPos());
		if (dist2 < closestDist2
		    && isInScreen(unk16C, unk1EC, unk2A0[i]->mPosition,
		                  mSaveNotice->mOnClipRatio.get())
		    && MsIsInSight(SMS_GetMarioPos(),
		                   SHORTANGLE2DEG(SMS_GetMarioAngleY()),
		                   unk2A0[i]->mPosition, dist2,
		                   mSaveNotice->mOnDegree.get(), -1.0f)) {
			closestDist2 = dist2;
			noticeActor  = unk2A0[i];
		}
	}

	return noticeActor;
}

void CPolarSubCamera::execNoticeOnOffProc_(EnumNoticeOnOffMode mode)
{
	switch (mode) {
	case NOTICE_MODE_UNK0:
		mNoticeActor = nullptr;
		unk64 &= ~CAMERA_FLAG_NOTICE_ACTIVE;
		break;
	case NOTICE_MODE_UNK1: {
		TLiveActor* actor = getNoticeActor_();
		if (actor != mNoticeActor && actor == nullptr) {
			mNoticeActor = nullptr;
			unk64 &= ~CAMERA_FLAG_NOTICE_ACTIVE;
		}
		break;
	}
	case NOTICE_MODE_UNK2: {
		TLiveActor* actor = getNoticeActor_();
		if (actor != mNoticeActor && actor != nullptr) {
			mNoticeActor = actor;
			unk64 |= CAMERA_FLAG_NOTICE_ACTIVE;
		}
		break;
	}
	}
}

void CPolarSubCamera::calcNoticeTargetYrot_(const Vec& target)
{
	JGeometry::TVec3<f32> mPos = gpCameraMario->unk0;

	f32 dist2 = CLBSquared<f32>(mPos.x - target.x)
	            + CLBSquared<f32>(mPos.z - target.z);
	f32 near2    = CLBSquared<f32>(mSaveNotice->mRotateMinDistXZ.get());
	f32 farClip2 = CLBSquared<f32>(mSaveNotice->mRotateFastMinDistXZ.get());

	if (dist2 > near2) {
		JGeometry::TVec3<f32> diff(mPos.x - target.x, mPos.y - target.y,
		                           mPos.z - target.z);
		MsVECNormalize(&diff, &diff);

		// The camera should be on the far side of Mario from the target
		JGeometry::TVec3<f32> desiredPos;
		desiredPos.scaleAdd(500.0f, diff, mPos);
		s16 desiredYaw = CLBCalcYaw(mCurrentTarget.mTarget, desiredPos);
		f32 angleRatio = CLBCalcAngleRatio(mCurrentTarget.mYaw, desiredYaw);

		f32 chase = dist2 > farClip2
		                ? 1.0f
		                : CLBCalcRatio<f32>(near2, farClip2, dist2);
		f32 base  = CLBLinearInbetween<f32>(
            1.0f, mSaveNotice->mRotateMagnifXmax.get(), mCurrentTarget.unk28);
		s16 rotateSpeed = mSaveNotice->mRotateYSpeed.get();
		f32 speed       = angleRatio * rotateSpeed * chase * base * unk288;
		if (speed > 32766.998f)
			speed = 32766.998f;
		s16 delta = CLBRoundf<s16>(speed);
		CLBChaseGeneralConstantSpecifySpeed<s16>(&mCurrentTarget.mYaw,
		                                         desiredYaw, delta);
	}
}

void CPolarSubCamera::getNozzleTopPos_(JGeometry::TVec3<f32>* out) const
{
	if (SMS_GetMarioWaterGun() == nullptr) {
		out->set(gpCameraMario->unk0);
	} else {
		MtxPtr mtx = SMS_GetMarioWaterGun()->getNozzleMtx();
		out->x     = mtx[0][3];
		out->y     = mtx[1][3];
		out->z     = mtx[2][3];

		const JGeometry::TVec3<f32> nozzleY(mtx[0][1], mtx[1][1], mtx[2][1]);
		JGeometry::TVec3<f32> offset;
		offset.set(nozzleY);
		offset.normalize();
		offset.scale(30.0f);
		*out += offset;
	}
}

void CPolarSubCamera::ctrlLButtonCamera_()
{
	JGeometry::TVec2<f32> stick;
	stick.x = -unk120->getCompSPos(2, 0);
	stick.y = -unk120->getCompSPos(2, 1);

	if (mTargetFreezeFrames == 0) {
		if (!SMS_CheckMarioFlag(MARIO_FLAG_HAS_FLUDD))
			mCurrentTarget.mTarget.set(gpCameraMario->unk0);
		else
			getNozzleTopPos_(&mCurrentTarget.mTarget);
	}

	if (mPosFreezeFrames == 0) {
		if (unk64 & CAMERA_FLAG_NOTICE_ACTIVE) {
			if (stick.x != 0.0f) {
				rotateY_ByStickX_(stick.x);
			} else {
				calcNoticeTargetYrot_(mNoticeActor->mPosition);
			}
		} else {
			rotateY_ByStickX_(stick.x);
		}
		rotateX_ByStickY_(stick.y);
	}

	calcPosAndAt_();
}
