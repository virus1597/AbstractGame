#pragma once
#include <string_view>
#include <mutex>
#include <format>
#include <iostream>
#include <Structures.hpp>
#include <Render.hpp>

using namespace Struct;

namespace Engine {
	class CoreEngine {
	private:
		CoreEngine() = default;
	public:
		static void processInput();

		void update(float dt);

		void render(float frametime);

		float FrameRate = 200;
		float lastFrameTime;

		float MouseSensitivity = 0.25;
		float MovementSpeed = 5;

		float Tick = 200;
		
		std::pair<uint8_t, GLFWwindow*> mainWindow;

		static CoreEngine& Get() {
			static CoreEngine instance;
			return instance;
		}

		void StartEngine();
		void StopEngine();
	};

	class Logger {
	private:
		bool m_Enabled = true;
		uint32_t m_ActiveGroupsMask = LogAll; // По умолчанию включены все группы
		std::mutex m_LogMutex;

		// Вспомогательный метод получения имени группы
		const char* GetGroupName(int group) {
			switch (group) {
			case LOG_Type::EngineInfo: return "\033[32mENGINE\033[0m";
			case LOG_Type::EngineWarn: return "\033[33mENGINE\033[0m";
			case LOG_Type::EngineError: return "\033[31mENGINE\033[0m";
			case LOG_Type::RenderInfo: return "\033[32mRENDER\033[0m";
			default : return "LOG";
			}
		}

	public:
		static Logger& Get() {
			static Logger instance;
			return instance;
		}

		// Включение / выключение логирования целиком
		void SetEnabled(bool state) { m_Enabled = state; }
		bool IsEnabled() const { return m_Enabled; }

		// Настройка групп (передавать через bitwise OR, например: LOG_P2P | LOG_SYSTEM)
		void SetActiveGroups(uint32_t groupMask) { m_ActiveGroupsMask = groupMask; }
		void EnableGroup(int group) { m_ActiveGroupsMask |= group; }
		void DisableGroup(int group) { m_ActiveGroupsMask &= ~group; }
		// Главная функция логирования с поддержкой форматирования (std::format из C++20)
		template <typename... Args>
		void Log(int group, std::string_view fmt, Args&&... args) {
			if (!m_Enabled) return;
			if (!(m_ActiveGroupsMask & group)) return; // Пропускаем, если группа отключена

			std::lock_guard<std::mutex> lock(m_LogMutex);
			try {
				std::string formattedMsg = std::vformat(fmt, std::make_format_args(args...));
				std::cout << "[" << GetGroupName(group) << "] " << formattedMsg << "\n";
			}
			catch (const std::exception& e) {
				std::cout << "[LOGGER ERROR] " << e.what() << "\n";
			}
		}
	};

	// Вспомогательный макрос для удобного вызова
#define SYS_LOG(group, fmt, ...) Engine::Logger::Get().Log(group, fmt, ##__VA_ARGS__)
}