#include <NPC/NpcBase.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <Map/Map.hpp>
#include <Map/MapData.hpp>
#include <NPC/NpcInitData.hpp>
#include <Player/MarioAccess.hpp>
#include <Camera/cameralib.hpp>

void TBaseNPC::initNpcObjCollision_(const TNpcInitInfo* init_info)
{
	u32 hitFilter     = HIT_CATEGORY_NPC;
	u16 maxCollisions = 2;
	switch (mActorType) {
	case ACTOR_TYPE_NPC_MONTE_ME:
	case ACTOR_TYPE_NPC_SUNFLOWER_L:
	case ACTOR_TYPE_NPC_SUNFLOWER_S:
	case ACTOR_TYPE_NPC_BOARD:
		maxCollisions = 0;
		hitFilter     = 0;
		break;
	}

	initHitActor(getActorType(), maxCollisions, hitFilter,
	             init_info->mAttackRadius * mScaling.x,
	             init_info->mAttackHeight * mScaling.y,
	             init_info->mDamageRadius * mScaling.x,
	             init_info->mDamageHeight * mScaling.y);
	offHitFilter(HIT_FILTER_NO_COLLISION);
	if (maxCollisions == 0)
		onHitFilter(HIT_FILTER_NO_ATTACK);
}

void TBaseNPC::execNpcObjCollision_()
{
	for (int i = 0; i < mColCount; ++i) {
		bool pushOther;

		if (isNerveWalk()) {
			pushOther = false;
		} else {
			if (!mCollisions[i]->isHitCategory(HIT_CATEGORY_NPC))
				continue;

			if (!((TBaseNPC*)mCollisions[i])->isNerveWalk())
				continue;

			pushOther = true;
		}

		JGeometry::TVec3<f32> push(mPosition.x - mCollisions[i]->mPosition.x,
		                           0.0f,
		                           mPosition.z - mCollisions[i]->mPosition.z);

		if (pushOther)
			push.negate();

		if (push.squared() <= JGeometry::TUtil<f32>::epsilon()) {
			if (ABS(mPosition.y - mCollisions[i]->mPosition.y) < 0.001f) {
				push.set(1.0f, 10.0f, 0.0f);
			} else {
				push.set(0.0f, mPosition.y - mCollisions[i]->mPosition.y, 0.0f);
			}
		} else {
			f32 overlap
			    = ABS(getAttackRadius() + mCollisions[i]->getDamageRadius()
			          - MsVECMag2(&push));

			if (overlap < 0.001f)
				overlap = 0.001f;

			push.setLength(overlap);
		}

		if (pushOther) {
			mCollisions[i]->mPosition += push;
		} else {
			mPositionDelta += push;
		}
	}
}

void TBaseNPC::setVariableDamageRadius_()
{
	f32 baseRadius
	    = SMSGetNpcInitData(mActorType - ACTOR_TYPE_NPC_MONTE_M)->mDamageRadius
	      * mScaling.x;
	f32 radius = baseRadius;
	if (isBeTrampledNpc() && !SMS_IsMarioTouchGround4cm()) {
		const JGeometry::TVec3<f32>& marioPos = SMS_GetMarioPos();
		if (marioPos.y > mPosition.y) {
			JGeometry::TVec3<f32> diff;
			diff.sub(marioPos, mPosition);
			JGeometry::TVec3<f32> diffXZ(diff.x, 0.0f, diff.z);
			if (diffXZ.squared() < CLBSquared(baseRadius * 3.0f))
				radius = mIndividualParams->mSLDamageRadiusSmall.get();
		}
	}

	mDamageRadius = radius;
	calcEntryRadius();
}

void TBaseNPC::bind()
{
	JGeometry::TVec3<f32> nextPos = mPosition;
	nextPos += mPositionDelta;
	nextPos += mVelocity;

	mVelocity.y -= getGravityY();

	if (mVelocity.y < mVelocityMinY)
		mVelocity.y = mVelocityMinY;

	mGroundHeight = gpMap->checkGroundIgnoreWaterSurface(
	    nextPos.x, nextPos.y + mHeadHeight, nextPos.z, &mGroundPlane);
	mGroundHeight += 1.0f;

	if (nextPos.y <= mGroundHeight + 0.05f) {
		const TBGCheckData* ground = getGroundPlane();
		if (ground && ground->isLegal()) {
			offLiveFlag(LIVE_FLAG_AIRBORNE);
			mVelocity.set(0.0f, 0.0f, 0.0f);
			nextPos.y = mGroundHeight;
		}

		// Probably fake, but better than void cast.
		// Matches marioL size for TBaseNPC::bind
		if (!getGroundPlane() || getGroundPlane()->isIllegalData()) {
			JUT_REPORT_MSG("%s (%f, %f, %f)", getName(), mPosition.x,
			               mPosition.y, mPosition.z);
		}
	} else {
		onLiveFlag(LIVE_FLAG_AIRBORNE);
	}

	if (checkLiveFlag(LIVE_FLAG_ENABLE_WALL_COLLISION)) {
		gpMap->isTouchedOneWallAndMoveXZ(&nextPos.x, nextPos.y + mHeadHeight,
		                                 &nextPos.z, 150.0f);
	}

	setPositionDelta(nextPos - mPosition);
}
