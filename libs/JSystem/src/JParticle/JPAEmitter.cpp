#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JParticle/JPAParticle.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>
#include <JSystem/JParticle/JPASweepShape.hpp>
#include <JSystem/JParticle/JPAMath.hpp>
#include <JSystem/JParticle/JPAEmitterLoader.hpp>
#include <JSystem/JSupport/JSUMemoryInputStream.hpp>

static JPAEmitterInfo JPAEmitterInfoObj;

JPAEmitterInfo* JPAGetEmitterInfoPtr() { return &JPAEmitterInfoObj; }

JPABaseEmitter::JPABaseEmitter()
    : unk0(this)
    , mRng(0)
{
	MTXIdentity(mGlobalRotation);

	mGlobalDynamicsScale.set(1.0f, 1.0f, 1.0f);

	mGlobalParticleScale.set(1.0f, 1.0f, 1.0f);

	unk16C.zero();
	mGlobalTranslation.zero();

	mChildSpawnTimer = 0.0f;

	mEmitTimer = 0.0f;

	mEmitRate = 1.0f;

	unk110                = nullptr;
	unk114                = nullptr;
	mEmitterDataBlockInfo = nullptr;

	mParticlesCreateChildren = 0;

	initStatus(0);
	setStatus(STATUS_FIRST_EMIT | STATUS_EMIT_NEXT_FRAME);
	mRng.setSeed(JPAEmitterInfoObj.unk8.get_bit32());
}

f32 JPABaseEmitter::getFovy() { return JPAEmitterInfoObj.mFovy; }

f32 JPABaseEmitter::getAspect() { return JPAEmitterInfoObj.mAspect; }

JPAParticle* JPABaseEmitter::newParticle()
{
	JPAParticle* particle
	    = (JPAParticle*)mManager->mParticleList.getFirst()->getObject();

	mManager->mParticleList.remove(particle->getLinkBufferPtr());
	particle->setStatus(JPABaseParticle::FLAG_JUST_BORN);

	return particle;
}

void JPABaseEmitter::deleteBaseParticle(JPABaseParticle* particle,
                                        JSUList<JPABaseParticle>* list)
{
	particle->init();
	list->remove(particle->getLinkBufferPtr());
	mManager->mParticleList.prepend(particle->getLinkBufferPtr());
}

void JPABaseEmitter::deleteParticle(JPABaseParticle* particle) { }

void JPABaseEmitter::deleteAllParticle()
{
	JSUList<JPABaseParticle>* list = &mParticleList;
	JSULink<JPABaseParticle>* it;
	JSULink<JPABaseParticle>* next;

	for (it = list->getFirst(); it != list->getEnd(); it = next) {
		next = it->getNext();
		deleteBaseParticle(it->getObject(), list);
	}

	list = &mChildParticleList;
	for (it = list->getFirst(); it != list->getEnd(); it = next) {
		next = it->getNext();
		deleteBaseParticle(it->getObject(), list);
	}
}

void JPABaseEmitter::createChildParticle(JPABaseParticle* parent)
{
	JGeometry::TVec3<f32> local_c0(0.0f, 0.0f, 0.0f);

	JPASweepShape* sweepShape = mEmitterDataBlockInfo->getSweepShape();
	int count                 = sweepShape->getRate();

	JGeometry::TVec3<f32> parentUnk20;
	parentUnk20.set(parent->mLocalPosition);
	JGeometry::TVec3<f32> parentUnk14;
	parentUnk14.set(parent->unk14);

	JPAEmitterInfo& eio = JPAEmitterInfoObj;
	bool ignoreFields   = false;
	if (!eio.mChildrenAffectedByFields)
		ignoreFields = true;

	for (int i = 0; i < count; ++i) {
		if (mManager->mParticleList.getNumLinks() == 0)
			break;

		JPAParticle* particle = newParticle();
		mChildParticleList.prepend(particle->getLinkBufferPtr());

		particle->setStatus(JPABaseParticle::FLAG_UNK4);
		particle->mLifeProgress = 0.0f;

		f32 life            = (f32)sweepShape->getLife();
		particle->mLifetime = life;
		particle->unk50     = unk114;

		if (ignoreFields) {
			particle->setStatus(JPABaseParticle::FLAG_IGNORE_FIELDS);
		} else {
			particle->mDragForce        = parent->getDragForce();
			particle->mCurrentDragForce = parent->getCurrentDragForce();
		}

		particle->mFieldVelocity.set(local_c0);

		f32 velInhRate = sweepShape->getVelInhRate();
		if (velInhRate != 0.0f) {
			JGeometry::TVec3<f32> baseVel;
			baseVel.scale(velInhRate, parent->accessBaseVelVec());
			JGeometry::TVec3<f32> fVel;
			fVel.scale(velInhRate, parent->accessFVelVec());
			particle->setBaseVelVec(baseVel);
			particle->mFieldAcceleration.set(fVel);
		} else {
			particle->setBaseVelVec(local_c0);
			particle->mFieldAcceleration.set(local_c0);
		}

		f32 baseVel = sweepShape->getBaseVel();
		if (baseVel != 0.0f) {
			f32 f18 = (baseVel * sweepShape->getBaseVelRndm()) * getRandomRF();
			f18 += baseVel;

			JGeometry::TVec3<f32> vec(getRandomSF(), getRandomSF(),
			                          getRandomSF());
			vec.setLength(f18);
			particle->addBaseVelVec(vec);
		}

		particle->unk68.set(JGeometry::TVec3<f32>(0.0f, -1.0f, 0.0f));

		particle->unk78           = sweepShape->getMoment();
		particle->mAirResistance  = parent->getAirResistance();
		particle->mDynamicsWeight = parent->getDynamicsWeight();
		particle->setVelocity();

		if (checkFlag(EMIT_FLAG_FOLLOW_EMITTER_CHILD))
			particle->setStatus(JPABaseParticle::FLAG_FOLLOW_EMITTER);

		particle->unk14.set(parentUnk14);
		particle->mLocalPosition.set(parentUnk20);

		f32 sweepShapeUnk8 = sweepShape->getPosRndm();
		if (sweepShapeUnk8 != 0.0f) {
			Mtx rotMtx;
			JPAGetXYRotateMtx(mRng.get(), mRng.get(), rotMtx);
			JGeometry::TVec3<f32> vec(0.0f, 0.0f,
			                          getRandomF() * sweepShapeUnk8);
			MTXMultVec(rotMtx, vec, vec);
			particle->mLocalPosition.add(vec);
		}

		mDraw.initChild(parent, particle);
		particle->unk54 = parent->unk54;
	}
}

void JPABaseEmitter::getEmitterGlobalTranslation(JGeometry::TVec3<f32>& vec)
{
	TPosition3f local_3c;
	MTXScale(local_3c, mGlobalDynamicsScale.x, mGlobalDynamicsScale.y,
	         mGlobalDynamicsScale.z);
	MTXConcat(mGlobalRotation, local_3c, local_3c);
	local_3c.setTrans(mGlobalTranslation);
	local_3c.mult(mTrans, vec);
}

void JPABaseEmitter::calcEmitterGlobalParams()
{
	JPAEmitterInfo& eio = JPAEmitterInfoObj;

	eio.mCurrentEmitter      = this;
	eio.mCurrentFieldManager = &mFieldManager;

	if (mEmitterDataBlockInfo->getSweepShape() != nullptr
	    && mEmitterDataBlockInfo->getSweepShape()->mChildrenAffectedByFields)
		eio.mChildrenAffectedByFields = true;
	else
		eio.mChildrenAffectedByFields = false;

	JPAGetXYZRotateMtx(mRot.x * 182, mRot.y * 182, mRot.z * 182, eio.unkCC);
	TPosition3f emitterMtx;
	MTXCopy(eio.unkCC, emitterMtx);

	eio.unk30.set(mScale);

	Mtx scaleMtx;
	MTXScale(scaleMtx, mScale.x, mScale.y, mScale.z);
	MTXConcat(eio.unkCC, scaleMtx, eio.unkFC);
	emitterMtx.setTrans(mTrans);

	eio.unk18.set(mGlobalDynamicsScale);
	eio.unk30.mul(mGlobalDynamicsScale);

	eio.unkC.scale(1.0f, eio.unk18);

	MTXScale(eio.unk9C, mGlobalDynamicsScale.x, mGlobalDynamicsScale.y,
	         mGlobalDynamicsScale.z);

	MTXCopy(mGlobalRotation, eio.unk6C);
	MTXConcat(eio.unk6C, eio.unkCC, eio.unkCC);
	MTXConcat(eio.unk6C, eio.unkFC, eio.unkFC);
	MTXConcat(eio.unk6C, eio.unk9C, eio.unk9C);

	eio.unk9C.setTrans(mGlobalTranslation);

	MTXConcat(eio.unk9C, emitterMtx, emitterMtx);
	eio.unk24.set(emitterMtx[0][3], emitterMtx[1][3], emitterMtx[2][3]);

	eio.mEmitterAxisX.set(eio.unkCC[0][0], eio.unkCC[1][0], eio.unkCC[2][0]);
	eio.mEmitterAxisY.set(eio.unkCC[0][1], eio.unkCC[1][1], eio.unkCC[2][1]);
	eio.mEmitterAxisZ.set(eio.unkCC[0][2], eio.unkCC[1][2], eio.unkCC[2][2]);

	JGeometry::TVec3<f32> local_84(0.0f, 0.0f, 1.0f);
	JGeometry::TVec3<f32> local_90;
	local_90.normalize(mEmitterDirection);

	eio.unk3C.set(local_90.x, local_90.y, local_90.z);
	if (local_90 == local_84) {
		MTXIdentity(eio.unk12C);
	} else {
		JPAVecToRotaMtx(eio.unk12C, local_90, local_84);
	}
}

void JPABaseEmitter::loadBaseEmitterBlock(JPADataBlock* block)
{
	s16 fix;
	JGeometry::TVec3<s16> fixVec;
	JGeometry::TVec3<f32> floatVec;

	JSUMemoryInputStream stream2(block->getRawData(),
	                             *(u32*)(block->getRawData() + 4));

	JSUInputStream& stream = stream2;
	stream.skip(0xC);
	stream.read(&mScale, sizeof(mScale));
	stream.read(&mTrans, sizeof(mTrans));
	stream.read(&mRot, sizeof(mRot));
	stream >> mVolumeType;
	stream >> mEmitInterval;
	stream.skip(2);
	stream >> mVolumeSubdivision;
	stream >> mChildSpawnRate;
	stream >> fix;
	mChildSpawnRateVariance = JPAConvertFixToFloat(fix);
	stream >> fix;
	mMaxFrame = fix;
	stream >> mStartFrame;
	stream >> mVolumeSize;
	stream >> fix;
	mVolumeYawSweep = JPAConvertFixToFloat(fix);
	stream >> fix;
	mVolumeMinRadius = JPAConvertFixToFloat(fix);
	stream >> mBaseLifetime;
	stream >> fix;
	mLifetimeRandomScale = JPAConvertFixToFloat(fix);
	stream >> fix;
	mBaseWeight = JPAConvertFixToFloat(fix);
	stream >> fix;
	mWeightRandomScale = JPAConvertFixToFloat(fix);
	stream >> fix;
	unk1C4 = JPAConvertFixToFloat(fix);
	stream >> fix;
	unk1CC = JPAConvertFixToFloat(fix);
	stream >> fix;
	mBaseAirResistance = JPAConvertFixToFloat(fix);
	stream >> fix;
	mAirResistanceVariance = JPAConvertFixToFloat(fix);
	stream >> unk1FC;
	stream >> unk200;
	stream >> unk204;
	stream >> unk208;
	stream >> unk1C8;

	stream.read(&fixVec, sizeof(fixVec));
	JPAConvertFixVecToFloatVec(floatVec, fixVec);
	mEmitterDirection.normalize(floatVec);
	stream >> fix;
	unk1E4 = JPAConvertFixToFloat(fix);
	stream >> mEmitFlags;
	stream >> mKeyAnmTypeMask;
}

void JPABaseEmitter::executeBeforeCallBack()
{
	if (unk110)
		unk110->execute(this);
}

void JPABaseEmitter::executeAfterCallBack()
{
	if (unk110)
		unk110->executeAfter(this);
}

void JPABaseEmitter::drawEmitterCallBack()
{
	if (unk110)
		unk110->draw(this);
}

JPABaseParticle* JPABaseEmitter::createParticle()
{
	JPAEmitterInfo& eio = JPAEmitterInfoObj;

	if (mManager->mParticleList.getNumLinks() != 0) {
		JPAParticle* particle = newParticle();
		mParticleList.prepend(particle->getLinkBufferPtr());

		if (checkFlag(EMIT_FLAG_FOLLOW_EMITTER))
			particle->setStatus(JPABaseParticle::FLAG_FOLLOW_EMITTER);

		particle->unk14.set(eio.unk24);

		s32 emitIndex;
		s32 emitCount;
		s16 yaw;
		s16 pitch;

		if (checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
			emitIndex = eio.mVolumeEmitIdx;
			emitCount = (s16)JPAEmitterInfoObj.mEmitCount;

			if (mVolumeType == VOLUME_TYPE_SPHERE) {
				pitch = eio.mSphereCurrentPitch;
				yaw   = eio.mSphereCurrentYaw;

				eio.mSphereParticlesEmittedForCurrentLayer++;
				eio.mSphereCurrentYaw += eio.mSphereYawStep;

				if (eio.mSphereParticlesEmittedForCurrentLayer
				    == eio.mSphereParticlesInCurrentLayer) {

					eio.mSphereParticlesEmittedForCurrentLayer = 0;

					if (eio.mHemisphereFlipFlop) {
						eio.mSphereParticlesInCurrentLayer -= 4;
						if (eio.mSphereParticlesInCurrentLayer == 0) {
							eio.mSphereParticlesInCurrentLayer = 1;
						} else {
							eio.mSphereYawStep
							    = (s16)((int)(mVolumeYawSweep * 65536.0f)
							            / (int)eio
							                  .mSphereParticlesInCurrentLayer);
						}
						eio.mSphereCurrentPitch = -eio.mSphereCurrentPitch;
						eio.mSphereCurrentPitch += eio.mSpherePitchStep;
						eio.mHemisphereFlipFlop = false;
					} else {
						eio.mSphereCurrentPitch = -eio.mSphereCurrentPitch;
						eio.mHemisphereFlipFlop = true;
					}
					eio.mSphereCurrentYaw = 0;
				}
			}
		}

		JGeometry::TVec3<f32> axisDirection;
		JGeometry::TVec3<f32> direction;
		JGeometry::TVec3<f32> position;

		f32 volumeSize = (f32)mVolumeSize;

		particle->unk68.zero();

		switch (mVolumeType) {
		case VOLUME_TYPE_POINT: {
			position.zero();
			break;
		}
		case VOLUME_TYPE_LINE: {
			f32 z;
			if (checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
				z = (volumeSize * (f32)emitIndex) / (f32)(emitCount - 1)
				    - volumeSize / 2.0f;
			} else {
				z = volumeSize * getRandomSF();
			}
			position.set(0.0f, 0.0f, z);
			break;
		}
		case VOLUME_TYPE_CIRCLE: {
			Mtx rotMtx;

			if (checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
				yaw = (emitIndex << 16) / emitCount;
			} else {
				// the pitch is drawn too, but a circle only uses the yaw
				yaw   = mRng.get();
				pitch = mRng.get();
			}

			if (mVolumeYawSweep < 1.0f) {
				JPAGetYRotateMtx(yaw * mVolumeYawSweep, rotMtx);
			} else {
				JPAGetYRotateMtx(yaw, rotMtx);
			}

			f32 distance = getRandomF();
			if (checkFlag(EMIT_FLAG_FIXED_DENSITY)) {
				distance = JPASqrtf(distance);
			}

			f32 r = volumeSize
			        * (mVolumeMinRadius + distance * (1.0f - mVolumeMinRadius));
			position.set(0.0f, 0.0f, r);

			MTXMultVec(rotMtx, &position, &position);
			break;
		}
		case VOLUME_TYPE_CUBE: {
			position.set(getRandomSF() * volumeSize, getRandomSF() * volumeSize,
			             getRandomSF() * volumeSize);
			break;
		}
		case VOLUME_TYPE_SPHERE: {
			Mtx local_408;

			if (checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
				JPAGetXYRotateMtx(pitch, yaw, local_408);
			} else {
				if (mVolumeYawSweep < 1.0f) {
					f32 y = mVolumeYawSweep * getRandomSS();
					JPAGetXYRotateMtx(getRandomRS(), y, local_408);
				} else {
					JPAGetXYZRotateMtx(mRng.get(), mRng.get(), mRng.get(),
					                   local_408);
				}
			}

			f32 distance = getRandomF();
			if (checkFlag(EMIT_FLAG_FIXED_DENSITY))
				distance = JPASqrtf(distance);

			f32 r = volumeSize
			        * (mVolumeMinRadius + distance * (1.0f - mVolumeMinRadius));
			position.set(0.0f, 0.0f, r);

			MTXMultVec(local_408, &position, &position);
			break;
		}
		case VOLUME_TYPE_CYLINDER: {
			if (mVolumeYawSweep < 1.0f) {
				pitch = mVolumeYawSweep * getRandomSS();
			} else {
				pitch = mRng.get();
			}

			f32 distance = getRandomF();
			if (checkFlag(EMIT_FLAG_FIXED_DENSITY)) {
				distance = JPASqrtf(distance);
			}

			f32 r = volumeSize
			        * (mVolumeMinRadius + distance * (1.0f - mVolumeMinRadius));

			position.x = r * JMASSin(pitch);
			position.y = (2.0f * volumeSize) * getRandomSF();
			position.z = r * JMASCos(pitch);
			break;
		}
		case VOLUME_TYPE_TORUS: {
			if (mVolumeYawSweep < 1.0f) {
				pitch = mVolumeYawSweep * getRandomSS();
			} else {
				pitch = mRng.get();
			}

			Mtx afStack_170;
			JPAGetYRotateMtx(pitch, afStack_170);

			position.x = volumeSize * JMASSin(pitch);
			position.y = 0.0f;
			position.z = volumeSize * JMASCos(pitch);

			JGeometry::TVec3<f32> local_3C8;

			f32 rad = volumeSize * mVolumeMinRadius;
			s16 phi = mRng.get();

			local_3C8.x = 0.0f;
			local_3C8.y = rad * JMASSin(phi);
			local_3C8.z = rad * JMASCos(phi);

			MTXMultVec(afStack_170, &local_3C8, &local_3C8);
			position += local_3C8;
			axisDirection.set(local_3C8);
			break;
		}
		}

		if (mVolumeType != VOLUME_TYPE_TORUS)
			axisDirection.set(position.x, 0.0f, position.z);

		direction.mul(position, eio.unk30);

		MTXMultVec(eio.unkFC, position, particle->mLocalPosition);

		f32 random_scale = unk1C4 * getRandomRF() + 1.0f;

		JGeometry::TVec3<f32> omniVelocity(0.0f, 0.0f, 0.0f);
		JGeometry::TVec3<f32> axisVelocity(0.0f, 0.0f, 0.0f);
		JGeometry::TVec3<f32> randomVelocity(0.0f, 0.0f, 0.0f);
		JGeometry::TVec3<f32> directionalVelocity(0.0f, 0.0f, 0.0f);

		if (unk1FC != 0.0f) {
			if (mVolumeType == VOLUME_TYPE_POINT) {
				direction.set(getRandomSF(), getRandomSF(), getRandomSF());
				omniVelocity.set(direction);
				omniVelocity.setLength(unk1FC);
			} else {
				omniVelocity.set(direction);
				omniVelocity.setLength(unk1FC);
			}
		}

		if (unk200 != 0.0f) {
			if (mVolumeType == VOLUME_TYPE_POINT) {
				if (checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
					yaw = (emitIndex << 16) / emitCount;
					direction.set(JMASSin(yaw), 0.0f, JMASCos(yaw));
				} else {
					direction.set(getRandomSF(), 0.0f, getRandomSF());
				}
				axisVelocity.set(direction);
				axisVelocity.setLength(unk200);
			} else {
				axisVelocity.setLength(axisDirection, unk200);
			}
		}

		if (unk204 != 0.0f) {
			randomVelocity.set(getRandomSF(), getRandomSF(), getRandomSF());
			randomVelocity.scale(unk204);
		}

		if (unk208 != 0.0f) {
			if (unk1E4 > 0.0f) {
				directionalVelocity.set(0.0f, 0.0f, 1.0f);
				Mtx temp;
				s16 y = (32768.0f * getRandomRF()) * unk1E4;
				JPAGetYZRotateMtx(y, mRng.get(), temp);
				MTXConcat(eio.unk12C, temp, temp);
				MTXMultVec(temp, &directionalVelocity, &directionalVelocity);
			} else {
				directionalVelocity.set(eio.unk3C);
			}
			directionalVelocity *= unk208;
		}

		JGeometry::TVec3<f32> local_35c;
		local_35c.x = omniVelocity.x + axisVelocity.x + randomVelocity.x
		              + directionalVelocity.x;
		local_35c.y = omniVelocity.y + axisVelocity.y + randomVelocity.y
		              + directionalVelocity.y;
		local_35c.z = omniVelocity.z + axisVelocity.z + randomVelocity.z
		              + directionalVelocity.z;

		if (unk1C4 != 0.0f)
			local_35c *= random_scale;

		if (checkFlag(EMIT_FLAG_INHERIT_SCALE)) {
			local_35c.mul(mScale);
		}

		MTXMultVec(eio.unkCC, &local_35c, &local_35c);
		particle->setBaseVelVec(local_35c);

		JGeometry::TVec3<f32> local_350;
		local_350.normalize(local_35c);
		JGeometry::TVec3<f32> local_340 = local_350;
		particle->unk68.set(local_340);

		f32 dynamics_scale = 0.0f;
		if (unk1C8 != 0.0f) {
			dynamics_scale = unk1C8 * (unk1CC * getRandomRF() + 1.0f);
		}
		particle->unk78 = dynamics_scale;

		f32 air = mBaseAirResistance + mAirResistanceVariance * getRandomSF();
		if (air > 1.0f)
			air = 1.0f;
		particle->mAirResistance = air;

		particle->mDynamicsWeight
		    = mBaseWeight * (1.0f - mWeightRandomScale * getRandomF());

		particle->initGlobalPosition();
		particle->mLifeProgress = 0.0f;

		f32 life = (f32)mBaseLifetime;
		if (mLifetimeRandomScale != 0.0f) {
			life *= 1.0f - mLifetimeRandomScale * getRandomF();
		}
		particle->mLifetime = life;
		particle->unk50     = unk114;
		mDraw.initParticle(particle);

		return particle;
	}

	return nullptr;
}

void JPABaseEmitter::calcCurrentRateTimerStep()
{
	if (mEmitInterval == 0) {
		mEmitRate = 1.0f;
	} else {
		mEmitRate = 1.0f / (mEmitInterval + 1.0f) + 1e-07f;
	}
}

int JPABaseEmitter::calcCreateParticle()
{
	int numToCreate = 0;

	JPAEmitterInfo& eio = JPAEmitterInfoObj;

	if (checkStatus(STATUS_EMIT_NEXT_FRAME)) {

		if (!checkFlag(EMIT_FLAG_FIXED_INTERVAL)) {
			f32 createRate = mChildSpawnRate;

			if (mChildSpawnRateVariance != 0.0f) {
				createRate
				    += createRate * mChildSpawnRateVariance * getRandomRF();
			}

			mChildSpawnTimer += createRate;

			if (mChildSpawnTimer >= 1.0f) {
				numToCreate = (s32)mChildSpawnTimer;
				mChildSpawnTimer
				    = mChildSpawnTimer - (f32)(s32)mChildSpawnTimer;
			} else if (createRate > 0.0f && checkStatus(STATUS_FIRST_EMIT)) {
				numToCreate = 1;
			} else {
				numToCreate = 0;
			}
		} else {
			if (mVolumeType == VOLUME_TYPE_SPHERE) {

				eio.mSphereParticlesEmittedForCurrentLayer = 0;
				eio.mSphereCurrentPitch                    = 0;
				eio.mSphereCurrentYaw                      = 0;
				eio.mSphereParticlesInCurrentLayer         = 2;
				eio.mHemisphereFlipFlop                    = true;
				eio.mSphereParticlesInCurrentLayer         = 0;

				numToCreate = 2;
				for (int i = 0; i < mVolumeSubdivision; ++i) {
					numToCreate += eio.mSphereParticlesInCurrentLayer;
					eio.mSphereParticlesInCurrentLayer += 4;
					numToCreate += eio.mSphereParticlesInCurrentLayer;
				}

				// 65536 is 360 degree
				s32 sweep = (s32)(65536.0f * mVolumeYawSweep);
				eio.mSphereYawStep
				    = (s16)(sweep / eio.mSphereParticlesInCurrentLayer);
				// 90 degrees divided by the number of layers
				eio.mSpherePitchStep = (s16)(65536 / 4 / mVolumeSubdivision);
			} else if (mVolumeType == VOLUME_TYPE_CIRCLE
			           || mVolumeType == VOLUME_TYPE_LINE) {
				numToCreate = mVolumeSubdivision;
			}
		}

		JPAEmitterInfoObj.mEmitCount = (s16)numToCreate;

		numToCreate = checkStatus(STATUS_STOP_EMIT) ? 0 : numToCreate;

		if (numToCreate != 0) {
			for (int i = 0; i < numToCreate; ++i) {
				eio.mVolumeEmitIdx = i;
				if (createParticle() == nullptr)
					break;
			}
		}
	}

	if (mEmitRate == 1.0f) {
		setStatus(STATUS_EMIT_NEXT_FRAME);
	} else {
		mEmitTimer += mEmitRate;

		if (mEmitTimer >= 1.0f) {
			mEmitTimer -= 1.0f;
			setStatus(STATUS_EMIT_NEXT_FRAME);
		} else {
			clearStatus(STATUS_EMIT_NEXT_FRAME);
		}
	}

	clearStatus(STATUS_FIRST_EMIT);

	return numToCreate;
}

bool JPABaseEmitter::checkStartFrame()
{
	if ((s16)unk18.getFrame() >= mStartFrame)
		return true;

	unk18.incFrame();
	return false;
}

bool JPABaseEmitter::checkMaxFrame()
{
	if (isContinuousParticle())
		return false;

	if (mMaxFrame < 0) {
		setStatus(STATUS_ENABLE_DELETE);
		return true;
	}

	if ((s32)unk10.getFrame() >= mMaxFrame) {
		setStatus(STATUS_ENABLE_DELETE);

		if (checkStatus(STATUS_IMMORTAL))
			return false;

		return true;
	}

	return false;
}

void JPABaseEmitter::doParticle()
{
	JSUList<JPABaseParticle>* list = &mParticleList;

	JSULink<JPABaseParticle>* link = list->getFirst();
	while (link) {
		JPABaseParticle* particle      = link->getObject();
		JSULink<JPABaseParticle>* next = link->getNext();

		particle->incTimer();
		if (!particle->checkStatus(JPABaseParticle::FLAG_DEAD)) {
			particle->calcVelocity();
			particle->executeParticleCallBack(this);
			if (!particle->checkStatus(JPABaseParticle::FLAG_DELETE)) {
				mDraw.calcParticle(particle);
				if (particle->checkCreateChildParticle())
					createChildParticle(particle);
				particle->calcGlobalPosition();
			}
		} else {
			particle->setDeleteParticleFlag();
		}

		if (particle->checkStatus(JPABaseParticle::FLAG_DELETE))
			deleteBaseParticle(particle, list);

		link = next;
	}
}

void JPABaseEmitter::doChildParticle()
{
	JSUList<JPABaseParticle>* list = &mChildParticleList;

	JSULink<JPABaseParticle>* link = list->getFirst();
	while (link) {
		JPABaseParticle* particle      = link->getObject();
		JSULink<JPABaseParticle>* next = link->getNext();

		particle->incTimer();
		if (!particle->checkStatus(JPABaseParticle::FLAG_DEAD)) {
			if (particle->getAge() != 0)
				particle->calcVelocity();
			particle->executeParticleCallBack(this);
			if (!particle->checkStatus(JPABaseParticle::FLAG_DELETE)) {
				mDraw.calcChild(particle);
				particle->calcGlobalPosition();
			}
		} else {
			particle->setDeleteParticleFlag();
		}

		if (particle->checkStatus(JPABaseParticle::FLAG_DELETE)) {
			deleteBaseParticle(particle, list);
		}

		link = next;
	}
}

f32 JPABaseEmitter::getKeyValue(f32 time, u16 frame_num, f32* frames)
{
	return JPAGetKeyFrameValue(time, frame_num, frames);
}

void JPABaseEmitter::calcKeyFrameAnime()
{
	u32 keyNum = mEmitterDataBlockInfo->getKeyNum();
	if (!keyNum)
		return;

	u32 mask = mKeyAnmTypeMask;

	JPAKeyFrameAnime** animeFrames = mEmitterDataBlockInfo->getKey();

	u32 bit    = 1;
	u32 bitIdx = 0;

	for (int i = 0; i < keyNum; ++i) {

		u32 stop = false;
		do {
			if ((mask & bit) != 0)
				stop = true;
			bit <<= 1;
			++bitIdx;
		} while (!stop);

		f32 time       = unk10.getFrame();
		u8* animeData  = animeFrames[i]->getRawData();
		f32* keyFrames = (f32*)(animeData + 0x20);
		u8 frameNum    = animeData[0x10];
		if (animeData[0x12] ? true : false) {
			s32 keyFrame = (s32)keyFrames[(frameNum - 1) * 4] + 1;
			s32 tmp      = (s32)unk10.getFrame() / keyFrame;
			time -= tmp * keyFrame;
		}

		switch (bitIdx - 1) {
		case 0:
			mChildSpawnRate = getKeyValue(time, frameNum, keyFrames);
			break;
		case 1:
			mVolumeSize = getKeyValue(time, frameNum, keyFrames);
			break;
		case 2:
			mVolumeYawSweep = getKeyValue(time, frameNum, keyFrames);
			break;
		case 3:
			unk20C = getKeyValue(time, frameNum, keyFrames);
			break;
		case 4:
			mBaseLifetime = getKeyValue(time, frameNum, keyFrames);
			break;
		case 5:
			mBaseWeight = getKeyValue(time, frameNum, keyFrames);
			break;
		case 6:
			unk1FC = getKeyValue(time, frameNum, keyFrames);
			break;
		case 7:
			unk1FC = getKeyValue(time, frameNum, keyFrames);
			break;
		case 8:
			unk208 = getKeyValue(time, frameNum, keyFrames);
			break;
		case 9:
			unk1E4 = getKeyValue(time, frameNum, keyFrames);
			break;
		case 10:
			mDraw.setKeyScl(getKeyValue(time, frameNum, keyFrames));
			break;
		}
	}
}

void JPABaseEmitter::calc()
{
	JPAEmitterInfoObj.mEmitCount = 0;

	if (!checkStatus(STATUS_STOP_CALC))
		calcKeyFrameAnime();

	executeBeforeCallBack();

	if (!checkStatus(STATUS_STOP_CALC)) {
		calcEmitterGlobalParams();
		mDraw.calc();
		mFieldManager.calcFieldParams();
		if (!checkStatus(STATUS_ENABLE_DELETE))
			calcCreateParticle();
	}

	executeAfterCallBack();

	if (!checkStatus(STATUS_STOP_CALC)) {
		doParticle();
		doChildParticle();
		unk10.incFrame();
	}
}

void JPABaseEmitter::setGlobalRMatrix(MtxPtr) { }

void JPABaseEmitter::setGlobalRTMatrix(MtxPtr param_1)
{
	JPAGetRMtxTVecElement(param_1, mGlobalRotation, getGlobalTranslation());
}

void JPABaseEmitter::setGlobalSRTMatrix(MtxPtr param_1)
{
	JPAGetRMtxSTVecElement(param_1, mGlobalRotation, getGlobalDynamicsScale(),
	                       getGlobalTranslation());
}

void JPABaseEmitter::getPivotX() { }

void JPABaseEmitter::getPivotY() { }
