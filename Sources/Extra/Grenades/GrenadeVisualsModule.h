/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <Core/Math.h>

namespace spades {
	namespace client {
		class Client;
		class FontManager;
		class IRenderer;
		class Player;

		namespace extra {
			class ExtraVisualAssets;

			class GrenadeVisualsModule {
				struct LiveTrail {
					std::vector<Vector3> points;
					Vector3 color = {1.0F, 0.65F, 0.25F};
				};

				struct PersistedTrail {
					std::vector<Vector3> points;
					Vector3 color = {1.0F, 0.55F, 0.2F};
					float expireTime = 0.0F;
					float duration = 1.0F;
				};

				Client& client;
				ExtraVisualAssets& assets;
				std::unordered_map<uint64_t, LiveTrail> liveTrails;
				std::vector<PersistedTrail> persistedTrails;
				bool highArcThrow = false;

				void DrawTrajectoryPreview(IRenderer& renderer, Player& player) const;
				void DrawTrailRibbon(IRenderer& renderer, const std::vector<Vector3>& points,
				                     const Vector3& color, float lifeAlpha,
				                     bool drawEndRing) const;

			public:
				GrenadeVisualsModule(Client& client, ExtraVisualAssets& assets);

				void ResetForWorld();
				void Update(float dt);
				void DrawWorld(IRenderer& renderer) const;
				void DrawTrajectory(IRenderer& renderer) const;
				void DrawHud(IRenderer& renderer, FontManager& fontManager,
				             const Vector2& bottomRight, const Vector4& hudColor,
				             const std::string& toggleKeyLabel) const;

				void ToggleThrowMode();
				bool IsHighArcThrow() const { return highArcThrow; }
				float GetActiveThrowPitchOffsetDeg() const;

				static bool IsTacticalGrenadesEnabled();
				static float GetTrajectoryStep();
			};
		} // namespace extra
	} // namespace client
} // namespace spades
