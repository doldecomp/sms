#ifndef ENEMY_ENEMY_HPP
#define ENEMY_ENEMY_HPP

#include <System/ParamInst.hpp>
#include <System/Params.hpp>
#include <Strategic/LiveActor.hpp>
#include <Strategic/SolidStack.hpp>
#include <Enemy/PathNode.hpp>
#include <Enemy/Graph.hpp>

class TSpineEnemyParams;
class TEnemyManager;
extern void* gpMarioAddress;

class TSpineEnemyParams : public TParams {
public:
	TSpineEnemyParams(const char*);

	/* 0x8 */ TParamRT<f32> mSLHeadHeight;
	/* 0x1C */ TParamRT<f32> mSLBodyRadius;
	/* 0x30 */ TParamRT<f32> mSLWallRadius;
	/* 0x44 */ TParamRT<f32> mSLClipRadius;
	/* 0x58 */ TParamRT<f32> mSLFarClip;
	/* 0x6C */ TParamRT<u8> mSLHitPointMax;
	/* 0x80 */ TParamRT<u8> mSLInstanceNum;
	/* 0x94 */ TParamRT<u8> mSLActiveEnemyNum;
};

class TSpineEnemy : public TLiveActor {
public:
	TSpineEnemy(const char*);
	~TSpineEnemy();

	virtual void load(JSUMemoryInputStream& stream);
	virtual void perform(u32 cue, JDrama::TGraphics* graphics);
	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void init(TLiveManager* manager);
	virtual void calcRootMatrix();
	virtual void reset();
	virtual void resetToPosition(const JGeometry::TVec3<f32>& position);
	virtual void resetSRTV(const JGeometry::TVec3<f32>& position,
	                       const JGeometry::TVec3<f32>& rotation,
	                       const JGeometry::TVec3<f32>& scaling,
	                       const JGeometry::TVec3<f32>& velocity);
	virtual TSpineEnemyParams* getSaveParam() const;
	virtual f32 getPhaseShift() const { return 0.0f; }
	virtual BOOL isReachedToGoal() const
	{
		return getGoalDistance() < 100.0f ? TRUE : FALSE;
	}

	void calcEnemyRootMatrix();
	f32 calcMinimumTurnRadius(f32, f32) const;
	f32 calcTurnSpeedToReach(f32, f32) const;
	void updateSquareToMario();
	BOOL isInSight(const JGeometry::TVec3<f32>& pos, f32 length, f32 angle,
	               f32 aware) const;
	void setGoalPathFromGraph();
	void goToInitialVisibleNode(f32, f32);
	void goToInitialGraphNodeCheckY(f32);
	int goToShortestNextGraphNode();
	int jumpToNextGraphNode();
	void goToRandomNextGraphNode();
	void goToRandomEscapeGraphNode();
	void goToExclusiveNextGraphNode();
	void goToDirectedNextGraphNode(const JGeometry::TVec3<f32>&);
	void goToDirLimitedNextGraphNode(f32);
	void updateStayCount(f32);
	BOOL turnToCurPathNode(f32);
	void walkToCurPathNode(f32 march_speed, f32 turn_speed, f32 yaw_offset);
	void zigzagToCurPathNode(f32 march_speed, f32 turn_speed, f32 cycle,
	                         f32 angle);
	void doShortCut();
	void searchNearestBrother() const;
	f32 getCurAnmFrameNo(int type) const;
	BOOL checkCurAnmEnd(int type) const;

	// fabricated
	f32 getDistToMarioSquared() const { return mDistToMarioSquared; }
	f32 getMarchSpeed() const { return mMarchSpeed; }
	f32 getTurnSpeed() const { return mTurnSpeed; }
	u8 getHitPoints() const { return mHitPoints; }
	void setHitPoints(u8 hit_points) { mHitPoints = hit_points; }
	f32 getHeadHeight() const { return mBodyScale * mHeadHeight; }
	f32 getWallRadius() const { return mBodyScale * mWallRadius; }
	f32 getBodyRadius() const { return mBodyScale * mBodyRadius; }
	f32 getBodyScale() const { return mBodyScale; }
	void setTurnSpeed(f32 speed) { mTurnSpeed = speed; }

	u8 getMaxHitPoints() const
	{
		return getSaveParam() ? getSaveParam()->mSLHitPointMax.get() : (u8)1;
	}
	void resetHitPoints() { mHitPoints = getMaxHitPoints(); }
	void decHitPoints()
	{
		if (mHitPoints > 0)
			mHitPoints -= 1;
	}

	void setGoal(const TPathNode& goal)
	{
		mCurrentTarget = goal;
		mGoal          = goal;
		mGoalPath.clear();
	}
	void pushGoalPathNode(const TPathNode& goal)
	{
		mGoalPath.push(mCurrentTarget);
		mCurrentTarget = goal;
	}
	void switchNextGoalPathNode()
	{
		if (!mGoalPath.empty())
			mCurrentTarget = mGoalPath.pop();
	}
	const TPathNode& getCurrentTarget() const { return mCurrentTarget; }
	const TPathNode& getGoal() const { return mGoal; }
	f32 getCurrentTargetDistance() const
	{
		JGeometry::TVec3<f32> delta = mCurrentTarget.getPoint();
		delta -= mPosition;
		return delta.length();
	}
	// fabricated
	f32 getSquareToCurrentTargetXZ() const
	{
		JGeometry::TVec3<f32> goal = mCurrentTarget.getPoint();
		JGeometry::TVec3<f32> delta(goal.x - mPosition.x, 0.0f,
		                            goal.z - mPosition.z);
		return delta.squared();
	}
	f32 getGoalDistance() const
	{
		JGeometry::TVec3<f32> delta = mGoal.getPoint();
		delta -= mPosition;
		return delta.length();
	}

	TGraphTracer* getTracer() { return unk124; }
	// fabricated
	TGraphWeb* getGraph() const { return unk124->getGraph(); }
	f32 getJumpSpeed()
	{
		TGraphTracer* tracer = getTracer();
		return tracer->unkC;
	}

	bool isJumping() const { return checkLiveFlag(LIVE_FLAG_JUMPING) ? 1 : 0; }

	// fabricated
	void resetStayCount()
	{
		mStayCount             = 0;
		mStayReferenceDistance = 0.0f;
	}

	enum {
		/// Allows this enemy to be recycled for spawning a new one even if it's
		/// not dead, as long as it's not immediately visible.
		LIVE_FLAG_RECYCLABLE = 1u << LIVE_FLAG_BIT_UNK800, // 0x800

		LIVE_FLAG_USE_SHARED_ANIMATION = 1u << LIVE_FLAG_BIT_USER0, // 0x4000

		/// Signifies that the enemy is currently mid-jump. Different from
		/// LIVE_FLAG_AIRBORNE in that it is not set if the enemy simply fell
		/// off a cliff.
		LIVE_FLAG_JUMPING = 1u << LIVE_FLAG_BIT_USER1, // 0x8000
	};

	enum {
		SURFACE_ALIGNMENT_NONE            = 0,
		SURFACE_ALIGNMENT_GROUND          = 1,
		SURFACE_ALIGNMENT_GROUND_AND_WALL = 2,
	};

public:
	/* 0xF4 */ TPathNode mCurrentTarget;
	/* 0x104 */ TPathNode mGoal;
	/* 0x114 */ TSolidStack<TPathNode> mGoalPath;
	/* 0x124 */ TGraphTracer* unk124;
	/* 0x128 */ s16 mStayCount;
	/* 0x12C */ f32 mStayReferenceDistance;
	/* 0x130 */ s8 mSurfaceAlignmentMode;
	/* 0x134 */ f32 mDistToMarioSquared;
	/* 0x138 */ const TBGCheckData* unk138; // TODO: type is a wild guess
	/* 0x13C */ u8 mHitPoints;
	/* 0x140 */ f32 mMarchSpeed;
	/* 0x144 */ f32 mTurnSpeed;
	/* 0x148 */ f32 mBodyScale;
	/* 0x14C */ f32 mWallRadius;
};

#endif
