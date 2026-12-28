/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "GrenadeSimulation.h"

#include <algorithm>
#include <cmath>

#include <Client/GameMap.h>

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr float kDownFadeStartDeg = -25.0F;
				constexpr float kDownFadeEndDeg = 0.0F;
				constexpr float kUpFadeStartDeg = 15.0F;
				constexpr float kMinUpFadeEndDeg = 82.0F;
				constexpr float kMaxLookPitchDeg = 89.0F;

				float SmoothStep01(float x) {
					x = Clamp(x, 0.0F, 1.0F);
					return x * x * (3.0F - 2.0F * x);
				}
			} // namespace

			Vector3 ComputeGrenadeThrowDirection(const Vector3& viewFront,
			                                     float maxPitchOffsetDeg) {
				if (viewFront.GetSquaredLength() < 1e-8F)
					return MakeVector3(1.0F, 0.0F, 0.0F);

				const Vector3 o = viewFront.Normalize();
				if (maxPitchOffsetDeg <= 0.01F)
					return o;

				const float yaw = atan2f(o.y, o.x);
				// ZeroSpades pitch convention: +Z is down, so positive pitch looks UP.
				float pitchRad = -atan2f(o.z, o.GetLength2D());
				const float pitchDeg = RAD2DEG(pitchRad);

				const float upFadeEndDeg =
				  Clamp(std::max(kMinUpFadeEndDeg, kUpFadeStartDeg + maxPitchOffsetDeg * 1.65F),
				        kUpFadeStartDeg + 10.0F, kMaxLookPitchDeg);

				float weight = 0.0F;
				if (pitchDeg <= kDownFadeStartDeg) {
					weight = 0.0F;
				} else if (pitchDeg < kDownFadeEndDeg) {
					weight = SmoothStep01((pitchDeg - kDownFadeStartDeg) /
					                      (kDownFadeEndDeg - kDownFadeStartDeg));
				} else if (pitchDeg <= kUpFadeStartDeg) {
					weight = 1.0F;
				} else if (pitchDeg < upFadeEndDeg) {
					weight = SmoothStep01((upFadeEndDeg - pitchDeg) /
					                      (upFadeEndDeg - kUpFadeStartDeg));
				}

				const float maxRad = DEG2RAD(kMaxLookPitchDeg);
				pitchRad = Clamp(pitchRad + DEG2RAD(maxPitchOffsetDeg * weight), -maxRad, maxRad);

				Vector3 dir;
				dir.x = cosf(pitchRad) * cosf(yaw);
				dir.y = cosf(pitchRad) * sinf(yaw);
				dir.z = -sinf(pitchRad);
				return dir.Normalize();
			}

			GrenadeStepResult StepGrenadePhysics(const GameMap& map, Vector3& position,
			                                     Vector3& velocity, float dt) {
				GrenadeStepResult result;
				const Vector3 oldPos = position;

				const float f = dt * kGrenadePhysicsScale;
				velocity.z += dt;
				position += velocity * f;

				const IntVector3 lp = position.Floor();
				const IntVector3 lp2 = oldPos.Floor();

				if (lp.z >= 63 && lp2.z < 63)
					result.enteredWater = true;

				if (map.ClipWorld(lp.x, lp.y, lp.z)) {
					result.hitWall = true;
					result.hitPos = oldPos;
					if (fabsf(velocity.x) > kGrenadeBounceSoundThreshold ||
					    fabsf(velocity.y) > kGrenadeBounceSoundThreshold ||
					    fabsf(velocity.z) > kGrenadeBounceSoundThreshold) {
						result.playBounceSound = true;
					}

					if (lp.z != lp2.z &&
					    ((lp.x == lp2.x && lp.y == lp2.y) || !map.ClipWorld(lp.x, lp.y, lp2.z))) {
						velocity.z = -velocity.z;
						result.hitNormal = MakeVector3(0.0F, 0.0F, lp2.z > lp.z ? 1.0F : -1.0F);
						const float face = static_cast<float>(lp2.z > lp.z ? lp2.z : lp.z);
						result.hitPos.z = face + result.hitNormal.z * 0.025F;
					} else if (lp.x != lp2.x &&
					           ((lp.y == lp2.y && lp.z == lp2.z) ||
					            !map.ClipWorld(lp2.x, lp.y, lp.z))) {
						velocity.x = -velocity.x;
						result.hitNormal = MakeVector3(lp2.x > lp.x ? 1.0F : -1.0F, 0.0F, 0.0F);
						const float face = static_cast<float>(lp2.x > lp.x ? lp2.x : lp.x);
						result.hitPos.x = face + result.hitNormal.x * 0.025F;
					} else if (lp.y != lp2.y &&
					           ((lp.x == lp2.x && lp.z == lp2.z) ||
					            !map.ClipWorld(lp.x, lp2.y, lp.z))) {
						velocity.y = -velocity.y;
						result.hitNormal = MakeVector3(0.0F, lp2.y > lp.y ? 1.0F : -1.0F, 0.0F);
						const float face = static_cast<float>(lp2.y > lp.y ? lp2.y : lp.y);
						result.hitPos.y = face + result.hitNormal.y * 0.025F;
					} else {
						Vector3 fallback = oldPos - position;
						result.hitNormal = fallback.GetSquaredLength() > 1e-6F
						                     ? fallback.Normalize()
						                     : MakeVector3(0.0F, 0.0F, -1.0F);
					}

					position = oldPos;
					velocity *= kGrenadeBounceDamping;
				}

				return result;
			}

			bool TraceGrenadeSegment(const GameMap& map, const Vector3& prevPos,
			                         const Vector3& nextPos, Vector3& outHitPos,
			                         Vector3& outHitNormal, float& outFrac) {
				const Vector3 seg = nextPos - prevPos;
				const float segLen = seg.GetLength();
				if (segLen <= 1e-5F)
					return false;

				const Vector3 dir = seg / segLen;
				const int maxSteps = static_cast<int>(ceilf(segLen)) + 4;
				const GameMap::RayCastResult ray = map.CastRay2(prevPos, dir, maxSteps);
				if (!ray.hit)
					return false;

				if (ray.startSolid) {
					outHitPos = prevPos;
					outHitNormal = -dir;
					outFrac = 0.0F;
					return true;
				}

				const float hitDist = (ray.hitPos - prevPos).GetLength();
				if (hitDist <= segLen + 1e-4F) {
					outHitPos = ray.hitPos;
					outHitNormal = MakeVector3(static_cast<float>(ray.normal.x),
					                           static_cast<float>(ray.normal.y),
					                           static_cast<float>(ray.normal.z));
					outFrac = Clamp(hitDist / segLen, 0.0F, 1.0F);
					return true;
				}
				return false;
			}

			bool EstimateGrenadeImpactFuse(const GameMap& map, Vector3 startPos, Vector3 startVel,
			                               float stepDt, float maxFuse, float& outFuse) {
				constexpr float kPhysicsSubstep = 1.0F / 60.0F;
				stepDt = std::min(Clamp(stepDt, 0.005F, 0.1F), kPhysicsSubstep);
				maxFuse = std::max(kGrenadeMinImpactFuseSeconds, maxFuse);

				Vector3 pos = startPos;
				Vector3 vel = startVel;
				for (float t = 0.0F; t < maxFuse;) {
					const float dt = std::min(stepDt, maxFuse - t);
					const Vector3 prevPos = pos;
					Vector3 nextVel = vel;
					nextVel.z += dt;
					const Vector3 attemptedPos = prevPos + nextVel * (dt * kGrenadePhysicsScale);

					Vector3 hitPos, hitNormal;
					float hitFrac = 1.0F;
					if (TraceGrenadeSegment(map, prevPos, attemptedPos, hitPos, hitNormal,
					                        hitFrac)) {
						outFuse = Clamp(t + dt * hitFrac, kGrenadeMinImpactFuseSeconds, maxFuse);
						return true;
					}

					const GrenadeStepResult step = StepGrenadePhysics(map, pos, vel, dt);
					t += dt;
					if (step.hitWall) {
						outFuse = Clamp(t, kGrenadeMinImpactFuseSeconds, maxFuse);
						return true;
					}
				}
				return false;
			}
		} // namespace extra
	} // namespace client
} // namespace spades
