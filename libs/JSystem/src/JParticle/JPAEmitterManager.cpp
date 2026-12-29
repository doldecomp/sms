#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JParticle/JPAParticle.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JParticle/JPAField.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>
#include <JSystem/JKernel/JKRHeap.hpp>
#include <JSystem/JKernel/JKRSolidHeap.hpp>
#include <macros.h>

JPAEmitterManager::JPAEmitterManager(JPAResourceManager* resMgr, s32 ptclNum,
                                     s32 emtrNum, s32 fieldNum,
                                     JKRHeap* pParentHeap)
    : unk3C(0.0f)
    , unk40(1.0f)
{
	if (!pParentHeap)
		pParentHeap = JKRHeap::getCurrentHeap();

	u32 bytesForParticles = ALIGN_NEXT(ptclNum * sizeof(JPAParticle), 0x20)
	                        + ALIGN_NEXT(sizeof(JKRSolidHeap), 0x10);
	mParticleHeap = JKRCreateSolidHeap(bytesForParticles, pParentHeap, false);
	if (mParticleHeap) {
		for (int i = 0; i < ptclNum; ++i) {
			JPABaseParticle* particle = new (mParticleHeap, 0) JPAParticle;
			mParticleList.prepend(particle->getLinkBufferPtr());
			particle->init();
		}
	}

	u32 bytesForEmitters = ALIGN_NEXT(emtrNum * sizeof(JPABaseEmitter), 0x20)
	                       + ALIGN_NEXT(sizeof(JKRSolidHeap), 0x10);
	mEmitterHeap = JKRCreateSolidHeap(bytesForEmitters, pParentHeap, false);
	if (mEmitterHeap) {
		for (int i = 0; i < emtrNum; ++i) {
			JPABaseEmitter* emitter = new (mEmitterHeap, 0) JPABaseEmitter;
			mEmitterList.prepend(emitter->getLinkBufferPtr());
		}
	}

	u32 bytesForFields = ALIGN_NEXT(fieldNum * sizeof(JPABaseField), 0x20)
	                     + ALIGN_NEXT(sizeof(JKRSolidHeap), 0x10);
	mFieldsHeap = JKRCreateSolidHeap(bytesForFields, pParentHeap, false);
	if (mFieldsHeap) {
		for (int i = 0; i < fieldNum; ++i) {
			JPABaseField* field = new (mFieldsHeap, 0) JPABaseField;
			mFieldsList.prepend(field->getLinkBufferPtr());
		}
	}

	mPtclNum  = ptclNum;
	mEmtrNum  = emtrNum;
	mFieldNum = fieldNum;

	mResourceManagers[0] = resMgr;

	for (int i = 1; i < 8; ++i) {
		mResourceManagers[i] = nullptr;
	}

	unkC4 = 0;

	for (int i = 0; i < 2; ++i) {
		unkC8[i][0]  = nullptr;
		unkC8[i][1]  = nullptr;
		unkC8[i][2]  = nullptr;
		unkC8[i][3]  = nullptr;
		unkC8[i][4]  = nullptr;
		unkC8[i][5]  = nullptr;
		unkC8[i][6]  = nullptr;
		unkC8[i][7]  = nullptr;
		unkC8[i][8]  = nullptr;
		unkC8[i][9]  = nullptr;
		unkC8[i][10] = nullptr;
		unkC8[i][11] = nullptr;
		unkC8[i][12] = nullptr;
		unkC8[i][13] = nullptr;
		unkC8[i][14] = nullptr;
		unkC8[i][15] = nullptr;
	}
}

u32 JPAEmitterManager::getEmitterNumber()
{
	u32 num = 0;

	for (int i = 0; i < 8; ++i)
		num += mActiveEmitters[i].getNumLinks();

	return num;
}

u32 JPAEmitterManager::getParticleNumber()
{
	u32 num = 0;

	for (int i = 0; i < 8; ++i) {
		JSUList<JPABaseEmitter>* list = &mActiveEmitters[i];

		for (JSULink<JPABaseEmitter>* link = list->getFirst();
		     link != list->getEnd(); link  = link->getNext())
            num += link->getObject()->getParticleNumber();
	}

	return num;
}

u32 JPAEmitterManager::getFieldNumber()
{
	u32 num = 0;

	for (int i = 0; i < 8; ++i) {
		JSUList<JPABaseEmitter>* list = &mActiveEmitters[i];

		for (JSULink<JPABaseEmitter>* link = list->getFirst();
		     link != list->getEnd(); link  = link->getNext())
            num += link->getObject()->getFieldManager()->unk0.getNumLinks();
	}

	return num;
}

void JPAEmitterManager::calcBase(u8 group_id)
{
	if (!mActiveEmitters[group_id].getNumLinks())
		return;

	JSUList<JPABaseEmitter>* list = &mActiveEmitters[group_id];

	JSULink<JPABaseEmitter>* next = nullptr;
	for (JSULink<JPABaseEmitter>* link = list->getFirst();
	     link != list->getEnd(); link  = next) {
		next = link->getNext();

		JPABaseEmitter* emitter = link->getObject();

		if (!emitter->checkStartFrame())
			continue;

		if (emitter->checkMaxFrame() != 0 && emitter->getParticleNumber() == 0)
			deleteEmitter(emitter);
		else
			emitter->calc();
	}
	unk3C += unk40;
	if (unk3C < 0.0f)
		unk3C = 0.0f;
}

void JPAEmitterManager::calc()
{
	for (int gid = 0; gid < 8; ++gid)
		calcBase(gid);
}

void JPAEmitterManager::calc(u8 group_id)
{
	if (group_id >= 8)
		return;

	calcBase(group_id);
}

void JPAEmitterManager::drawBase(JPADrawInfo* info, u8 group_id)
{
	JPAGetEmitterInfoPtr()->mFovy   = info->getFovy();
	JPAGetEmitterInfoPtr()->mAspect = info->getAspect();
	if (!mActiveEmitters[group_id].getNumLinks())
		return;

	JSUList<JPABaseEmitter>* list = &mActiveEmitters[group_id];

	for (JSULink<JPABaseEmitter>* link = list->getFirst();
	     link != list->getEnd(); link  = link->getNext()) {

		JPABaseEmitter* emitter = link->getObject();

		if (emitter->isDraw())
			emitter->draw(info->getCameraMtxPtr());
	}
}

void JPAEmitterManager::draw(JPADrawInfo* info)
{
	for (int i = 0; i < 8; ++i)
		drawBase(info, i);
}

void JPAEmitterManager::draw(MtxPtr cam_mtx)
{
	JPADrawInfo info(cam_mtx);

	for (int i = 0; i < 8; ++i)
		drawBase(&info, i);
}

void JPAEmitterManager::draw(JPADrawInfo* info, u8 group_id)
{
	if (group_id >= 8)
		return;

	drawBase(info, group_id);
}

void JPAEmitterManager::draw(MtxPtr cam_mtx, u8 group_id) { }

JPABaseEmitter* JPAEmitterManager::createVolumeEmitter(JPADataBlock* block,
                                                       u8 group_id)
{
	JPABaseEmitter* emitter = nullptr;

	if (mEmitterList.getNumLinks()) {
		emitter = (JPABaseEmitter*)mEmitterList.getFirst()->getObjectPtr();
		mEmitterList.remove(emitter->getLinkBufferPtr());
		new (emitter) JPABaseEmitter;
		mActiveEmitters[group_id].append(emitter->getLinkBufferPtr());
		emitter->loadBaseEmitterBlock(block);
	}

	return emitter;
}

JPABaseEmitter* JPAEmitterManager::createEmitterBase(
    s32 user_index, u8 group_id, u8 res_mgr_id,
    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback)
{
	if (group_id >= 8)
		return nullptr;

	if (getResourceManager(res_mgr_id)) {
		JPAEmitterData* emitterData = getResourceManager(res_mgr_id)
		                                  ->getEmitterResource()
		                                  ->getByUserIndex(user_index);
		if (!emitterData)
			return nullptr;

		JPADataBlockLinkInfo* linkInfo = emitterData->getLinkInfo()[0];
		JPADataBlock* block            = linkInfo->getBaseEmitterBlock();

		JPABaseEmitter* emitter = createVolumeEmitter(block, group_id);

		if (emitter) {
			emitter->mGroupId = group_id;
			emitter->mManager = this;
			emitter->setGlobalPrmColor(0xff, 0xff, 0xff);
			emitter->setGlobalEnvColor(0xff, 0xff, 0xff);
			emitter->setGlobalAlpha(0xff);

			emitter->setFieldList(&mFieldsList);

			int count             = linkInfo->getFieldNum();
			JPADataBlock** blocks = linkInfo->getField();
			for (int i = 0; i < count; ++i) {
				JPADataBlock* block = blocks[i];
				JPABaseField* field = emitter->getFieldManager()->setField(
				    block->getRawData()[0xC]);
				if (field)
					field->loadFieldBlock(block);
			}
			emitter->mEmitterDataBlockInfo = linkInfo;
			if (linkInfo->getSweepShape())
				emitter->mParticlesCreateChildren = true;

			emitter->calcCurrentRateTimerStep();
			emitter->getDraw()->initialize(
			    emitter, getResourceManager(res_mgr_id)->getTextureResource());
			emitter->setEmitterCallBackPtr(emitterCallback);
			emitter->setParticleCallBackPtr(particleCallback);
		}
		return emitter;
	}
	return nullptr;
}

JPABaseEmitter* JPAEmitterManager::createSimpleEmitterID(
    const JGeometry::TVec3<f32>& position, s32 user_index, u8 group_id,
    u8 res_mgr_id, JPACallBackBase<JPABaseEmitter*>* emitterCallback,
    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback)
{
	JPABaseEmitter* result = createEmitterBase(
	    user_index, group_id, res_mgr_id, emitterCallback, particleCallback);

	if (result) {
		result->setGlobalTranslation(position);
		return result;
	}

	return nullptr;
}

JPABaseEmitter* JPAEmitterManager::createSimpleEmitter(
    const JGeometry::TVec3<f32>& position, s32 user_index,
    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback)
{
	return createSimpleEmitterID(position, user_index, 0, 0, emitterCallback,
	                             particleCallback);
}

bool JPAEmitterManager::createEmitter(
    const JGeometry::TVec3<f32>& position, s32 user_index,
    JPACallBackBase<JPABaseEmitter*>* emitterCallback,
    JPACallBackBase2<JPABaseEmitter*, JPABaseParticle*>* particleCallback)
{
	JPABaseEmitter* result = createSimpleEmitterID(
	    position, user_index, 0, 0, emitterCallback, particleCallback);

	if (result) {
		unkC4       = 1;
		unkC8[0][0] = result; // @NOTE: bug?
		return true;
	}

	return false;
}

void JPAEmitterManager::deleteEmitter(JPABaseEmitter* emitter)
{
	emitter->getFieldManager()->deleteAllField();
	mActiveEmitters[emitter->getGroupID()].remove(emitter->getLinkBufferPtr());
	mEmitterList.prepend(emitter->getLinkBufferPtr());
}

void JPAEmitterManager::forceDeleteEmitter(JPABaseEmitter* emitter)
{
	emitter->deleteAllParticle();
	deleteEmitter(emitter);
}

void JPAEmitterManager::forceDeleteAllEmitter()
{
	for (int i = 0; i < 8; ++i) {
		JSUList<JPABaseEmitter>* list = &mActiveEmitters[i];

		JSULink<JPABaseEmitter>* next = nullptr;
		for (JSULink<JPABaseEmitter>* link = list->getFirst();
		     link != list->getEnd(); link  = next) {
			next = link->getNext();
			forceDeleteEmitter(link->getObject());
		}
	}
}
