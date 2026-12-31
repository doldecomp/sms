#ifndef ANIMAL_ANIMAL_MANAGER_HPP
#define ANIMAL_ANIMAL_MANAGER_HPP

#include <Enemy/EnemyManager.hpp>

class TAnimalSaveIndividual;

class TAnimalManagerBase : public TEnemyManager {
public:
	TAnimalManagerBase(const char* name);

	virtual void clipEnemies(JDrama::TGraphics*);

	// Unused 128B in map
	void loadSaveParams_(const char*);

	// fabricated
	f32 getViewClipNear() const { return mViewClipNear; }
	const f32& getViewClipFar() const { return *mViewClipFarPtr; }

public:
	/* 0x54 */ f32 mViewClipNear;
	/* 0x58 */ const f32* mViewClipFarPtr;
	/* 0x5C */ TAnimalSaveIndividual* mAnimalSave;
};

class TMewManager : public TAnimalManagerBase {
public:
	TMewManager(const char* name = "?")
	    : TAnimalManagerBase(name)
	{
	}

	virtual void load(JSUMemoryInputStream& stream);
	virtual void loadAfter();
	virtual void createModelData();
};

#endif
