/*
 Copyright (c) 2026 Graf Sandwich

 This file is part of ExtraSpades, a fork of ZeroSpades.
 */

#pragma once

#include <list>
#include <unordered_map>
#include <vector>

#include <Client/GameConstants.h>
#include <Client/Weapon.h>
#include <Core/Math.h>

namespace spades {
	namespace client {
		class Client;
		class Tracer;

		namespace extra {
			class BulletTrailLogEntity;
			class ExtraVisualAssets;

			class BulletTrailsModule {
				struct ActiveTracer {
					int playerId = -1;
					Tracer* tracer = nullptr;
				};

				Client& client;
				ExtraVisualAssets& assets;
				std::list<ActiveTracer> tracerOrder;
				std::unordered_map<int, std::list<std::list<ActiveTracer>::iterator>> tracersByPlayer;
				BulletTrailLogEntity* trailLogEntity = nullptr;

				BulletTrailLogEntity& EnsureTrailLogEntity();

			public:
				BulletTrailsModule(Client& client, ExtraVisualAssets& assets);

				void ResetForWorld();
				void ClearLocalEntities();
				void Update(float dt);

				bool IsEnhancedTracersEnabled() const;
				bool ShouldUseTeamColors() const;
				bool ShouldDrawFirstPersonTracers() const;
				float GetTracerHoldTime() const;
				float GetTracerFadeTime() const;

				void RegisterTracer(int playerId, Tracer* tracer);
				void UnregisterTracer(int playerId, Tracer* tracer);

				void OnBulletShot(int ownerPlayerId, Vector3 startPos, Vector3 endPos,
				                  Vector4 color, WeaponType weaponType);
			};
		} // namespace extra
	} // namespace client
} // namespace spades
