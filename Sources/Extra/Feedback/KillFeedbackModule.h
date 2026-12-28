/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <Client/GameConstants.h>

namespace spades {
	namespace client {
		class Client;
		class IRenderer;
		class Player;

		namespace extra {
			class ExtraVisualAssets;

			class KillFeedbackModule {
				Client& client;
				ExtraVisualAssets& assets;
				float flashRemaining = 0.0F;
				float flashDuration = 0.0F;
				bool flashHeadshot = false;

			public:
				KillFeedbackModule(Client& client, ExtraVisualAssets& assets);

				void ResetForWorld();
				void OnLocalPlayerKilled(Player& killer, Player& victim, KillType killType);
				void Update(float dt);
				void DrawHud(IRenderer& renderer) const;
			};
		} // namespace extra
	} // namespace client
} // namespace spades
