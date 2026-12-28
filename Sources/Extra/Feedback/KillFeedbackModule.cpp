/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "KillFeedbackModule.h"

#include <algorithm>

#include <Client/Client.h>
#include <Client/IImage.h>
#include <Client/IRenderer.h>
#include <Client/Player.h>
#include <Core/Settings.h>
#include <Extra/Render/ExtraVisualAssets.h>

DEFINE_SPADES_SETTING(es_killFlash, "1");
DEFINE_SPADES_SETTING(es_killFlashDuration, "0.35");
DEFINE_SPADES_SETTING(es_killFlashAlpha, "0.5");

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr float kMinFlashDuration = 0.02F;
				constexpr float kMaxFlashDuration = 2.0F;
				const Vector3 kNormalFlashColor = {0.92F, 0.96F, 1.0F};
				const Vector3 kHeadshotFlashColor = {1.0F, 0.80F, 0.35F};
			} // namespace

			KillFeedbackModule::KillFeedbackModule(Client& client, ExtraVisualAssets& assets)
			    : client(client), assets(assets) {}

			void KillFeedbackModule::ResetForWorld() {
				flashRemaining = 0.0F;
				flashDuration = 0.0F;
				flashHeadshot = false;
			}

			void KillFeedbackModule::OnLocalPlayerKilled(Player& killer, Player& victim,
			                                             KillType killType) {
				if (!static_cast<int>(es_killFlash))
					return;
				if (killer.GetId() == victim.GetId() || killer.IsTeammate(victim))
					return;

				flashDuration = Clamp(static_cast<float>(es_killFlashDuration), kMinFlashDuration,
				                      kMaxFlashDuration);
				flashRemaining = flashDuration;
				flashHeadshot = (killType == KillTypeHeadshot);
			}

			void KillFeedbackModule::Update(float dt) {
				if (static_cast<int>(es_killFlash))
					assets.EnsureVignette(client.GetRenderer());

				if (flashRemaining > 0.0F)
					flashRemaining = std::max(0.0F, flashRemaining - dt);
			}

			void KillFeedbackModule::DrawHud(IRenderer& renderer) const {
				if (!static_cast<int>(es_killFlash) || flashRemaining <= 0.0F ||
				    flashDuration <= 0.0F) {
					return;
				}

				const float baseAlpha = Clamp(static_cast<float>(es_killFlashAlpha), 0.0F, 1.0F);
				if (baseAlpha <= 0.0F)
					return;

				// Punchy non-linear decay: sharp kill pop, smooth fade tail.
				const float t = Clamp(flashRemaining / flashDuration, 0.0F, 1.0F);
				const float alpha = baseAlpha * t * t;
				const Vector3 rgb = flashHeadshot ? kHeadshotFlashColor : kNormalFlashColor;
				const Vector4 color = MakeVector4(rgb.x * alpha, rgb.y * alpha, rgb.z * alpha, alpha);

				renderer.SetColorAlphaPremultiplied(color);
				const AABB2 screen(0.0F, 0.0F, renderer.ScreenWidth(), renderer.ScreenHeight());
				if (IImage* vig = assets.GetVignette())
					renderer.DrawImage(*vig, screen);
				else
					renderer.DrawImage(nullptr, screen);
			}
		} // namespace extra
	} // namespace client
} // namespace spades
