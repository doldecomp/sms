#include <Enemy/RiccoHook.hpp>
#include <Strategic/Spine.hpp>
#include <Enemy/Graph.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <M3DUtil/MActorAnm.hpp>

#if !defined(VERSION_GMSJ01)
#include <MSound/MSound.hpp>
#include <MSound/MSSetSound.hpp>
#include <MSound/MSoundBGM.hpp>
#include <MSound/SoundEffects.hpp>
#endif

// @non-matching -- the issue seems to stem from the JDrama TNameRefGen
// search/push_back calls.
THookTake::THookTake(TRiccoHook* owner, const char* name)
    : TTakeActor(name)
    , mOwner(owner)
{
	initHitActor(ACTOR_TYPE_ELASTIC_CODE, 1, HIT_CATEGORY_PLAYER,
	             mOwner->getSaveLoadParam()->mSLHitRadius.get(),
	             mOwner->getSaveLoadParam()->mSLHitHeight.get(),
	             mOwner->getSaveLoadParam()->mSLHitRadius.get(),
	             mOwner->getSaveLoadParam()->mSLHitHeight.get());

	static_cast<TIdxGroupObj*>(
	    JDrama::TNameRefGen::search("オブジェクトグループ"))
	    ->getChildren()
	    .push_back(this);
}

MtxPtr THookTake::getTakingMtx() { return nullptr; }

f32 THookTake::getRadiusAtY(f32 y) const
{
	return mOwner->getSaveLoadParam()->mSLHangRadius.get();
}

BOOL THookTake::receiveMessage(THitActor* sender, u32 message)
{
	if (sender->mActorType == ACTOR_TYPE_MARIO) {
		if (message == HIT_MESSAGE_ATTACH) {
			mHeldObject = (TTakeActor*)sender;
			return TRUE;
		}

		if (message == HIT_MESSAGE_THROWN || message == HIT_MESSAGE_DETACH) {
			mHeldObject = nullptr;
			return TRUE;
		}
	}

	return FALSE;
}

void THookTake::perform(u32 cue, JDrama::TGraphics* graphics)
{
	if ((cue & CUE_MOVE) != 0) {
		mPosition = mOwner->getPosition();
		mPosition.y -= 900.0f;
	}

	THitActor::perform(cue, graphics);

	if ((cue & CUE_MOVE) != 0 && mHeldObject != nullptr) {
		moveHeldObject();
	}
}

THookParams::THookParams(const char* path)
    : TSpineEnemyParams(path)
    , PARAM_INIT(mSLHitHeight, 900.0f)
    , PARAM_INIT(mSLHitRadius, 120.0f)
    , PARAM_INIT(mSLHangRadius, 30.0f)
    , PARAM_INIT(mSLMoveSpeed, 4.0f)
{
	TParams::load(mPrmPath);
}

TRiccoHook::TRiccoHook(const char* name)
    : TSpineEnemy(name)
    , mHookTake(nullptr)
    , mTimer(0)
{
}

// @non-matching - stack issues, maybe caused by THookTake ctor?
void TRiccoHook::init(TLiveManager* manager)
{
	TSpineEnemy::init(manager);
	mSpine->initWith(&TNerveRHGraphWander::theNerve());
	onHitFilter(HIT_FILTER_NO_COLLISION);
	mHookTake = new THookTake(this);
	unk124->reset();
	goToShortestNextGraphNode();
	mMarchSpeed = getSaveLoadParam()->mSLMoveSpeed.get();
	mTurnSpeed  = 10.0f;
	onLiveFlag(LIVE_FLAG_NO_BIND);
}

void TRiccoHook::kill() { }

BOOL TRiccoHook::receiveMessage(THitActor* sender, u32 message)
{
	return FALSE;
}

void TRiccoHook::perform(u32 cue, JDrama::TGraphics* graphics)
{
	TSpineEnemy::perform(cue, graphics);
	mHookTake->perform(cue, graphics);
#if defined(VERSION_GMSJ01)
	if ((cue & CUE_MOVE) && mTimer > 0) {
		mTimer--;
	}
#else
	if (cue & CUE_MOVE) {
		if (mTimer > 0) {
			mTimer--;
		} else if (mInstanceIndex & 1) {
			SMSGetMSound()->startSoundActor(MSD_SE_OBJ_CRANE_SIDEMOVE1,
			                                &mPosition, 0, nullptr, 0, 4);
		} else {
			SMSGetMSound()->startSoundActor(MSD_SE_OBJ_CRANE_SIDEMOVE2,
			                                &mPosition, 0, nullptr, 0, 4);
		}
	}
#endif
}

TRiccoHookManager::TRiccoHookManager(const char* name)
    : TEnemyManager(name)
{
}

void TRiccoHookManager::createModelData()
{
	static const TModelDataLoadEntry entry[2]
	    = { { "riccohook.bmd", J3DMLF_MaterialPEFull, 0 }, { 0 } };
	createModelDataArray(entry);
}

void TRiccoHookManager::load(JSUMemoryInputStream& stream)
{
	mParams = new THookParams("/enemy/riccohook.prm");
	TEnemyManager::load(stream);
}

TSpineEnemy* TRiccoHookManager::createEnemyInstance() { return nullptr; }

// Same "fake" inline as seen in walkerEnemy.cpp's moveObject func
// Can't find any other way to get the * 1.0f's to emit
static inline JGeometry::TVec3<f32> polarXZ(f32 theta, f32 radius)
{
	f32 c = radius * MsCos(theta);
	f32 s = radius * MsSin(theta);
	return JGeometry::TVec3<f32>(s, 0.0f, c);
}

DEFINE_NERVE(TNerveRHGraphWander, TLiveActor)
{
	TRiccoHook* self = (TRiccoHook*)spine->getBody();

	if (spine->getTime() == 0) {
		f32 y                              = self->getRotation().y;
		const JGeometry::TVec3<f32>& polar = polarXZ(y, 1.0f);

		self->goToDirectedNextGraphNode(polar);
	}

	if (self->getGoalDistance() < 10.0f) {
		TGraphNode& node = self->unk124->getCurrent();

		if (node.checkFlag(TRailNode::FLAG_UNK800)) {
			self->mTimer = node.getRailNode()->unkC;
		}

		spine->pushAfterCurrent(&TNerveRHGraphWander::theNerve());
		return true;
	} else {
		if (self->getTracer()->getGraph() == nullptr
		    || self->getTracer()->getGraph()->isDummy()) {
			return false;
		}

		if (self->mTimer > 0) {
			return false;
		}

		JGeometry::TVec3<f32> dPos = self->getCurrentTarget().getPoint();
		dPos.sub(self->getPosition());
		PSVECNormalize(&dPos, &dPos);
		dPos.scale(self->getMarchSpeed());
		self->mPosition.add(dPos);
		return false;
	}
}
