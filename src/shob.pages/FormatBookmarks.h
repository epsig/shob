#pragma once
#include "../shob.general/MultipleStrings.h"
#include "../shob.general/Translations.h"
#include "../shob.html/Settings.h"
#include "../shob.bookmarks/ConfigurableBookmarks.h"

namespace shob::pages
{
    struct SportLinks
    {
        general::MultipleStrings os;
        general::MultipleStrings ekwk;
        general::MultipleStrings ekwk_D;
        general::MultipleStrings eredivisie;
        general::MultipleStrings europacup;
    };

    class FormatBookmarks
    {
    public:
        FormatBookmarks(const std::string& folder, const int dd, const html::Settings& settings = {});
        void rebuildBookmarks(const std::string& page, const bool is_tmp = false) const;
        void rebuildOwnSportLinks() const;
        void rebuildOverzicht() const;
        general::MultipleStrings getBookmarks(const std::string& page, const bool is_tmp) const;
        general::MultipleStrings getOwnSportLinks() const;
        general::MultipleStrings getOverzicht() const;
    private:
        bookmarks::ConfigurableBookmarks bookmarks;
        int dd;
        std::string folder;
        html::Settings settings;
        general::Translations translations;
        static constexpr int last_dd = 20260912;
        std::string output_folder;
        std::string tr(const std::string& key) const;
        SportLinks FillSportLinks() const;
        general::MultipleStrings currentEventsLinks() const;
        void AddPunctuation(general::MultipleStrings& extra) const;
    };
}
