#include "HandleBookmarksPages.h"
#include "../shob.pages/FormatHomePage.h"
#include "../shob.pages/FormatBookmarks.h"

namespace shob::main
{
    using namespace shob::pages;

    void HandleBookmarksPages::buildAllBookmarks(std::string& part, int dd, const html::Settings& settings)
    {
        part = "bookmarks";
        auto fmt_home_page = FormatHomePage("bookmarks/", settings);
        fmt_home_page.rebuildHomePage(dd);

        const auto fmt_bookmarks = FormatBookmarks("bookmarks/", dd, settings);
        if (settings.lang == html::Language::Dutch)
        {   // Only rebuild letters and ascii codes for Dutch, since these are only available in Dutch
            // And they need a major update.
            fmt_bookmarks.rebuildBookmarks("media");
            fmt_bookmarks.rebuildBookmarks("treinen");
            fmt_bookmarks.rebuildBookmarks("computers");
            fmt_bookmarks.rebuildBookmarks("sport");
            fmt_bookmarks.rebuildBookmarks("science", true);
            fmt_bookmarks.rebuildBookmarks("milieu", true);
        }
        fmt_bookmarks.rebuildOwnSportLinks();
        fmt_bookmarks.rebuildOverzicht();
    }
}
