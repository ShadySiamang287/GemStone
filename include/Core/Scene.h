#pragma once

#include "Graphics/Model.h"

namespace GEM {

	class Scene {
	public:
		virtual ~Scene() = default;
		virtual std::span<Model> GetModels() = 0;

		virtual void OnImGuiRender() {};
	};
}