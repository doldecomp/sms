#ifndef ENEMY_TYPICAL_ENEMY_HPP
#define ENEMY_TYPICAL_ENEMY_HPP

#include <Enemy/Enemy.hpp>
#include <Enemy/EnemyManager.hpp>

class TLiveActor;

class TTypicalEnemy : public TSpineEnemy {
public:
	TTypicalEnemy(const char* name = "典型敵");
	void init(TLiveManager* manager);
};

class TTypicalParams : public TSpineEnemyParams {
public:
	TTypicalParams(const char* path);

	/* 0xA8 */ TParamRT<f32> mSLMoveSpeed;
};

class TTypicalManager : public TEnemyManager {
public:
	TTypicalManager(const char* name = "典型敵マネージャ");
	void load(JSUMemoryInputStream&);
	TTypicalEnemy* createEnemyInstance();
};

DECLARE_NERVE(TNerveTypicalGraphWander, TLiveActor);

#endif
