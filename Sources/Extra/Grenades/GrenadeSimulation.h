/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <cstdint>
#include <Core/Math.h>

namespace spades {
	namespace client {
		class GameMap;

		namespace extra {
			constexpr float kGrenadeMaxFuseSeconds = 3.0F;
			constexpr float kGrenadeMinImpactFuseSeconds = 0.05F;
			constexpr float kGrenadePhysicsScale = 32.0F;
			constexpr float kGrenadeBounceDamping = 0.36F;
			constexpr float kGrenadeBounceSoundThreshold = 0.1F;

			struct GrenadeStepResult {
				bool hitWall = false;
				bool playBounceSound = false;
				bool enteredWater = false;
				Vector3 hitNormal = {0.0F, 0.0F, 0.0F};
				Vector3 hitPos = {0.0F, 0.0F, 0.0F};
			};

			/**
			 * Computes the grenade launch unit direction from the camera look vector.
			 * When `maxPitchOffsetDeg > 0`, adds a smooth upward pitch offset centered on
			 * level/forward aim that tapers cleanly to 0 when looking steeply downward or
			 * upward, preserving `|dir| == 1.0`.
			 */
			Vector3 ComputeGrenadeThrowDirection(const Vector3& viewFront,
			                                     float maxPitchOffsetDeg);

			/**
			 * Shared grenade physics integrator used by `Grenade::MoveGrenade`,
			 * trajectory preview, and optional tactical impact-fuse estimation.
			 */
			GrenadeStepResult StepGrenadePhysics(const GameMap& map, Vector3& position,
			                                     Vector3& velocity, float dt);

			/**
			 * Continuous voxel raycast along a single physics step `[prevPos, nextPos]`.
			 * Returns true if the segment intersects a solid block surface, populating
			 * `outHitPos`, `outHitNormal`, and the normalized hit fraction `outFrac` in [0, 1].
			 */
			bool TraceGrenadeSegment(const GameMap& map, const Vector3& prevPos,
			                         const Vector3& nextPos, Vector3& outHitPos,
			                         Vector3& outHitNormal, float& outFrac);

			/**
			 * Estimates the flight time until the first solid collision
			 * along a grenade trajectory. Returns false if nothing is hit within
			 * `maxFuse`.
			 */
			bool EstimateGrenadeImpactFuse(const GameMap& map, Vector3 startPos, Vector3 startVel,
			                               float stepDt, float maxFuse, float& outFuse);
		} // namespace extra
	} // namespace client
} // namespace spades
