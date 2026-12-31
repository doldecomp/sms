#ifndef MOVE_BG_MAP_OBJ_TURN_HPP
#define MOVE_BG_MAP_OBJ_TURN_HPP

#include <MoveBG/MapObjHide.hpp>

class TMapObjTurn : public THideObjBase {
public:
	TMapObjTurn(const char* name = "水回転オブジェ");

	virtual void loadAfter();
	virtual BOOL receiveMessage(THitActor* sender, u32 message);
	virtual void control();
	virtual void initMapObj();
	virtual u32 touchWater(THitActor*);
	virtual void turn();

	// fabricated
	void setModelMtxTrans(MtxPtr mtx)
	{
		mtx[0][3] = mPosition.x;
		mtx[1][3] = mPosition.y;
		mtx[2][3] = mPosition.z;
		mtx[1][3] -= getObjCollisionHeightOffset();
		getModel()->setAnmMtx(0, mtx);
	}

protected:
	/* 0x150 */ u32 unk150;
	/* 0x154 */ f32 unk154;
	/* 0x158 */ f32 unk158;
	/* 0x15C */ f32 unk15C;
	/* 0x160 */ f32 unk160;
	/* 0x164 */ f32 unk164;
	/* 0x168 */ u8 unk168;
};

#endif
