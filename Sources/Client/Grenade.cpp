/*
 Copyright (c) 2013 yvt
 based on code of pysnip (c) Mathias Kaerlev 2011-2012.

 This file is part of OpenSpades.

 OpenSpades is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 OpenSpades is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with OpenSpades.	 If not, see <http://www.gnu.org/licenses/>.

 */

#include "GameConstants.h"
#include "GameMap.h"
#include "Grenade.h"
#include "IWorldListener.h"
#include "World.h"
#include <Core/Debug.h>
#include <Extra/Grenades/GrenadeSimulation.h>

namespace spades {
	namespace client {
		namespace {
			uint64_t g_nextGrenadeUniqueId = 1;
		} // namespace

		Grenade::Grenade(World& w, int ownerId, Vector3 pos, Vector3 vel, float fuse)
			: world{w}, uniqueId{g_nextGrenadeUniqueId++}, ownerId{ownerId} {
			SPADES_MARK_FUNCTION();

			position = pos;
			velocity = vel;
			this->fuse = fuse;
			orientation = Quaternion{0.0F, 0.0F, 0.0F, 1.0F};
		}

		Grenade::~Grenade() { SPADES_MARK_FUNCTION(); }

		bool Grenade::Update(float dt) {
			SPADES_MARK_FUNCTION();

			fuse -= dt;
			if (fuse < 0.0F) {
				Explode();
				return true;
			}

			int ret = MoveGrenade(dt);
			if (ret == 2) {
				if (world.GetListener())
					world.GetListener()->GrenadeBounced(*this);
			} else if (ret == -1) {
				if (world.GetListener())
					world.GetListener()->GrenadeDroppedIntoWater(*this);
			}

			// do rotation
			float f = dt * 32.0F;
			Vector3 rotAxis = {0.0F, 0.0F, 0.0F};
			if (fabsf(velocity.x) > BOUNCE_SOUND_THRESHOLD ||
				fabsf(velocity.y) > BOUNCE_SOUND_THRESHOLD) {
				rotAxis.x -= f * velocity.y * DEG2RAD(45);
				rotAxis.y += f * velocity.x * DEG2RAD(45);
				orientation = Quaternion::MakeRotation(rotAxis) * orientation;
				orientation = orientation.Normalize();
			}

			return false;
		}

		void Grenade::Explode() {
			SPADES_MARK_FUNCTION();

			if (world.GetListener())
				world.GetListener()->GrenadeExploded(*this);
		}

		int Grenade::MoveGrenade(float fsynctics) {
			SPADES_MARK_FUNCTION();

			const Handle<GameMap> m = world.GetMap();
			const extra::GrenadeStepResult step =
			  extra::StepGrenadePhysics(*m, position, velocity, fsynctics);

			if (step.hitWall)
				return step.playBounceSound ? 2 : 1;
			if (step.enteredWater)
				return -1;
			return 0;
		}

		int Grenade::GetDamage(const Vector3& playerPosition) const {
			const Vector3 diff = playerPosition - position;
			if (fabsf(diff.x) < GRENADE_DAMAGE_RADIUS &&
				fabsf(diff.y) < GRENADE_DAMAGE_RADIUS &&
				fabsf(diff.z) < GRENADE_DAMAGE_RADIUS) {
				const float distSqr = diff.GetSquaredLength();
				if (distSqr == 0.0F)
					return 100;
				// calculate damage based on distance from grenade.
				return std::min((int)ceilf(GRENADE_DAMAGE_SCALAR / distSqr), 100);
			}
			return 0; // player is outside the explosion radius.
		}
	} // namespace client
} // namespace spades