#include <dolphin/types.h>
#include <Camera/cameralib.hpp>
#include <JSystem/JMath.hpp>
#include <MarioUtil/MathUtil.hpp>

const JGeometry::TVec3<f32> CLBConstUpVec(0.0f, 1.0f, 0.0f);

static const f32 SHORTANGLE_TO_DEGREES = 0.005493164f; // 360/65536
static const f32 DEGREES_TO_RADIANS    = 0.017453294f; // pi/180

void CLBCalc2DFPos(JGeometry::TVec2<f32>* out_ndc_pos, const f32 (*proj_mtx)[4],
                   const f32 (*view_mtx)[4], const Vec& world_pos,
                   u32* out_depth, bool disable_z_clip)
{
	Vec camSpacePos;

	MTXMultVec((MtxPtr)view_mtx, (Vec*)&world_pos, &camSpacePos);

	if (camSpacePos.z == 0.0f) {
		out_ndc_pos->x = out_ndc_pos->y = 10000.0f;
		return;
	}

	JGeometry::TVec4<f32> clipSpacePos;
	clipSpacePos.w = -camSpacePos.z;

	f32 perspectiveFactor = 1.0f / clipSpacePos.w;

	clipSpacePos.z = proj_mtx[2][2] * camSpacePos.z + proj_mtx[2][3];
	clipSpacePos.z *= perspectiveFactor;
	if (!disable_z_clip && (clipSpacePos.z > 0.0f || clipSpacePos.z < -1.0f)) {
		out_ndc_pos->x = out_ndc_pos->y = 10000.0f;
		return;
	}

	clipSpacePos.x
	    = proj_mtx[0][0] * camSpacePos.x + proj_mtx[0][2] * camSpacePos.z;
	clipSpacePos.y
	    = proj_mtx[1][1] * camSpacePos.y + proj_mtx[1][2] * camSpacePos.z;
	out_ndc_pos->x = clipSpacePos.x * perspectiveFactor;
	out_ndc_pos->y = clipSpacePos.y * perspectiveFactor;

	if (out_depth != nullptr)
		*out_depth
		    = CLBLinearInbetween<u32>(0, 0xffffff, clipSpacePos.z + 1.0f);
}

BOOL CLBChaseAngleDecrease(s16* value, s16 desired, s16 ratio)
{
	if (ratio == 0) {
		*value = desired;
	} else {
		s16 newValue = *value - desired;
		newValue -= newValue / ratio;
		newValue += desired;
		if (newValue == *value)
			return false;

		*value = newValue;
	}

	if (*value == desired)
		return false;

	return true;
}

BOOL CLBChaseDecrease(f32* value, f32 desired, f32 ratio, f32 threshold)
{
	if (ratio > 1.0f)
		ratio = 1.0f;

	*value += ratio * (desired - *value);

	// You'd think this would just be
	// "return ABS(*dstValue - targetValue) > ABS(threshold);"
	// but this gives an exact match
	if (ABS(*value - desired) <= ABS(threshold))
		return false;

	return true;
}

BOOL CLBChaseSpecialDecrease(f32* value, f32 desired, f32 ratio, f32 speed)
{
	if (ratio > 1.0f)
		ratio = 1.0f;

	f32 actualSpeed = ratio * (desired - *value);

	if (CLBAbs(actualSpeed) < CLBAbs(speed))
		actualSpeed = speed;

	return CLBChaseGeneralConstantSpecifySpeed(value, desired, actualSpeed);
}

void CLBCrossToPolar(const Vec& origin, const Vec& in, f32* out_radius,
                     s16* out_pitch, s16* out_yaw)
{
	f32 dx = in.x - origin.x;
	f32 dy = in.y - origin.y;
	f32 dz = in.z - origin.z;

	*out_radius = MsSqrtf(dx * dx + dy * dy + dz * dz);

	*out_pitch = matan(MsSqrtf(dx * dx + dz * dz), dy);
	*out_yaw   = matan(dz, dx);
}

void CLBPolarToCross(const Vec& origin, Vec* out, f32 radius, s16 vAngle,
                     s16 hAngle)
{
	out->x = origin.x + radius * JMASCos(vAngle) * JMASSin(hAngle);
	out->y = origin.y + radius * JMASSin(vAngle);
	out->z = origin.z + radius * JMASCos(vAngle) * JMASCos(hAngle);
}

void CLBRevisionLookatByAngleX(s16 vAngleMin, s16 vAngleMax, const Vec& origin,
                               Vec* inOut)
{
	f32 radius;
	s16 vAngle;
	s16 hAngle;

	CLBCrossToPolar(origin, *inOut, &radius, &vAngle, &hAngle);
	vAngle = MsClamp(vAngle, vAngleMin, vAngleMax);
	CLBPolarToCross(origin, inOut, radius, vAngle, hAngle);
}

void CLBRotatePosAndUp(s16 pitch_angle, s16 yaw_angle,
                       const JGeometry::TVec3<f32>& pitch_axis,
                       const JGeometry::TVec3<f32>& yaw_axis,
                       const JGeometry::TVec3<f32>& pivot,
                       JGeometry::TVec3<f32>* in_out_pos,
                       JGeometry::TVec3<f32>* in_out_up)
{
	f32 pitch = pitch_angle * SHORTANGLE_TO_DEGREES * DEGREES_TO_RADIANS;
	f32 yaw   = yaw_angle * SHORTANGLE_TO_DEGREES * DEGREES_TO_RADIANS;

	JGeometry::TVec3<f32> relativePos = *in_out_pos - pivot;
	RotateAboutAxis(pitch_axis, -pitch, &relativePos);
	*in_out_pos = pivot + relativePos;
	RotateAboutAxis(pitch_axis, -pitch, in_out_up);

	relativePos = *in_out_pos - pivot;
	RotateAboutAxis(yaw_axis, -yaw, &relativePos);
	*in_out_pos = pivot + relativePos;
	RotateAboutAxis(yaw_axis, -yaw, in_out_up);
}

// fabricated
static inline void rotateX(Vec& vec, s16 angle)
{
	f32 y = vec.y;
	vec.y = y * JMASCos(angle) - vec.z * JMASSin(angle);
	vec.z = y * JMASSin(angle) + vec.z * JMASCos(angle);
}

// fabricated
static inline void rotateY(JGeometry::TVec3<f32>& vec, s16 angle)
{
	f32 x = vec.x;
	vec.x = x * JMASCos(angle) + vec.z * JMASSin(angle);
	vec.z = -x * JMASSin(angle) + vec.z * JMASCos(angle);
}

// fabricated
static inline void rotateZ(Vec& vec, f32 degrees)
{
	s16 angle = CLBDegToShortAngle(degrees);
	f32 c     = JMASCos(angle);
	f32 s     = JMASSin(angle);
	f32 ys    = vec.y * s;
	vec.y     = vec.x * s + vec.y * c;
	vec.x     = vec.x * c - ys;
}

bool CLBIsPointInCube(const Vec& param_1, const Vec& param_2,
                      const Vec& param_3, const Vec& param_4)
{
	Vec offset;
	offset.x = param_1.x - param_2.x;
	offset.y = param_1.y - param_2.y;
	offset.z = param_1.z - param_2.z;

	bool result = false;

	if (param_3.y != 0.0f || param_3.x != 0.0f || param_3.z != 0.0f) {
		if (param_3.z != 0.0f)
			rotateZ(offset, -param_3.z);
		if (param_3.y != 0.0f)
			CLBRotateVecY(offset, CLBDegToShortAngle(-param_3.y));
		if (param_3.x != 0.0f)
			rotateX(offset, CLBDegToShortAngle(-param_3.x));
	}

	if ((-param_4.x * 0.5f < offset.x && offset.x < param_4.x * 0.5f)
	    && (0.0f < offset.y && offset.y < param_4.y)
	    && (-param_4.z * 0.5f < offset.z && offset.z < param_4.z * 0.5f)) {
		result = true;
	}

	return result;
}

void CLBCalcPointInCubeRatio(const Vec& param_1, const Vec& param_2,
                             const Vec& param_3, const Vec& param_4,
                             f32* param_5, f32* param_6, f32* param_7)
{
	Vec offset;
	offset.x = param_1.x - param_2.x;
	offset.y = param_1.y - param_2.y;
	offset.z = param_1.z - param_2.z;

	if (param_3.z != 0.0f)
		rotateZ(offset, -param_3.z);
	if (param_3.y != 0.0f)
		CLBRotateVecY(offset, CLBDegToShortAngle(-param_3.y));
	if (param_3.x != 0.0f)
		rotateX(offset, CLBDegToShortAngle(-param_3.x));

	if (param_5 != nullptr) {
		*param_5 = CLBCalcRatio(-param_4.x * 0.5f, param_4.x * 0.5f, offset.x);
	}

	if (param_6 != nullptr) {
		*param_6 = CLBCalcRatio(0.0f, param_4.y, offset.y);
	}

	if (param_7 != nullptr) {
		*param_7 = CLBCalcRatio(-param_4.z * 0.5f, param_4.z * 0.5f, offset.z);
	}
}

void CLBCalcRotateZXYTranslateMatrix(MtxPtr mtx, const Vec& rotate,
                                     const Vec& translate)
{
	s16 sAngleX = CLBDegToShortAngle(rotate.x);
	s16 sAngleY = CLBDegToShortAngle(rotate.y);
	s16 sAngleZ = CLBDegToShortAngle(rotate.z);

	f32 sinX = JMASSin(sAngleX);
	f32 cosX = JMASCos(sAngleX);
	f32 sinY = JMASSin(sAngleY);
	f32 cosY = JMASCos(sAngleY);
	f32 sinZ = JMASSin(sAngleZ);
	f32 cosZ = JMASCos(sAngleZ);

	mtx[0][0] = cosY * cosZ + sinY * sinX * sinZ;
	mtx[0][1] = -sinZ * cosY + cosZ * sinY * sinX;
	mtx[0][2] = sinY * cosX;
	mtx[0][3] = translate.x;

	mtx[1][0] = cosX * sinZ;
	mtx[1][1] = cosX * cosZ;
	mtx[1][2] = -sinX;
	mtx[1][3] = translate.y;

	mtx[2][0] = -sinY * cosZ + sinZ * cosY * sinX;
	mtx[2][1] = sinY * sinZ + cosZ * cosY * sinX;
	mtx[2][2] = cosY * cosX;
	mtx[2][3] = translate.z;
}

void CLBCalcScaleTranslateMatrix(MtxPtr mtx, const Vec& scale,
                                 const Vec& translate)
{
	mtx[0][0] = scale.x;
	mtx[0][1] = 0.0f;
	mtx[0][2] = 0.0f;
	mtx[0][3] = translate.x;

	mtx[1][0] = 0.0f;
	mtx[1][1] = scale.y;
	mtx[1][2] = 0.0f;
	mtx[1][3] = translate.y;

	mtx[2][0] = 0.0f;
	mtx[2][1] = 0.0f;
	mtx[2][2] = scale.z;
	mtx[2][3] = translate.z;
}

void CLBCalcNearClipAngle(JGeometry::TVec3<f32>* out_pos, S16Vec* out_euler,
                          const JGeometry::TVec3<f32>& origin,
                          const JGeometry::TVec3<f32>& lookat, s16 roll,
                          f32 near_dist)
{
	JGeometry::TVec3<f32> direction;
	unitVecTo(origin, lookat, &direction);
	out_pos->scaleAdd(near_dist, direction, origin);

	out_euler->x = -CLBCalcPitch(lookat, origin);
	out_euler->y = matan(origin.z - lookat.z, origin.x - lookat.x);
	out_euler->z = roll;
}

void CLBCalcNearNinePos(JGeometry::TVec3<f32>* out_grid, S16Vec* out_euler,
                        const JGeometry::TVec3<f32>& origin,
                        const JGeometry::TVec3<f32>& lookat, s16 roll,
                        f32 near_dist, const JGeometry::TVec2<f32>& near_dims)
{
	CLBCalcNearClipAngle(&out_grid[4], out_euler, origin, lookat, roll,
	                     near_dist);

	JGeometry::TVec3<f32> up(0.0f, 1.0f, 0.0f);
	JGeometry::TVec3<f32> right(1.0f, 0.0f, 0.0f);

	JGeometry::TVec3<f32> direction;
	unitVecTo(origin, lookat, &direction);

	f32 rollRad = MsDegToRad(CLBShortAngleToDeg(out_euler->z));

	// Bring the up and right vectors from camera space into world space.
	rotateX(up, out_euler->x);
	rotateY(up, out_euler->y);
	RotateAboutAxis(direction, rollRad, &up);

	rotateX(right, out_euler->x);
	rotateY(right, out_euler->y);
	RotateAboutAxis(direction, rollRad, &right);

	f32 halfHeight = near_dims.y * 0.5f;
	f32 halfWidth  = near_dims.x * 0.5f;

	// Edge midpoints
	out_grid[1].scaleAdd(halfHeight, up, out_grid[4]);
	out_grid[7].scaleAdd(-halfHeight, up, out_grid[4]);
	out_grid[3].scaleAdd(-halfWidth, right, out_grid[4]);
	out_grid[5].scaleAdd(halfWidth, right, out_grid[4]);

	// Corners
	f32 halfDiagonal = MsSqrtf(halfHeight * halfHeight + halfWidth * halfWidth);

	JGeometry::TVec3<f32> diagonal;
	JGeometry::TVec3<f32> halfUp;
	halfUp.scale(halfHeight, up);

	diagonal.scale(-halfWidth, right);
	diagonal += halfUp;
	MsVECNormalize(&diagonal, &diagonal);
	out_grid[0].scaleAdd(halfDiagonal, diagonal, out_grid[4]);
	diagonal.negate();
	out_grid[8].scaleAdd(halfDiagonal, diagonal, out_grid[4]);

	diagonal.scale(halfWidth, right);
	diagonal += halfUp;
	MsVECNormalize(&diagonal, &diagonal);
	out_grid[2].scaleAdd(halfDiagonal, diagonal, out_grid[4]);
	diagonal.negate();
	out_grid[6].scaleAdd(halfDiagonal, diagonal, out_grid[4]);
}
