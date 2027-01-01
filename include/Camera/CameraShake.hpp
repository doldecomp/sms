#ifndef CAMERA_CAMERA_SHAKE_HPP
#define CAMERA_CAMERA_SHAKE_HPP

#include <JSystem/JGeometry.hpp>
#include <macros.h>

class TCamSaveShake;

enum EnumCamShakeMode {
	CAM_SHAKE_MODE_UNK1  = 0x1,
	CAM_SHAKE_MODE_UNK2  = 0x2,
	CAM_SHAKE_MODE_UNK3  = 0x3,
	CAM_SHAKE_MODE_UNK4  = 0x4,
	CAM_SHAKE_MODE_UNK5  = 0x5,
	CAM_SHAKE_MODE_UNK6  = 0x6,
	CAM_SHAKE_MODE_UNK7  = 0x7,
	CAM_SHAKE_MODE_UNK8  = 0x8,
	CAM_SHAKE_MODE_UNK9  = 0x9,
	CAM_SHAKE_MODE_UNKA  = 0xA,
	CAM_SHAKE_MODE_UNKB  = 0xB,
	CAM_SHAKE_MODE_UNKC  = 0xC,
	CAM_SHAKE_MODE_UNKD  = 0xD,
	CAM_SHAKE_MODE_UNK12 = 0x12,
	CAM_SHAKE_MODE_UNK13 = 0x13,
	CAM_SHAKE_MODE_UNK14 = 0x14,
	CAM_SHAKE_MODE_UNK15 = 0x15,
	CAM_SHAKE_MODE_UNK16 = 0x16,
	CAM_SHAKE_MODE_UNK17 = 0x17,
	CAM_SHAKE_MODE_UNK1B = 0x1B,
	CAM_SHAKE_MODE_UNK1C = 0x1C,
	CAM_SHAKE_MODE_UNK1D = 0x1D,
	CAM_SHAKE_MODE_UNK1E = 0x1E,
	CAM_SHAKE_MODE_UNK1F = 0x1F,
	CAM_SHAKE_MODE_UNK20 = 0x20,
	CAM_SHAKE_MODE_UNK21 = 0x21,
	CAM_SHAKE_MODE_UNK22 = 0x22,
	CAM_SHAKE_MODE_UNK23 = 0x23,
	CAM_SHAKE_MODE_UNK24 = 0x24,
	CAM_SHAKE_MODE_UNK25 = 0x25,
	CAM_SHAKE_MODE_UNK26 = 0x26,
};

class TCameraShake;

extern TCameraShake* gpCameraShake;

class TCameraShake {
public:
	struct TCamShakeAngle {
		/* 0x0 */ f32 mAmp;
		/* 0x4 */ f32 mDec;
		/* 0x8 */ s16 mVel;
	};

	struct TCamShakeInfo {

		bool isActive() const { return mDuration != 0 ? true : false; }

		// fabricated
		// Steps the shake by one frame, returns whether it has finished.
		bool advance()
		{
			bool finished = false;
			mFrame += 1;
			if (mIsKeep != 0) {
				mDuration += 1;
				mIsKeep = 0;
			} else {
				mIsDecreasing = 1;
				mAngleX.mAmp -= mAngleX.mDec;
				mAngleY.mAmp -= mAngleY.mDec;
				mAngleZ.mAmp -= mAngleZ.mDec;
				if (mFrame >= mDuration)
					finished = true;
			}
			return finished;
		}

		void reset()
		{
			mMode         = 1;
			mIsKeep       = 0;
			mIsDecreasing = 0;
			mFrame        = 0;
			mDuration     = 0;
			mAngleX.mDec  = 0.0f;
			mAngleX.mAmp  = 0.0f;
			mAngleX.mVel  = 0;
			mAngleY.mDec  = 0.0f;
			mAngleY.mAmp  = 0.0f;
			mAngleY.mVel  = 0;
			mAngleZ.mDec  = 0.0f;
			mAngleZ.mAmp  = 0.0f;
			mAngleZ.mVel  = 0;
		}

		/* 0x00 */ int mMode;
		/* 0x04 */ u8 mIsKeep;
		/* 0x05 */ u8 mIsDecreasing;
		/* 0x06 */ u16 mDuration;
		/* 0x08 */ u16 mFrame;
		/* 0x0C */ TCamShakeAngle mAngleX;
		/* 0x18 */ TCamShakeAngle mAngleY;
		/* 0x24 */ TCamShakeAngle mAngleZ;
	};

	// fabricated
	bool isShaking() const
	{
		bool shaking = false;
		int i;
		const TCamShakeInfo* it = mShakeInfo;
		for (i = 0; i < ARRAY_COUNT(mShakeInfo); ++i, ++it) {
			if (it->isActive()) {
				shaking = true;
				break;
			}
		}
		return shaking;
	}

	TCameraShake();
	TCamShakeInfo* getUseShakeData_();
	void setShakeAngleOne_(TCameraShake::TCamShakeAngle*, f32, s16, u16, f32);
	void setShakeAngleAll_(TCameraShake::TCamShakeInfo*, const TCamSaveShake*,
	                       u16, f32);
	void startShake(EnumCamShakeMode, f32);
	void keepShake(EnumCamShakeMode, f32);
	void execShake(const JGeometry::TVec3<f32>&, JGeometry::TVec3<f32>*,
	               JGeometry::TVec3<f32>*);

	static const char* mCamShakeNameSave[];

public:
	/* 0x000 */ s16 mRollAccum;
	/* 0x004 */ TCamShakeInfo mShakeInfo[32];
	/* 0x604 */ TCamSaveShake* mShakeData[41];
};

#endif
