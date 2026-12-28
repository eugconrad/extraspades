/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "BulletTrailsModule.h"

#include <algorithm>
#include <cstddef>
#include <deque>
#include <iterator>
#include <memory>
#include <utility>

#include <Client/Client.h>
#include <Client/IImage.h>
#include <Client/ILocalEntity.h>
#include <Client/IRenderer.h>
#include <Client/Tracer.h>
#include <Core/Settings.h>
#include <Extra/Render/ExtraVisualAssets.h>

DEFINE_SPADES_SETTING(es_tracersEnhanced, "1");
DEFINE_SPADES_SETTING(es_tracersTeamColor, "1");
DEFINE_SPADES_SETTING(es_tracersFirstPerson, "1");
DEFINE_SPADES_SETTING(es_tracersPerPlayerMax, "15");
DEFINE_SPADES_SETTING(es_tracersHoldTime, "3.0");
DEFINE_SPADES_SETTING(es_tracersFadeTime, "1.0");

DEFINE_SPADES_SETTING(es_trailLogs, "0");
DEFINE_SPADES_SETTING(es_trailLogsPerPlayerMax, "10");
DEFINE_SPADES_SETTING(es_trailLogLifetime, "5.0");

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr float kShotgunGroupWindowSeconds = 0.05F;
				constexpr std::size_t kShotgunMaxSegments = 16;
				constexpr float kMinTrailLifetime = 0.5F;
				constexpr float kMaxTrailLifetime = 20.0F;
				constexpr float kMaxHoldTime = 2.0F;

				constexpr float kTrailOuterRadius = 0.012F;
				constexpr float kTrailInnerRadius = 0.0045F;
				constexpr float kShotgunTrailRadiusScale = 0.85F;
				constexpr float kImpactDotRadius = 0.075F;
				constexpr float kShotgunImpactDotRadius = 0.055F;

				bool IsShotgun(WeaponType type) { return type == SHOTGUN_WEAPON; }

				Vector4 Premul(const Vector4& col, float alpha) {
					const float a = Clamp(alpha, 0.0F, 1.0F);
					return MakeVector4(col.x * a, col.y * a, col.z * a, a);
				}
			} // namespace

			/**
			 * Stores static bullet flight trails with O(1) insertion/removal per player.
			 * Uses soft 3D ribbons and impact glow sprites on GL (AddDebugLine fallback on SW).
			 */
			class BulletTrailLogEntity : public ILocalEntity {
				struct Segment {
					Vector3 startPos;
					Vector3 endPos;
				};

				struct TrailLog {
					int ownerPlayerId = -1;
					WeaponType weaponType = RIFLE_WEAPON;
					Vector4 color = MakeVector4(1.0F, 1.0F, 1.0F, 1.0F);
					float age = 0.0F;
					float lifeTime = 5.0F;
					float holdTime = 1.25F;
					std::vector<Segment> segments;
				};

				using TrailList = std::list<TrailLog>;

				Client& client;
				ExtraVisualAssets& assets;
				TrailList trails;
				std::unordered_map<int, std::deque<TrailList::iterator>> trailsByPlayer;

				void EraseTrail(TrailList::iterator it, int ownerPlayerId, bool popFrontFromPlayer) {
					auto pit = trailsByPlayer.find(ownerPlayerId);
					if (pit != trailsByPlayer.end()) {
						auto& dq = pit->second;
						if (popFrontFromPlayer && !dq.empty() && dq.front() == it) {
							dq.pop_front();
						} else {
							dq.erase(std::remove(dq.begin(), dq.end(), it), dq.end());
						}
						if (dq.empty())
							trailsByPlayer.erase(pit);
					}
					trails.erase(it);
				}

				static float ComputeAlpha(const TrailLog& trail) {
					if (trail.age <= trail.holdTime)
						return 1.0F;
					const float fadeTime = std::max(0.01F, trail.lifeTime - trail.holdTime);
					return Clamp(1.0F - (trail.age - trail.holdTime) / fadeTime, 0.0F, 1.0F);
				}

				static void DrawImpactCrossFallback(IRenderer& renderer, const Segment& seg,
				                                    const Vector4& color, float alpha,
				                                    WeaponType weaponType) {
					Vector3 dir = seg.endPos - seg.startPos;
					if (dir.GetSquaredLength() < 0.0001F)
						return;
					dir = dir.Normalize();

					Vector3 side = Vector3::Cross(dir, MakeVector3(0.0F, 0.0F, 1.0F));
					if (side.GetSquaredLength() < 0.0001F)
						side = Vector3::Cross(dir, MakeVector3(0.0F, 1.0F, 0.0F));
					side = side.Normalize();
					const Vector3 up = Vector3::Cross(side, dir).Normalize();

					const float size = IsShotgun(weaponType) ? 0.08F : 0.10F;
					Vector4 marker = color;
					marker.w = alpha * 0.75F;

					const Vector3 d1 = (side + up).Normalize() * size;
					const Vector3 d2 = (side - up).Normalize() * size;
					renderer.AddDebugLine(seg.endPos - d1, seg.endPos + d1, marker);
					renderer.AddDebugLine(seg.endPos - d2, seg.endPos + d2, marker);
				}

			public:
				BulletTrailLogEntity(Client& client, ExtraVisualAssets& assets)
				    : client(client), assets(assets) {}

				void AddTrail(int ownerPlayerId, Vector3 startPos, Vector3 endPos, Vector4 color,
				              float lifeTime, WeaponType weaponType, int maxPerPlayer) {
					lifeTime = Clamp(lifeTime, kMinTrailLifetime, kMaxTrailLifetime);
					maxPerPlayer = std::max(1, maxPerPlayer);

					if (IsShotgun(weaponType)) {
						auto pit = trailsByPlayer.find(ownerPlayerId);
						if (pit != trailsByPlayer.end() && !pit->second.empty()) {
							TrailLog& latest = *pit->second.back();
							if (IsShotgun(latest.weaponType) &&
							    latest.age <= kShotgunGroupWindowSeconds &&
							    latest.segments.size() < kShotgunMaxSegments) {
								latest.segments.push_back({startPos, endPos});
								latest.lifeTime = std::max(latest.lifeTime, lifeTime);
								latest.holdTime = std::min(kMaxHoldTime, latest.lifeTime * 0.5F);
								return;
							}
						}
					}

					TrailLog trail;
					trail.ownerPlayerId = ownerPlayerId;
					trail.weaponType = weaponType;
					trail.color = color;
					trail.lifeTime = lifeTime;
					trail.holdTime = std::min(kMaxHoldTime, trail.lifeTime * 0.5F);
					trail.segments.push_back({startPos, endPos});

					trails.push_back(std::move(trail));
					auto newIt = std::prev(trails.end());
					auto& dq = trailsByPlayer[ownerPlayerId];
					dq.push_back(newIt);

					while (static_cast<int>(dq.size()) > maxPerPlayer)
						EraseTrail(dq.front(), ownerPlayerId, true);
				}

				bool Update(float dt) override {
					for (auto it = trails.begin(); it != trails.end();) {
						it->age += dt;
						if (it->age > it->lifeTime) {
							auto toErase = it++;
							EraseTrail(toErase, toErase->ownerPlayerId, false);
						} else {
							++it;
						}
					}
					return true;
				}

				void Render3D() override {
					IRenderer& renderer = client.GetRenderer();
					IImage* dot = assets.GetSoftDot();
					IImage* ribbon = assets.GetRibbon();
					const bool useLines = renderer.IsRendererSW() || !ribbon;

					const Vector3 viewOrigin = client.GetLastSceneDef().viewOrigin;
					const Vector3 fallbackRight = client.GetLastSceneDef().viewAxis[0];

					for (const auto& trail : trails) {
						const float alpha = ComputeAlpha(trail);
						if (alpha <= 0.0F)
							continue;

						if (useLines) {
							Vector4 lineColor = trail.color;
							lineColor.w = alpha * 0.85F;
							for (const auto& seg : trail.segments) {
								renderer.AddDebugLine(seg.startPos, seg.endPos, lineColor);
								DrawImpactCrossFallback(renderer, seg, trail.color, alpha,
								                        trail.weaponType);
							}
							continue;
						}

						const bool shotgun = IsShotgun(trail.weaponType);
						const float radiusScale = shotgun ? kShotgunTrailRadiusScale : 1.0F;
						const float opacityScale = shotgun ? 0.72F : 1.0F;
						const Vector4 saturatedColor = trail.color;
						const Vector4 brightCore = MakeVector4(
						  saturatedColor.x * 0.75F + 0.25F, saturatedColor.y * 0.75F + 0.25F,
						  saturatedColor.z * 0.75F + 0.25F, 1.0F);

						for (const auto& seg : trail.segments) {
							const Vector3 totalDelta = seg.endPos - seg.startPos;
							const float totalLen = totalDelta.GetLength();
							if (totalLen < 1e-4F)
								continue;

							// Subdivide long lines so perspective width stays uniform from
							// muzzle to impact (prevents far end fading out earlier).
							const int subCount = Clamp(static_cast<int>(ceilf(totalLen / 8.0F)), 1, 8);
							for (int k = 0; k < subCount; ++k) {
								const float t0 = static_cast<float>(k) / static_cast<float>(subCount);
								const float t1 =
								  static_cast<float>(k + 1) / static_cast<float>(subCount);
								const Vector3 p0 = seg.startPos + totalDelta * t0;
								const Vector3 p1 = seg.startPos + totalDelta * t1;
								const Vector3 delta = p1 - p0;
								const Vector3 mid = (p0 + p1) * 0.5F;

								Vector3 viewDir = viewOrigin - mid;
								const float dist = viewDir.GetLength();
								if (dist < 1e-4F)
									viewDir = MakeVector3(0.0F, 0.0F, -1.0F);

								Vector3 side = Vector3::Cross(delta, viewDir);
								if (side.GetSquaredLength() < 1e-6F)
									side = fallbackRight;
								side = side.Normalize();

								const float distScale = Clamp(dist * 0.032F, 0.45F, 1.8F);
								const Vector3 outerSide =
								  side * (kTrailOuterRadius * radiusScale * distScale);
								renderer.SetColorAlphaPremultiplied(
								  Premul(saturatedColor, alpha * 0.22F * opacityScale));
								renderer.AddImagePlane(*ribbon, p0 - outerSide, outerSide * 2.0F,
								                       delta);

								const Vector3 innerSide =
								  side * (kTrailInnerRadius * radiusScale * distScale);
								renderer.SetColorAlphaPremultiplied(
								  Premul(brightCore, alpha * 0.52F * opacityScale));
								renderer.AddImagePlane(*ribbon, p0 - innerSide, innerSide * 2.0F,
								                       delta);
							}

							if (dot) {
								const float endDist = (viewOrigin - seg.endPos).GetLength();
								const float baseDot =
								  shotgun ? kShotgunImpactDotRadius : kImpactDotRadius;
								const float dotRadius =
								  baseDot * Clamp(endDist * 0.035F, 0.55F, 1.4F);
								renderer.SetColorAlphaPremultiplied(
								  Premul(brightCore, alpha * 0.58F * opacityScale));
								renderer.AddSprite(*dot, seg.endPos, dotRadius, 0.0F);
							}
						}
					}
				}
			};

			BulletTrailsModule::BulletTrailsModule(Client& client, ExtraVisualAssets& assets)
			    : client(client), assets(assets) {}

			void BulletTrailsModule::ResetForWorld() {
				tracerOrder.clear();
				tracersByPlayer.clear();
				trailLogEntity = nullptr;
			}

			void BulletTrailsModule::ClearLocalEntities() {
				tracerOrder.clear();
				tracersByPlayer.clear();
				trailLogEntity = nullptr;
			}

			void BulletTrailsModule::Update(float) {
				if (static_cast<int>(es_trailLogs)) {
					assets.EnsureDot(client.GetRenderer());
					assets.EnsureRibbon(client.GetRenderer());
				}
			}

			bool BulletTrailsModule::IsEnhancedTracersEnabled() const {
				return static_cast<int>(es_tracersEnhanced) != 0;
			}

			bool BulletTrailsModule::ShouldUseTeamColors() const {
				return static_cast<int>(es_tracersTeamColor) != 0;
			}

			bool BulletTrailsModule::ShouldDrawFirstPersonTracers() const {
				return static_cast<int>(es_tracersFirstPerson) != 0;
			}

			float BulletTrailsModule::GetTracerHoldTime() const {
				return Clamp(static_cast<float>(es_tracersHoldTime), 0.0F, 15.0F);
			}

			float BulletTrailsModule::GetTracerFadeTime() const {
				return Clamp(static_cast<float>(es_tracersFadeTime), 0.05F, 10.0F);
			}

			void BulletTrailsModule::RegisterTracer(int playerId, Tracer* tracer) {
				if (!tracer)
					return;

				const int maxPerPlayer = std::max(1, static_cast<int>(es_tracersPerPlayerMax));
				auto& dq = tracersByPlayer[playerId];

				std::vector<Tracer*> toExpire;
				while (static_cast<int>(dq.size()) >= maxPerPlayer) {
					auto oldOrderIt = dq.front();
					dq.pop_front();
					if (oldOrderIt->tracer)
						toExpire.push_back(oldOrderIt->tracer);
					tracerOrder.erase(oldOrderIt);
				}

				tracerOrder.push_back({playerId, tracer});
				dq.push_back(std::prev(tracerOrder.end()));

				for (Tracer* oldTracer : toExpire)
					oldTracer->ExpireNow();
			}

			void BulletTrailsModule::UnregisterTracer(int playerId, Tracer* tracer) {
				auto pit = tracersByPlayer.find(playerId);
				if (pit == tracersByPlayer.end())
					return;

				auto& dq = pit->second;
				for (auto it = dq.begin(); it != dq.end(); ++it) {
					if ((*it)->tracer == tracer) {
						tracerOrder.erase(*it);
						dq.erase(it);
						break;
					}
				}
				if (dq.empty())
					tracersByPlayer.erase(pit);
			}

			BulletTrailLogEntity& BulletTrailsModule::EnsureTrailLogEntity() {
				if (!trailLogEntity) {
					assets.EnsureDot(client.GetRenderer());
					assets.EnsureRibbon(client.GetRenderer());
					auto ent = stmp::make_unique<BulletTrailLogEntity>(client, assets);
					trailLogEntity = ent.get();
					client.AddLocalEntity(std::move(ent));
				}
				return *trailLogEntity;
			}

			void BulletTrailsModule::OnBulletShot(int ownerPlayerId, Vector3 startPos,
			                                      Vector3 endPos, Vector4 color,
			                                      WeaponType weaponType) {
				if (!static_cast<int>(es_trailLogs))
					return;

				EnsureTrailLogEntity().AddTrail(ownerPlayerId, startPos, endPos, color,
				                                 static_cast<float>(es_trailLogLifetime),
				                                 weaponType,
				                                 static_cast<int>(es_trailLogsPerPlayerMax));
			}
		} // namespace extra
	} // namespace client
} // namespace spades
