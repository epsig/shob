#include "HandleRemainingPages.h"
#include "../shob.pages/FormatRest.h"

namespace shob::main
{
    using namespace shob::pages;

    void HandleRemainingPages::buildAllRemaining(std::string& part, int dd, const std::string& stats_folder)
    {
        part = "rest";
        auto fmt_rest = FormatRest("doc/");
        fmt_rest.rebuildTechDoc(TechDocType::Klaverjas, 20261023);
        fmt_rest.rebuildTechDoc(TechDocType::Shob, 20261023);
        fmt_rest.rebuildEpsig(20261023);
        fmt_rest = FormatRest("./");
        fmt_rest.rebuildLetters();
        fmt_rest.rebuildAsciiCodes();
        if (!stats_folder.empty())
        {
            fmt_rest = FormatRest(stats_folder);
            fmt_rest.rebuildStats(dd);
        }
    }
}
