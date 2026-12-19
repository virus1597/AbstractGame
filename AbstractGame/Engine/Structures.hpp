#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vulkan/vulkan.h>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
namespace Struct {
    enum LOG_Type : uint32_t {
        EngineInfo = 1 << 0,
        EngineWarn = 1 << 1,
        EngineError = 1 << 2,
        RenderInfo = 1 << 3,
        RenderError = 1 << 4,
        LogAll = 0xFFFF
    };

	struct AllocatedBuffer {
		VkBuffer Buffer;
		VkDeviceMemory BufferMemory;
	};
	struct UniformBufferObject {
		glm::mat4 view;
		glm::mat4 proj;
		glm::vec2 resolution;
	};

	struct Pipeline {
		VkPipeline Handle = nullptr;
		VkPipelineLayout PipelineLayout = nullptr;
	};


	struct Texture {
		VkImage Image;
		VkImageView ImageView;
		VkSampler Sampler;
		VkDescriptorSet DescriptorSet;
		VkDeviceMemory DeviceMemory;
		bool brokenBool;
	};

	struct Mesh {
		AllocatedBuffer vertexBuffer;
		AllocatedBuffer IndexBuffer;
		uint32_t IndexCount;
	};

	struct Transform {

		glm::vec3 position = { 0.0f, 0.0f, 0.0f };
		glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f); // Единичный кватернион (без поворота)
		glm::vec3 scale = { 1.0f, 1.0f, 1.0f };

		// Собирает актуальную матрицу модели в правильном порядке: T * R * S
		glm::mat4 getModelMatrix() const {
			glm::mat4 mat = glm::mat4(1.0f);
			mat = glm::translate(mat, position);
			mat *= glm::mat4_cast(rotation);
			mat = glm::scale(mat, scale);
			return mat;
		}

		// Удобный метод для поворота на углы в градусах
		void rotate(float degrees, const glm::vec3& axis) {
			rotation = glm::normalize(glm::angleAxis(glm::radians(degrees), glm::normalize(axis)) * rotation);
		}
	};

	struct RenderObject {
		Mesh* mesh;
		Texture* texture;
		Pipeline* pipeline;
		Transform transform;
	};

	struct Camera {
		glm::vec3 position = { 0.0f, 0.0f, 0.0f };

		// Базовая ориентация: взгляд вдоль +X, верх по +Z
		glm::quat orientation = glm::quatLookAt(glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));

		float fov = 90.0f;
		float nearPlane = 0.01f;
		float farPlane = 100.0f;

		// Векторы направления самой камеры (локальные оси)
		glm::vec3 getFront() const { return orientation * glm::vec3(0.0f, 0.0f, -1.0f); }
		glm::vec3 getUp() const { return orientation * glm::vec3(0.0f, 1.0f, 0.0f); }
		glm::vec3 getRight() const { return orientation * glm::vec3(1.0f, 0.0f, 0.0f); }

		glm::mat4 getViewMatrix() const {
			// Матрица вида — это обратная трансформация камеры
			glm::mat4 rot = glm::mat4_cast(glm::conjugate(orientation));
			glm::mat4 trans = glm::translate(glm::mat4(1.0f), -position);
			return rot * trans;
		}

		glm::mat4 getProjectionMatrix(float aspectRatio) const {
			glm::mat4 proj = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
			proj[1][1] *= -1; // Инверсия оси Y для Vulkan
			return proj;
		}
		void move(float forward, float right, float up, float speed, float deltaTime) {
			float velocity = speed * deltaTime;
			position += getFront() * (forward * velocity);
			position += getRight() * (right * velocity);
			position += getUp() * (up * velocity);
		}
		void rotateFree(float yawDeg, float pitchDeg, float rollDeg) {
			glm::quat qYaw = glm::angleAxis(glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
			glm::quat qPitch = glm::angleAxis(glm::radians(pitchDeg), glm::vec3(1.0f, 0.0f, 0.0f));
			glm::quat qRoll = glm::angleAxis(glm::radians(rollDeg), glm::vec3(0.0f, 0.0f, -1.0f));

			// Умножаем справа для локальных осей и нормализуем от накопления погрешности float
			orientation = glm::normalize(orientation * qYaw * qPitch * qRoll);
		}
		void rotateConstrained(float yawDeg, float pitchDeg, const glm::vec3& worldUp = { 0.0f, 0.0f, 1.0f }) {
			// Рыскание вокруг вашего произвольного вектора «верха»
			glm::quat qYaw = glm::angleAxis(glm::radians(yawDeg), glm::normalize(worldUp));

			// Тангаж вокруг локальной оси X камеры (ось «вправо» самой камеры)
			glm::quat qPitch = glm::angleAxis(glm::radians(pitchDeg), glm::vec3(1.0f, 0.0f, 0.0f));

			orientation = glm::normalize(qYaw * orientation * qPitch);
		}
	};
}