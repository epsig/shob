#pragma once
#include "Language.h"
#include <string>

namespace shob::html
{
    enum class AddCountryType
    {
        notAtAll,
        withAcronym,
        fullCountryName
    };

    class Settings
    {
    public:
        std::string langCode() const {return (lang == Language::Dutch ? "nl" : "en");};
        Language lang = Language::Dutch;
        bool dateFormatShort = true;
        AddCountryType addCountry = AddCountryType::notAtAll;
    };
}
