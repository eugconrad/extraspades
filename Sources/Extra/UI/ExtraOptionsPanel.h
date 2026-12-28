/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <Gui/UI/Settings/PreferenceLayouter.h>

namespace spades {
	namespace client {
		class FontManager;
	}
	namespace gui {
		struct PreferenceViewOptions;

		/**
		 * Native preferences tab for all ExtraSpades client settings.
		 * Reuses `StandardPreferenceLayouter` and `HeadingNavIndex` directly
		 * without duplicating any Preference UI framework classes.
		 */
		class ExtraOptionsPanel : public ui::UIElement {
			Handle<StandardPreferenceLayouter> layouter;

			void OnResetDefaultsClicked(ui::UIElement& sender);

		public:
			ExtraOptionsPanel(ui::UIManager* manager, const PreferenceViewOptions& options,
			                  client::FontManager* fontManager, HeadingNavIndex* nav = nullptr);
		};
	} // namespace gui
} // namespace spades
