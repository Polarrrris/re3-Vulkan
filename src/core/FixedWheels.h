#pragma once

struct FixedEquipment
{
	float rotation, turret, spotX, spotY;

	static float advanceRotor(float angle)
	{
		angle += TWOPI / 13.0f;
		return angle > TWOPI ? angle - TWOPI : angle;
	}

	FixedEquipment sample(const FixedEquipment &next, float alpha) const
	{
		return {rw::interpolateWrapped(rotation, next.rotation, TWOPI, alpha),
		        rw::interpolateWrapped(turret, next.turret, TWOPI, alpha),
		        rw::interpolateScalar(spotX, next.spotX, alpha),
		        rw::interpolateScalar(spotY, next.spotY, alpha)};
	}
};

struct FixedWheels
{
	float rotation[4], height[4], steer;

	FixedWheels sample(const FixedWheels &next, float alpha) const
	{
		FixedWheels result;
		for(int i = 0; i < 4; i++){
			// Ground wheels accumulate signed turns without wrapping. Preserve full revolutions.
			result.rotation[i] = rw::interpolateScalar(rotation[i], next.rotation[i], alpha);
			result.height[i] = rw::interpolateScalar(height[i], next.height[i], alpha);
		}
		result.steer = rw::interpolateScalar(steer, next.steer, alpha);
		return result;
	}
};
