#pragma once

#include "rphanim.h"
#include "AnimBlendClumpData.h"

// Compare live handles before touching any object retained across simulation ticks.
struct FixedTarget
{
	RwFrame *root;
	RpHAnimHierarchy *skin;
	CAnimBlendClumpData *joints;	// rigid body parts, one frame each (original III peds)
	int32 handle, model, parent;

	bool sameEntity(const FixedTarget &other) const
	{
		return root && root == other.root && skin == other.skin && joints == other.joints &&
		       handle == other.handle && model == other.model;
	}

	bool matches(const FixedTarget &other) const
	{
		return sameEntity(other) && parent == other.parent;
	}
};

template<int MaxBones>
class FixedEntityPose
{
	struct Pose {
		RwMatrix root;
		rw::LocalPose bones[MaxBones ? MaxBones : 1];
	};
	struct Joint { RwFrame *frame; bool rigid; };
	Pose previous = {}, current = {}, saved = {};
	Joint oldJoints[MaxBones ? MaxBones : 1] = {}, newJoints[MaxBones ? MaxBones : 1] = {};
	RwMatrix savedJoints[MaxBones ? MaxBones : 1] = {};
	FixedTarget target = {};
	bool applied = false;
	int count = 0;
	bool paired = false;
	int32 transitionVehicle = -1;

	static int boneCount(RpHAnimHierarchy *skin)
	{
		if(!skin || !skin->matrices || !skin->interpolator || skin->numNodes <= 0 || skin->numNodes > MaxBones)
			return 0;
		rw::AnimInterpolator *anim = skin->interpolator;
		if(anim->numNodes != skin->numNodes || anim->currentInterpKeyFrameSize != sizeof(rw::HAnimInterpFrame))
			return 0;
		return skin->numNodes;
	}

	static int jointCount(CAnimBlendClumpData *joints)
	{
		return joints && joints->frames && joints->numFrames > 0 && joints->numFrames <= MaxBones ? joints->numFrames : 0;
	}

	static int poseCount(const FixedTarget &t) { return t.skin ? boneCount(t.skin) : jointCount(t.joints); }

	// A severed or rescaled limb has no rotation to interpolate: leave it at the tick pose.
	bool jointPaired(const FixedTarget &live, int i) const
	{
		return oldJoints[i].rigid && newJoints[i].rigid && oldJoints[i].frame == newJoints[i].frame &&
		       newJoints[i].frame == live.joints->frames[i].frame;
	}

	static rw::HAnimInterpFrame &bone(RpHAnimHierarchy *skin, int index)
	{
		return *reinterpret_cast<rw::HAnimInterpFrame*>(skin->interpolator->getInterpFrame(index));
	}

public:
	void reset(void) { target = {}; paired = false; transitionVehicle = -1; }

	bool capture(FixedTarget next, bool cut, int32 animatedVehicle = -1)
	{
		if(!next.root || !rw::isRigidTransform(*RwFrameGetMatrix(next.root))){
			reset();
			return false;
		}
		int n = poseCount(next);
		previous = current;
		if(MaxBones) memcpy(oldJoints, newJoints, sizeof(oldJoints));
		current.root = *RwFrameGetMatrix(next.root);
		float distance = rw::length(rw::sub(current.root.pos, previous.root.pos));
		// The last animation tick identifies the vehicle before the seat callback
		// flips bInVehicle. Only bridge a short, continuous on-foot/seat handoff.
		bool handoff = MaxBones && transitionVehicle >= 0 && distance <= 1.0f &&
			(animatedVehicle < 0 || animatedVehicle == transitionVehicle) &&
			((target.parent == -1 && next.parent == transitionVehicle) ||
			 (target.parent == transitionVehicle && next.parent == -1));
		paired = !cut && target.sameEntity(next) && n == count && distance <= 5.0f &&
		         (target.parent == next.parent || handoff);
		target = next;
		transitionVehicle = animatedVehicle;
		count = n;
		for(int i = 0; i < n; i++){
			if(next.skin){
				const auto &f = bone(next.skin, i);
				current.bones[i] = {f.q, f.t};
			}else{
				RwFrame *frame = next.joints->frames[i].frame;
				newJoints[i] = {frame, frame && rw::isRigidTransform(*RwFrameGetMatrix(frame))};
				if(newJoints[i].rigid)
					current.bones[i] = {RwFrameGetMatrix(frame)->getRotation(), RwFrameGetMatrix(frame)->pos};
			}
		}
		return paired;
	}

	// CPed::PreRender evaluates the skeleton from local channels, not world matrices.
	bool apply(FixedTarget live, float alpha)
	{
		if(!paired || !target.matches(live) || poseCount(live) != count) return false;
		saved.root = *RwFrameGetMatrix(live.root);
		*RwFrameGetMatrix(live.root) = rw::interpolateRigid(previous.root, current.root, alpha);
		// Dirtying the root resynchronises every joint below it.
		RwFrameUpdateObjects(live.root);
		for(int i = 0; i < count; i++){
			if(!live.skin){
				if(!jointPaired(live, i)) continue;
				RwMatrix *mat = RwFrameGetMatrix(newJoints[i].frame);
				savedJoints[i] = *mat;
				auto pose = rw::interpolatePose(previous.bones[i], current.bones[i], alpha);
				RwMatrix shown;
				RwMatrix::makeRotation(&shown, pose.rotation);
				shown.pos = pose.translation;
				*mat = shown;
				continue;
			}
			auto &f = bone(live.skin, i);
			saved.bones[i] = {f.q, f.t};
			auto pose = rw::interpolatePose(previous.bones[i], current.bones[i], alpha);
			f.q = pose.rotation;
			f.t = pose.translation;
		}
		applied = true;
		return true;
	}

	bool restore(FixedTarget live)
	{
		if(!applied) return false;
		applied = false;
		if(!target.matches(live)) return false;
		*RwFrameGetMatrix(live.root) = saved.root;
		RwFrameUpdateObjects(live.root);
		if(!live.skin){
			// Limbs can only be severed by a tick, never between apply and restore.
			if(poseCount(live) == count)
				for(int i = 0; i < count; i++)
					if(jointPaired(live, i)) *RwFrameGetMatrix(newJoints[i].frame) = savedJoints[i];
		}else if(boneCount(live.skin) == count){
			for(int i = 0; i < count; i++){
				auto &f = bone(live.skin, i);
				f.q = saved.bones[i].rotation;
				f.t = saved.bones[i].translation;
			}
			if(count) RpHAnimHierarchyUpdateMatrices(live.skin);
		}
		return true;
	}
};

// RpAnimBlendClumpInitSkinned uses a 64-entry bone table.
typedef FixedEntityPose<64> FixedPedPose;
typedef FixedEntityPose<0> FixedRigidPose;
