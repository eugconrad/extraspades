/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

namespace spades {
	namespace client {
		class ClientPlayer;
		class Player;
		struct PlayerInput;
		struct WeaponInput;

		namespace extra {
			/**
			 * Gives weapon fire, aiming down sights, grenades, digging, and block placement
			 * priority over sprinting so initiating a tool action interrupts sprint cleanly.
			 */
			class SprintPriorityModule {
			public:
				static bool IsEnabled();

				/** Clears `inp.sprint` when a higher-priority local tool action is active. */
				void ApplyToLocalInput(Player& player, ClientPlayer* clientPlayer,
				                       bool pieMenuOpen, bool effectiveSecondary,
				                       PlayerInput& inp, const WeaponInput& winp) const;

				/**
				 * Cancels passive toggle-ADS when sprint is freshly pressed while not
				 * holding fire or aim.
				 */
				void OnSprintKeyDown(Player& player, const WeaponInput& weapInput,
				                     bool holdAds, bool& aimingDownSight) const;
			};
		} // namespace extra
	} // namespace client
} // namespace spades
