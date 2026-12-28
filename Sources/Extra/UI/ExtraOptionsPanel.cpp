/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "ExtraOptionsPanel.h"

#include <Core/Settings.h>
#include <Core/Strings.h>
#include <Gui/UI/Settings/Formatters.h>

namespace spades {
	namespace gui {
		void ExtraOptionsPanel::OnResetDefaultsClicked(ui::UIElement&) {
			static const char* const kExtraSettings[] = {
				"es_keyToggleFreecam",
				"es_freecamSpeed",
				"es_freecamSprintScale",
				"es_freecamSneakScale",
				"es_keyToggleFog",
				"es_disableFogVisual",
				"es_freeCameraWhileDead",
				"es_adsZoomEnabled",
				"es_adsZoomMin",
				"es_adsZoomMax",
				"es_adsZoomStep",
				"es_sprintInterrupt",
				"es_tracersEnhanced",
				"es_tracersTeamColor",
				"es_tracersFirstPerson",
				"es_tracersPerPlayerMax",
				"es_tracersHoldTime",
				"es_tracersFadeTime",
				"es_trailLogs",
				"es_trailLogsPerPlayerMax",
				"es_trailLogLifetime",
				"es_grenadeTrail",
				"es_grenadeTrailPersist",
				"es_grenadeTrailMaxPoints",
				"es_grenadeTrajectory",
				"es_grenadeTrajectoryAlways",
				"es_grenadeTrajectoryStep",
				"es_grenadeTrajectoryMaxPoints",
				"es_grenadeHighArcPitch",
				"es_tacticalGrenades",
				"es_killFlash",
				"es_killFlashDuration",
				"es_killFlashAlpha",
			};

			for (const char* name : kExtraSettings) {
				Settings::ItemHandle item(name, nullptr);
				if (!item.IsUnknown())
					item = item.GetDescriptor().defaultValue;
			}
		}

		ExtraOptionsPanel::ExtraOptionsPanel(ui::UIManager* manager, const PreferenceViewOptions&,
		                                     client::FontManager* fontManager,
		                                     HeadingNavIndex* nav)
		    : ui::UIElement(manager) {
			layouter = Handle<StandardPreferenceLayouter>::New(this, fontManager);
			layouter->headingNav = nav;

			// -- Camera & Fog --
			layouter->AddHeading(_Tr("ExtraSpades", "Camera & Fog"));
			layouter->AddControl(_Tr("ExtraSpades", "Toggle Freecamera"), "es_keyToggleFreecam");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Detaches the camera locally for screenshots without moving "
			                      "your player or sending combat/build actions."));
			layouter->AddSliderField(_Tr("ExtraSpades", "Freecamera Speed"), "es_freecamSpeed",
			                         4.0F, 128.0F, 2.0F, NumberFormatter(0, ""));
			layouter->AddSliderField(_Tr("ExtraSpades", "Freecamera Sprint Scale"),
			                         "es_freecamSprintScale", 1.0F, 6.0F, 0.25F,
			                         NumberFormatter(2, "x"));
			layouter->AddSliderField(_Tr("ExtraSpades", "Freecamera Sneak Scale"),
			                         "es_freecamSneakScale", 0.1F, 1.0F, 0.05F,
			                         NumberFormatter(2, "x"));

			layouter->AddToggleField(_Tr("ExtraSpades", "Free Camera While Dead"),
			                         "es_freeCameraWhileDead");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Switches to a free-flying camera after dying while waiting "
			                      "to respawn."));

			layouter->AddToggleField(_Tr("ExtraSpades", "Disable Visual Fog"),
			                         "es_disableFogVisual");
			layouter->AddControl(_Tr("ExtraSpades", "Toggle Visual Fog"), "es_keyToggleFog");

			layouter->AddToggleField(_Tr("ExtraSpades", "ADS Wheel Zoom"), "es_adsZoomEnabled");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Use the mouse wheel while aiming down sights to adjust "
			                      "additional zoom."));
			layouter->AddSliderField(_Tr("ExtraSpades", "ADS Zoom Min"), "es_adsZoomMin",
			                         0.5F, 5.0F, 0.1F, NumberFormatter(1, "x"));
			layouter->AddSliderField(_Tr("ExtraSpades", "ADS Zoom Max"), "es_adsZoomMax",
			                         1.0F, 10.0F, 0.25F, NumberFormatter(2, "x"));
			layouter->AddSliderField(_Tr("ExtraSpades", "ADS Zoom Step"), "es_adsZoomStep",
			                         0.05F, 1.0F, 0.05F, NumberFormatter(2, "x"));

			layouter->AddToggleField(_Tr("ExtraSpades", "Actions Interrupt Sprint"),
			                         "es_sprintInterrupt");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Gives shooting, aiming, grenades, digging, and block "
			                      "placement priority over sprint, stopping sprint "
			                      "immediately when you act."));

			// -- Tracers & Bullet Trails --
			layouter->AddHeading(_Tr("ExtraSpades", "Tracers & Trails"));
			layouter->AddToggleField(_Tr("ExtraSpades", "Enhanced Tracers"), "es_tracersEnhanced");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Enables team-colored tracers with configurable hold/fade "
			                      "time, per-player cap, and first-person toggle."));
			layouter->AddToggleField(_Tr("ExtraSpades", "Team-Colored Tracers"),
			                         "es_tracersTeamColor");
			layouter->AddToggleField(_Tr("ExtraSpades", "First-Person Tracers"),
			                         "es_tracersFirstPerson");
			layouter->AddSliderField(_Tr("ExtraSpades", "Max Tracers Per Player"),
			                         "es_tracersPerPlayerMax", 1.0F, 64.0F, 1.0F,
			                         NumberFormatter(0, ""));
			layouter->AddSliderField(_Tr("ExtraSpades", "Tracer Hold Time"), "es_tracersHoldTime",
			                         0.0F, 15.0F, 0.25F, NumberFormatter(2, "s"));
			layouter->AddSliderField(_Tr("ExtraSpades", "Tracer Fade Time"), "es_tracersFadeTime",
			                         0.05F, 10.0F, 0.05F, NumberFormatter(2, "s"));

			layouter->AddToggleField(_Tr("ExtraSpades", "Static Bullet Trail Logs"),
			                         "es_trailLogs");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Keeps thin shot lines and impact crosses in the world "
			                      "(shotgun pellets grouped automatically)."));
			layouter->AddSliderField(_Tr("ExtraSpades", "Max Trail Logs Per Player"),
			                         "es_trailLogsPerPlayerMax", 1.0F, 64.0F, 1.0F,
			                         NumberFormatter(0, ""));
			layouter->AddSliderField(_Tr("ExtraSpades", "Trail Log Lifetime"),
			                         "es_trailLogLifetime", 0.5F, 20.0F, 0.5F,
			                         NumberFormatter(1, "s"));

			// -- Grenades --
			layouter->AddHeading(_Tr("ExtraSpades", "Grenades"));
			layouter->AddToggleField(_Tr("ExtraSpades", "Grenade Trails"), "es_grenadeTrail");
			layouter->AddSliderField(_Tr("ExtraSpades", "Trail Persist Time"),
			                         "es_grenadeTrailPersist", 0.0F, 60.0F, 1.0F,
			                         NumberFormatter(0, "s"));
			layouter->AddSliderField(_Tr("ExtraSpades", "Trail Max Points"),
			                         "es_grenadeTrailMaxPoints", 8.0F, 256.0F, 4.0F,
			                         NumberFormatter(0, ""));

			layouter->AddToggleField(_Tr("ExtraSpades", "Trajectory Preview"),
			                         "es_grenadeTrajectory");
			layouter->AddToggleField(_Tr("ExtraSpades", "Always Preview When Holding"),
			                         "es_grenadeTrajectoryAlways");
			layouter->AddSliderField(_Tr("ExtraSpades", "High-Arc Throw Offset"),
			                         "es_grenadeHighArcPitch", 5.0F, 42.0F, 1.0F,
			                         NumberFormatter(0, " deg"));
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Press Reload [R] while holding a grenade to toggle between "
			                      "normal (low) and high-arc throw trajectories. Smoothly "
			                      "tapers to zero when looking steeply down or up."));
			layouter->AddSliderField(_Tr("ExtraSpades", "Trajectory Step"),
			                         "es_grenadeTrajectoryStep", 0.01F, 0.1F, 0.005F,
			                         NumberFormatter(3, "s"));
			layouter->AddSliderField(_Tr("ExtraSpades", "Trajectory Max Points"),
			                         "es_grenadeTrajectoryMaxPoints", 8.0F, 256.0F, 4.0F,
			                         NumberFormatter(0, ""));

			layouter->AddToggleField(_Tr("ExtraSpades", "Tactical Impact Grenades (RMB)"),
			                         "es_tacticalGrenades");
			layouter->AddBadge(_Tr("ExtraSpades", "EXPERIMENTAL"),
			                   MakeVector4(1.0F, 0.65F, 0.25F, 1.0F),
			                   MakeVector4(1.0F, 0.5F, 0.15F, 0.85F));
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "EXPERIMENTAL: Holding RMB cooks an impact-timed grenade "
			                      "using the shared physics preview. May be disallowed or "
			                      "behave unfairly on public multiplayer servers."));

			// -- Kill Feedback --
			layouter->AddHeading(_Tr("ExtraSpades", "Kill Feedback"));
			layouter->AddToggleField(_Tr("ExtraSpades", "Kill Flash"), "es_killFlash");
			layouter->AddHelp(_Tr("ExtraSpades",
			                      "Brief screen flash on enemy kills (warmer tint on "
			                      "headshots). Ignored on suicides and teamkills."));
			layouter->AddSliderField(_Tr("ExtraSpades", "Kill Flash Duration"),
			                         "es_killFlashDuration", 0.05F, 2.0F, 0.05F,
			                         NumberFormatter(2, "s"));
			layouter->AddSliderField(_Tr("ExtraSpades", "Kill Flash Intensity"),
			                         "es_killFlashAlpha", 0.0F, 1.0F, 0.05F,
			                         NumberFormatter(2, ""));

			// -- Reset --
			layouter->AddHeading(_Tr("ExtraSpades", "Maintenance"));
			layouter->AddButtonField(_Tr("ExtraSpades", "ExtraSpades Defaults"),
			                         _Tr("Preferences", "Reset"),
			                         [this](ui::UIElement& s) { OnResetDefaultsClicked(s); });

			layouter->FinishLayout();
		}
	} // namespace gui
} // namespace spades
