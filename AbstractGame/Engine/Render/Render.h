#pragma once
#include <iostream>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
namespace Render {
	class RenderInstance {
	private:
		RenderInstance() = default;

	public:
		RenderInstance(const RenderInstance&) = delete;
		RenderInstance& operator=(const RenderInstance&) = delete;
		static RenderInstance& Get() {
			static RenderInstance instance;
			return instance;
		}


		void RenderInit();
		


		static void error_callback(int error, const char* description)
		{
			fprintf(stderr, "Error: %s\n", description);
		}
	};
}