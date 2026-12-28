/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "GrenadeVisualsModule.h"

#include <algorithm>
#include <cmath>

#include "GrenadeSimulation.h"
#include <Client/Client.h>
#include <Client/Grenade.h>
#include <Client/IImage.h>
#include <Client/IModel.h>
#include <Client/IRenderer.h>
#include <Client/Player.h>
#include <Client/World.h>
#include <Core/Settings.h>
#include <Extra/Render/ExtraVisualAssets.h>

DEFINE_SPADES_SETTING(es_grenadeTrail, "1");
DEFINE_SPADES_SETTING(es_grenadeTrailPersist, "15.0");
DEFINE_SPADES_SETTING(es_grenadeTrailMaxPoints, "96");

DEFINE_SPADES_SETTING(es_grenadeTrajectory, "1");
DEFINE_SPADES_SETTING(es_grenadeTrajectoryStep, "0.033");
DEFINE_SPADES_SETTING(es_grenadeTrajectoryMaxPoints, "96");

DEFINE_SPADES_SETTING(es_tacticalGrenades, "1");

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr float kMinPointSpacingSq = 0.02F * 0.02F;
				constexpr float kPhysicsSubstepSeconds = 1.0F / 60.0F;

				// Trajectory visual tuning.
				constexpr float kHandOffsetRight = 0.28F;
				constexpr float kHandOffsetUp = -0.20F;
				constexpr float kHandOffsetForward = 0.25F;
				constexpr float kHandBlendDistance = 2.0F;

				constexpr float kRibbonOuterHalfWidth = 0.075F;
				constexpr float kRibbonInnerHalfWidth = 0.028F;

				// Live/persisted grenade trail tuning.
				constexpr float kTrailOuterHalfWidth = 0.055F;
				constexpr float kTrailInnerHalfWidth = 0.020F;
				constexpr float kTrailEndGlowRadius = 0.28F;
				constexpr float kTrailEndRingRadius = 0.34F;

				constexpr std::size_t kMaxBounceRings = 6;
				constexpr float kBounceRingRadius = 0.26F;
				constexpr float kEndpointRingRadius = 0.44F;
				constexpr float kEndpointGlowRadius = 0.42F;
				constexpr float kSurfaceRingOffset = 0.025F;
				constexpr float kGhostSurfaceOffset = 0.16F;
				constexpr float kGhostGrenadeScale = 0.034F;
				constexpr float kGhostGrenadeOpacity = 0.85F;
				constexpr float kEndpointLightRadius = 4.5F;
				constexpr float kEndpointLightIntensity = 0.32F;

				struct BounceMarker {
					Vector3 position;
					Vector3 normal;
				};

				Vector3 MixVec3(const Vector3& a, const Vector3& b, float t) {
					t = Clamp(t, 0.0F, 1.0F);
					return MakeVector3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
					                   a.z + (b.z - a.z) * t);
				}

				Vector3 TrajectoryColor(bool impactPreview, float t, float fuseUrgency) {
					if (impactPreview) {
						const Vector3 start = MakeVector3(0.25F, 0.90F, 1.0F);
						const Vector3 mid = MakeVector3(0.45F, 0.82F, 1.0F);
						const Vector3 end = MakeVector3(1.0F, 0.28F, 0.16F);
						return t < 0.55F ? MixVec3(start, mid, t / 0.55F)
						                 : MixVec3(mid, end, (t - 0.55F) / 0.45F);
					}

					const Vector3 start = MixVec3(MakeVector3(1.0F, 0.95F, 0.72F),
					                              MakeVector3(1.0F, 0.52F, 0.22F), fuseUrgency);
					const Vector3 end = MixVec3(MakeVector3(1.0F, 0.58F, 0.18F),
					                            MakeVector3(1.0F, 0.20F, 0.10F), fuseUrgency);
					return MixVec3(start, end, t);
				}

				Vector4 Premul(const Vector3& rgb, float alpha) {
					const float a = Clamp(alpha, 0.0F, 1.0F);
					return MakeVector4(rgb.x * a, rgb.y * a, rgb.z * a, a);
				}

				Vector3 ResolveGrenadeColor(World& world, int ownerId) {
					if (stmp::optional<Player&> owner = world.GetPlayer(ownerId)) {
						const int teamId = owner->GetTeamId();
						if (teamId >= 0 && teamId < 2) {
							const Vector3 team = ConvertColorRGB(world.GetTeamColor(teamId));
							return MixVec3(team, MakeVector3(1.0F, 1.0F, 1.0F), 0.25F);
						}
					}
					return MakeVector3(1.0F, 0.65F, 0.25F);
				}

				void BuildSurfaceBasis(const Vector3& normal, Vector3& outU, Vector3& outV) {
					const Vector3 ref =
					  fabsf(normal.z) < 0.9F ? MakeVector3(0.0F, 0.0F, 1.0F)
					                         : MakeVector3(1.0F, 0.0F, 0.0F);
					outU = Vector3::Cross(normal, ref).Normalize();
					outV = Vector3::Cross(normal, outU).Normalize();
				}

				void DrawSurfaceRing(IRenderer& renderer, IImage& ringImg, const Vector3& center,
				                     const Vector3& normal, float radius, const Vector3& color,
				                     float alpha) {
					Vector3 u, v;
					BuildSurfaceBasis(normal, u, v);
					const Vector3 origin = center + normal * kSurfaceRingOffset - u * radius -
					                       v * radius;
					renderer.SetColorAlphaPremultiplied(Premul(color, alpha));
					renderer.AddImagePlane(ringImg, origin, u * (radius * 2.0F),
					                       v * (radius * 2.0F));
				}

				void DrawBillboardRibbonSegment(IRenderer& renderer, IImage& ribbonImg,
				                                const Vector3& p0, const Vector3& p1,
				                                const Vector3& viewOrigin,
				                                const Vector3& fallbackRight, float halfWidth,
				                                const Vector3& color, float alpha) {
					const Vector3 seg = p1 - p0;
					if (seg.GetSquaredLength() < 1e-6F)
						return;

					const Vector3 mid = (p0 + p1) * 0.5F;
					Vector3 viewDir = viewOrigin - mid;
					if (viewDir.GetSquaredLength() < 1e-6F)
						viewDir = MakeVector3(0.0F, 0.0F, -1.0F);

					Vector3 side = Vector3::Cross(seg, viewDir);
					if (side.GetSquaredLength() < 1e-6F)
						side = fallbackRight;
					side = side.Normalize() * halfWidth;

					renderer.SetColorAlphaPremultiplied(Premul(color, alpha));
					renderer.AddImagePlane(ribbonImg, p0 - side, side * 2.0F, seg);
				}

				float SmoothStep01(float x) {
					x = Clamp(x, 0.0F, 1.0F);
					return x * x * (3.0F - 2.0F * x);
				}
			} // namespace

			GrenadeVisualsModule::GrenadeVisualsModule(Client& client, ExtraVisualAssets& assets)
			    : client(client), assets(assets) {}

			void GrenadeVisualsModule::ResetForWorld() {
				liveTrails.clear();
				persistedTrails.clear();
			}

			bool GrenadeVisualsModule::IsTacticalGrenadesEnabled() {
				return static_cast<int>(es_tacticalGrenades) != 0;
			}

			float GrenadeVisualsModule::GetTrajectoryStep() {
				return Clamp(static_cast<float>(es_grenadeTrajectoryStep), 0.01F, 0.1F);
			}

			void GrenadeVisualsModule::Update(float) {
				IRenderer& renderer = client.GetRenderer();
				const bool wantTrajectory = static_cast<int>(es_grenadeTrajectory) != 0;
				const bool wantTrail = static_cast<int>(es_grenadeTrail) != 0;

				if (wantTrajectory || wantTrail) {
					assets.EnsureDot(renderer);
					assets.EnsureRibbon(renderer);
					assets.EnsureRing(renderer);
				}
				if (wantTrajectory)
					assets.EnsureGrenadeModel(renderer);

				World* world = client.GetWorld();
				if (!wantTrail || !world) {
					liveTrails.clear();
					persistedTrails.clear();
					return;
				}

				const float now = client.GetTime();
				const int maxPoints = std::max(8, static_cast<int>(es_grenadeTrailMaxPoints));
				const float persistSecs = std::max(0.0F, static_cast<float>(es_grenadeTrailPersist));

				std::unordered_map<uint64_t, bool> activeIds;
				for (const auto& nade : world->GetAllGrenades()) {
					const uint64_t uid = nade->GetUniqueId();
					activeIds[uid] = true;

					auto it = liveTrails.find(uid);
					if (it == liveTrails.end()) {
						LiveTrail created;
						created.color = ResolveGrenadeColor(*world, nade->GetOwnerId());
						it = liveTrails.emplace(uid, std::move(created)).first;
					}

					auto& points = it->second.points;
					const Vector3 pos = nade->GetPosition();
					if (points.empty() ||
					    (pos - points.back()).GetSquaredLength() >= kMinPointSpacingSq) {
						points.push_back(pos);
						if (static_cast<int>(points.size()) > maxPoints) {
							points.erase(points.begin(),
							             points.begin() +
							               (static_cast<int>(points.size()) - maxPoints));
						}
					}
				}

				for (auto it = liveTrails.begin(); it != liveTrails.end();) {
					if (activeIds.find(it->first) == activeIds.end()) {
						if (it->second.points.size() >= 2 && persistSecs > 0.0F) {
							persistedTrails.push_back({std::move(it->second.points),
							                           it->second.color, now + persistSecs,
							                           persistSecs});
						}
						it = liveTrails.erase(it);
					} else {
						++it;
					}
				}

				persistedTrails.erase(
				  std::remove_if(persistedTrails.begin(), persistedTrails.end(),
				                 [now](const PersistedTrail& t) {
					                 return now >= t.expireTime || t.points.size() < 2;
				                 }),
				  persistedTrails.end());
			}

			void GrenadeVisualsModule::DrawTrailRibbon(IRenderer& renderer,
			                                           const std::vector<Vector3>& points,
			                                           const Vector3& color, float lifeAlpha,
			                                           bool drawEndRing) const {
				if (points.size() < 2 || lifeAlpha <= 0.0F)
					return;

				IImage* ribbon = assets.GetRibbon();
				IImage* dot = assets.GetSoftDot();
				IImage* ring = assets.GetTargetRing();
				if (renderer.IsRendererSW() || !ribbon) {
					for (std::size_t i = 1; i < points.size(); ++i) {
						const float t = static_cast<float>(i) / static_cast<float>(points.size());
						renderer.AddDebugLine(points[i - 1], points[i],
						                      MakeVector4(color.x, color.y, color.z,
						                                  lifeAlpha * t));
					}
					return;
				}

				const Vector3 viewOrigin = client.GetLastSceneDef().viewOrigin;
				const Vector3 fallbackRight = client.GetLastSceneDef().viewAxis[0];
				const Vector3 whiteCore = MixVec3(color, MakeVector3(1.0F, 1.0F, 1.0F), 0.28F);

				for (std::size_t i = 1; i < points.size(); ++i) {
					const float t = static_cast<float>(i) / static_cast<float>(points.size());
					const float segAlpha = lifeAlpha * (0.30F + 0.70F * t);
					const float radiusScale = 0.55F + 0.45F * t;

					DrawBillboardRibbonSegment(renderer, *ribbon, points[i - 1], points[i],
					                           viewOrigin, fallbackRight,
					                           kTrailOuterHalfWidth * radiusScale, color,
					                           0.52F * segAlpha);

					DrawBillboardRibbonSegment(renderer, *ribbon, points[i - 1], points[i],
					                           viewOrigin, fallbackRight,
					                           kTrailInnerHalfWidth * radiusScale, whiteCore,
					                           0.92F * segAlpha);
				}

				if (drawEndRing) {
					const Vector3 endPos = points.back();
					if (dot) {
						renderer.SetColorAlphaPremultiplied(Premul(color, 0.42F * lifeAlpha));
						renderer.AddSprite(*dot, endPos,
						                   kTrailEndGlowRadius * (0.75F + 0.25F * lifeAlpha), 0.0F);
					}
					if (ring) {
						const Vector3 viewDir = viewOrigin - endPos;
						const Vector3 normal = viewDir.GetSquaredLength() > 1e-4F
						                         ? viewDir.Normalize()
						                         : MakeVector3(0.0F, 0.0F, -1.0F);
						DrawSurfaceRing(renderer, *ring, endPos, normal,
						                kTrailEndRingRadius * (1.2F - 0.2F * lifeAlpha), color,
						                0.70F * lifeAlpha);
					}
				}
			}

			void GrenadeVisualsModule::DrawWorld(IRenderer& renderer) const {
				if (!static_cast<int>(es_grenadeTrail))
					return;

				for (const auto& entry : liveTrails)
					DrawTrailRibbon(renderer, entry.second.points, entry.second.color, 1.0F, false);

				const float now = client.GetTime();
				for (const auto& trail : persistedTrails) {
					const float lifeAlpha =
					  Clamp((trail.expireTime - now) / std::max(0.01F, trail.duration), 0.0F, 1.0F);
					DrawTrailRibbon(renderer, trail.points, trail.color, lifeAlpha * lifeAlpha,
					                true);
				}
			}

			void GrenadeVisualsModule::DrawTrajectoryPreview(IRenderer& renderer,
			                                                 Player& player) const {
				if (!player.IsAlive() || !player.IsToolGrenade() || !player.IsCookingGrenade())
					return;

				World* world = client.GetWorld();
				if (!world)
					return;
				const Handle<GameMap>& map = world->GetMap();
				if (!map)
					return;

				const int maxVisualPoints =
				  std::max(8, static_cast<int>(es_grenadeTrajectoryMaxPoints));
				const bool impactPreview =
				  IsTacticalGrenadesEnabled() && player.GetWeaponInput().secondary;

				const float now = client.GetTime();
				const float cookTime = player.GetGrenadeCookTime();
				const float simDuration = impactPreview
				                            ? kGrenadeMaxFuseSeconds
				                            : std::max(0.1F, kGrenadeMaxFuseSeconds - cookTime);
				const float visualStep = std::max(
				  GetTrajectoryStep(),
				  simDuration / static_cast<float>(std::max(8, maxVisualPoints - 4)));
				const float subStep = std::min(visualStep, kPhysicsSubstepSeconds);
				const float fuseUrgency = impactPreview
				                            ? 0.0F
				                            : Clamp((cookTime - (kGrenadeMaxFuseSeconds - 1.25F)) / 1.25F,
				                                    0.0F, 1.0F);
				const float pulse =
				  impactPreview ? (0.95F + 0.05F * sinf(now * 6.0F))
				                : (1.0F + fuseUrgency * 0.18F * sinf(now * 16.0F));

				const Vector3 front = player.GetFront();
				const Vector3 right = player.GetRight();
				const Vector3 up = player.GetUp();
				const Vector3 handOffset =
				  right * kHandOffsetRight + up * kHandOffsetUp + front * kHandOffsetForward;

				Vector3 pos = player.GetEye() + (front * 0.1F);
				Vector3 vel = front + player.GetVelocity();

				std::vector<Vector3> pts;
				std::vector<float> cumDist;
				std::vector<BounceMarker> bounces;
				pts.reserve(static_cast<std::size_t>(maxVisualPoints));
				cumDist.reserve(static_cast<std::size_t>(maxVisualPoints));
				pts.push_back(pos);
				cumDist.push_back(0.0F);

				bool endedOnSurface = false;
				Vector3 endNormal = MakeVector3(0.0F, 0.0F, -1.0F);
				Vector3 endSurfacePos = pos;

				float totalDist = 0.0F;
				float sampleAccum = 0.0F;
				for (float t = 0.0F;
				     t < simDuration && static_cast<int>(pts.size()) < maxVisualPoints;) {
					const float dt = std::min(subStep, simDuration - t);
					const Vector3 prevPos = pos;
					Vector3 nextVel = vel;
					nextVel.z += dt;
					const Vector3 attemptedPos =
					  prevPos + nextVel * (dt * kGrenadePhysicsScale);

					Vector3 rayHitPos, rayHitNormal;
					float rayFrac = 1.0F;
					const bool rayHit = TraceGrenadeSegment(*map, prevPos, attemptedPos, rayHitPos,
					                                        rayHitNormal, rayFrac);

					if (impactPreview && rayHit) {
						endedOnSurface = true;
						endNormal = rayHitNormal;
						endSurfacePos = rayHitPos;
						totalDist += (rayHitPos - pts.back()).GetLength();
						pts.push_back(rayHitPos);
						cumDist.push_back(totalDist);
						break;
					}

					const GrenadeStepResult step = StepGrenadePhysics(*map, pos, vel, dt);
					t += dt;
					sampleAccum += dt;

					if (step.hitWall) {
						if (rayHit && bounces.size() < kMaxBounceRings)
							bounces.push_back({rayHitPos, rayHitNormal});
						if (impactPreview) {
							endedOnSurface = rayHit;
							if (rayHit) {
								endNormal = rayHitNormal;
								endSurfacePos = rayHitPos;
							}
							totalDist += (pos - pts.back()).GetLength();
							pts.push_back(pos);
							cumDist.push_back(totalDist);
							break;
						}
						if ((pos - pts.back()).GetSquaredLength() > 1e-4F) {
							totalDist += (pos - pts.back()).GetLength();
							pts.push_back(pos);
							cumDist.push_back(totalDist);
							sampleAccum = 0.0F;
						}
					} else if (sampleAccum >= visualStep - 1e-4F || t >= simDuration - 1e-4F) {
						totalDist += (pos - pts.back()).GetLength();
						pts.push_back(pos);
						cumDist.push_back(totalDist);
						sampleAccum = 0.0F;
					}
				}

				if (pts.size() < 2)
					return;

				const float blendDist =
				  std::max(0.25F, std::min(kHandBlendDistance, totalDist * 0.65F));
				std::vector<Vector3> visualPts = pts;
				for (std::size_t i = 0; i < visualPts.size(); ++i) {
					const float blend = 1.0F - SmoothStep01(cumDist[i] / blendDist);
					if (blend <= 0.001F)
						break;
					visualPts[i] += handOffset * blend;
				}

				const Vector3 endColor = TrajectoryColor(impactPreview, 1.0F, fuseUrgency);
				const Vector3 endPos = pts.back();
				IImage* dotImage = assets.GetSoftDot();
				IImage* ribbonImage = assets.GetRibbon();
				IImage* ringImage = assets.GetTargetRing();
				IModel* grenadeModel = assets.GetGrenadeModel();

				if (renderer.IsRendererSW() || !ribbonImage || !ringImage) {
					for (std::size_t i = 1; i < visualPts.size(); ++i) {
						const float t = static_cast<float>(i) / static_cast<float>(visualPts.size());
						const float fadeIn = SmoothStep01(t / 0.08F);
						const Vector3 c = TrajectoryColor(impactPreview, t, fuseUrgency);
						renderer.AddDebugLine(visualPts[i - 1], visualPts[i],
						                      MakeVector4(c.x, c.y, c.z, 0.90F * fadeIn));
					}
					const float m = 0.25F;
					const Vector4 ec = MakeVector4(endColor.x, endColor.y, endColor.z, 0.95F);
					renderer.AddDebugLine(endPos - MakeVector3(m, 0, 0),
					                      endPos + MakeVector3(m, 0, 0), ec);
					renderer.AddDebugLine(endPos - MakeVector3(0, m, 0),
					                      endPos + MakeVector3(0, m, 0), ec);
					renderer.AddDebugLine(endPos - MakeVector3(0, 0, m),
					                      endPos + MakeVector3(0, 0, m), ec);
					return;
				}

				// Layer 1: continuous, crisp 3D billboard ribbon (outer glow + bright core).
				const Vector3 viewOrigin = client.GetLastSceneDef().viewOrigin;
				for (std::size_t i = 1; i < visualPts.size(); ++i) {
					const float t = static_cast<float>(i) / static_cast<float>(visualPts.size());
					const float fadeIn = SmoothStep01(t / 0.08F);
					const float alphaScale = fadeIn * Clamp(pulse, 0.85F, 1.15F);
					const Vector3 c = TrajectoryColor(impactPreview, t, fuseUrgency);
					const Vector3 coreColor = MixVec3(c, MakeVector3(1.0F, 1.0F, 1.0F), 0.25F);

					DrawBillboardRibbonSegment(renderer, *ribbonImage, visualPts[i - 1],
					                           visualPts[i], viewOrigin, right,
					                           kRibbonOuterHalfWidth, c, 0.45F * alphaScale);

					DrawBillboardRibbonSegment(renderer, *ribbonImage, visualPts[i - 1],
					                           visualPts[i], viewOrigin, right,
					                           kRibbonInnerHalfWidth, coreColor,
					                           0.95F * alphaScale);
				}

				// Layer 2: surface-aligned bounce rings.
				for (std::size_t i = 0; i < bounces.size(); ++i) {
					const float fade = 1.0F - static_cast<float>(i) /
					                            static_cast<float>(kMaxBounceRings + 1);
					const Vector3 c = TrajectoryColor(impactPreview, 0.65F, fuseUrgency);
					DrawSurfaceRing(renderer, *ringImage, bounces[i].position, bounces[i].normal,
					                kBounceRingRadius, c, 0.85F * fade);
				}

				// Layer 3: impact/explosion endpoint (ring + glow + subtle light + ghost grenade).
				const float endRingRadius =
				  kEndpointRingRadius * (0.96F + 0.06F * sinf(now * 6.0F));
				if (endedOnSurface) {
					DrawSurfaceRing(renderer, *ringImage, endSurfacePos, endNormal, endRingRadius,
					                endColor, 0.95F);
				} else {
					const Vector3 viewDir = viewOrigin - endPos;
					const Vector3 billboardNormal = viewDir.GetSquaredLength() > 1e-4F
					                                  ? viewDir.Normalize()
					                                  : MakeVector3(0.0F, 0.0F, -1.0F);
					DrawSurfaceRing(renderer, *ringImage, endPos, billboardNormal, endRingRadius,
					                endColor, 0.92F);
				}

				if (dotImage) {
					const Vector3 glowPos =
					  endedOnSurface ? (endSurfacePos + endNormal * kSurfaceRingOffset) : endPos;
					renderer.SetColorAlphaPremultiplied(Premul(endColor, 0.55F * pulse));
					renderer.AddSprite(*dotImage, glowPos, kEndpointGlowRadius * pulse, 0.0F);
				}

				DynamicLightParam light;
				light.type = DynamicLightTypePoint;
				light.origin = endedOnSurface ? (endSurfacePos + endNormal * 0.25F) : endPos;
				light.radius = kEndpointLightRadius;
				light.color = endColor * (kEndpointLightIntensity * pulse);
				renderer.AddLight(light);

				if (grenadeModel) {
					Vector3 ghostPos = endPos;
					if (endedOnSurface)
						ghostPos = endSurfacePos + endNormal * kGhostSurfaceOffset;
					else
						ghostPos.z += sinf(now * 3.5F) * 0.05F;

					ModelRenderParam param;
					param.matrix = Matrix4::Translate(ghostPos) *
					               Matrix4::Rotate(MakeVector3(0.0F, 0.0F, 1.0F), now * 2.2F) *
					               Matrix4::Scale(kGhostGrenadeScale);
					param.ghost = true;
					param.castShadow = false;
					param.drawOutline = false;
					param.opacity = kGhostGrenadeOpacity;
					param.customColor = endColor;
					renderer.RenderModel(*grenadeModel, param);
				}
			}

			void GrenadeVisualsModule::DrawTrajectory(IRenderer& renderer) const {
				if (!static_cast<int>(es_grenadeTrajectory))
					return;
				World* world = client.GetWorld();
				if (!world)
					return;
				if (stmp::optional<Player&> maybePlayer = world->GetLocalPlayer())
					DrawTrajectoryPreview(renderer, maybePlayer.value());
			}
		} // namespace extra
	} // namespace client
} // namespace spades
