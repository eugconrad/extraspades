/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <string>
#include <Core/Math.h>

namespace spades {
	namespace client {
		class Client;
		class FontManager;
		class IRenderer;
		struct SceneDefinition;

		namespace extra {
			class CameraModule {
				Client& client;
				bool freecamEnabled = false;
				float adsZoomScale = 1.0F;
				float adsZoomBadgeTimer = 0.0F;
				bool adsZoomActiveLastFrame = false;

				bool IsAdsActive() const;
				void NormalizeAdsBounds(float& outMin, float& outMax, float& outStep) const;

			public:
				explicit CameraModule(Client& client);

				void ResetForWorld();
				void OnLocalPlayerDied();

				bool HandleKeyEvent(const std::string& name, bool down);
				bool HandleWheelEvent(const std::string& name);

				void Update(float dt);
				bool UpdateFreecam(float dt);
				void ApplySceneDefinition(SceneDefinition& def) const;
				void DrawHudOverlays(IRenderer& renderer, FontManager& fontManager) const;

				bool IsFreecamEnabled() const { return freecamEnabled; }
				bool ShouldUseFreeCameraWhileDead() const;
				bool ShouldDisableFogVisual() const;

				void ToggleFreecam();
				void ExitFreecam();
				void ToggleFogVisual();

				float ApplyAdsZoomScale(float baseZoom) const;
			};
		} // namespace extra
	} // namespace client
} // namespace spades
