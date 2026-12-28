/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <string>

#include <Core/Math.h>
#include <Extra/Camera/CameraModule.h>
#include <Extra/Feedback/KillFeedbackModule.h>
#include <Extra/Grenades/GrenadeVisualsModule.h>
#include <Extra/Input/SprintPriorityModule.h>
#include <Extra/Render/ExtraVisualAssets.h>
#include <Extra/Trails/BulletTrailsModule.h>

namespace spades {
	namespace client {
		class Client;
		class ClientPlayer;
		class FontManager;
		class IRenderer;
		class Player;
		class Tracer;
		struct PlayerInput;
		struct SceneDefinition;
		struct WeaponInput;

		namespace extra {
			/**
			 * Composition root for all ExtraSpades client modules.
			 * Owned by `Client` via `std::unique_ptr<ExtraClientExtension>`.
			 * Communicates strictly through public `Client` APIs (no friend access).
			 */
			class ExtraClientExtension {
				ExtraVisualAssets visualAssets;
				CameraModule camera;
				BulletTrailsModule bulletTrails;
				GrenadeVisualsModule grenades;
				KillFeedbackModule killFeedback;
				SprintPriorityModule sprintPriority;

			public:
				explicit ExtraClientExtension(Client& client);

				void OnWorldReset();
				void OnClearLocalEntities();
				void OnLocalPlayerDied();
				void OnLocalPlayerKilled(Player& killer, Player& victim, KillType killType);

				bool HandleKeyEvent(const std::string& name, bool down);
				bool HandleWheelEvent(const std::string& name);

				void Update(float dt);
				bool UpdateFreecam(float dt);
				void ApplySceneDefinition(SceneDefinition& def) const;

				void DrawWorld(IRenderer& renderer) const;
				void DrawTrajectory(IRenderer& renderer) const;
				void DrawHud(IRenderer& renderer) const;
				void DrawHudOverlays(IRenderer& renderer, FontManager& fontManager) const;
				void DrawGrenadeHud(IRenderer& renderer, FontManager& fontManager,
				                    const Vector2& bottomRight, const Vector4& hudColor,
				                    const std::string& toggleKeyLabel) const;

				void ToggleGrenadeThrowMode() { grenades.ToggleThrowMode(); }
				float GetGrenadeThrowPitchOffsetDeg() const {
					return grenades.GetActiveThrowPitchOffsetDeg();
				}

				bool IsSprintInterruptEnabled() const {
					return SprintPriorityModule::IsEnabled();
				}
				void ApplySprintPriority(Player& player, ClientPlayer* clientPlayer,
				                         bool pieMenuOpen, bool effectiveSecondary,
				                         PlayerInput& inp, const WeaponInput& winp) const;
				void OnSprintKeyDown(Player& player, const WeaponInput& weapInput,
				                     bool holdAds, bool& aimingDownSight) const;

				bool IsFreecamEnabled() const { return camera.IsFreecamEnabled(); }
				bool ShouldBlockGameplayActions() const { return camera.IsFreecamEnabled(); }
				bool ShouldUseFreeCameraWhileDead() const {
					return camera.ShouldUseFreeCameraWhileDead();
				}
				float ApplyAdsZoomScale(float baseZoom) const {
					return camera.ApplyAdsZoomScale(baseZoom);
				}

				bool IsEnhancedTracersEnabled() const {
					return bulletTrails.IsEnhancedTracersEnabled();
				}
				bool ShouldUseTracerTeamColors() const {
					return bulletTrails.ShouldUseTeamColors();
				}
				bool ShouldDrawFirstPersonTracers() const {
					return bulletTrails.ShouldDrawFirstPersonTracers();
				}
				float GetTracerHoldTime() const { return bulletTrails.GetTracerHoldTime(); }
				float GetTracerFadeTime() const { return bulletTrails.GetTracerFadeTime(); }

				void RegisterTracer(int playerId, Tracer* tracer);
				void UnregisterTracer(int playerId, Tracer* tracer);
				void OnBulletShot(int ownerPlayerId, Vector3 startPos, Vector3 endPos,
				                  Vector4 color, WeaponType weaponType);
			};
		} // namespace extra
	} // namespace client
} // namespace spades
