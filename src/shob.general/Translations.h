#pragma once

#include <string>
#include <unordered_map>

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
}
