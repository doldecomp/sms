#include <JSystem/JDrama/JDRSmJ3DAct.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DModelLoader.hpp>
#include <JSystem/J3D/J3DGraphLoader/J3DAnmLoader.hpp>
#include <JSystem/JDrama/JDRCharacter.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DJoint.hpp>
#include <JSystem/J3D/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/JGeometry.hpp>
#include <math.h>
#include <macros.h>

using namespace JDrama;

void TSmJ3DAct::initModDat()
{
	void* modelRes = mCharacter->getRes("/default.bmd");

	unk44 = J3DModelLoaderDataBase::load(
	    modelRes, J3DMLF_UseUniqueMaterials | (4 << J3DMLF_TevStageNumShift));
	unk48 = new J3DModel(unk44, 0, 1);

	void* anmRes = mCharacter->getRes("/default.bck");
	if (anmRes) {
		unk4C = J3DAnmLoaderDataBase::load(anmRes);
		unk54 = J3DNewMtxCalcAnm(unk44->getFlag() & J3DMLF_MtxCalcMask,
		                         (J3DAnmTransform*)unk4C);
		unk50 = new J3DFrameCtrl;
		unk50->setEnd(unk4C->getFrameMax());
	}
}

void TSmJ3DAct::load(JSUMemoryInputStream& stream)
{
	TActor::load(stream);
	initModDat();
}

void TSmJ3DAct::perform(u32 cue, TGraphics* graphics)
{
	if (cue & CUE_CALC_ANIM) {
		TPosition3f rotation;
		TPosition3f mtx;
		mtx.identity();
		mtx.setTrans(mPosition);

		rotation.setEularZ(DEG_TO_RAD(mRotation.z));
		rotation.setTrans(JGeometry::TVec3<f32>(0.0f));
		TPosition3f result;
		result.concat(mtx, rotation);

		rotation.setEularY(DEG_TO_RAD(mRotation.y));
		rotation.setTrans(JGeometry::TVec3<f32>(0.0f));
		mtx.concat(result, rotation);

		rotation.setEularX(DEG_TO_RAD(mRotation.x));
		rotation.setTrans(JGeometry::TVec3<f32>(0.0f));
		result.concat(mtx, rotation);

		unk48->setBaseTRMtx(result);
		unk48->setBaseScale(mScaling);

		if (unk4C == nullptr) {
			unk48->calc();
		} else {
			unk50->update();
			unk4C->setFrame(unk50->getFrame());
			J3DMtxCalc* prevCalc
			    = unk48->getModelData()->getJointNodePointer(0)->getMtxCalc();
			unk48->getModelData()->getJointNodePointer(0)->setMtxCalc(unk54);
			unk48->calc();
			unk48->getModelData()->getJointNodePointer(0)->setMtxCalc(prevCalc);
		}
	}

	if (cue & CUE_ENTRY)
		unk48->entry();

	if (cue & CUE_CALC_VIEW)
		unk48->viewCalc();
}
