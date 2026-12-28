/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <Core/RefCountedObject.h>

namespace spades {
	namespace client {
		class IImage;
		class IModel;
		class IRenderer;

		namespace extra {
			/**
			 * Lazily synthesized procedural images and cached models shared across
			 * ExtraSpades visual modules. Requires zero external asset files.
			 */
			class ExtraVisualAssets {
				Handle<IImage> softDot;
				Handle<IImage> ribbon;
				Handle<IImage> targetRing;
				Handle<IImage> vignette;
				Handle<IModel> grenadeModel;

			public:
				ExtraVisualAssets();
				~ExtraVisualAssets();

				void EnsureDot(IRenderer& renderer);
				void EnsureRibbon(IRenderer& renderer);
				void EnsureRing(IRenderer& renderer);
				void EnsureVignette(IRenderer& renderer);
				void EnsureGrenadeModel(IRenderer& renderer);

				IImage* GetSoftDot() const { return softDot.GetPointerOrNull(); }
				IImage* GetRibbon() const { return ribbon.GetPointerOrNull(); }
				IImage* GetTargetRing() const { return targetRing.GetPointerOrNull(); }
				IImage* GetVignette() const { return vignette.GetPointerOrNull(); }
				IModel* GetGrenadeModel() const { return grenadeModel.GetPointerOrNull(); }
			};
		} // namespace extra
	} // namespace client
} // namespace spades
