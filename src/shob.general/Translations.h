#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace shob::general
{
	class Translations
	{
	public:
		explicit Translations(std::string fallbackLocale = "en");
		void loadFile(const std::string& locale, const std::string& filename);
		std::string translate(const std::string& locale, const std::string& key) const;
		bool hasLocale(const std::string& locale) const;

	private:
		std::string fallbackLocale;
		std::unordered_map<std::string, std::unordered_map<std::string, std::string>> values;
	};

	class TranslationLoader
	{
	public:
		// Loads the first folder containing both locales; throws if none exists.
		static Translations loadFromFolders(const std::vector<std::filesystem::path>& folders);
		// Preferred folders precede data-relative paths; extra fallbacks precede the working-directory data folder.
		static Translations loadForDataFolder(const std::filesystem::path& dataFolder,
			const std::vector<std::filesystem::path>& preferredFolders = {},
			const std::vector<std::filesystem::path>& extraFallbackFolders = {});
	};
}
