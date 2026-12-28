/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "ExtraClientExtension.h"

namespace spades {
	namespace client {
		namespace extra {
			ExtraClientExtension::ExtraClientExtension(Client& client)
			    : camera(client), bulletTrails(client, visualAssets),
			      grenades(client, visualAssets), killFeedback(client, visualAssets) {}

			void ExtraClientExtension::OnWorldReset() {
				camera.ResetForWorld();
				bulletTrails.ResetForWorld();
				grenades.ResetForWorld();
				killFeedback.ResetForWorld();
			}

			void ExtraClientExtension::OnClearLocalEntities() {
				bulletTrails.ClearLocalEntities();
			}

			void ExtraClientExtension::OnLocalPlayerDied() {
				camera.OnLocalPlayerDied();
			}

			void ExtraClientExtension::OnLocalPlayerKilled(Player& killer, Player& victim,
			                                               KillType killType) {
				killFeedback.OnLocalPlayerKilled(killer, victim, killType);
			}

			bool ExtraClientExtension::HandleKeyEvent(const std::string& name, bool down) {
				return camera.HandleKeyEvent(name, down);
			}

			bool ExtraClientExtension::HandleWheelEvent(const std::string& name) {
				return camera.HandleWheelEvent(name);
			}

			void ExtraClientExtension::Update(float dt) {
				camera.Update(dt);
				bulletTrails.Update(dt);
				grenades.Update(dt);
				killFeedback.Update(dt);
			}

			bool ExtraClientExtension::UpdateFreecam(float dt) {
				return camera.UpdateFreecam(dt);
			}

			void ExtraClientExtension::ApplySceneDefinition(SceneDefinition& def) const {
				camera.ApplySceneDefinition(def);
			}

			void ExtraClientExtension::DrawWorld(IRenderer& renderer) const {
				grenades.DrawWorld(renderer);
			}

			void ExtraClientExtension::DrawTrajectory(IRenderer& renderer) const {
				grenades.DrawTrajectory(renderer);
			}

			void ExtraClientExtension::DrawHud(IRenderer& renderer) const {
				killFeedback.DrawHud(renderer);
			}

			void ExtraClientExtension::DrawHudOverlays(IRenderer& renderer,
			                                           FontManager& fontManager) const {
				camera.DrawHudOverlays(renderer, fontManager);
			}

			void ExtraClientExtension::DrawGrenadeHud(IRenderer& renderer,
			                                          FontManager& fontManager,
			                                          const Vector2& bottomRight,
			                                          const Vector4& hudColor,
			                                          const std::string& toggleKeyLabel) const {
				grenades.DrawHud(renderer, fontManager, bottomRight, hudColor, toggleKeyLabel);
			}

			void ExtraClientExtension::ApplySprintPriority(Player& player,
			                                               ClientPlayer* clientPlayer,
			                                               bool pieMenuOpen,
			                                               bool effectiveSecondary,
			                                               PlayerInput& inp,
			                                               const WeaponInput& winp) const {
				sprintPriority.ApplyToLocalInput(player, clientPlayer, pieMenuOpen,
				                                 effectiveSecondary, inp, winp);
			}

			void ExtraClientExtension::OnSprintKeyDown(Player& player,
			                                           const WeaponInput& weapInput,
			                                           bool holdAds,
			                                           bool& aimingDownSight) const {
				sprintPriority.OnSprintKeyDown(player, weapInput, holdAds, aimingDownSight);
			}

			void ExtraClientExtension::RegisterTracer(int playerId, Tracer* tracer) {
				bulletTrails.RegisterTracer(playerId, tracer);
			}

			void ExtraClientExtension::UnregisterTracer(int playerId, Tracer* tracer) {
				bulletTrails.UnregisterTracer(playerId, tracer);
			}

			void ExtraClientExtension::OnBulletShot(int ownerPlayerId, Vector3 startPos,
			                                        Vector3 endPos, Vector4 color,
			                                        WeaponType weaponType) {
				bulletTrails.OnBulletShot(ownerPlayerId, startPos, endPos, color, weaponType);
			}
		} // namespace extra
	} // namespace client
} // namespace spades
