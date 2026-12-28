/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#include "ExtraVisualAssets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <Client/IImage.h>
#include <Client/IModel.h>
#include <Client/IRenderer.h>
#include <Core/Bitmap.h>
#include <Core/Math.h>

namespace spades {
	namespace client {
		namespace extra {
			namespace {
				constexpr int kDotSize = 64;
				constexpr int kRibbonWidth = 64;
				constexpr int kRibbonHeight = 8;
				constexpr int kRingSize = 128;
				constexpr int kVignetteSize = 128;

				/**
				 * OpenSpades/ZeroSpades shaders (`BasicImage.fs`, `Sprite.fs`, `LongSprite.fs`)
				 * premultiply RGB by alpha on the GPU, so procedural bitmaps must store
				 * straight white `(255, 255, 255)` with alpha in the top byte.
				 */
				uint32_t PackWhiteStraight(float alpha) {
					const float clamped = Clamp(alpha, 0.0F, 1.0F);
					const uint32_t a = static_cast<uint32_t>(clamped * 255.0F + 0.5F);
					return 0x00FFFFFFU | (a << 24);
				}

				Handle<IImage> BuildSoftDot(IRenderer& renderer) {
					Handle<Bitmap> bmp = Handle<Bitmap>::New(kDotSize, kDotSize);
					uint32_t* px = bmp->GetPixels();
					const float half = static_cast<float>(kDotSize - 1) * 0.5F;

					for (int y = 0; y < kDotSize; ++y) {
						const float dy = (static_cast<float>(y) - half) / half;
						for (int x = 0; x < kDotSize; ++x) {
							const float dx = (static_cast<float>(x) - half) / half;
							const float r = sqrtf(dx * dx + dy * dy);
							float a = 0.0F;
							if (r < 1.0F) {
								const float t = 1.0F - r;
								a = t * t * (1.35F - 0.35F * t);
							}
							px[y * kDotSize + x] = PackWhiteStraight(a);
						}
					}
					return renderer.CreateImage(*bmp);
				}

				Handle<IImage> BuildRibbon(IRenderer& renderer) {
					Handle<Bitmap> bmp = Handle<Bitmap>::New(kRibbonWidth, kRibbonHeight);
					uint32_t* px = bmp->GetPixels();
					const float half = static_cast<float>(kRibbonWidth - 1) * 0.5F;

					for (int y = 0; y < kRibbonHeight; ++y) {
						for (int x = 0; x < kRibbonWidth; ++x) {
							const float u = fabsf(static_cast<float>(x) - half) / half;
							float a = 0.0F;
							if (u < 1.0F) {
								// Wide solid core so distant ribbons stay crisp across mip levels.
								const float edge = Clamp((u - 0.45F) / 0.52F, 0.0F, 1.0F);
								const float t = 1.0F - edge;
								a = t * t * (3.0F - 2.0F * t);
							}
							px[y * kRibbonWidth + x] = PackWhiteStraight(a);
						}
					}
					return renderer.CreateImage(*bmp);
				}

				Handle<IImage> BuildTargetRing(IRenderer& renderer) {
					Handle<Bitmap> bmp = Handle<Bitmap>::New(kRingSize, kRingSize);
					uint32_t* px = bmp->GetPixels();
					const float half = static_cast<float>(kRingSize - 1) * 0.5F;

					for (int y = 0; y < kRingSize; ++y) {
						const float dy = (static_cast<float>(y) - half) / half;
						for (int x = 0; x < kRingSize; ++x) {
							const float dx = (static_cast<float>(x) - half) / half;
							const float r = sqrtf(dx * dx + dy * dy);
							float a = 0.0F;
							if (r < 0.96F) {
								const float dOuter = fabsf(r - 0.76F) / 0.12F;
								const float outer =
								  dOuter < 1.0F ? (1.0F - dOuter * dOuter) * (1.0F - dOuter * dOuter)
								                : 0.0F;
								const float innerFill =
								  r < 0.70F ? (0.10F + 0.14F * (r / 0.70F) * (r / 0.70F)) : 0.0F;
								const float pip = r < 0.14F ? (1.0F - r / 0.14F) * 0.90F : 0.0F;
								a = std::max({outer, innerFill, pip});
							}
							px[y * kRingSize + x] = PackWhiteStraight(a);
						}
					}
					return renderer.CreateImage(*bmp);
				}

				Handle<IImage> BuildVignette(IRenderer& renderer) {
					Handle<Bitmap> bmp = Handle<Bitmap>::New(kVignetteSize, kVignetteSize);
					uint32_t* px = bmp->GetPixels();
					const float half = static_cast<float>(kVignetteSize - 1) * 0.5F;

					for (int y = 0; y < kVignetteSize; ++y) {
						const float dy = (static_cast<float>(y) - half) / half;
						for (int x = 0; x < kVignetteSize; ++x) {
							const float dx = (static_cast<float>(x) - half) / half;
							const float r = sqrtf(dx * dx + dy * dy);
							const float inner = 0.42F;
							const float outer = 1.25F;
							const float t = Clamp((r - inner) / (outer - inner), 0.0F, 1.0F);
							const float a = t * t * (3.0F - 2.0F * t);
							px[y * kVignetteSize + x] = PackWhiteStraight(a);
						}
					}
					return renderer.CreateImage(*bmp);
				}
			} // namespace

			ExtraVisualAssets::ExtraVisualAssets() = default;
			ExtraVisualAssets::~ExtraVisualAssets() = default;

			void ExtraVisualAssets::EnsureDot(IRenderer& renderer) {
				if (!softDot)
					softDot = BuildSoftDot(renderer);
			}

			void ExtraVisualAssets::EnsureRibbon(IRenderer& renderer) {
				if (!ribbon)
					ribbon = BuildRibbon(renderer);
			}

			void ExtraVisualAssets::EnsureRing(IRenderer& renderer) {
				if (!targetRing)
					targetRing = BuildTargetRing(renderer);
			}

			void ExtraVisualAssets::EnsureVignette(IRenderer& renderer) {
				if (!vignette)
					vignette = BuildVignette(renderer);
			}

			void ExtraVisualAssets::EnsureGrenadeModel(IRenderer& renderer) {
				if (!grenadeModel)
					grenadeModel = renderer.RegisterModel("Models/Weapons/Grenade/Grenade.kv6");
			}
		} // namespace extra
	} // namespace client
} // namespace spades
