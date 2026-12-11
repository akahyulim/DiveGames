#include "Audio/SoundManager.h"
#include "Core/LogManager.h"

namespace Dive
{
	bool SoundManager::Initialize()
	{
		// 추후 파일목록을 전달받아 한 번에 로드
		return true;
	}

	void SoundManager::Shutdown()
	{
		m_sounds.clear();
	}

	Sound* SoundManager::LoadFromFile(const std::filesystem::path& filePath)
	{
		const std::string name = filePath.stem().string();

		if (auto it = m_sounds.find(name); it != m_sounds.end())
			return it->second.get();

		auto sound = std::make_unique<Sound>();
		if (!sound->LoadFromFile(filePath))
			return nullptr;

		auto [insertedIt, _] = m_sounds.emplace(name, std::move(sound));
		return insertedIt->second.get();
	}

	Sound* SoundManager::GetSound(const std::string& name)
	{
		auto it = m_sounds.find(name);
		if (it == m_sounds.end())
			return nullptr;

		return it->second.get();
	}
}