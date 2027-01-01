#include <NPC/NpcNerve.hpp>
#include <Strategic/Spine.hpp>
#include <System/MarDirector.hpp>
#include <M3DUtil/MActor.hpp>
#include <MarioUtil/MathUtil.hpp>
#include <Enemy/Graph.hpp>
#include <Camera/cameralib.hpp>
#include <Player/MarioAccess.hpp>
#include <NPC/NpcBase.hpp>

DEFINE_NERVE(TNerveNPCGraphWander, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();
	if (spine->getTime() == 0) {
		self->unk22C->set(
		    TBaseNPC::mPtrSaveNormal->mSLGraphWanderMinFrame.get(),
		    TBaseNPC::mPtrSaveNormal->mSLGraphWanderMaxFrame.get());
	}

	self->execWalk(true);

	f32 squareToGoal = self->getSquareToCurrentTargetXZ();

	if (!self->mGoalPath.empty()) {
		if (squareToGoal < CLBSquared(100.0f))
			self->switchNextGoalPathNode();
	} else {
		bool isDeadEnd = false;
		bool bVar5     = false;
		if (self->isAtGraphDeadEnd()) {
			isDeadEnd = true;
			if (self->getCurRailNode()->unkC == 0 ? true : false)
				bVar5 = true;
		}
		bool bVar4 = self->unk22C->doThing2();
		if ((isDeadEnd == true && squareToGoal < CLBSquared(50.0f))
		    || (isDeadEnd == false && squareToGoal < CLBSquared(100.0f))) {
			if (!self->checkActionFlag(TBaseNPC::NPC_ACTION_UNK80) && bVar4) {
				spine->pushAfterCurrent(&TNerveNPCGraphWait::theNerve());
				return true;
			}

			self->goToShortestNextGraphNode();
			if (isDeadEnd) {
				spine->pushAfterCurrent(&TNerveNPCUTurn::theNerve());
				if (bVar5)
					self->onLiveFlag(TBaseNPC::LIVE_FLAG_UTURN_POSITIVE_YAW);
				return true;
			}
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNPCUTurn, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (self->execUTurn()) {
		self->mMarchSpeed = 0.0f;
		self->offLiveFlag(TBaseNPC::LIVE_FLAG_UTURN_POSITIVE_YAW);
		spine->pushAfterCurrent(&TNerveNPCGraphWander::theNerve());
		return true;
	}
	return false;
}

DEFINE_NERVE(TNerveNPCGraphWait, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->unk22C->set(TBaseNPC::mPtrSaveNormal->mSLGraphWaitMinFrame.get(),
		                  TBaseNPC::mPtrSaveNormal->mSLGraphWaitMaxFrame.get());

	if (self->getMarchSpeed() < 0.001f) {
		if (self->unk22C->doThing2()) {
			spine->pushAfterCurrent(&TNerveNPCGraphWander::theNerve());
			return true;
		}
	} else {
		self->execWalk(false);
	}
	return false;
}

DEFINE_NERVE(TNerveNPCWaitContinue, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0) {
		if (self->getHolder() != nullptr) {
			self->npcTakenIn();
		} else {
			self->npcWaitIn();
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNPCWaitMarioApproach, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (self->isInBodyTurnSearchRange() && self->isClean()) {
		spine->pushAfterCurrent(&TNerveNPCTurnToMario::theNerve());
		return true;
	}

	u32 actorType = self->getActorType();
	if (actorType - ACTOR_TYPE_NPC_DUMMY > 1) {

		if (!self->isPeachTired()) {

			if (self->isSunflowerReviving()) {
				self->sunflowerReviving();
			} else if (actorType == ACTOR_TYPE_NPC_MONTE_ME) {
				self->monteMESetAnmWhenFar();
				self->execTurnToFirstState();
			} else {
				if (self->isNeedTurnToFirstState()) {
					if (self->execTurnToFirstState())
						self->npcWaitIn();
					else
						self->npcStepIn();
				} else {
					if (spine->getTime() == 0)
						self->npcWaitIn();
				}
			}
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNPCTurnToMario, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (!self->isInBodyTurnSearchRange() || self->mPollutionAmount != 0.0f) {
		spine->pushAfterCurrent(&TNerveNPCWaitMarioApproach::theNerve());
		return true;
	}

	u32 actorType = self->getActorType();
	if (actorType - ACTOR_TYPE_NPC_DUMMY > 1) {
		if (!self->isPeachTired()) {
			if (self->isSunflowerReviving()) {
				self->sunflowerReviving();
			} else if (actorType == ACTOR_TYPE_NPC_MONTE_ME) {
				self->monteMESetAnmWhenNear();
				self->execTurnToFirstState();
			} else if (self->isTurnToMarioWhenApproach()) {
				SMS_GoRotate(self->mPosition, SMS_GetMarioPos(),
				             self->getTurnSpeed(), &self->mRotation.y);

				Vec toMario = SMS_GetMarioPos() - self->mPosition;
				f32 angle   = MsGetRotFromZaxisY(toMario);
				if (MsWrap(abs(self->mRotation.y - angle), 0.0f, 360.0f)
				    < 0.001f)
					self->npcWaitIn();
				else
					self->npcStepIn();
			} else {
				if (self->isNeedTurnToFirstState()) {
					if (self->execTurnToFirstState())
						self->npcWaitIn();
					else
						self->npcStepIn();
				} else {
					if (spine->getTime() == 0)
						self->npcWaitIn();
				}
			}
		}
	}

	return false;
}

DEFINE_NERVE(TNerveNPCWet, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcWetIn();

	if (self->npcWetting())
		return true;

	return false;
}

DEFINE_NERVE(TNerveNPCSink, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();
	self->npcSinking();
	return false;
}

DEFINE_NERVE(TNerveNPCRecoverFromSink, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (self->npcRecoverFromSinking()) {
		spine->pushAfterCurrent(&TNerveNPCRecoverAfter::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveNPCRecoverAfter, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcRecoverAfterIn();

	if (self->mLodAnm->getCurrentAnmKind() == NPC_ANM_KIND_UNK3
	    && self->getMActor()->isCurAnmAlreadyEnd(ANM_TYPE_BCK)) {
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveNPCSetPosAfterSinkBottom, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	self->setPosAndInitAfterSinkBottom();

	return true;
}

DEFINE_NERVE(TNerveNPCTalk, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (SMSGetMarDirector()->isInTalkNow()) {
		if (spine->getTime() == 0)
			self->npcTalkIn();
		self->npcTalking();
	} else {
		if (self->getActorType() == ACTOR_TYPE_NPC_DUMMY)
			return true;
		self->npcTalkOut();
	}

	return false;
}

DEFINE_NERVE(TNerveNPCThrow, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcThrowIn();

	if (self->npcThrowing())
		return true;

	return false;
}

DEFINE_NERVE(TNerveNPCMad, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcMadIn();

	if (self->npcMadding())
		return true;

	return false;
}

DEFINE_NERVE(TNerveNPCBlown, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcBlownIn();

	if (self->npcBlowning()) {
		if (self->isNormalMare())
			spine->pushAfterCurrent(&TNerveNPCMareStand::theNerve());
		return true;
	}

	return false;
}

DEFINE_NERVE(TNerveNPCMareStand, TLiveActor)
{
	TBaseNPC* self = (TBaseNPC*)spine->getBody();

	if (spine->getTime() == 0)
		self->npcMareStandIn();

	if (self->npcMareStanding())
		return true;

	return false;
}
