#include <Enemy/Walker.hpp>
#include <Enemy/Spider.hpp>
#include <Enemy/Enemy.hpp>
#include <Map/MapCollisionData.hpp>
#include <Map/Map.hpp>
#include <Strategic/LiveActor.hpp>
#include <Map/MapData.hpp>
#include <M3DUtil/MActorAnm.hpp>

static f32 calcFarthestVertex(const TBGCheckData* param_1,
                              const JGeometry::TVec3<f32>& param_2,
                              const JGeometry::TVec3<f32>& param_3)
{
	JGeometry::TVec3<f32> diffs[3];
	f32 dx1 = param_1->getPoint1().x - param_2.x;
	f32 dz1 = param_1->getPoint1().z - param_2.z;
	diffs[0].set(dx1, 0.0f, dz1);
	f32 dx2 = param_1->getPoint2().x - param_2.x;
	f32 dz2 = param_1->getPoint2().z - param_2.z;
	diffs[1].set(dx2, 0.0f, dz2);
	f32 dx3 = param_1->getPoint3().x - param_2.x;
	f32 dz3 = param_1->getPoint3().z - param_2.z;
	diffs[2].set(dx3, 0.0f, dz3);

	int bVar8 = 1;
	f32 f7    = 0.0;
	for (int i = 0; i < 3; ++i) {
		if (diffs[i].dot(param_3) > 0.0f) {
			if (bVar8) {
				bVar8 = false;
				f7    = diffs[i].squared();
			} else {
				f32 distSq = diffs[i].squared();
				if (f7 < distSq)
					f7 = distSq;
			}
		}
	}

	if (bVar8) {
		f7 = 0.0;
	} else {
		// TODO: yet another copy of the standard sqrt
		// but without the newton iterations...
		volatile f32 tmp = f7 * __frsqrte(f7);
		f7               = tmp;
	}
	return f7;
}

TWalker::TWalker()
    : unk4(4)
    , unk14(0)
    , unk18(1.0f)
    , unk1C(0)
    , unk20(0)
    , unk24(0)
    , unk28(0)
    , mSpider(0)
    , unk30(1)
{
	reset();
}

TWalker::~TWalker() { }

void TWalker::reset()
{
	unk14 = 0;
	unk1C = 0;
	unk20 = 30;
	unk24 = 0;
	unk4.clear();
}

void TWalker::bind(TLiveActor* param_1)
{
	if (unk28 == 1 && mSpider != nullptr) {
		mSpider->bind(param_1);
		return;
	}

	TSpineEnemy* enemy = (TSpineEnemy*)param_1;

	JGeometry::TVec3<f32> lv       = enemy->mPositionDelta;
	JGeometry::TVec3<f32> local_30 = enemy->mPosition;
	local_30 += lv;
	unk1C = 0;
	if (enemy->isAirborne()) {
		JGeometry::TVec3<f32> local_3c = enemy->getVelocity();
		local_30 += local_3c;
		local_3c.y -= enemy->getGravityY();
		if (local_3c.y < TLiveActor::mVelocityMinY)
			local_3c.y = TLiveActor::mVelocityMinY;
		enemy->setVelocity(local_3c);
	}
	if (unk30 != 0 || enemy->getVelocity().y < 0.0f) {
		f32 fVar1;
		const TBGCheckData* local_40;

		if (enemy->checkLiveFlag(LIVE_FLAG_IGNORE_WATER_IN_GROUND_CHECKS)) {
			fVar1 = gpMap->checkGroundIgnoreWaterSurface(
			    local_30.x, local_30.y + enemy->getHeadHeight(), local_30.z,
			    &local_40);
		} else {
			fVar1 = gpMap->checkGround(local_30.x,
			                           local_30.y + enemy->getHeadHeight(),
			                           local_30.z, &local_40);
		}
		fVar1 += 1.0f;

		if (unk30 == 2 && enemy->mPosition.y - local_30.y > 0.0f
		    && !local_40->isIllegalData()) {
			if (!local_40->isEnemyThrough()) {
				f32 dVar16;
				const TBGCheckData* local_44;
				if (enemy->checkLiveFlag(
				        LIVE_FLAG_IGNORE_WATER_IN_GROUND_CHECKS)) {
					dVar16 = gpMap->checkGroundIgnoreWaterSurface(
					    local_30.x, enemy->mPosition.y + enemy->getHeadHeight(),
					    local_30.z, &local_44);
				} else {
					dVar16 = gpMap->checkGround(
					    local_30.x, enemy->mPosition.y + enemy->getHeadHeight(),
					    local_30.z, &local_44);
				}
				dVar16 += 1.0f;
				if (dVar16 > fVar1) {
					local_40 = local_44;
					fVar1    = dVar16;
				}
			}
		}

		if (local_40->isIllegalData()) {
			if (unk20 <= 0) {
				enemy->kill();
				return;
			}

			local_30.y = enemy->mPosition.y;
			fVar1      = local_30.y;
			unk20 -= 1;
		} else {
			unk20 = 30;
		}

		if (local_30.y <= fVar1 + 0.05f && !local_40->isIllegalData()
		    && !local_40->isEnemyThrough()) {
			local_30.y       = fVar1;
			enemy->mVelocity = JGeometry::TVec3<f32>(0.0f, 0.0f, 0.0f);
			enemy->offLiveFlag(LIVE_FLAG_AIRBORNE);
			enemy->offLiveFlag(TSpineEnemy::LIVE_FLAG_JUMPING);
		} else {
			enemy->onLiveFlag(LIVE_FLAG_AIRBORNE);
		}

		enemy->mGroundHeight = fVar1;
		enemy->mGroundPlane  = local_40;
	}

	f32 f31 = local_30.y;
	TBGWallCheckRecord local_70(local_30.x, local_30.y + enemy->getHeadHeight(),
	                            local_30.z, enemy->getWallRadius(), 4, 0);

	if (!gpMap->isTouchedWallsAndMoveXZ(&local_70)) {
		unk4.clear();
		unk14         = 0;
		unk24         = 0;
		enemy->unk138 = nullptr;
	} else {
		const TBGCheckData* pTVar14 = nullptr;
		for (int i = 0; i < local_70.getResultWallsNum(); ++i)
			if (!unk4.contain(local_70.getResultWall(i))) {
				pTVar14 = local_70.getResultWall(i);
				break;
			}
		if (pTVar14 == nullptr) {
			unk24 += 1;
		} else {
			enemy->unk138 = pTVar14;
			if (!enemy->isAirborne() && pTVar14->getMaxY() - f31 <= unk18
			    && pTVar14->isPool()) {
				unk1C = 1;
			}

			unk4.push(pTVar14);

			JGeometry::TVec3<f32> normal = pTVar14->getNormal();
			JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
			JGeometry::TVec3<f32> local_94;
			local_94.cross3(normal, up);
			local_94.y = 0.0f;
			local_94.normalize();
			if (unk14 == 0) {
				JGeometry::TVec3<f32> local_a0 = lv;
				local_a0.y                     = 0.0f;
				if (local_a0.dot(local_94) > 0.0f) {
					unk14 = 2;
				} else {
					local_94.negate();
					unk14 = 1;
				}

				f32 dVar18
				    = calcFarthestVertex(pTVar14, enemy->mPosition, local_94);
				local_a0
				    = enemy->mPosition
				      + local_94 * (enemy->getWallRadius() * 2.0f + dVar18);

				if (gpMap->isTouchedOneWallAndMoveXZ(
				        &local_a0.x, local_a0.y + enemy->getHeadHeight(),
				        &local_a0.z, enemy->getWallRadius())) {
					JGeometry::TVec3<f32> local_ac = local_94;
					local_ac.negate();

					f32 dVar18 = calcFarthestVertex(pTVar14, enemy->mPosition,
					                                local_ac);

					local_a0
					    = enemy->mPosition
					      + local_ac * (enemy->getWallRadius() * 2.0f + dVar18);

					if (!gpMap->isTouchedOneWallAndMoveXZ(
					        &local_a0.x, local_a0.y + enemy->getHeadHeight(),
					        &local_a0.z, enemy->getWallRadius())) {
						local_94.negate();
					}
				}
			} else if (unk14 == 1) {
				local_94.negate();
			}

			f32 dVar18
			    = calcFarthestVertex(pTVar14, enemy->mPosition, local_94);
			f32 fVar4 = (enemy->getWallRadius()) * 2.0f + dVar18;

			if (enemy->mGoalPath.size() == 0) {
				enemy->pushGoalPathNode(enemy->mPosition
				                        - normal * enemy->getWallRadius()
				                        + local_94 * fVar4);
			} else {
				enemy->mCurrentTarget = TPathNode(
				    enemy->mPosition - normal * enemy->getWallRadius()
				    + local_94 * fVar4);
			}
		}
	}

	local_30.x            = local_70.getCenter().x;
	local_30.z            = local_70.getCenter().z;
	enemy->mPositionDelta = local_30 - enemy->mPosition;
}

void TWalker::setMode(int mode)
{
	unk28 = mode;
	if (unk28 == 1 && mSpider == nullptr)
		mSpider = new TSpider;
}
