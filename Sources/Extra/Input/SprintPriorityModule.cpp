/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "SprintPriorityModule.h"

#include <Client/ClientPlayer.h>
#include <Client/Player.h>
#include <Client/Weapon.h>
#include <Core/Settings.h>
#include <Extra/Grenades/GrenadeVisualsModule.h>

DEFINE_SPADES_SETTING(es_sprintInterrupt, "1");

namespace spades {
	namespace client {
		namespace extra {
			bool SprintPriorityModule::IsEnabled() {
				return static_cast<bool>(es_sprintInterrupt);
			}

			void SprintPriorityModule::ApplyToLocalInput(Player& player,
			                                               ClientPlayer* clientPlayer,
			                                               bool pieMenuOpen,
			                                               bool effectiveSecondary,
			                                               PlayerInput& inp,
			                                               const WeaponInput& winp) const {
				if (!IsEnabled() || !inp.sprint)
					return;

				if (!player.IsAlive() || (clientPlayer && clientPlayer->IsChangingTool()))
					return;

				bool wantsPrimary = winp.primary;
				bool wantsSecondary = effectiveSecondary;
				if (pieMenuOpen) {
					wantsPrimary = false;
					if (!player.IsToolWeapon())
						wantsSecondary = false;
				}

				bool interrupt = false;
				switch (player.GetTool()) {
					case Player::ToolWeapon: {
						Weapon& weapon = player.GetWeapon();
						if (weapon.IsAwaitingReloadCompletion() && !weapon.IsReloadSlow())
							return;
						if (weapon.GetAmmo() == 0)
							wantsPrimary = false;
						interrupt = wantsPrimary || wantsSecondary;
					} break;
					case Player::ToolGrenade: {
						const bool tactical = GrenadeVisualsModule::IsTacticalGrenadesEnabled();
						const bool hasAction =
						  player.GetNumGrenades() > 0 &&
						  (wantsPrimary || (tactical && wantsSecondary));
						interrupt = player.IsCookingGrenade() || hasAction;
					} break;
					case Player::ToolSpade:
						interrupt = wantsPrimary || wantsSecondary;
						break;
					case Player::ToolBlock:
						interrupt = player.IsBlockCursorDragging() ||
						            (player.GetNumBlocks() > 0 && (wantsPrimary || wantsSecondary));
						break;
				}

				if (interrupt)
					inp.sprint = false;
			}

			void SprintPriorityModule::OnSprintKeyDown(Player& player,
			                                           const WeaponInput& weapInput,
			                                           bool holdAds,
			                                           bool& aimingDownSight) const {
				if (!IsEnabled() || holdAds || !player.IsToolWeapon())
					return;

				if (aimingDownSight && !weapInput.primary && !weapInput.secondary)
					aimingDownSight = false;
			}
		} // namespace extra
	} // namespace client
} // namespace spades
