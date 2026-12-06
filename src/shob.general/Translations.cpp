#include "Translations.h"

#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>

#include "ShobException.h"

namespace shob::general
{
	Translations::Translations(std::string fallbackLocale)
		: fallbackLocale(std::move(fallbackLocale))
	{
	}

	void Translations::loadFile(const std::string& locale, const std::string& filename)
	{
		if (locale.empty())
		{
			throw ShobException("Locale can not be empty");
		}

		boost::property_tree::ptree pt;
		read_xml(filename, pt);

		auto& localeValues = values[locale];
		localeValues.clear();

		const auto textNodes = pt.get_child_optional("translations");
		if (!textNodes)
		{
			return;
		}

		for (const auto& node : textNodes.value())
		{
			if (node.first != "text")
			{
				continue;
			}

			const auto key = node.second.get<std::string>("<xmlattr>.key", "");
			if (key.empty())
			{
				continue;
			}

			localeValues[key] = node.second.data();
		}
	}

	std::string Translations::translate(const std::string& locale, const std::string& key) const
	{
		const auto localeIt = values.find(locale);
		if (localeIt != values.end())
		{
			const auto valueIt = localeIt->second.find(key);
			if (valueIt != localeIt->second.end())
			{
				return valueIt->second;
			}
		}

		const auto fallbackIt = values.find(fallbackLocale);
		if (fallbackIt != values.end())
		{
			const auto valueIt = fallbackIt->second.find(key);
			if (valueIt != fallbackIt->second.end())
			{
				return valueIt->second;
			}
		}

		return key;
	}

	bool Translations::hasLocale(const std::string& locale) const
	{
		return values.contains(locale);
	}
}
