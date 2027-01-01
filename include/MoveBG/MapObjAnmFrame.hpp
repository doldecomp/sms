#ifndef MOVE_BG_MAP_OBJ_ANM_FRAME_HPP
#define MOVE_BG_MAP_OBJ_ANM_FRAME_HPP

#include <M3DUtil/MActor.hpp>
#include <Strategic/LiveActor.hpp>

// fabricated
static inline J3DFrameCtrl* getAnmFrameCtrl(TLiveActor* actor, int type)
{
	return actor->getMActor()->getFrameCtrl(type);
}

// fabricated
static inline f32 getAnmFrame(const TLiveActor* actor, int type)
{
	return getAnmFrameCtrl(actor, type)->getFrame();
}

// fabricated
static inline void setAnmFrame(TLiveActor* actor, int type, f32 frame)
{
	getAnmFrameCtrl(actor, type)->setFrame(frame);
}

// fabricated
static inline void addAnmFrame(TLiveActor* actor, int type, f32 speed)
{
	getAnmFrameCtrl(actor, type)
	    ->setFrame(speed + getAnmFrameCtrl(actor, type)->getFrame());
}

#endif
