#ifndef JG_ROTATION3_HPP
#define JG_ROTATION3_HPP

#include <dolphin/types.h>
#include <algorithm>
#include <JSystem/JMath.hpp>
#include <JSystem/JGeometry/JGVec3.hpp>
#include <JSystem/JGeometry/JGQuat4.hpp>
#include <JSystem/JGeometry/JGMatrix34.hpp>

namespace JGeometry {

template <class T> inline T max(const T& a, const T& b)
{
	return a >= b ? a : b;
}

// fabricated, counterpart of max
template <class T> inline T min(T a, T b) { return a >= b ? b : a; }

template <class T> class TRotation3 : public T {
public:
	TRotation3() { }

	TRotation3(const JGeometry::TVec3<f32>& axis, f32 angle)
	{
		this->identity();
		setRotate(axis, angle);
	}

	void identity33()
	{
		this->ref(0, 0) = 1.0f;
		this->ref(1, 0) = 0.0f;
		this->ref(2, 0) = 0.0f;

		this->ref(0, 1) = 0.0f;
		this->ref(1, 1) = 1.0f;
		this->ref(2, 1) = 0.0f;

		this->ref(0, 2) = 0.0f;
		this->ref(1, 2) = 0.0f;
		this->ref(2, 2) = 1.0f;
	}

	void setRotate(const JGeometry::TVec3<f32>& axis, f32 angle)
	{
		TVec3<f32> unit;
		unit.normalize(axis);
		f32 s = sin(angle);
		f32 c = cos(angle);
		f32 t = 1.0f - c;

		f32 x  = unit.x;
		f32 y  = unit.y;
		f32 z  = unit.z;
		f32 xx = x * x;
		f32 yy = y * y;
		f32 zz = z * z;

		this->ref(0, 0) = t * xx + c;
		this->ref(0, 1) = t * x * y - s * z;
		this->ref(0, 2) = t * x * z + s * y;

		this->ref(1, 0) = t * x * y + s * z;
		this->ref(1, 1) = t * yy + c;
		this->ref(1, 2) = t * y * z - s * x;

		this->ref(2, 0) = t * x * z - s * y;
		this->ref(2, 1) = t * y * z + s * x;
		this->ref(2, 2) = t * zz + c;
	}

	void setEular(s16 yaw, s16 pitch, s16 roll)
	{
		f32 f3 = JMASSin(yaw);
		f32 f5 = JMASSin(pitch);
		f32 f4 = JMASSin(roll);

		f32 f6 = JMASCos(yaw);
		f32 f7 = JMASCos(pitch);
		f32 f8 = JMASCos(roll);

		f32 f9  = f6 * f8;
		f32 f10 = f3 * f5;
		f32 f11 = f6 * f4;

		setXDir(f7 * f8, f7 * f4, -f5);
		setYDir(f10 * f8 - f11, f10 * f4 + f9, f3 * f7);
		setZDir(f9 * f5 + f3 * f4, f11 * f5 - f3 * f8, f6 * f7);
	}

	void setEular(f32 yaw, f32 pitch, f32 roll)
	{
		f32 f3 = sin(yaw);
		f32 f5 = sin(pitch);
		f32 f4 = sin(roll);
		f32 f6 = cos(yaw);
		f32 f7 = cos(pitch);
		f32 f8 = cos(roll);

		f32 f9  = f6 * f8;
		f32 f10 = f3 * f5;
		f32 f11 = f6 * f4;

		this->ref(0, 0) = f7 * f8;
		this->ref(1, 0) = f7 * f4;
		this->ref(2, 0) = -f5;

		this->ref(0, 1) = f10 * f8 - f11;
		this->ref(1, 1) = f10 * f4 + f9;
		this->ref(2, 1) = f3 * f7;

		this->ref(0, 2) = f9 * f5 + f3 * f4;
		this->ref(1, 2) = f11 * f5 - f3 * f8;
		this->ref(2, 2) = f6 * f7;
	}
	void setLookDir(const JGeometry::TVec3<f32>& param_1,
	                const JGeometry::TVec3<f32>& param_2)
	{
		TVec3<f32> z;
		z.normalize(param_1);
		z.negate();
		TVec3<f32> right;
		right.cross(param_2, z);
		TVec3<f32> up;
		up.cross(z, right);
		TVec3<f32> x;
		x.set(right);
		x.normalize();
		TVec3<f32> y;
		y.set(up);
		y.normalize();

		this->ref(0, 0) = x.x;
		this->ref(0, 1) = x.y;
		this->ref(0, 2) = x.z;

		this->ref(1, 0) = y.x;
		this->ref(1, 1) = y.y;
		this->ref(1, 2) = y.z;

		this->ref(2, 0) = z.x;
		this->ref(2, 1) = z.y;
		this->ref(2, 2) = z.z;
	}
	void setQuat(const JGeometry::TQuat4<f32>& qt)
	{
		f32 yy = 2.0f * qt.y * qt.y;
		f32 zz = 2.0f * qt.z * qt.z;
		f32 xx = 2.0f * qt.x * qt.x;
		f32 xy = 2.0f * qt.x * qt.y;
		f32 xz = 2.0f * qt.x * qt.z;
		f32 yz = 2.0f * qt.y * qt.z;
		f32 wz = 2.0f * qt.w * qt.z;
		f32 wx = 2.0f * qt.w * qt.x;
		f32 wy = 2.0f * qt.w * qt.y;

		this->ref(0, 0) = 1.0f - yy - zz;
		this->ref(0, 1) = xy - wz;
		this->ref(0, 2) = xz + wy;

		this->ref(1, 0) = xy + wz;
		this->ref(1, 1) = 1.0f - xx - zz;
		this->ref(1, 2) = yz - wx;

		this->ref(2, 0) = xz - wy;
		this->ref(2, 1) = yz + wx;
		this->ref(2, 2) = 1.0f - xx - yy;
	}

	void getQuat(JGeometry::TQuat4<f32>& quat) const
	{
		// Shoemake's matrix to quaternion conversion. `s` is first the root,
		// then the factor for the remaining three components.
		f32 s;
		f32 trace = this->at(0, 0) + this->at(1, 1) + this->at(2, 2);
		if (trace >= 0.0f) {
			s      = TUtil<f32>::sqrt(trace + TUtil<f32>::one());
			quat.w = 0.5f * s;
			s      = 0.5f / s;
			quat.x = s * (this->at(2, 1) - this->at(1, 2));
			quat.y = s * (this->at(0, 2) - this->at(2, 0));
			quat.z = s * (this->at(1, 0) - this->at(0, 1));
			return;
		}

		f32 maxDiag = max(max(this->at(0, 0), this->at(1, 1)), this->at(2, 2));

		if (maxDiag == this->at(0, 0)) {
			s      = TUtil<f32>::sqrt(this->at(0, 0)
			                          - (this->at(1, 1) + this->at(2, 2))
			                          + TUtil<f32>::one());
			quat.x = 0.5f * s;
			s      = 0.5f / s;
			quat.y = s * (this->at(0, 1) + this->at(1, 0));
			quat.z = s * (this->at(2, 0) + this->at(0, 2));
			quat.w = s * (this->at(2, 1) - this->at(1, 2));
			return;
		}

		if (maxDiag == this->at(1, 1)) {
			s      = TUtil<f32>::sqrt(this->at(1, 1)
			                          - (this->at(2, 2) + this->at(0, 0))
			                          + TUtil<f32>::one());
			quat.y = 0.5f * s;
			s      = 0.5f / s;
			quat.z = s * (this->at(1, 2) + this->at(2, 1));
			quat.x = s * (this->at(0, 1) + this->at(1, 0));
			quat.w = s * (this->at(0, 2) - this->at(2, 0));
			return;
		}

		s = TUtil<f32>::sqrt(this->at(2, 2) - (this->at(0, 0) + this->at(1, 1))
		                     + TUtil<f32>::one());
		quat.z = 0.5f * s;
		s      = 0.5f / s;
		quat.x = s * (this->at(2, 0) + this->at(0, 2));
		quat.y = s * (this->at(1, 2) + this->at(2, 1));
		quat.w = s * (this->at(1, 0) - this->at(0, 1));
	}

	void setSQ(const JGeometry::TVec3<f32>& scale,
	           const JGeometry::TQuat4<f32>& qt)
	{
		f32 yy = 2.0f * qt.y * qt.y;
		f32 zz = 2.0f * qt.z * qt.z;
		f32 xx = 2.0f * qt.x * qt.x;
		f32 xy = 2.0f * qt.x * qt.y;
		f32 xz = 2.0f * qt.x * qt.z;
		f32 yz = 2.0f * qt.y * qt.z;
		f32 wz = 2.0f * qt.w * qt.z;
		f32 wy = 2.0f * qt.w * qt.y;
		f32 wx = 2.0f * qt.w * qt.x;

		this->ref(0, 0) = scale.x * (1.0f - yy - zz);
		this->ref(0, 1) = scale.x * (xy - wz);
		this->ref(0, 2) = scale.x * (xz + wy);

		this->ref(1, 0) = scale.y * (xy + wz);
		this->ref(1, 1) = scale.y * (1.0f - xx - zz);
		this->ref(1, 2) = scale.y * (yz - wx);

		this->ref(2, 0) = scale.z * (xz - wy);
		this->ref(2, 1) = scale.z * (yz + wx);
		this->ref(2, 2) = scale.z * (1.0f - xx - yy);
	}

	// from TP, may be useful in the future?
	void getEulerXYZ(JGeometry::TVec3<f32>&) const;

	// From SMG
	void setXDir(const TVec3<f32>& param_1)
	{
		this->ref(0, 0) = param_1.x;
		this->ref(1, 0) = param_1.y;
		this->ref(2, 0) = param_1.z;
	}
	void setXDir(f32 x, f32 y, f32 z)
	{
		this->ref(0, 0) = x;
		this->ref(1, 0) = y;
		this->ref(2, 0) = z;
	}
	void getXDir(JGeometry::TVec3<f32>& param_1) const
	{
		param_1.set(this->at(0, 0), this->at(1, 0), this->at(2, 0));
	}
	void setYDir(const TVec3<f32>& param_1)
	{
		this->ref(0, 1) = param_1.x;
		this->ref(1, 1) = param_1.y;
		this->ref(2, 1) = param_1.z;
	}
	void setYDir(f32 x, f32 y, f32 z)
	{
		this->ref(0, 1) = x;
		this->ref(1, 1) = y;
		this->ref(2, 1) = z;
	}
	void getYDir(JGeometry::TVec3<f32>& param_1) const
	{
		param_1.set(this->at(0, 1), this->at(1, 1), this->at(2, 1));
	}
	void setZDir(const TVec3<f32>& param_1)
	{
		this->ref(0, 2) = param_1.x;
		this->ref(1, 2) = param_1.y;
		this->ref(2, 2) = param_1.z;
	}
	void setZDir(f32 x, f32 y, f32 z)
	{
		this->ref(0, 2) = x;
		this->ref(1, 2) = y;
		this->ref(2, 2) = z;
	}
	void getZDir(JGeometry::TVec3<f32>& param_1) const
	{
		param_1.set(this->at(0, 2), this->at(1, 2), this->at(2, 2));
	}
	void setXYZDir(const TVec3<f32>& param_1, const TVec3<f32>& param_2,
	               const TVec3<f32>& param_3)

	{
		setXDir(param_1);
		setYDir(param_2);
		setZDir(param_3);
	}

	void setEularX(float param_1)
	{
		f32 s = sin(param_1);
		f32 c = cos(param_1);

		this->ref(1, 1) = c;
		this->ref(1, 2) = -s;
		this->ref(2, 1) = s;
		this->ref(2, 2) = c;
		this->ref(0, 0) = 1.0f;
		this->ref(0, 1) = this->ref(0, 2) = this->ref(1, 0) = this->ref(2, 0)
		    = 0.0f;
	}

	void setEularY(float param_1)
	{
		f32 s = sin(param_1);
		f32 c = cos(param_1);

		this->ref(0, 0) = c;
		this->ref(0, 2) = s;
		this->ref(2, 0) = -s;
		this->ref(2, 2) = c;
		this->ref(1, 1) = 1.0f;
		this->ref(0, 1) = this->ref(1, 0) = this->ref(1, 2) = this->ref(2, 1)
		    = 0.0f;
	}

	void setEularZ(float param_1)
	{

		f32 s = sin(param_1);
		f32 c = cos(param_1);

		this->ref(0, 0) = c;
		this->ref(0, 1) = -s;
		this->ref(1, 0) = s;
		this->ref(1, 1) = c;
		this->ref(2, 2) = 1.0f;
		this->ref(0, 2) = this->ref(2, 0) = this->ref(1, 2) = this->ref(2, 1)
		    = 0.0f;
	}

	void mult33(const TVec3<f32>& param_1, TVec3<f32>& param_2) const
	{
		param_2.set(
		    // clang-format off
		this->at(0, 0) * param_1.x + this->at(0, 1) * param_1.y + this->at(0, 2) * param_1.z,
		this->at(1, 0) * param_1.x + this->at(1, 1) * param_1.y + this->at(1, 2) * param_1.z,
		this->at(2, 0) * param_1.x + this->at(2, 1) * param_1.y + this->at(2, 2) * param_1.z
		    // clang-format on
		);
	}

	void mult33(TVec3<f32>& param_1) const { mult33(param_1, param_1); }

	void setScale(f32 param_1, f32 param_2, f32 param_3)
	{
		this->ref(0, 0) = param_1;
		this->ref(0, 1) = 0.0f;
		this->ref(0, 2) = 0.0f;

		this->ref(1, 0) = 0.0f;
		this->ref(1, 1) = param_2;
		this->ref(1, 2) = 0.0f;

		this->ref(2, 0) = 0.0f;
		this->ref(2, 1) = 0.0f;
		this->ref(2, 2) = param_3;
	}
};

} // namespace JGeometry

#endif
