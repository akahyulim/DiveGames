#pragma once
#include <filesystem>
#include <memory>
#include <unordered_map>
#include <string>
#include "Sound.h"

namespace Dive
{
	class SoundManager
	{
	public:
		static SoundManager& Get()
		{
			static SoundManager inst;
			return inst;
		}

		bool Initialize();
		void Shutdown();

		Sound* LoadFromFile(const std::filesystem::path& filePath);

		Sound* GetSound(const std::string& name);

	private:
		SoundManager() = default;
		SoundManager(const SoundManager&) = delete;
		SoundManager(SoundManager&&) = default;
		~SoundManager() = default;

		SoundManager& operator=(const SoundManager&) = delete;
		SoundManager& operator=(SoundManager&&) = default;

	private:
		std::unordered_map<std::string, std::unique_ptr<Sound>> m_sounds;
	};
}