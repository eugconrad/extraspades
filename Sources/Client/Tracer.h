//
//  Tracer.h
//  OpenSpades
//
//  Created by Tomoaki Kawada on 8/30/13.
//  Copyright (c) 2013 yvt.jp. All rights reserved.
//

#pragma once

#include <functional>

#include "ILocalEntity.h"
#include <Core/Math.h>
#include <Core/RefCountedObject.h>

namespace spades {
	namespace client {
		class Client;
		class IImage;
		class Tracer : public ILocalEntity {
		public:
			struct Options {
				bool useCustomStyle = false;
				Vector4 color = MakeVector4(1.0F, 1.0F, 1.0F, 1.0F);
				float holdTime = 0.0F;
				float fadeTime = 0.0F;
				std::function<void(Tracer*)> onDestroy;
			};

		private:
			Client& client;
			Handle<IImage> image;
			Vector3 startPos, dir;
			float length;
			float curDistance;
			float visibleLength;
			float velocity;
			bool firstUpdate;
			bool shotgun;
			bool forceExpire = false;
			float age = 0.0F;
			Options options;

		public:
			Tracer(Client&, Vector3 p1, Vector3 p2, float bulletVel, bool shotgun);
			Tracer(Client&, Vector3 p1, Vector3 p2, float bulletVel, bool shotgun, Options options);
			~Tracer();

			void ExpireNow() { forceExpire = true; }

			bool Update(float dt) override;
			void Render3D() override;
		};
	} // namespace client
} // namespace spades