#ifndef MARIO_UTIL_MATH_UTIL_HPP
#define MARIO_UTIL_MATH_UTIL_HPP

#include <JSystem/JGeometry.hpp>

/**
 * @brief Steps an integer @p value one increment towards @p target without
 * overshooting, using a separate step size for each direction of travel.
 *
 * @details When @p value is below @p target it is raised by @p inc; when it is
 * at or above @p target it is lowered by @p dec. In either case the result is
 * clamped so that a single call can never move @p value past @p target.
 *
 * @param value the current value
 * @param target the value to converge towards
 * @param inc amount added per call while @p value is below @p target
 * @param dec amount subtracted per call while @p value is at or above @p target
 * @return @p value advanced by one step towards @p target
 */
int IConverge(int value, int target, int inc, int dec);

/**
 * @brief Floating-point counterpart of IConverge(): steps @p value one
 * increment towards @p target without overshooting, using a separate step size
 * for each direction of travel.
 *
 * @details When @p value is below @p target it is raised by @p inc; when it is
 * at or above @p target it is lowered by @p dec. In either case the result is
 * clamped so that a single call can never move @p value past @p target.
 *
 * @param value the current value
 * @param target the value to converge towards
 * @param inc amount added per call while @p value is below @p target
 * @param dec amount subtracted per call while @p value is at or above @p target
 * @return @p value advanced by one step towards @p target
 */
f32 FConverge(f32 value, f32 target, f32 inc, f32 dec);

/**
 * @brief Computes the direction of the 2D vector (@p x, @p y) as a binary
 * angle, i.e. atan2(@p y, @p x) measured from the +@p x axis towards the +@p y
 * axis.
 *
 * @param x the component along the zero-angle (reference) axis
 * @param y the component along the quarter-turn axis
 * @return the angle of (@p x, @p y) as a signed 16-bit binary angle
 */
s16 matan(f32 x, f32 y);

// fabricated. DEG_TO_RAD rounds to the neighbouring float.
inline f32 MsDegToRad(f32 degrees) { return degrees * 0.017453294f; }

// fabricated
inline f32 MsAtan2(f32 y, f32 x) { return matan(x, y) * (360.0f / 65536.0f); }

// fabricated
inline f32 MsAsin(f32 x)
{
	if (x == 1.0f) {
		return 90.0f;
	} else if (x == -1.0f) {
		return -90.0f;
	} else {
		f32 cosSq           = -((x * x) - 1.0f);
		volatile f32 cosVal = cosSq * __frsqrte(cosSq);
		return MsAtan2(x, cosVal);
	}
}

// fabricated
inline f32 MsAcos(f32 x)
{
	if (x == 1.0f) {
		return 0.0f;
	} else if (x == -1.0f) {
		return 180.0f;
	} else {
		f32 cosSq           = -((x * x) - 1.0f);
		volatile f32 cosVal = cosSq * __frsqrte(cosSq);
		f32 tmp             = MsAtan2(x, cosVal);
		return 90.0f - tmp;
	}
}

inline f32 MsGetRotFromZaxisY(const JGeometry::TVec3<f32>& axis)
{
	if (axis.z == 0.0f) {
		if (axis.x >= 0.0f)
			return 90.0f;
		else
			return -90.0f;
	}

	if (axis.z >= 0.0f) {
		return MsAtan2(axis.x, axis.z);
	} else {
		return 180.0f - MsAtan2(axis.x, -axis.z);
	}
}

inline f32 MsGetRotFromYaxisZ(const JGeometry::TVec3<f32>& axis)
{
	if (axis.y == 0.0f) {
		if (axis.x >= 0.0f)
			return -90.0f;
		else
			return 90.0f;
	}

	if (axis.y >= 0.0f) {
		return -MsAtan2(axis.x, axis.y);
	} else {
		f32 theta = MsAtan2(axis.x, -axis.y);
		return 180.0f + theta;
	}
}

JGeometry::TVec3<f32> MsGetRotFromZaxis(const JGeometry::TVec3<f32>&);
JGeometry::TQuat4<f32> SMS_Eular2Quat(const JGeometry::TVec3<f32>&);
void MsMtxSetRotRPH(MtxPtr mtx, f32 x, f32 y, f32 z);
void MsMtxSetXYZRPH(MtxPtr mtx, f32 x, f32 y, f32 z, s16 r, s16 p, s16 h);
inline void MsMtxSetXYZRPH(MtxPtr mtx, f32 x, f32 y, f32 z, f32 r, f32 p, f32 h)
{
	MsMtxSetXYZRPH(mtx, x, y, z, static_cast<s16>(r * (65536.0f / 360.0f)),
	               static_cast<s16>(p * (65536.0f / 360.0f)),
	               static_cast<s16>(h * (65536.0f / 360.0f)));
}
void MsMtxSetTRS(MtxPtr result, f32 x, f32 y, f32 z, f32 r, f32 p, f32 h,
                 f32 sx, f32 sy, f32 sz);

inline void MsMtxSetTRS(MtxPtr result, const JGeometry::TVec3<f32>& trans,
                        const JGeometry::TVec3<f32>& rot,
                        const JGeometry::TVec3<f32>& scale)
{
	MsMtxSetTRS(result, trans.x, trans.y, trans.z, rot.x, rot.y, rot.z, scale.x,
	            scale.y, scale.z);
}

// Fabricated AND wrong!
inline void MsMtxSetTRS(MtxPtr result, f32 x, f32 y, f32 z, s16 r, s16 p, s16 h,
                        f32 sx, f32 sy, f32 sz)
{
	MsMtxSetTRS(result, x, y, z, r * (360.0f / 65536.0f),
	            p * (360.0f / 65536.0f), h * (360.0f / 65536.0f), sx, sy, sz);
}

template <class T> inline T MsWrap(T t, T l, T r)
{
	if (l >= r)
		return l;

	while (t >= r)
		t -= r - l;
	while (t < l)
		t += r - l;

	return t;
}

// fabricated, inspired by Petari's MR::repeat
template <class T> inline T MsRepeat(T value, T period)
{
	return JGeometry::TUtil<T>::mod(period + value, period);
}

// fabricated, inspired by Petari's MR::repeat
template <class T> inline T MsRepeat(T value, T minimum, T maximum)
{
	if (minimum >= maximum)
		return minimum;

	T result = minimum + MsRepeat(value - minimum, maximum - minimum);
	return result;
}

// fabricated
// NOTE: these MUST take references, as constants passed to them are stored in
// sdata, not sdata2. See also the note on TParamRT::set.
template <class T> inline T MsMin(const T& a, const T& b)
{
	return a > b ? b : a;
}

// fabricated
template <class T> inline T MsMax(const T& a, const T& b)
{
	return a > b ? a : b;
}

template <class T> inline T MsClamp(T t, T l, T r)
{
	if (t > r)
		t = r;
	else if (t < l)
		t = l;
	return t;
}

// fabricated
inline f32 MsAngleDiff(f32 alpha, f32 beta)
{
	f32 wrapped = MsWrap(beta, alpha - 180.0f, alpha + 180.0f);
	return alpha - wrapped;
}

// fabricated
inline f32 MsAngleWrap(f32 angle) { return MsWrap(angle, 0.0f, 360.0f); }

// fabricated
inline f32 MsAngleBetween(const JGeometry::TVec3<f32>& a,
                          const JGeometry::TVec3<f32>& b)
{
	JGeometry::TVec3<f32> cross;
	cross.cross3(a, b);
	f32 crossMag = cross.length();
	f32 dot      = a.dot(b);
	f32 angle    = atan2(crossMag, dot);
	return fabsf(angle);
}

// fabricated
inline f32 MsAngleBetween(const JGeometry::TVec2<f32>& a,
                          const JGeometry::TVec2<f32>& b)
{
	f32 cross = a.cross(b);
	f32 dot   = a.dot(b);
	f32 angle = atan2f(cross, dot);
	return fabsf(angle);
}

/**
 * @brief Checks whether the point \p target is within the line of sight of
 * an \p eye looking in direction \p sight, given a sight cone \p angle and
 * \p length, as well as a distance \p aware, which is the distance at which
 * the target is considered to be in sight regardless of the angle.
 *
 * @param eye the point from which the sight is checked
 * @param sight the direction of sight
 * @param target the point to check
 * @param length the distance of the sight
 * @param angle the sweep angle of the sight cone
 * @param aware distance closer than which angle is not considered
 * @return BOOL true if the target is in sight, false otherwise
 */
BOOL MsIsInSight(const JGeometry::TVec3<f32>& eye, f32 sight,
                 const JGeometry::TVec3<f32>& target, f32 length, f32 angle,
                 f32 aware);

void SMS_GoRotate(const JGeometry::TVec3<f32>&, const JGeometry::TVec3<f32>&,
                  f32, f32*);
void SMSCalcJumpVelocityY(const JGeometry::TVec3<f32>&,
                          const JGeometry::TVec3<f32>&, f32, f32, f32,
                          JGeometry::TVec3<f32>*);
void SMSCalcJumpVelocityXZ(const JGeometry::TVec3<f32>&,
                           const JGeometry::TVec3<f32>&, f32, f32,
                           JGeometry::TVec3<f32>*);

void MsVECNormalize(Vec*, Vec*);
f32 MsVECMag2(Vec*);

// fabricated
inline f32 getAngleBetween(const JGeometry::TVec3<f32>& a,
                           const JGeometry::TVec3<f32>& b)
{
	JGeometry::TVec3<f32> crossVec;
	crossVec.cross(a, b);

	return fabsf(MsAtan2(MsVECMag2(&crossVec), a.dot(b)));
}

inline JGeometry::TVec3<f32>
MsPerpendicFootToLineR(const JGeometry::TVec3<f32>& start,
                       const JGeometry::TVec3<f32>& end,
                       const JGeometry::TVec3<f32>& point)
{
	// TODO: stack frame is 8 bytes too small, both vectors are 4 bytes too low
	JGeometry::TVec3<f32> diff = end;
	diff -= start;

	f32 t = point.dot(diff) - start.dot(diff);
	t /= diff.squared();
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 1.0f)
		t = 1.0f;

	diff *= t;
	return start + diff;
}

inline f32 MsSqrtf(f32 x)
{
	// We love copy-pasting code, don't we?
	volatile float y;
	if (x > 0.0f) {
		double guess = __frsqrte((double)x);
		guess        = .5 * guess * (3.0 - guess * guess * x);
		y            = (float)(x * guess);
		return y;
	}
	return x;
}

// NOTE: MsCos is **real**.
inline f32 MsSin(f32 deg)
{
	return jmaSinTable[static_cast<u16>(
	                       static_cast<s16>(deg * (65536.0f / 360.0f)))
	                   >> jmaSinShift];
}
inline f32 MsCos(f32 deg)
{
	return jmaCosTable[static_cast<u16>(
	                       static_cast<s16>(deg * (65536.0f / 360.0f)))
	                   >> jmaSinShift];
}

inline void MsMtxSetRotX(MtxPtr mtx, f32 x)
{
	f32 s = MsSin(x);
	f32 c = MsCos(x);

	mtx[0][0] = 1.0f;
	mtx[0][1] = 0.0f;
	mtx[0][2] = 0.0f;
	mtx[0][3] = 0.0f;
	mtx[1][0] = 0.0f;
	mtx[1][1] = c;
	mtx[1][2] = -s;
	mtx[1][3] = 0.0f;
	mtx[2][0] = 0.0f;
	mtx[2][1] = s;
	mtx[2][2] = c;
	mtx[2][3] = 0.0f;
}

inline void MsMtxSetRotY(MtxPtr mtx, f32 y)
{
	f32 s = MsSin(y);
	f32 c = MsCos(y);

	mtx[0][0] = c;
	mtx[0][1] = 0.0f;
	mtx[0][2] = s;
	mtx[0][3] = 0.0f;
	mtx[1][0] = 0.0f;
	mtx[1][1] = 1.0f;
	mtx[1][2] = 0.0f;
	mtx[1][3] = 0.0f;
	mtx[2][0] = -s;
	mtx[2][1] = 0.0f;
	mtx[2][2] = c;
	mtx[2][3] = 0.0f;
}

inline void MsMtxSetRotZ(MtxPtr mtx, f32 z)
{
	f32 s = MsSin(z);
	f32 c = MsCos(z);

	mtx[0][0] = c;
	mtx[0][1] = -s;
	mtx[0][2] = 0.0f;
	mtx[0][3] = 0.0f;
	mtx[1][0] = s;
	mtx[1][1] = c;
	mtx[1][2] = 0.0f;
	mtx[1][3] = 0.0f;
	mtx[2][0] = 0.0f;
	mtx[2][1] = 0.0f;
	mtx[2][2] = 1.0f;
	mtx[2][3] = 0.0f;
}

#endif
