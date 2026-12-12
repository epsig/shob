#pragma once
#include "../shob.general/MultipleStrings.h"
#include "../shob.general/Translations.h"
#include "../shob.html/Settings.h"

namespace shob::pages
{
    class FormatHomePage
    {
    public:
        FormatHomePage(const std::string& data_folder, const html::Settings& settings = {});
        void rebuildHomePage(const int dd) const;
        general::MultipleStrings getHomePage(const int dd) const;
    private:
        std::string data_folder;
        html::Settings settings;
        general::Translations translations;
        std::string tr(const std::string& key) const;
        general::MultipleStrings ownSportLinks() const;
        general::MultipleStrings currentEventsLinks(const int dd) const;
        general::MultipleStrings blockTopLeft() const;
        general::MultipleStrings blockBottomRight() const;
        static void AddPunctuation(general::MultipleStrings& extra);
    };
}
