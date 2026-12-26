#include <MarioUtil/MathUtil.hpp>
#include <MarioUtil/RumbleMgr.hpp>
#include <Player/MarioAccess.hpp>
#include <System/Application.hpp>

const f32 RumbleBase::maxLevel            = 1.0f;
const f32 RumbleChannelMgr::maxDistance   = 3000.0f;
const f32 RumbleChannelMgr::minDistance   = 300.0f;
const int RumbleControllerMgr::maxChannel = 32;
const f32 RumbleMgr::pauseTimerMax        = 0.5f;
const int RumbleMgr::maxContNum           = PAD_MAX_CONTROLLERS;

int RumbleMgr::mMotorCountLimit  = 900;
u16 RumbleMgr::mMotorTimerPeriod = 80;
f32 RumbleMgr::mPowerThreshold   = 0.5f;

RumbleMgr* SMSRumbleMgr = nullptr;

void RumbleBase::init()
{
	mPower       = 0.0f;
	mAccumulator = 0.0f;
}

void RumbleBase::stop() { PADControlMotor(mChan, PAD_MOTOR_STOP_HARD); }

void RumbleBase::update(f32 power, bool stopHard)
{
	mPower = power;
	mAccumulator += mPower;

	if (mPower <= 0.0f) {
		stop();
	} else if (mAccumulator < maxLevel) {
		if (stopHard) {
			stop();
		} else {
			PADControlMotor(mChan, PAD_MOTOR_STOP);
		}
	} else {
		mAccumulator -= maxLevel;
		PADControlMotor(mChan, PAD_MOTOR_RUMBLE);
	}
}

void RumbleChannelDataMgr::init() { mChannelDataTbl = channelDataTbl; }

RumbleChannelDataTbl* RumbleChannelDataMgr::getChannelDataTbl(int index)
{
	return &channelDataTbl[index];
}

RumbleChannelMgr::RumbleChannelMgr() { reset(); }

void RumbleChannelMgr::init(RumbleChannelDataMgr* dataMgr)
{
	mElapsedTime    = 0.0f;
	mPower          = 0.0f;
	mChannelDataIdx = -1;
	mRepeatCount    = 0;
	mMultiplierF    = nullptr;
	mWorldPos       = nullptr;
	mChannelDataTbl = nullptr;
	mChannelDataMgr = dataMgr;
}

void RumbleChannelMgr::reset()
{
	mElapsedTime    = 0.0f;
	mPower          = 0.0f;
	mChannelDataIdx = -1;
	mRepeatCount    = 0;
	mMultiplierF    = nullptr;
	mWorldPos       = nullptr;
	mChannelDataTbl = nullptr;
}

void RumbleChannelMgr::repeat() { mElapsedTime = 0.0f; }

void RumbleChannelMgr::start(int channelDataIdx, int repeatCount,
                             f32* multiplierF)
{
	mElapsedTime    = 0.0f;
	mChannelDataTbl = mChannelDataMgr->getChannelDataTbl(channelDataIdx);
	mChannelDataIdx = channelDataIdx;
	mRepeatCount    = repeatCount;
	mMultiplierF    = multiplierF;
}

void RumbleChannelMgr::start(int channelDataIdx, int repeatCount, Vec* worldPos)
{
	mElapsedTime    = 0.0f;
	mChannelDataTbl = mChannelDataMgr->getChannelDataTbl(channelDataIdx);
	mChannelDataIdx = channelDataIdx;
	mRepeatCount    = repeatCount;
	mWorldPos       = worldPos;
}

f32 RumbleChannelMgr::update()
{
	f32 updateRate = 1.0f / SMSGetVSyncTimesPerSec();
	f32 mult;

	if (mMultiplierF != nullptr) {
		mult = *mMultiplierF;
		if (mult < 0.0f)
			mult = 0.0f;
		else if (mult > 1.0f)
			mult = 1.0f;
	} else if (mWorldPos != nullptr) {
		const JGeometry::TVec3<f32>& worldPos
		    = *static_cast<const JGeometry::TVec3<f32>*>(mWorldPos);
		f32 dist = SMS_DistanceFromMario(worldPos);
		mult     = 1.0f - (dist - minDistance) * (1.0f / maxDistance);
		if (mult < 0.0f)
			mult = 0.0f;
		else if (mult > 1.0f)
			mult = 1.0f;
	} else {
		mult = 1.0f;
	}

	mPower = 0.0f;
	if (mRepeatCount == 0)
		reset();

	if (mChannelDataTbl != nullptr) {
		mElapsedTime += updateRate;

		for (int i = 0; i < *mChannelDataTbl->mPointData - 1; i++) {
			if (mElapsedTime > mChannelDataTbl->mFrameData[i]) {
				f32 delta = mChannelDataTbl->mFrameData[i + 1]
				            - mChannelDataTbl->mFrameData[i];
				f32 frameDelta = mElapsedTime - mChannelDataTbl->mFrameData[i];
				f32 progress;

				if (delta > 0.0f)
					progress = frameDelta / delta;
				else
					progress = 1.0f;

				mPower = (1.0f - progress) * mChannelDataTbl->mPowerData[i]
				         + progress * mChannelDataTbl->mPowerData[i + 1];
			}
		}

		if (mElapsedTime
		    > mChannelDataTbl->mFrameData[*mChannelDataTbl->mPointData - 1]) {
			if (mRepeatCount > 1) {
				repeat();
				mRepeatCount--;
			} else if (mRepeatCount < 0) {
				repeat();
			} else {
				reset();
			}
		}
	}

	mPower *= mult;
	return mPower;
}

RumbleControllerMgr::RumbleControllerMgr()
{
	mPower         = 0.0f;
	mChannelMgrTbl = new RumbleChannelMgr[maxChannel];
}

void RumbleControllerMgr::init()
{
	mPower = 0.0f;

	for (int i = 0; i < maxChannel; i++)
		mChannelMgrTbl[i].init(mChannelDataMgr);
}

void RumbleControllerMgr::reset()
{
	mPower = 0.0f;

	for (int i = 0; i < maxChannel; i++)
		mChannelMgrTbl[i].reset();

	mMotorCounter     = 0;
	mMotorTimer       = 0;
	mMotorCoolingDown = 0;
}

void RumbleControllerMgr::start(int channelDataIdx, int repeatCount,
                                f32* multiplierF)
{
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data == nullptr) {
			mChannelMgrTbl[i].start(channelDataIdx, repeatCount, multiplierF);
			break;
		}
	}
}

void RumbleControllerMgr::start(int channelDataIdx, int repeatCount,
                                Vec* worldPos)
{
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data == nullptr) {
			mChannelMgrTbl[i].start(channelDataIdx, repeatCount, worldPos);
			break;
		}
	}
}

void RumbleControllerMgr::stop()
{
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data != nullptr)
			mChannelMgrTbl[i].reset();
	}
}

void RumbleControllerMgr::stop(int channelDataIdx)
{
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data != nullptr
		    && mChannelMgrTbl[i].mChannelDataIdx == channelDataIdx) {
			mChannelMgrTbl[i].reset();
		}
	}
}

bool RumbleControllerMgr::channelMgrIsAllFree()
{
	bool allFree = true;
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data != nullptr)
			allFree = false;
	}
	return allFree;
}

void RumbleControllerMgr::updateMotorCount()
{
	if (mMotorCoolingDown) {
		if (mMotorCounter > 0) {
			mMotorCounter--;
		} else {
			mMotorCoolingDown = 0;
			mMotorTimer       = 0;
		}
	} else if (mMotorCounter > RumbleMgr::mMotorCountLimit) {
		mMotorCoolingDown = 1;
	} else if (mMotorTimer > 0) {
		mMotorTimer--;
		mMotorCounter++;
	} else {
		mMotorCounter = 0;
	}
}

f32 RumbleControllerMgr::update()
{
	f32 maxPower = 0.0f;
	for (int i = 0; i < maxChannel; i++) {
		RumbleChannelDataTbl* data = mChannelMgrTbl[i].mChannelDataTbl;
		if (data != nullptr) {
			mPower = mChannelMgrTbl[i].update();
			if (mPower > maxPower)
				maxPower = mPower;
		}
	}

	mPower = maxPower;
	if (mPower > RumbleBase::maxLevel)
		mPower = RumbleBase::maxLevel;
	else if (mPower < 0.0f)
		mPower = 0.0f;

	if (mPower > RumbleMgr::mPowerThreshold)
		mMotorTimer = RumbleMgr::mMotorTimerPeriod;

	if (mMotorCoolingDown)
		mPower = 0.0f;

	return mPower;
}

RumbleMgr::RumbleMgr(bool controller1, bool controller2, bool controller3,
                     bool controller4)
{
	bool enable[maxContNum];

	mPower = 0.0f;
	mTimer = 0.0f;

	enable[0] = controller1;
	enable[1] = controller2;
	enable[2] = controller3;
	enable[3] = controller4;

	for (int i = 0; i < maxContNum; i++) {
		mControllerMgrTbl[i] = nullptr;
		mRumbleBaseTbl[i]    = nullptr;

		if (enable[i]) {
			mControllerMgrTbl[i] = new RumbleControllerMgr();
			mRumbleBaseTbl[i]    = new RumbleBase(i);
		}
	}

	mChannelDataMgr = nullptr;
	mChannelDataMgr = new RumbleChannelDataMgr();
	mActive         = true;
	mPaused         = false;
	mStopHard       = true;
}

void RumbleMgr::init()
{
	mPower = 0.0f;
	mTimer = 0.0f;

	for (int i = 0; i < maxContNum; i++) {
		if (mControllerMgrTbl[i] != nullptr) {
			mControllerMgrTbl[i]->init();
			mRumbleBaseTbl[i]->init();
		}
	}

	mChannelDataMgr->init();
	mActive   = true;
	mPaused   = false;
	mStopHard = true;
}

void RumbleMgr::reset()
{
	mPower = 0.0f;
	mTimer = 0.0f;

	for (int i = 0; i < maxContNum; i++) {
		if (mControllerMgrTbl[i] != nullptr) {
			mControllerMgrTbl[i]->reset();
			mRumbleBaseTbl[i]->stop();
			mRumbleBaseTbl[i]->init();
		}
	}

	mPaused = false;
}

void RumbleMgr::start(int channelDataIdx, f32* multiplierF)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, 1, multiplierF);
}

void RumbleMgr::start(int channelDataIdx, Vec* worldPos)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, 1, worldPos);
}

void RumbleMgr::start(int channelDataIdx, MtxPtr mtx)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, 1, mtx);
}

void RumbleMgr::start(int channelDataIdx, int repeatCount, f32* multiplierF)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, repeatCount, multiplierF);
}

void RumbleMgr::start(int channelDataIdx, int repeatCount, Vec* worldPos)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, repeatCount, worldPos);
}

void RumbleMgr::start(int channelDataIdx, int repeatCount, MtxPtr mtx)
{
	int controllerIdx = 0;
	start(controllerIdx, channelDataIdx, repeatCount, mtx);
}

void RumbleMgr::start(int controllerIdx, int channelDataIdx, int repeatCount,
                      f32* multiplierF)
{
	if (controllerIdx >= 0 && controllerIdx < maxContNum && !mPaused && mActive
	    && mControllerMgrTbl[controllerIdx] != nullptr) {
		mControllerMgrTbl[controllerIdx]->start(channelDataIdx, repeatCount,
		                                        multiplierF);
	}
}

void RumbleMgr::start(int controllerIdx, int channelDataIdx, int repeatCount,
                      Vec* worldPos)
{
	if (controllerIdx >= 0 && controllerIdx < maxContNum && !mPaused && mActive
	    && mControllerMgrTbl[controllerIdx] != nullptr) {
		mControllerMgrTbl[controllerIdx]->start(channelDataIdx, repeatCount,
		                                        worldPos);
	}
}

void RumbleMgr::start(int controllerIdx, int channelDataIdx, int repeatCount,
                      MtxPtr mtx)
{
	if (controllerIdx >= 0 && controllerIdx < maxContNum && !mPaused && mActive
	    && mControllerMgrTbl[controllerIdx] != nullptr) {
		Vec worldPos;
		worldPos.x = mtx[3][0];
		worldPos.y = mtx[3][1];
		worldPos.z = mtx[3][2];

		mControllerMgrTbl[controllerIdx]->start(channelDataIdx, repeatCount,
		                                        &worldPos);
	}
}

void RumbleMgr::stop()
{
	for (int i = 0; i < maxContNum; i++)
		if (mControllerMgrTbl[i] != nullptr)
			mControllerMgrTbl[i]->stop();
}

void RumbleMgr::stop(int channelDataIdx)
{
	int controllerIdx = 0;
	stop(controllerIdx, channelDataIdx);
}

void RumbleMgr::stop(int controllerIdx, int channelDataIdx)
{
	if (controllerIdx >= 0 && controllerIdx < maxContNum && !mPaused && mActive
	    && mControllerMgrTbl[controllerIdx] != nullptr)
		mControllerMgrTbl[controllerIdx]->stop(channelDataIdx);
}

void RumbleMgr::update()
{
	f32 updateRate = 1.0f / SMSGetVSyncTimesPerSec();

	if (mPaused || !mActive)
		return;

	for (int i = 0; i < maxContNum; i++) {
		if (mControllerMgrTbl[i] != nullptr) {
			if (!mControllerMgrTbl[i]->channelMgrIsAllFree()) {
				mPower = mControllerMgrTbl[i]->update();

				if (mTimer > 0.0f)
					mPower *= (1.0f - mPower) * (mTimer / pauseTimerMax) + 1.0f;

				if (mPower > RumbleBase::maxLevel)
					mPower = RumbleBase::maxLevel;
				else if (mPower < 0.0f)
					mPower = 0.0f;

				mRumbleBaseTbl[i]->update(mPower, mStopHard);
			} else {
				mRumbleBaseTbl[i]->stop();
				mRumbleBaseTbl[i]->init();
			}

			mControllerMgrTbl[i]->updateMotorCount();
		}
	}

	if (mTimer > 0.0f)
		mTimer -= updateRate;
}

void RumbleMgr::setActive(bool active)
{
	mActive = active;
	if (!mActive)
		reset();
}

void RumbleMgr::startPause()
{
	for (int i = 0; i < maxContNum; i++)
		if (mRumbleBaseTbl[i] != nullptr)
			mRumbleBaseTbl[i]->stop();

	mPaused = true;
}

void RumbleMgr::finishPause()
{
	mTimer  = pauseTimerMax;
	mPaused = false;
}

void RumbleMgr::changePause()
{
	if (mPaused)
		finishPause();
	else
		startPause();
}

void RumbleMgr::changeMode()
{
	if (mStopHard)
		mStopHard = false;
	else
		mStopHard = true;
}
