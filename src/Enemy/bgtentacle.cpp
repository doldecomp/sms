#include <Enemy/BossGessoTentacle.hpp>
#include <Enemy/BossGesso.hpp>
#include <Enemy/Spline.hpp>
#include <Player/MarioAccess.hpp>
#include <Player/Mario.hpp>
#include <Map/Map.hpp>
#include <System/EmitterViewObj.hpp>
#include <System/MarDirector.hpp>
#include <System/Particles.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RandomUtil.hpp>
#include <MarioUtil/LightUtil.hpp>
#include <Strategic/ObjModel.hpp>
#include <Strategic/Strategy.hpp>
#include <M3DUtil/MActor.hpp>
#include <MSound/MSound.hpp>
#include <MSound/MSoundSE.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/JDrama/JDRNameRefGen.hpp>
#include <JSystem/JMath.hpp>
#include <stdlib.h>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

const char* tstatestr[] = {
	"TSTATE_WAIT",     "TSTATE_ATTACK", "TSTATE_REST", "TSTATE_HELD",
	"TSTATE_AMPUTEE",  "TSTATE_STUN",   "TSTATE_HIDE", "TSTATE_FOLLOWBODY",
	"TSTATE_SYNCBODY", "TSTATE_GUARD",  nullptr,
};

TBGTentacle::TTentacleParams::TTentacleParams(const char* path)
    : TParams(path)
    , PARAM_INIT(mNodeLength, 130.0f)
    , PARAM_INIT(mNodeLenLimit, 1000.0f)
    , PARAM_INIT(mTotalLenLimit, 800.0f)
    , PARAM_INIT(mSpeedProp, 1.4f)
    , PARAM_INIT(mInertiaProp, 0.6f)
    , PARAM_INIT(mReflectProp, 0.1f)
    , PARAM_INIT(mSpeedMax, 50.0f)
    , PARAM_INIT(mVibrationForce, 6.0f)
    , PARAM_INIT(mVibrationSpeed, 3.0f)
    , PARAM_INIT(mDamagePropF, 4.0f)
    , PARAM_INIT(mDamagePropS, 2.0f)
    , PARAM_INIT(mDamageCountMax, 256)
    , PARAM_INIT(mDamageReflectProp, 1.5f)
    , PARAM_INIT(mDamageNodeLength, 100.0f)
    , PARAM_INIT(mAttackRadius, 80.0f)
    , PARAM_INIT(mAttackHeight, 120.0f)
    , PARAM_INIT(mDamageRadius, 150.0f)
    , PARAM_INIT(mDamageHeight, 200.0f)
    , PARAM_INIT(mAtkSoundTime, 120.0f)
{
	TParams::load(mPrmPath);
}

TBGTentacleMtxCalc::TBGTentacleMtxCalc(TBGTentacle* owner)
    : J3DMtxCalcSoftimageAnm(nullptr)
    , mOwner(owner)
{
}

void TBGTentacleMtxCalc::calc(u16 param_1)
{
	int uVar9 = mOwner->getUnk2C()->getModel()->getModelData()->getJointNum();
	J3DMtxCalcAnm::calc(param_1);
	int iVar8 = uVar9 - 1;

	MtxPtr asdf = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1);

	JGeometry::TVec3<f32> local_278
	    = mOwner->mSpline->getPoint(param_1 / f32(iVar8));

	asdf[0][3] = local_278.x;
	asdf[1][3] = local_278.y;
	asdf[2][3] = local_278.z;

	JGeometry::TVec3<f32> local_68;

	if (param_1 == iVar8) {
		// TODO: an inline for extracting a column out of a matrix?
		MtxPtr mtx1 = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1 - 2);
		JGeometry::TVec3<f32> vec1(mtx1[0][3], mtx1[1][3], mtx1[2][3]);

		MtxPtr mtx2 = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1 - 1);
		JGeometry::TVec3<f32> vec2(mtx2[0][3], mtx2[1][3], mtx2[2][3]);

		JGeometry::TVec3<f32> dir = vec2 - vec1;

		if (!dir.isZero()) {
			VECNormalize(&dir, &local_68);
		} else {
			local_68.set(1.0f, 0.0f, 0.0f);
		}
	} else {
		MtxPtr mtx1 = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1 + 1);
		JGeometry::TVec3<f32> vec1(mtx1[0][3], mtx1[1][3], mtx1[2][3]);

		vec1 -= local_278;

		if (!vec1.isZero()) {
			VECNormalize(&vec1, &local_68);
		} else {
			local_68.set(1.0f, 0.0f, 0.0f);
		}
	}

	f32 fVar1 = 1.0f;
	JGeometry::TVec3<f32> local_74;
	if (param_1 == 0) {
		local_74.set(0.0f, 1.0f, 0.0f);
	} else {
		MtxPtr mtx1 = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1 - 1);
		JGeometry::TVec3<f32> vec1(mtx1[0][2], mtx1[1][2], mtx1[2][2]);

		local_74.cross2(local_68, vec1);

		if (local_74.squared() < 0.01f) {
			local_74.set(mtx1[0][1], mtx1[1][1], mtx1[2][1]);
		}

		VECNormalize(&local_74, &local_74);
		JGeometry::TVec3<f32> local_d4(mtx1[0][3], mtx1[1][3], mtx1[2][3]);
		local_d4 -= local_278;

		f32 fVar13 = VECMag(&local_d4);
		if (fVar13 == 0.0f) {
			fVar1 = 1.0f;
		} else {
			f32 tmp = fVar13 * 3.0f;
			fVar1   = mOwner->getNodeLen() / tmp;
		}

		JGeometry::TVec3<f32> tmp1(mtx1[0][0], mtx1[1][0], mtx1[2][0]);
		JGeometry::TVec3<f32> tmp2(mtx1[0][1], mtx1[1][1], mtx1[2][1]);
		if (param_1 < iVar8 && tmp1.dot(local_68) > 0.0f
		    && tmp2.dot(local_74) < 0.0f) {
			local_74.negate();
		}
	}

	JGeometry::TVec3<f32> local_80;
	local_80.cross2(local_68, local_74);

	if (!local_80.isZero()) {
		VECNormalize(&local_80, &local_80);
	} else {
		local_80.set(0.0f, 0.0f, 1.0f);
	}

	if ((param_1 == iVar8 || param_1 == uVar9 - 2) && fVar1 < 1.0f) {
		fVar1 = 1.0f;
	}

	if (abs(fVar1) > 0.01f) {
		fVar1 *= __frsqrte(fVar1);
	}

	if (fVar1 > 1.2f)
		fVar1 = 1.2f;
	else if (fVar1 < 0.7f)
		fVar1 = 0.7f;

	local_68.scale(fVar1);
	local_74.scale(fVar1);
	local_80.scale(fVar1);

	if (mOwner->getState() == TBGTentacle::TSTATE_STUN
	    && (param_1 == iVar8 || param_1 == uVar9 - 2)) {
		local_74.set(0.0f, 0.3f, 0.0f);
		local_68.cross2(local_74, local_80);
		VECNormalize(&local_68, &local_68);
		local_80.cross2(local_68, local_74);
		VECNormalize(&local_80, &local_80);
		local_80.scale(2.0f);
	}

	MtxPtr dst = mOwner->getUnk2C()->getModel()->getAnmMtx(param_1);

	dst[0][0] = local_68.x;
	dst[1][0] = local_68.y;
	dst[2][0] = local_68.z;
	dst[0][1] = local_74.x;
	dst[1][1] = local_74.y;
	dst[2][1] = local_74.z;
	dst[0][2] = local_80.x;
	dst[1][2] = local_80.y;
	dst[2][2] = local_80.z;
}

TBGTakeHit::TBGTakeHit(TBGTentacle* owner, const char* name)
    : TTakeActor(name)
    , mOwner(owner)
{
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);

	TBGTentacle::TTentacleParams* pTVar3 = mOwner->getParams();
	initHitActor(ACTOR_TYPE_BOSS_GESSO_TENTACLE, 1, HIT_CATEGORY_PLAYER,
	             pTVar3->mAttackRadius.get(), pTVar3->mAttackHeight.get(),
	             pTVar3->mDamageRadius.get(),
	             mOwner->getParams()->mDamageHeight.get());
	offHitFilter(HIT_FILTER_NO_COLLISION);
	unk74.zero();
}

void TBGTakeHit::enableAttackCheck() { offHitFilter(HIT_FILTER_NO_ATTACK); }
void TBGTakeHit::disableAttackCheck() { onHitFilter(HIT_FILTER_NO_ATTACK); }

MtxPtr TBGTakeHit::getTakingMtx() { return unk80; }

// TODO: fake
static inline JGeometry::TVec3<f32> fromPolar(f32 theta, f32 radius)
{
	f32 c = radius * MsCos(theta);
	f32 s = radius * MsSin(theta);
	return JGeometry::TVec3<f32>(s, 0.0f, c);
}

BOOL TBGTakeHit::moveRequest(const JGeometry::TVec3<f32>& where_to)
{
	JGeometry::TVec3<f32> local_EC = where_to;
	gpMap->isTouchedOneWallAndMoveXZ(&local_EC.x, local_EC.y, &local_EC.z,
	                                 150.0f);

	bool overLimit;
	{
		JGeometry::TVec3<f32> delta = local_EC;
		delta -= mOwner->mOwner->getPosition();
		f32 totalLenLimit = mOwner->getParams()->mTotalLenLimit.get();
		overLimit         = delta.length() > totalLenLimit;
	}

	if (overLimit) {
		f32 stretch
		    = mOwner->getOwner()->getSaveParams()->getSLTentacleStretch();
		unk74 = fromPolar(gpMarioOriginal->getIntendedYaw(),
		                  stretch * gpMarioOriginal->mIntendedMag);

		JGeometry::TVec3<f32> local_44 = mOwner->getOwner()->getPosition();
		local_44 -= local_EC;

		if (local_44.dot(unk74) < 0.0f)
			mOwner->incDamage();

		mOwner->getLastNode()->setPosition(local_EC);
		return false;
	} else {
		mOwner->getLastNode()->setPosition(local_EC);
		return true;
	}
}

BOOL TBGTakeHit::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->getActorType() == ACTOR_TYPE_MARIO) {
		if (message == HIT_MESSAGE_TAKE) {
			TTakeActor* casted = (TTakeActor*)sender;
			if (casted->getHeldObject() != nullptr
			    && casted->getHeldObject() != this)
				return false;

			if (mOwner->canTake()) {
				mHolder = casted;
				mOwner->changeStateAndFixNodes(TBGTentacle::TSTATE_HELD);
				return true;
			}
		}

		if (message == HIT_MESSAGE_THROWN || message == HIT_MESSAGE_DETACH) {
			mHolder = nullptr;
			if (mOwner->mState != TBGTentacle::TSTATE_AMPUTEE)
				mOwner->returnToDefaultState();
			return true;
		}

		if (message == HIT_MESSAGE_TRAMPLE || message == HIT_MESSAGE_HIP_DROP) {
			if (mOwner->mState != TBGTentacle::TSTATE_AMPUTEE
			    && mOwner->mState != TBGTentacle::TSTATE_STUN
			    && mOwner->mState != TBGTentacle::TSTATE_HELD
			    && mOwner->mState != TBGTentacle::TSTATE_HIDE
			    && mOwner->mState != TBGTentacle::TSTATE_UNKA) {
				mOwner->changeStateAndFixNodes(TBGTentacle::TSTATE_STUN);
				return true;
			}
		}
	}

	return false;
}

void TBGTakeHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		mPosition = mOwner->mSpline->getPoint(1.0f);
		mPosition.y -= mDamageHeight * 0.5f;

		ensureTakeSituation();

		if (mHolder != nullptr) {
			J3DModel* model = mOwner->unk2C->getModel();
			MtxPtr mtx
			    = model->getAnmMtx(model->getModelData()->getJointNum() - 1);

			JGeometry::TVec3<f32> jointVec(mtx[0][0], mtx[1][0], mtx[2][0]);
			JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
			JGeometry::TVec3<f32> xDir;
			jointVec.cross2(up, jointVec);
			xDir.normalize(jointVec);

			JGeometry::TVec3<f32> zDir;
			zDir.cross3(xDir, up);
			zDir.normalize();

			unk80.setXYZDir(xDir, up, zDir);

			zDir.scale(mDamageRadius);
			jointVec.set(mtx[0][3], mtx[1][3], mtx[2][3]);
			jointVec += zDir;
			unk80.setTrans(jointVec);

			JGeometry::TVec3<f32> local_8c
			    = mOwner->getLastNode()->getVelocity();
			local_8c.y = 0.0f;
			local_8c.scale(0.1f);

			if (!unk74.isZero()) {
				// TODO: one more inlining layer?!
				mOwner->getLastNode()->addForce(unk74);
				local_8c += unk74;
			}

			local_8c += mHolder->getPosition();
			gpMap->isTouchedOneWallAndMoveXZ(&local_8c.x, local_8c.y,
			                                 &local_8c.z, 150.0f);
			mHolder->moveRequest(local_8c);
			unk74.zero();
		}

		if (mOwner->isAttacking()) {
			for (int i = 0; i < mColCount; ++i) {
				THitActor* col = mCollisions[i];
				if (!col->isActorType(ACTOR_TYPE_MARIO))
					continue;

				if (gpMarioOriginal->isRoofing())
					continue;

				if (mOwner->mOwner->getAttackMode() == 7)
					mOwner->throwMario(col, this);
				else if (mOwner->mOwner->getAttackMode() == 4)
					mOwner->throwMario(col, mOwner->mOwner);
				else
					col->receiveMessage(this, HIT_MESSAGE_ATTACK);
			}
		}

		if (mOwner->getState() != TBGTentacle::TSTATE_HELD
		    && mOwner->getState() != TBGTentacle::TSTATE_AMPUTEE
		    && mHolder != nullptr) {
			TTakeActor* holder = mHolder;
			holder->receiveMessage(this, HIT_MESSAGE_DETACH);
		}
	}
}

TBGAttackHit::TBGAttackHit(TBGTentacle* owner, f32 pos_on_spline,
                           const char* name)
    : THitActor(name)
    , mOwner(owner)
    , mPosOnSpline(pos_on_spline)
{
	TIdxGroupObj* group
	    = static_cast<TIdxGroupObj*>(JDrama::TNameRefGen::search("敵グループ"));
	group->getChildren().push_back(this);
	initHitActor(ACTOR_TYPE_BOSS_GESSO_TAKE_HIT, 1, HIT_CATEGORY_PLAYER, 50.0f,
	             50.0f, 50.0f, 50.0f);
	offHitFilter(HIT_FILTER_NO_COLLISION);
}

void TBGAttackHit::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if (cue & CUE_MOVE) {
		mPosition = mOwner->mSpline->getPoint(mPosOnSpline);

		if (mOwner->isAttacking()) {
			for (int i = 0; i < mColCount; ++i) {
				THitActor* col = mCollisions[i];
				if (gpMarioOriginal->isRoofing())
					continue;

				// TODO: this is an inline, see TBGTakeHit::perform
				if (mOwner->mOwner->getAttackMode() == 7)
					mOwner->throwMario(col, this);
				else if (mOwner->mOwner->getAttackMode() == 4)
					mOwner->throwMario(col, mOwner->mOwner);
				else
					col->receiveMessage(this, HIT_MESSAGE_ATTACK);
			}
		}
	}
}

TBGTentacle::TNode::TNode()
    : unk24(0)
{
	mPosition.zero();
	mVelocity.zero();
	unk18.zero();
}

void TBGTentacle::TNode::calcVelocity(TBGTentacle* param_1,
                                      TBGTentacle::TNode* param_2, f32 param_3)
{
	f32 inertiaProp = param_1->getParams()->mInertiaProp.get();
	f32 speedMax    = param_1->getParams()->mSpeedMax.get();

	JGeometry::TVec3<f32> local_A8 = param_2->mPosition;
	local_A8 += param_2->mVelocity;

	JGeometry::TVec3<f32> local_9C = mPosition;
	local_9C -= local_A8;

	f32 nodeLen = param_1->getNodeLen();

	f32 nodeLenLimit = param_1->getParams()->mNodeLenLimit.get();

	JGeometry::TVec3<f32> local_8C = local_9C;
	f32 fVar5;
	if (local_9C.isZero()) {
		fVar5 = 0.0f;
		local_8C.zero();
	} else {
		fVar5 = VECMag(&local_9C);
		VECNormalize(&local_8C, &local_8C);
	}

	if (fVar5 > nodeLenLimit) {
		if (unk24) {
			if (!param_2->unk24) {
				local_8C.scale(nodeLenLimit);
				param_2->mPosition += local_8C;
			}
		} else {
			local_8C.scale(nodeLenLimit);
			mPosition = local_A8;
			mPosition += local_8C;
		}
	} else {
		if (fVar5 < nodeLen) {
			fVar5 += MsMin(nodeLen - fVar5, speedMax);
		} else {
			fVar5 -= MsMin(fVar5 - nodeLen, speedMax);
		}

		local_8C.scale(fVar5);

		JGeometry::TVec3<f32> local_80 = local_A8;
		local_80 += local_8C;

		JGeometry::TVec3<f32> local_74 = local_80;
		local_74 -= mPosition;

		local_74.scale(param_3);

		mVelocity.scale(inertiaProp);
		mVelocity += local_74;
	}
}

void TBGTentacle::TNode::calcPosition(TBGTentacle* param_1)
{
	if (unk24)
		return;

	if (param_1->getState() == TSTATE_STUN) {
		mPosition += mVelocity;
		return;
	}

	if (param_1->getState() == TSTATE_AMPUTEE) {
		mPosition += mVelocity;
		return;
	}

	if (param_1->getState() == TSTATE_FOLLOWBODY) {
		mPosition += mVelocity;
		return;
	}

	if (param_1->getState() == TSTATE_HELD) {
		mPosition += mVelocity;
		return;
	}

	JGeometry::TVec3<f32> local_1c = unk18;
	local_1c -= mPosition;
	if (local_1c.squared() > 0.01f) {
		f32 fVar2;
		if (local_1c.squared() > 100000000.0f) {
			fVar2 = 1.0f;
		} else {
			if (param_1->getState() == TSTATE_SYNCBODY) {
				f32 maxPull = 0.5f;
				if (param_1->mTimeInCurrentState < 60)
					fVar2 = (maxPull * param_1->mTimeInCurrentState) / 60.0f;
				else
					fVar2 = maxPull;
			} else if (param_1->getState() == TSTATE_ATTACK
			           || param_1->getState() == TSTATE_UNKA) {
				f32 maxPull = 0.4f;
				if (param_1->mTimeInCurrentState < 180)
					fVar2 = (maxPull * param_1->mTimeInCurrentState) / 180.0f;
				else
					fVar2 = maxPull;
			} else if (param_1->getState() == TSTATE_REST) {
				f32 maxPull = 0.05f;
				if (param_1->mTimeInCurrentState < 120)
					fVar2 = (maxPull * param_1->mTimeInCurrentState) / 120.0f;
				else
					fVar2 = maxPull;
			} else {
				fVar2 = VECMag(&local_1c);
				fVar2 = fVar2 * 0.00025f;
				fVar2 *= fVar2;
			}
		}

		if (fVar2 > 1.0f)
			fVar2 = 1.0f;

		local_1c.scale(fVar2);
		mVelocity += local_1c;
	}

	mPosition += mVelocity;
}

TBGTentacle::TBGTentacle(TBossGesso* owner, int node_num, int index)
    : JDrama::TViewObj("あし")
    , mState(TSTATE_WAIT)
    , mTimeInCurrentState(0)
    , mIndex(index)
    , mDamageCount(0)
    , mNodeNum(node_num)
    , mNodes(new TNode[node_num])
    , mSpline(nullptr)
    , unk2C(nullptr)
    , mMtxCalc(nullptr)
    , mOwner(owner)
    , mParams(new TTentacleParams("/enemy/tentacle.prm"))
    , mTakeHit(nullptr)
    , unk40(0.0f)
    , unk44(0.0f)
    , unk48(0)
    , unk4C(0)
    , unk80(nullptr)
{
	mSpline = new TSplinePath(node_num);
	unk40   = (int)(MsRandF() * 360.0f);
	unk44   = (int)(MsRandF() * 360.0f);

	TMActorKeeper* keeper = mOwner->getActorKeeper();

	unk2C    = keeper->createMActor("bgeso_hand.bmd", 0);
	mMtxCalc = new TBGTentacleMtxCalc(this);
	unk2C->setBckMtxCalc(mMtxCalc);
	unk2C->calc();
	unk2C->setLightType(LIGHT_TYPE_OBJECT);
	unk80 = keeper->createMActor("bgeso_shand.bmd", 0);
	unk84.zero();
	mTakeHit = new TBGTakeHit(this);
	for (int i = 0; i < 5; ++i)
		mAttackHit[i] = new TBGAttackHit(this, i / 5.0f);
}

void TBGTentacle::incDamage()
{
	if (getState() != TSTATE_AMPUTEE)
		changeStateAndFixNodes(TSTATE_HELD);

	if (mDamageCount < getParams()->mDamageCountMax.get())
		mDamageCount += 1;
}

void TBGTentacle::throwMario(THitActor* param_1, THitActor* param_2)
{
	JGeometry::TVec3<f32> local_e0 = param_1->getPosition();
	local_e0 -= param_2->mPosition;

	local_e0.normalize();
	local_e0.scale(2.0f);
	local_e0.y += 1.0f;

	SMS_SendMessageToMario(param_2, HIT_MESSAGE_ATTACK);
	SMS_SendMessageToMario(param_2, HIT_MESSAGE_THROWN);

	SMS_ThrowMario(local_e0, 60.0f);
	mOwner->showMessage(0xE0005);
	mOwner->stopIfRoll();
}

bool TBGTentacle::isAttacking() const
{
	if (mTakeHit->checkHitFilter(HIT_FILTER_NO_ATTACK))
		return false;
	if (mState == TSTATE_UNKA)
		return false;
	if (mState == TSTATE_AMPUTEE)
		return false;
	if (mState == TSTATE_HIDE)
		return false;
	if (mState == TSTATE_ATTACK
	    || mOwner->getAttackMode() == TBossGesso::ASTATE_ROLL)
		return true;
	return false;
}

bool TBGTentacle::canTake() const
{
	if (mState == TSTATE_UNKA)
		return false;
	if (mState == TSTATE_AMPUTEE)
		return false;
	if (mState == TSTATE_HIDE)
		return false;
	return true;
}

f32 TBGTentacle::getNodeLen() const
{
	return mState == TSTATE_AMPUTEE ? mParams->mDamageNodeLength.get()
	                                : mParams->mNodeLength.get();
}

void TBGTentacle::continuousRumble()
{
	switch (mState) {
	case TSTATE_AMPUTEE:
		if (mTakeHit->getHolder() != nullptr && mTimeInCurrentState % 4 == 0)
			mOwner->rumblePad(1, mTakeHit->getPosition());
		break;
	case TSTATE_HELD:
		if (mTakeHit->getHolder() != nullptr && mTimeInCurrentState % 16 == 0)
			mOwner->rumblePad(0, mTakeHit->getPosition());
		break;
	}
}

void TBGTentacle::beatNode(int index, const JGeometry::TVec3<f32>& param_2)
{
	mNodes[index].setVelocity(param_2);

	f32 fVar1;
	if (mState == TSTATE_AMPUTEE)
		fVar1 = mParams->mDamageReflectProp.get();
	else
		fVar1 = mParams->mReflectProp.get();

	for (int i = index + 1; i < mNodeNum; ++i) {
		mNodes[i].calcVelocity(this, &mNodes[i - 1], fVar1);

		bool fixed = mNodes[i].isUnk24();
		if (fixed) {
			for (int j = i - 1; j >= 0; --j)
				mNodes[j].calcVelocity(this, &mNodes[j + 1], fVar1);
			break;
		}
	}

	for (int i = index - 1; i >= 0; --i) {
		mNodes[i].calcVelocity(this, &mNodes[i + 1], fVar1);

		bool fixed = mNodes[i].isUnk24();
		if (fixed) {
			for (int j = i + 1; j < mNodeNum; ++j)
				mNodes[j].calcVelocity(this, &mNodes[j - 1], fVar1);
			break;
		}
	}
}

// fabricated
inline f32 TBGTentacle::getAttackSpeed() const
{
	if (mOwner->getAttackMode() == TBossGesso::ASTATE_UNISON)
		return mOwner->getSaveParams()->mSLUnisonAttackSpeed.get();

	if (mOwner->getAttackMode() == TBossGesso::ASTATE_DOUBLE)
		return mOwner->getSaveParams()->mSLDoubleAttackSpeed.get();

	if (mOwner->getAttackMode() == TBossGesso::ASTATE_SKIP_ROPE)
		return mOwner->getSaveParams()->mSLSkipRopeAttackSpeed.get();

	return 1.0f;
}

void TBGTentacle::setAttackTarget()
{
	unk84 = SMS_GetMarioPos();

	if (mOwner->getAttackMode() == 2) {
		int iVar9;
		switch (mIndex) {
		case 0:
			iVar9 = -2;
			break;
		case 1:
			iVar9 = -1;
			break;
		case 2:
			iVar9 = 2;
			break;
		case 3:
			iVar9 = 1;
			break;
		default:
			iVar9 = 0;
			break;
		}

		JGeometry::TVec3<f32> local_148 = unk84;
		local_148 -= mOwner->mPosition;

		JGeometry::TVec3<f32> local_3c;
		local_3c.cross2(JGeometry::TVec3<f32>(0.0f, 1.0f, 0.0f), local_148);
		local_3c.normalize();

		unk84 += local_3c * iVar9 * 80.0f;
	}

	if (mOwner->is2ndFightNow() && unk84.y < mOwner->mPosition.y + 20.0f)
		unk84.y = mOwner->mPosition.y + 20.0f;

	if (mOwner->getAttackMode() == 2) {
		if (gpMarioOriginal->isTouchGround4cm()
		    || gpMarioOriginal->isRoofing()) {
			unk80->setBckFromIndex(23);
		} else {
			unk80->setBckFromIndex(21);
		}
	} else if (mOwner->getAttackMode() == 1) {
		unk80->setBckFromIndex(23);
	} else if (mOwner->getAttackMode() == 4) {
		unk80->setBckFromIndex(24);
	} else {
		if (gpMarioOriginal->isTouchGround4cm()
		    || gpMarioOriginal->isRoofing()) {
			unk80->setBckFromIndex(20);
		} else {
			unk80->setBckFromIndex(21);
		}
	}

	J3DFrameCtrl* ctrl = unk80->getFrameCtrl(0);
	ctrl->setRate(getAttackSpeed() * SMSGetAnmFrameRate());
	unk4C = 0;
}

void TBGTentacle::changeStateAndFixNodes(int new_state)
{
	if (mState == new_state)
		return;

	mState              = new_state;
	mTimeInCurrentState = 0;

	for (int i = 0; i < mNodeNum; ++i)
		mNodes[i].offUnk24();

	switch (mState) {
	case TSTATE_ATTACK:
		mNodes[0].onUnk24();
		setAttackTarget();
		break;

	case TSTATE_AMPUTEE:
		if (unk48) {
			mNodes[mNodeNum - 1].onUnk24();
			break;
		}

		{
			mNodes[mNodeNum - 1].onUnk24();
			mOwner->gotTentacleDamage();
			unk48        = 1;
			mDamageCount = 0;

			static const int idx[] = { 8, 14, 28, 34 };
			MtxPtr mtx             = mOwner->getModel()->getAnmMtx(idx[mIndex]);
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    SCENE_BGESO_JPA_MS_BOGE_DAMAGE_A, mtx, 0, nullptr);
			gpMarioParticleManager->emitAndBindToMtxPtr(
			    SCENE_BGESO_JPA_MS_BOGE_DAMAGE_B, mtx, 0, nullptr);

			mOwner->rumblePad(1, mOwner->mPosition);
		}
		break;

	case TSTATE_STUN: {
		mNodes[0].onUnk24();
		if (mOwner->getAttackMode() == 6)
			mNodes[1].onUnk24();
		JGeometry::TVec3<f32> zero;
		zero.zero();
		for (int i = 0; i < mNodeNum; ++i)
			mNodes[i].setVelocity(zero);
		break;
	}

	case TSTATE_HELD:
		mNodes[0].onUnk24();
		mNodes[mNodeNum - 1].onUnk24();
		break;

	case TSTATE_UNKA:
		mNodes[0].onUnk24();
		unk80->setBckFromIndex(0x16);
		break;

	case TSTATE_WAIT:
	case TSTATE_REST:
	case TSTATE_FOLLOWBODY:
	case TSTATE_SYNCBODY:
		mNodes[0].onUnk24();
		break;

	case TSTATE_GUARD:
		mNodes[0].onUnk24();
		mNodes[1].onUnk24();
		break;

	case TSTATE_HIDE:
		mNodes[0].onUnk24();
		mDamageCount = 0;
		unk48        = 0;
		break;
	}

	if (mState == TSTATE_HIDE)
		mTakeHit->onHitFilter(HIT_FILTER_NO_COLLISION);
	else
		mTakeHit->offHitFilter(HIT_FILTER_NO_COLLISION);

	if (mState == TSTATE_GUARD)
		mTakeHit->disableAttackCheck();

	mTakeHit->offHitFilter(HIT_FILTER_NO_DAMAGE);
}

void TBGTentacle::returnToDefaultState()
{
	if (mOwner->getAttackMode() == TBossGesso::ASTATE_UNK6)
		changeStateAndFixNodes(TSTATE_GUARD);
	else
		changeStateAndFixNodes(TSTATE_WAIT);
}

void TBGTentacle::moveNode()
{
	f32 force = mParams->mVibrationForce.get();
	f32 speed = mParams->mVibrationSpeed.get();

	if (mState == TSTATE_AMPUTEE) {
		force *= mParams->mDamagePropF.get();
		speed *= mParams->mDamagePropS.get();
		unk40 = MsWrap(unk40 + speed, 0.0f, 360.0f);
		unk44 = MsWrap(unk44 + speed * 1.3f, 0.0f, 360.0f);
	} else {
		unk40 = MsWrap(unk40 + speed, 0.0f, 360.0f);
		unk44 = MsWrap(unk44 + speed * 1.3f, 0.0f, 360.0f);
	}

	JGeometry::TVec3<f32> local_88;
	switch (mIndex) {
	case 0:
		local_88.x = MsSin(unk40) * -1.9f * force;
		local_88.y = MsSin(unk40) * 1.0f * force;
		local_88.z = MsCos(unk44) * 1.8f * force;
		break;
	case 1:
		local_88.x = MsSin(unk40) * -1.0f * force;
		local_88.y = MsSin(unk44) * 0.8f * force;
		local_88.z = MsCos(unk44) * 1.1f * force;
		break;
	case 3:
		local_88.x = MsSin(unk40) * 1.0f * force;
		local_88.y = MsSin(unk44) * 0.8f * force;
		local_88.z = MsCos(unk44) * 1.1f * force;
		break;
	default:
		local_88.x = MsSin(unk40) * 1.9f * force;
		local_88.y = MsSin(unk40) * 1.0f * force;
		local_88.z = MsCos(unk44) * 1.8f * force;
		break;
	}

	if (mState == TSTATE_STUN) {
		for (int i = 0; i < mNodeNum; ++i) {
			JGeometry::TVec3<f32> local_94 = mNodes[i].getVelocity();

			local_94.x = 0.0f;
			local_94.z = 0.0f;

			local_94.y -= mOwner->getGravityY();

			mNodes[i].setVelocity(local_94);
		}
	} else if (mState == TSTATE_HELD) {
		beatNode(mNodeNum - 1, local_88);
	} else {
		beatNode(mNodeNum - 1, local_88);
		local_88.negate();
		beatNode(mNodeNum - 3, local_88);
	}

	for (int i = 0; i < mNodeNum; ++i) {
		mNodes[i].calcPosition(this);

		if ((i == 0 || i == 1) && mOwner->getAttackMode() == 6)
			continue;

		TNode* node = &mNodes[i];

		JGeometry::TVec3<f32> local_ac = node->getPosition();

		gpMap->isTouchedOneWallAndMoveXZ(&local_ac.x, local_ac.y, &local_ac.z,
		                                 150.0f);

		const TBGCheckData* pTStack_b0;
		f32 groundY;
		if ((SMSGetMarDirector()->getCurrentStage() == 3
		     && SMSGetMarDirector()->getCurrentScenario() == 0)
		    || SMSGetMarDirector()->getCurrentStage() == 59) {
			groundY = gpMap->checkGround(local_ac.x, local_ac.y + 200.0f,
			                             local_ac.z, &pTStack_b0);
		} else if (mOwner->is2ndFightNow()) {
			groundY = mOwner->mPosition.y;
		} else if (SMSGetMarDirector()->getCurrentStage() == 9
		           && SMSGetMarDirector()->getCurrentScenario() == 1) {
			groundY
			    = gpMap->checkGround(local_ac.x, mOwner->mPosition.y + 500.0f,
			                         local_ac.z, &pTStack_b0);
			f32 ownerY = mOwner->mPosition.y;
			if (groundY < ownerY)
				groundY = ownerY;
		} else {
			groundY
			    = gpMap->checkGround(local_ac.x, mOwner->mPosition.y + 500.0f,
			                         local_ac.z, &pTStack_b0);
		}

		groundY += 20.0f;
		if (local_ac.y < groundY) {
			JGeometry::TVec3<f32> zero;
			zero.zero();
			mNodes[i].setVelocity(zero);
			local_ac.y = groundY;
		}

		if (mState == TSTATE_STUN && local_ac.y < mOwner->mPosition.y) {
			local_ac.y = mOwner->mPosition.y + 10.0f;
		}

		JGeometry::TVec3<f32> local_c8 = mOwner->mPosition;
		if (local_c8.y < local_ac.y) {
			local_c8 -= local_ac;

			f32 bodyRad = mOwner->getBodyRadius();
			if (local_c8.length() < bodyRad) {
				local_c8.normalize();
				local_c8.scale(bodyRad);
				local_ac += local_c8;
			}
		}

		mNodes[i].setPosition(local_ac);
	}

	for (int i = 0; i < mNodeNum; ++i)
		mSpline->setPoint(i, mNodes[i].getPosition());
}

void TBGTentacle::moveConstraint()
{
	switch (mState) {
	case TSTATE_ATTACK: {
		for (int i = 0; i < mNodeNum; ++i) {
			MtxPtr mtx = unk80->getModel()->getAnmMtx(i);
			JGeometry::TVec3<f32> pos(mtx[0][3], mtx[1][3], mtx[2][3]);
			mNodes[i].setUnk18(pos);
		}

		int homingTime;
		if (mOwner->beakHeld()) {
			homingTime = mOwner->getSaveParams()->mSLBeakHoming.get();
		} else if (mOwner->getAttackMode() == TBossGesso::ASTATE_UNISON) {
			homingTime = mOwner->getSaveParams()->mSLUnisonHoming.get();
		} else {
			homingTime = mOwner->getSaveParams()->mSLSingleHoming.get();
		}

		if (mTimeInCurrentState < homingTime
		    && mOwner->getAttackMode() != TBossGesso::ASTATE_UNISON) {
			unk84.x = SMS_GetMarioPos().x;
			unk84.z = SMS_GetMarioPos().z;
		}
		break;
	}

	case TSTATE_UNKA:
		for (int i = 0; i < mNodeNum; ++i) {
			MtxPtr mtx = unk80->getModel()->getAnmMtx(i);
			JGeometry::TVec3<f32> pos(mtx[0][3], mtx[1][3], mtx[2][3]);
			mNodes[i].setUnk18(pos);
		}
		break;

	case TSTATE_STUN:
		if (mOwner->getAttackMode() == TBossGesso::ASTATE_UNK6)
			return;
	// FALLTHROUGH
	case TSTATE_WAIT:
	case TSTATE_REST:
	case TSTATE_SYNCBODY:
		if (mOwner->checkLiveFlag(LIVE_FLAG_CLIPPED_OUT)) {
			JGeometry::TVec3<f32> local_38 = mOwner->getPosition();
			for (int i = 0; i < mNodeNum; ++i) {
				mNodes[i].setUnk18(local_38);
				local_38.y += getNodeLen();
			}
		} else {
			static int jntidx[] = { 8, 14, 28, 34 };
			int firstJoint      = jntidx[mIndex];
			for (int i = 0; i < mNodeNum; ++i) {
				MtxPtr mtx = mOwner->getModel()->getAnmMtx(i + firstJoint);
				JGeometry::TVec3<f32> pos(mtx[0][3], mtx[1][3], mtx[2][3]);
				mNodes[i].setUnk18(pos);
			}
		}
		break;

	case TSTATE_GUARD: {
		JGeometry::TVec3<f32> local_58 = getFirstNode()->getPosition();
		mNodes[0].setUnk18(local_58);
		for (int i = 1; i < mNodeNum; ++i) {
			local_58.x -= getNodeLen() * 1.3f;
			local_58.y -= getNodeLen() * 1.5f;
			mNodes[i].setUnk18(local_58);
		}
		break;
	}

	case TSTATE_HIDE: {
		JGeometry::TVec3<f32> local_38 = mOwner->mPosition;
		for (int i = 0; i < mNodeNum; ++i) {
			mNodes[i].setUnk18(local_38);
			local_38.y += 0.5f * getNodeLen();
		}
		break;
	}
	}
}

void TBGTentacle::decideOwnState()
{
	switch (mState) {
	case TSTATE_ATTACK:
		if (unk80->curAnmEndsNext())
			changeStateAndFixNodes(TSTATE_REST);
		break;

	case TSTATE_STUN: {
		JGeometry::TVec3<f32> delta = getLastNode()->getPosition();
		delta -= mOwner->getPosition();
		f32 rot = MsGetRotFromZaxisY(delta);
		if (abs(MsAngleDiff(mOwner->getRotation().y, rot)) > 45.0f) {
			changeStateAndFixNodes(TSTATE_REST);
		}

		if (mState == TSTATE_STUN
		    && mTimeInCurrentState
		           >= mOwner->getSaveParams()->mSLStunTime.get()) {
			returnToDefaultState();
		}
	} // FALLTHROUGH

	case TSTATE_WAIT:
	case TSTATE_REST:
		if (mState == TSTATE_REST
		    && mTimeInCurrentState
		           >= mOwner->getSaveParams()->mSLRestTime.get()) {
			returnToDefaultState();
		}
		break;

	case TSTATE_AMPUTEE: {
		int amputeeTime = mOwner->getSaveParams()->getSLAmputeeTime();
		if (mTimeInCurrentState >= amputeeTime) {
			changeStateAndFixNodes(TSTATE_HIDE);
			break;
		}

		if (mTimeInCurrentState >= amputeeTime - 240
		    && mTakeHit->getHolder() != nullptr) {
			TTakeActor* holder = mTakeHit->getHolder();
			holder->receiveMessage(mTakeHit, HIT_MESSAGE_DETACH);
		}
		break;
	}

	case TSTATE_UNKA:
		break;
	}
}

void TBGTentacle::checkDamage()
{
	if (mDamageCount >= mParams->mDamageCountMax.get()) {
		if (mOwner->getAttackMode() == 6)
			SMSGetMarDirector()->fireStreamingMovie(10);

		mOwner->unk1A8 = mOwner->getSaveParams()->mSLAmputeeWait.get();
		changeStateAndFixNodes(TSTATE_AMPUTEE);
	}
}

void TBGTentacle::calcAtkParticleAndSE()
{
	if ((unk80->checkCurBckFromIndex(20) || unk80->checkCurBckFromIndex(23))
	    && unk4C == 0) {
		f32 frame = unk80->getFrameCtrl(0)->getFrame();
		if ((unk80->checkCurBckFromIndex(20) && 118.0f <= frame
		     && frame <= 160.0f)
		    || (unk80->checkCurBckFromIndex(23) && 75.0f <= frame
		        && frame <= 110.0f)) {
			JGeometry::TVec3<f32> local_28 = getLastNode()->getPosition();
			const TBGCheckData* pTStack_2c;
			f32 dVar10 = gpMap->checkGround(local_28.x, local_28.y + 500.0f,
			                                local_28.z, &pTStack_2c);
			if (local_28.y < dVar10 + 100.0f) {
				local_28.y = dVar10 + 5.0f;
				gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_ATTACK_A,
				                             &local_28, 0, nullptr);
				gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_ATTACK_B,
				                             &local_28, 0, nullptr);
				gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_ATTACK_C,
				                             &local_28, 0, nullptr);
				gpMarioParticleManager->emit(BGESO_JPA_MS_BOGE_ATTACK_D,
				                             &local_28, 0, nullptr);
				unk4C = 1;

				SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_ATK_IMPACT,
				                                &mTakeHit->mPosition, 0,
				                                nullptr, 0, 4);

				mOwner->rumblePad(2, mOwner->getPosition());
			}
		}
	}

	f32 fVar2 = mOwner->getSaveParams()->mSLBlurScale.get();
	int iVar5;
	if (unk80->checkCurBckFromIndex(23))
		iVar5 = 7;
	else
		iVar5 = mOwner->getSaveParams()->mSLBlurJoint.get();

	MTXCopy(unk80->getModel()->getAnmMtx(3), unk50);
	MTXScaleApply(unk50, unk50, fVar2, fVar2, fVar2);

	MtxPtr mtx  = unk2C->getModel()->getAnmMtx(iVar5);
	unk50[0][3] = mtx[0][3];
	unk50[1][3] = mtx[1][3];
	unk50[2][3] = mtx[2][3];

	if (mState != TSTATE_UNKA && mState != TSTATE_SYNCBODY) {
		if (unk80->checkCurBckFromIndex(24)) {
			if (unk80->checkBckPass(115.0f))
				gpMarioParticleManager->emitAndBindToSRTMtxPtr(
				    SCENE_BGESO_JPA_MS_BOGE_BLUR_J, unk50, 0, nullptr);
		} else if (unk80->checkCurBckFromIndex(20)) {
			if (unk80->checkBckPass(115.0f))
				gpMarioParticleManager->emitAndBindToSRTMtxPtr(
				    SCENE_BGESO_JPA_MS_BOGE_BLUR, unk50, 0, nullptr);
		} else if (unk80->checkCurBckFromIndex(23)) {
			if (unk80->checkBckPass(86.0f))
				gpMarioParticleManager->emitAndBindToSRTMtxPtr(
				    SCENE_BGESO_JPA_MS_BOGE_BLUR, unk50, 0, nullptr);
		} else {
			if (unk80->checkBckPass(81.0f))
				gpMarioParticleManager->emitAndBindToSRTMtxPtr(
				    SCENE_BGESO_JPA_MS_BOGE_BLUR_F, unk50, 0, nullptr);
		}
	}

	f32 atkSoundTime = mParams->mAtkSoundTime.get();
	s16 endFrame     = unk80->getFrameCtrl(0)->getEnd();
	if (unk80->checkBckPass(endFrame - atkSoundTime)) {
		if (mState != TSTATE_UNKA) {
			SMSGetMSound()->startSoundActor(
			    MSD_SE_BS_GESO_ATK, &mTakeHit->mPosition, 0, nullptr, 0, 4);

			if (!mOwner->unk1AC) {
				mOwner->unk1AC = 0xF0;

				SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_VO_ATTACK,
				                                &mOwner->getPosition(), 0,
				                                nullptr, 0, 4);
			}
		}
	}
}

void TBGTentacle::decideAtkColExists()
{
	mTakeHit->disableAttackCheck();

	f32 frame = unk80->getFrameCtrl(0)->getFrame();

	BOOL shouldCollisionExist = false;

	if (mState == TSTATE_UNKA) {
		shouldCollisionExist = true;
	} else if (mOwner->getAttackMode() == 7) {
		shouldCollisionExist = true;
	} else if (unk80->checkCurBckFromIndex(21)) {
		if (75.0f <= frame && frame <= 130.0f)
			shouldCollisionExist = true;
		else
			shouldCollisionExist = false;
	} else if (unk80->checkCurBckFromIndex(23)) {
		if (75.0f <= frame && frame <= 110.0f)
			shouldCollisionExist = true;
		else
			shouldCollisionExist = false;
	} else if (unk80->checkCurBckFromIndex(20)) {
		if (75.0f <= frame && frame <= 130.0f)
			shouldCollisionExist = true;
		else
			shouldCollisionExist = false;
	} else if (unk80->checkCurBckFromIndex(24)) {
		if (80.0f <= frame && frame <= 220.0f)
			shouldCollisionExist = true;
		else
			shouldCollisionExist = false;
	}

	if (shouldCollisionExist) {
		mTakeHit->enableAttackCheck();
	} else {
		mTakeHit->disableAttackCheck();
	}
}

void TBGTentacle::calcAttackGuideAnm()
{
	int state = getState();
	if (state != TSTATE_ATTACK && state != TSTATE_SYNCBODY
	    && state != TSTATE_UNKA)
		return;

	JGeometry::TVec3<f32> local_30 = getFirstNode()->getPosition();
	JGeometry::TVec3<f32> local_3c = unk84;
	local_3c -= local_30;
	JGeometry::TVec3<f32> local_b4 = MsGetRotFromZaxis(local_3c);

	f32 zScale;
	if (getState() == TSTATE_UNKA) {
		zScale = 1.0f;
	} else if (unk80->checkCurBckFromIndex(20)) {
		zScale = local_3c.length() * (1.0f / 1500.0f);
	} else {
		zScale = local_3c.length() * (1.0f / 1200.0f);
	}

	if (zScale > 2.0f)
		zScale = 2.0f;

	Mtx afStack_78;
	MsMtxSetTRS(afStack_78, local_30.x, local_30.y, local_30.z, local_b4.x,
	            local_b4.y, local_b4.z, 1.0f, 1.0f, zScale);

	Mtx local_a8;
	if (getState() == TSTATE_UNKA) {
		static const f32 zangle[] = { 80.0f, 60.0f, -80.0f, -60.0f };
		MsMtxSetRotZ(local_a8, zangle[mIndex]);
	} else if (mOwner->getAttackMode() == 2 || mOwner->getAttackMode() == 1) {
		static const f32 zangle[] = { 65.0f, 40.0f, -65.0f, -40.0f };
		MsMtxSetRotZ(local_a8, zangle[mIndex]);
	} else if (mOwner->getAttackMode() == 4) {
		static const f32 zangle[] = { 80.0f, 70.0f, -80.0f, -70.0f };
		MsMtxSetRotZ(local_a8, zangle[mIndex]);
	} else {
		static const f32 zangle[] = { 20.0f, 7.5f, -20.0f, -7.5f };
		MsMtxSetRotZ(local_a8, zangle[mIndex]);
	}

	MTXConcat(afStack_78, local_a8, afStack_78);
	MTXCopy(afStack_78, unk80->getModel()->getBaseTRMtx());
	unk80->calcAnm();
	calcAtkParticleAndSE();
}

void TBGTentacle::resetAllNodes(const JGeometry::TVec3<f32>& param_1)
{
	JGeometry::TVec3<f32> local_78 = param_1;
	JGeometry::TVec3<f32> zero;
	zero.z = 0.0f;
	zero.y = 0.0f;
	zero.x = 0.0f;

	getFirstNode()->onUnk24();

	for (int i = 0; i < mNodeNum; ++i) {
		mNodes[i].setPosition(local_78);
		mNodes[i].setUnk18(local_78);
		mNodes[i].setVelocity(zero);
		local_78.y += getNodeLen();
	}

	unk2C->getModel()->setBaseScale(JGeometry::TVec3<f32>(1.0f, 1.0f, 1.0f));

	unk80->setBckFromIndex(0x14);
	MtxPtr mtx = unk80->getModel()->getBaseTRMtx();
	MTXTrans(mtx, param_1.x, param_1.y, param_1.z);
	unk80->calc();
}

void TBGTentacle::perform(u32 cue, JDrama::TGraphics* graphics)
{
	mTakeHit->perform(cue, graphics);

	if (cue & CUE_MOVE) {
		// Uuuuh... the hit boxes move along the tentacle's spline,
		// looping back after reaching the end? Why?!
		for (int i = 0; i < 5; ++i) {
			f32 pos = mAttackHit[i]->getPosOnSpline() + 0.05f;
			if (pos > 0.8f)
				pos -= 0.8f;
			mAttackHit[i]->setPosOnSpline(pos);
		}
	}

	for (int i = 0; i < 5; ++i)
		mAttackHit[i]->perform(cue, graphics);

	if (cue & CUE_CALC_ANIM)
		calcAttackGuideAnm();

	if (cue & CUE_MOVE) {
		decideAtkColExists();
		moveConstraint();
		moveNode();
		decideOwnState();
		checkDamage();
		continuousRumble();

		++mTimeInCurrentState;
	}

	if (cue & CUE_CALC_ANIM)
		unk2C->getModel()->getModelData()->getJointNodePointer(0)->setMtxCalc(
		    mMtxCalc);

	if (cue & CUE_ENTRY) {
		unk2C->setLightData(mOwner->getGroundPlane(), mOwner->getPosition());

		if (mState == TSTATE_AMPUTEE) {
			int blinkStart = mOwner->getSaveParams()->getSLAmputeeTime() - 240;
			if (mTimeInCurrentState >= blinkStart
			    && mTimeInCurrentState % 6 >= 3) {
				cue &= ~CUE_ENTRY;
			}
		}
	}

	if ((cue & CUE_MOVE) && mState == TSTATE_AMPUTEE) {
		int blinkStart = mOwner->getSaveParams()->getSLAmputeeTime() - 240;
		if (mTimeInCurrentState < blinkStart) {
			SMSGetMSound()->startSoundActor(MSD_SE_BS_GESO_TAKEN_HAND,
			                                &mTakeHit->getPosition(), 0,
			                                nullptr, 0, 4);
		}
	}

	if (mState != TSTATE_HIDE)
		unk2C->perform(cue, graphics);
}
