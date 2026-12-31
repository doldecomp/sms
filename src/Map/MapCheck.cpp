#include <Map/MapCollisionData.hpp>
#include <Map/MapCollisionPlane.hpp>
#include <Map/MapData.hpp>
#include <MarioUtil/MathUtil.hpp>

// rogue includes needed for matching sinit & bss
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>

// fabricated
// Cross product of (x, y) -> (x1, y1) and (x1, y1) -> (x2, y2). The sign tells
// which side of the edge the point is on.
static inline f32 edgeCross(f32 x, f32 y, f32 x1, f32 y1, f32 x2, f32 y2)
{
	return (y1 - y) * (x2 - x1) - (x1 - x) * (y2 - y1);
}

// fabricated, either this or have to use gotos
inline static bool checkWall(const TBGCheckData* data,
                             TBGWallCheckRecord* record)
{
	f32 radius = record->getRadius();

	u32 flags = record->getFlags();

	if ((flags & TBGWallCheckRecord::IGNORE_WATER_THROUGH)
	    && data->isWaterThrough())
		return false;

	if ((flags & TBGWallCheckRecord::IGNORE_WATER_SURFACE)
	    && data->isWaterSurface())
		return false;

	f32 cz = record->getCenter().z;

	f32 d = data->getPlaneDistance();

	f32 signedDist = d
	                 + (record->getCenter().x * data->getNormal().x
	                    + record->getCenter().y * data->getNormal().y
	                    + cz * data->getNormal().z);

	if (signedDist < -radius || radius < signedDist)
		return false;

	// The triangle is projected along the dominant axis of its normal, so the
	// horizontal coordinate is either -z or x.
	f32 x, x1, x2, x3;
	f32 y1 = data->getPoint1().y;
	f32 y2 = data->getPoint2().y;
	f32 y3 = data->getPoint3().y;

	if (data->checkFlag(BG_CHECK_FLAG_X_FACING)) {
		if (data->getNormal().x > 0.0f) {
			x  = -cz;
			x1 = -data->getPoint1().z;
			x2 = -data->getPoint2().z;
			x3 = -data->getPoint3().z;

			if (edgeCross(x, record->getCenter().y, x1, y1, x2, y2) > 1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x2, y2, x3, y3) > 1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x3, y3, x1, y1) > 1.0f)
				return false;
		} else {
			x  = -cz;
			x1 = -data->getPoint1().z;
			x2 = -data->getPoint2().z;
			x3 = -data->getPoint3().z;

			if (edgeCross(x, record->getCenter().y, x1, y1, x2, y2) < -1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x2, y2, x3, y3) < -1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x3, y3, x1, y1) < -1.0f)
				return false;
		}
	} else {
		if (data->getNormal().z > 0.0f) {
			x  = record->getCenter().x;
			x1 = data->getPoint1().x;
			x2 = data->getPoint2().x;
			x3 = data->getPoint3().x;

			if (edgeCross(x, record->getCenter().y, x1, y1, x2, y2) > 1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x2, y2, x3, y3) > 1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x3, y3, x1, y1) > 1.0f)
				return false;
		} else {
			x  = record->getCenter().x;
			x1 = data->getPoint1().x;
			x2 = data->getPoint2().x;
			x3 = data->getPoint3().x;

			if (edgeCross(x, record->getCenter().y, x1, y1, x2, y2) < -1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x2, y2, x3, y3) < -1.0f)
				return false;

			if (edgeCross(x, record->getCenter().y, x3, y3, x1, y1) < -1.0f)
				return false;
		}
	}

	if (!(flags & TBGWallCheckRecord::DONT_MOVE_XZ)) {
		f32 push = radius - signedDist;
		record->mCenter.x += push * data->getNormal().x;
		record->mCenter.z += push * data->getNormal().z;
	}

	return true;
}

int TMapCollisionData::checkWallList(const TBGCheckList* param_1,
                                     TBGWallCheckRecord* param_2)
{
	if (!param_1)
		return 0;

	TBGCheckData* data;
	f32 y   = param_2->getCenter().y;
	int num = 0;
	while (param_1) {
		f32 minY = param_1->mData->mMinY;
		data     = param_1->mData;
		param_1  = param_1->getNext();

		if (minY > y)
			continue;

		if (data->mMaxY < y)
			return num;

		if (!checkWall(data, param_2))
			continue;

		++num;
		param_2->mResultWalls[param_2->getResultWallsNum()] = data;
		++param_2->mResultWallsNum;
		if (param_2->getResultWallsNum() >= param_2->getMaxResults())
			return num;
	}

	return num;
}

int TMapCollisionData::checkWalls(TBGWallCheckRecord* record) const
{
	record->mResultWallsNum = 0;
	if (record->getCenter().x < -mGridExtentX
	    || mGridExtentX <= record->getCenter().x
	    || record->getCenter().z < -mGridExtentY
	    || mGridExtentY <= record->getCenter().z)
		return 0;

	int gridX = worldToGridX(record->getCenter().x);
	int gridZ = worldToGridZ(record->getCenter().z);

	int num = checkWallList(
	    getMoveCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_WALL].getNext(),
	    record);
	if (num >= record->getMaxResults())
		return num;

	num += checkWallList(
	    getStaticCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_WALL].getNext(),
	    record);
	return num;
}

f32 TMapCollisionData::checkRoofList(f32 x, f32 y, f32 z, u8 param_4,
                                     const TBGCheckList* head,
                                     const TBGCheckData** result)
{
	const TBGCheckData* data;
	while (head) {
		data = head->getData();
		head = head->getNext();

		if ((param_4 & IGNORE_WATER_THROUGH) && data->isWaterThrough())
			continue;

		f32 x1 = data->getPoint1().x;
		f32 z1 = data->getPoint1().z;

		if ((z1 - z) * (data->mPoint2.x - x1)
		        - (x1 - x) * (data->mPoint2.z - z1)
		    > 1.0f)
			continue;

		if ((data->mPoint2.z - z) * (data->mPoint3.x - data->mPoint2.x)
		        - (data->mPoint2.x - x) * (data->mPoint3.z - data->mPoint2.z)
		    > 1.0f)
			continue;

		if ((data->mPoint3.z - z) * (x1 - data->mPoint3.x)
		        - (data->mPoint3.x - x) * (z1 - data->mPoint3.z)
		    > 1.0f)
			continue;

		f32 tmp = (x * data->mNormal.x) + (z * data->mNormal.z)
		          + data->mPlaneDistance;
		f32 dVar10 = -tmp / data->mNormal.y;

		if (!(y - (dVar10 - -78.0f) > 0.0f)) {
			*result = data;
			return dVar10;
		}
	}

	*result = &mIllegalCheckData;
	return 9999999.0f;
}

f32 TMapCollisionData::checkRoof(f32 x, f32 y, f32 z, u8 flags,
                                 const TBGCheckData** result) const
{
	if (x < -mGridExtentX || mGridExtentX <= x || z < -mGridExtentY
	    || mGridExtentY <= z) {
		*result = &mIllegalCheckData;
		return 9999999.0f;
	}

	int gridX = worldToGridX(x);
	int gridZ = worldToGridZ(z);

	const TBGCheckData* local_4c;
	f32 dVar5 = checkRoofList(
	    x, y, z, flags,
	    getMoveCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_ROOF].getNext(),
	    &local_4c);

	const TBGCheckData* local_50;
	f32 dVar6 = checkRoofList(
	    x, y, z, flags,
	    getStaticCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_ROOF].getNext(),
	    &local_50);

	if (dVar5 < dVar6) {
		*result = local_4c;
		return dVar5;
	} else {
		*result = local_50;
		return dVar6;
	}
}

f32 TMapCollisionData::checkGroundList(f32 x, f32 y, f32 z, u8 flags,
                                       const TBGCheckList* head,
                                       const TBGCheckData** result)
{
	while (head) {
		const TBGCheckData* data = head->getData();
		head                     = head->getNext();

		if (data->mMinY > y)
			continue;

		if ((flags & IGNORE_WATER_THROUGH) && data->isWaterThrough())
			continue;

		if ((flags & IGNORE_WATER_SURFACE) && data->isWaterSurface())
			continue;

		f32 x1 = data->getPoint1().x;
		f32 z1 = data->getPoint1().z;

		if ((z1 - z) * (data->mPoint2.x - x1)
		        - (x1 - x) * (data->mPoint2.z - z1)
		    < -1.0f)
			continue;

		if ((data->mPoint2.z - z) * (data->mPoint3.x - data->mPoint2.x)
		        - (data->mPoint2.x - x) * (data->mPoint3.z - data->mPoint2.z)
		    < -1.0f)
			continue;

		if ((data->mPoint3.z - z) * (x1 - data->mPoint3.x)
		        - (data->mPoint3.x - x) * (z1 - data->mPoint3.z)
		    < -1.0f)
			continue;

		f32 tmp
		    = x * data->mNormal.x + z * data->mNormal.z + data->mPlaneDistance;
		f32 dVar10 = -tmp / data->mNormal.y;

		if (!(y - (dVar10 + -78.0f) < 0.0f)) {
			*result = data;
			return dVar10;
		}
	}

	*result = &mIllegalCheckData;
	return -32767.0f;
}

f32 TMapCollisionData::checkGround(f32 x, f32 y, f32 z, u8 flags,
                                   const TBGCheckData** result) const
{
	if (x < -mGridExtentX || mGridExtentX <= x || z < -mGridExtentY
	    || mGridExtentY <= z) {
		*result = &mIllegalCheckData;
		return -32767.0f;
	}

	int gridX = worldToGridX(x);
	int gridZ = worldToGridZ(z);

	const TBGCheckData* local_60;
	f32 dVar5 = checkGroundList(
	    x, y, z, flags,
	    getMoveCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_GROUND].getNext(),
	    &local_60);

	const TBGCheckData* local_64;
	f32 dVar6 = checkGroundList(
	    x, y, z, flags,
	    getStaticCheckList(gridX, gridZ).unk0[BG_PLANE_TYPE_GROUND].getNext(),
	    &local_64);

	if (mGroundPlane != nullptr) {
		const TBGCheckData* local_68;
		f32 dVar7 = mGroundPlane->checkPlaneGround(x, y, z, &local_68);
		if (dVar7 > dVar6) {
			local_64 = local_68;
			dVar6    = dVar7;
		}
	}

	if (dVar5 > dVar6) {
		*result = local_60;
		return dVar5;
	} else {
		*result = local_64;
		return dVar6;
	}
}

static bool bgIntersectLine(const TBGCheckData* data,
                            const JGeometry::TVec3<f32>& start,
                            const JGeometry::TVec3<f32>& end, bool front_only,
                            JGeometry::TVec3<f32>* hit_pos)
{
	if (!data)
		return false;

	if (data->isMarioThrough())
		return false;

	JGeometry::TVec3<f32> normal = data->getNormal();
	JGeometry::TVec3<f32> dir    = end;
	dir -= start;

	f32 nDotDir = normal.dot(dir);
	if (front_only && nDotDir >= 0.0f)
		return false;

	if (fabsf(nDotDir) < 0.00001f)
		return false;

	f32 planeDist = -(data->getPlaneDistance() + normal.dot(start)) / nDotDir;

	if (planeDist < 0.0f)
		return false;

	if (1.0f < planeDist)
		return false;

	dir *= planeDist;

	JGeometry::TVec3<f32> hit = start + dir;

	JGeometry::TVec3<f32> a;
	a.set(data->getPoint1());
	JGeometry::TVec3<f32> b;
	b.set(data->getPoint2());
	JGeometry::TVec3<f32> c;
	c.set(data->getPoint3());
	a -= hit;
	b -= hit;
	c -= hit;

	f32 angleSum = 0.0f;

	angleSum += fabsf(MsAngleBetween(a, b));
	angleSum += fabsf(MsAngleBetween(b, c));
	angleSum += fabsf(MsAngleBetween(c, a));

	if (fabsf(6.2831855f - angleSum) > 0.001f)
		return false;

	if (hit_pos)
		*hit_pos = hit;

	return true;
}

static const TBGCheckData* intersectLineList(const TBGCheckList* head,
                                             const JGeometry::TVec3<f32>& start,
                                             const JGeometry::TVec3<f32>& end,
                                             bool front_only,
                                             JGeometry::TVec3<f32>* hit_pos)
{
	while (head) {
		const TBGCheckData* data = head->getData();
		head                     = head->getNext();

		if (bgIntersectLine(data, start, end, front_only, hit_pos))
			return data;
	}

	return nullptr;
}

static inline f32 crossFrom(const JGeometry::TVec2<f32>& origin,
                            const JGeometry::TVec2<f32>& p,
                            const JGeometry::TVec2<f32>& q)
{
	JGeometry::TVec2<f32> dp = p;
	JGeometry::TVec2<f32> dq = q;
	dp -= origin;
	dq -= origin;
	return dp.cross(dq);
}

static bool LineInLineXZ(const JGeometry::TVec2<f32>& a0,
                         const JGeometry::TVec2<f32>& a1,
                         const JGeometry::TVec2<f32>& b0,
                         const JGeometry::TVec2<f32>& b1)
{
	f32 side = crossFrom(a0, a1, b0) * crossFrom(a0, a1, b1);
	if (side <= 0.0f) {
		side = crossFrom(b0, b1, a0) * crossFrom(b0, b1, a1);
		if (side <= 0.0f)
			return true;
	}

	return false;
}

const TBGCheckData* TMapCollisionData::intersectLine(
    const JGeometry::TVec3<f32>& start, const JGeometry::TVec3<f32>& end,
    bool front_only, JGeometry::TVec3<f32>* hit_pos) const
{
	int gridX;
	int gridZ;
	int minXi = start.x;
	int minZi = start.z;
	int maxXi = end.x;
	int maxZi = end.z;
	if (minXi > maxXi) {
		int tmp = minXi;
		minXi   = maxXi;
		maxXi   = tmp;
	}

	if (minZi > maxZi) {
		int tmp = minZi;
		minZi   = maxZi;
		maxZi   = tmp;
	}

	int minGridX = worldToGridX(minXi);
	int minGridZ = worldToGridZ(minZi);
	int maxGridX = worldToGridX(maxXi);
	int maxGridZ = worldToGridZ(maxZi);

	JGeometry::TVec2<f32> startXZ;
	startXZ.x = start.x;
	startXZ.y = start.z;
	JGeometry::TVec2<f32> endXZ;
	endXZ.x = end.x;
	endXZ.y = end.z;

	for (gridZ = minGridZ; gridZ <= maxGridZ; ++gridZ) {
		for (gridX = minGridX; gridX <= maxGridX; ++gridX) {
			if (gridX != minGridX || gridZ != minGridZ) {
				JGeometry::TVec2<f32> corners[4];
				corners[0].set(gridToWorldX(gridX), gridToWorldZ(gridZ));
				corners[1].set(gridToWorldX(gridX + 1), gridToWorldZ(gridZ));
				corners[2].set(gridToWorldX(gridX), gridToWorldZ(gridZ + 1));
				corners[3].set(gridToWorldX(gridX + 1),
				               gridToWorldZ(gridZ + 1));

				if (!LineInLineXZ(startXZ, endXZ, corners[0], corners[1])
				    && !LineInLineXZ(startXZ, endXZ, corners[0], corners[2])
				    && !LineInLineXZ(startXZ, endXZ, corners[1], corners[3])
				    && !LineInLineXZ(startXZ, endXZ, corners[2], corners[3]))
					continue;
			}

			const TBGCheckData* hit
			    = intersectLineList(getStaticCheckList(gridX, gridZ)
			                            .unk0[BG_PLANE_TYPE_GROUND]
			                            .getNext(),
			                        start, end, front_only, hit_pos);
			if (hit)
				return hit;

			hit = intersectLineList(getStaticCheckList(gridX, gridZ)
			                            .unk0[BG_PLANE_TYPE_WALL]
			                            .getNext(),
			                        start, end, front_only, hit_pos);
			if (hit)
				return hit;

			hit = intersectLineList(getStaticCheckList(gridX, gridZ)
			                            .unk0[BG_PLANE_TYPE_ROOF]
			                            .getNext(),
			                        start, end, front_only, hit_pos);
			if (hit)
				return hit;
		}
	}

	return nullptr;
}
