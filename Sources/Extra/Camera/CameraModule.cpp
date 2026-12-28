/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "CameraModule.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <Client/Client.h>
#include <Client/Fonts.h>
#include <Client/IAudioChunk.h>
#include <Client/IAudioDevice.h>
#include <Client/IFont.h>
#include <Client/IRenderer.h>
#include <Client/Player.h>
#include <Client/SceneDefinition.h>
#include <Client/World.h>
#include <Core/Settings.h>
#include <Core/Strings.h>

DEFINE_SPADES_SETTING(es_keyToggleFreecam, "o");
DEFINE_SPADES_SETTING(es_freecamSpeed, "32.0");
DEFINE_SPADES_SETTING(es_freecamSprintScale, "3.0");
DEFINE_SPADES_SETTING(es_freecamSneakScale, "0.5");

DEFINE_SPADES_SETTING(es_keyToggleFog, "i");
DEFINE_SPADES_SETTING(es_disableFogVisual, "0");

DEFINE_SPADES_SETTING(es_freeCameraWhileDead, "1");

DEFINE_SPADES_SETTING(es_adsZoomEnabled, "1");
DEFINE_SPADES_SETTING(es_adsZoomMin, "1.0");
DEFINE_SPADES_SETTING(es_adsZoomMax, "5.0");
DEFINE_SPADES_SETTING(es_adsZoomStep, "0.25");

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr float kMinZoomScale = 0.01F;
				constexpr float kMinZoomStep = 0.05F;
				constexpr float kMinFreecamSpeed = 1.0F;
				constexpr float kMaxFreecamSpeed = 256.0F;

				bool CheckExtraKey(const std::string& cfg, const std::string& input) {
					if (cfg.empty())
						return false;

					if (EqualsIgnoringCase(cfg, "space") || EqualsIgnoringCase(cfg, "spacebar") ||
					    EqualsIgnoringCase(cfg, "spacekey")) {
						return input == " ";
					}
					return EqualsIgnoringCase(cfg, input);
				}

				void PlayToggleSound(Client& client) {
					if (client.IsMuted())
						return;
					Handle<IAudioChunk> c =
					  client.GetAudioDevice().RegisterSound("Sounds/Player/Flashlight.opus");
					client.GetAudioDevice().PlayLocal(c.GetPointerOrNull(), AudioParam());
				}
			} // namespace

			CameraModule::CameraModule(Client& client) : client(client) {}

			void CameraModule::ResetForWorld() {
				freecamEnabled = false;
				adsZoomScale = 1.0F;
				adsZoomBadgeTimer = 0.0F;
				adsZoomActiveLastFrame = false;
			}

			void CameraModule::OnLocalPlayerDied() {
				if (freecamEnabled)
					ExitFreecam();
				adsZoomActiveLastFrame = false;
				adsZoomBadgeTimer = 0.0F;
				float minScale = 1.0F, maxScale = 1.0F, step = kMinZoomStep;
				NormalizeAdsBounds(minScale, maxScale, step);
				adsZoomScale = minScale;
			}

			bool CameraModule::IsAdsActive() const {
				World* world = client.GetWorld();
				if (!world)
					return false;
				stmp::optional<Player&> maybePlayer = world->GetLocalPlayer();
				if (!maybePlayer)
					return false;
				Player& p = maybePlayer.value();
				return !freecamEnabled && p.IsAlive() && !p.IsSpectator() && p.IsToolWeapon() &&
				       p.GetWeaponInput().secondary;
			}

			void CameraModule::NormalizeAdsBounds(float& outMin, float& outMax,
			                                      float& outStep) const {
				outMin = static_cast<float>(es_adsZoomMin);
				outMax = static_cast<float>(es_adsZoomMax);
				outStep = static_cast<float>(es_adsZoomStep);

				if (!(outMin > kMinZoomScale))
					outMin = 1.0F;
				if (!(outMax > kMinZoomScale))
					outMax = 1.0F;
				if (outMin > outMax)
					std::swap(outMin, outMax);
				if (!(outStep > 0.0F))
					outStep = kMinZoomStep;
			}

			bool CameraModule::ShouldUseFreeCameraWhileDead() const {
				return static_cast<int>(es_freeCameraWhileDead) != 0;
			}

			bool CameraModule::ShouldDisableFogVisual() const {
				return static_cast<int>(es_disableFogVisual) != 0;
			}

			void CameraModule::ToggleFreecam() {
				if (!client.GetWorld())
					return;

				if (freecamEnabled) {
					ExitFreecam();
				} else {
					freecamEnabled = true;
					client.ClearTransientInputState();

					const SceneDefinition def = client.GetLastSceneDef();
					const Vector3 look = -def.viewAxis[2];
					const float yaw = atan2f(look.y, look.x);
					const float pitch = -atan2f(look.z, look.GetLength2D());
					client.SetFreeCameraPose(def.viewOrigin, yaw, pitch);
					client.SendIdlePlayerInput();

					client.ShowNotice(_Tr("ExtraSpades", "Freecamera: ON"));
					PlayToggleSound(client);
				}
			}

			void CameraModule::ExitFreecam() {
				if (!freecamEnabled)
					return;
				freecamEnabled = false;
				client.ClearTransientInputState();
				client.ShowNotice(_Tr("ExtraSpades", "Freecamera: OFF"));
				PlayToggleSound(client);
			}

			void CameraModule::ToggleFogVisual() {
				const bool newDisabled = !ShouldDisableFogVisual();
				es_disableFogVisual = newDisabled ? 1 : 0;
				client.ShowNotice(_Tr("ExtraSpades", "Visual fog: {0}", newDisabled ? "OFF" : "ON"));
				PlayToggleSound(client);
			}

			bool CameraModule::HandleKeyEvent(const std::string& name, bool down) {
				if (!down || !client.GetWorld())
					return false;

				if (CheckExtraKey(es_keyToggleFreecam, name)) {
					ToggleFreecam();
					return true;
				}
				if (CheckExtraKey(es_keyToggleFog, name)) {
					ToggleFogVisual();
					return true;
				}
				return false;
			}

			bool CameraModule::HandleWheelEvent(const std::string& name) {
				if (!static_cast<int>(es_adsZoomEnabled))
					return false;
				if (!IsAdsActive())
					return false;

				float minScale = 1.0F, maxScale = 5.0F, step = 0.25F;
				NormalizeAdsBounds(minScale, maxScale, step);

				const float oldScale = adsZoomScale;
				if (name == "WheelUp")
					adsZoomScale = std::min(adsZoomScale + step, maxScale);
				else if (name == "WheelDown")
					adsZoomScale = std::max(adsZoomScale - step, minScale);
				else
					return false;
				adsZoomBadgeTimer = 1.1F;
				return true;
			}

			void CameraModule::Update(float dt) {
				if (adsZoomBadgeTimer > 0.0F)
					adsZoomBadgeTimer = std::max(0.0F, adsZoomBadgeTimer - dt);

				float minScale = 1.0F, maxScale = 5.0F, step = 0.25F;
				NormalizeAdsBounds(minScale, maxScale, step);

				const bool adsActive = static_cast<int>(es_adsZoomEnabled) != 0 && IsAdsActive();
				if (adsZoomActiveLastFrame && !adsActive) {
					adsZoomScale = minScale;
					adsZoomBadgeTimer = 0.0F;
				}
				adsZoomActiveLastFrame = adsActive;
			}

			bool CameraModule::UpdateFreecam(float dt) {
				if (!freecamEnabled)
					return false;

				const PlayerInput& input = client.GetRawPlayerInput();
				float yaw = 0.0F;
				float pitch = 0.0F;
				Vector3 pos = MakeVector3(0.0F, 0.0F, 0.0F);
				client.GetFreeCameraPose(pos, yaw, pitch);

				// Full 3D fly vector like Minecraft Freecam / ZeroSpades spectator.
				Vector3 up = {0.0F, 0.0F, -1.0F};
				Vector3 front = {
					cosf(pitch) * -cosf(yaw),
					cosf(pitch) * -sinf(yaw),
					sinf(pitch)
				};
				Vector3 right = -Vector3::Cross(up, front).Normalize();
				Vector3 localUp = Vector3::Cross(right, front).Normalize();

				Vector3 move = {0.0F, 0.0F, 0.0F};
				if (input.moveForward)
					move += front;
				if (input.moveBackward)
					move -= front;
				if (input.moveLeft)
					move -= right;
				if (input.moveRight)
					move += right;
				if (input.jump)
					move += up;
				if (input.crouch)
					move -= up;

				// Prevent unused localUp warning if only world-vertical jump/crouch is used
				(void)localUp;

				float speed = Clamp(static_cast<float>(es_freecamSpeed), kMinFreecamSpeed,
				                    kMaxFreecamSpeed);
				if (input.sprint)
					speed *= std::max(0.1F, static_cast<float>(es_freecamSprintScale));
				else if (input.sneak)
					speed *= std::max(0.05F, static_cast<float>(es_freecamSneakScale));

				if (move.GetSquaredLength() > 0.0F)
					pos += move.Normalize() * (speed * dt);

				client.SetFreeCameraPose(pos, yaw, pitch);
				return true;
			}

			void CameraModule::ApplySceneDefinition(SceneDefinition& def) const {
				if (ShouldDisableFogVisual())
					def.fogEnabled = false;
				if (freecamEnabled)
					def.skipBackface = true;
			}

			void CameraModule::DrawHudOverlays(IRenderer& renderer,
			                                   FontManager& fontManager) const {
				const float sw = renderer.ScreenWidth();
				const float sh = renderer.ScreenHeight();
				IFont& font = fontManager.GetSmallFont();

				// Minimal bottom-center indicator while in Freecamera (hidden via Home/F3).
				if (freecamEnabled) {
					const std::string keyName = static_cast<std::string>(es_keyToggleFreecam);
					const int speedInt = static_cast<int>(
					  Clamp(static_cast<float>(es_freecamSpeed), kMinFreecamSpeed, kMaxFreecamSpeed) +
					  0.5F);
					std::string text;
					if (!keyName.empty()) {
						text = _Tr("ExtraSpades", "FREECAM  |  {0} u/s  |  [{1}] Exit", speedInt,
						           ToUpperCase(keyName));
					} else {
						text = _Tr("ExtraSpades", "FREECAM  |  {0} u/s", speedInt);
					}

					const Vector2 size = font.Measure(text);
					const float padX = 12.0F;
					const float padY = 5.0F;
					const float boxW = size.x + padX * 2.0F;
					const float boxH = size.y + padY * 2.0F;
					const float x = (sw - boxW) * 0.5F;
					const float y = sh - boxH - 18.0F;

					renderer.SetColorAlphaPremultiplied(MakeVector4(0.0F, 0.0F, 0.0F, 0.55F));
					renderer.DrawImage(nullptr, AABB2(x, y, boxW, boxH));

					// Subtle top accent hairline.
					renderer.SetColorAlphaPremultiplied(MakeVector4(0.28F, 0.85F, 1.0F, 0.85F));
					renderer.DrawImage(nullptr, AABB2(x, y, boxW, 2.0F));

					font.Draw(text, MakeVector2(x + padX, y + padY), 1.0F,
					          MakeVector4(1.0F, 1.0F, 1.0F, 0.92F));
				}

				// Fading zoom multiplier badge next to crosshair when adjusting ADS zoom.
				if (adsZoomBadgeTimer > 0.0F && static_cast<int>(es_adsZoomEnabled) != 0 &&
				    IsAdsActive()) {
					const float alpha = Clamp(adsZoomBadgeTimer / 0.35F, 0.0F, 1.0F);
					char buf[32];
					std::snprintf(buf, sizeof(buf), "%.2fx", adsZoomScale);
					const std::string text(buf);
					const Vector2 size = font.Measure(text);
					const float padX = 7.0F;
					const float padY = 3.0F;
					const float x = sw * 0.5F + 26.0F;
					const float y = sh * 0.5F + 18.0F;

					renderer.SetColorAlphaPremultiplied(
					  MakeVector4(0.0F, 0.0F, 0.0F, 0.42F * alpha));
					renderer.DrawImage(nullptr,
					                   AABB2(x, y, size.x + padX * 2.0F, size.y + padY * 2.0F));
					font.Draw(text, MakeVector2(x + padX, y + padY), 1.0F,
					          MakeVector4(1.0F, 0.95F, 0.78F, 0.95F * alpha));
				}
			}

			float CameraModule::ApplyAdsZoomScale(float baseZoom) const {
				if (!static_cast<int>(es_adsZoomEnabled))
					return baseZoom;
				float minScale = 1.0F, maxScale = 5.0F, step = 0.25F;
				NormalizeAdsBounds(minScale, maxScale, step);
				return baseZoom * Clamp(adsZoomScale, minScale, maxScale);
			}
		} // namespace extra
	} // namespace client
} // namespace spades
