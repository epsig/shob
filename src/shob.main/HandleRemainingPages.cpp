#include "HandleRemainingPages.h"
#include "../shob.pages/FormatRest.h"

namespace shob::main
{
    using namespace shob::pages;

    void HandleRemainingPages::buildAllRemaining(std::string& part, int dd, const std::string& stats_folder, html::Settings settings)
    {
        part = "rest";

        auto fmt_rest_kj = FormatRest("doc/", settings);
        fmt_rest_kj.rebuildTechDoc(TechDocType::Klaverjas, 20261023);
        fmt_rest_kj.rebuildTechDoc(TechDocType::Shob, 20261023);

        auto fmt_rest = FormatRest("./", settings);
        fmt_rest.rebuildEpsig(20261023);
        if (settings.lang == html::Language::Dutch)
        {   // Only rebuild letters and ascii codes for Dutch, since these are only available in Dutch
            // And they need a major update.
            fmt_rest.rebuildLetters();
            fmt_rest.rebuildAsciiCodes();
        }
        fmt_rest.rebuildReactie();
        fmt_rest.rebuildPhDThesis();

        if (!stats_folder.empty())
        {
            auto fmt_rest_stats = FormatRest(stats_folder, settings);
            fmt_rest_stats.rebuildStats(dd);
        }
    }
}
