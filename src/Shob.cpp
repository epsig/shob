#include <filesystem>
#include <iostream>

#include "shob.main/GetDefaultFirstLastYear.h"
#include "shob.main/HandleAllSportPages.h"
#include "shob.main/HandleKlaverjasPages.h"
#include "shob.main/HandleBookmarksPages.h"
#include "shob.main/HandleRemainingPages.h"
#include "shob.main/CommandLine.h"
#include "shob.main/ReadEnvironment.h"
#include "shob.html/UpdateIfNewer.h"
#include "shob.html/Settings.h"

int main(int argc, char* argv[])
{
    using namespace shob::general;
    using namespace shob::main;
    using namespace shob::html;

    std::string part;
    try
    {
        int first_year;
        int last_year;
        GetDefaultFirstLastYear::get(first_year, last_year);
        bool skip_kj = true;

        CommandLine::readCommandLine(argc, argv, first_year, last_year, skip_kj);
        const auto stats_folder = ReadEnvironment::readStatsFolder();

        Settings settings;
        for (const auto language : { Language::Dutch, Language::English })
        {
            settings.lang = language;
            int dd = 0;
            HandleAllSportPages::buildAllSport(first_year, last_year, dd, part, settings);

            HandleBookmarksPages::buildAllBookmarks(part, dd, settings);

            HandleKlaverjasPages::buildAllKJ(part, skip_kj, settings);

            HandleRemainingPages::buildAllRemaining(part, dd, stats_folder, settings);
        }

        part = "copy style sheets";
        UpdateIfDifferent::update("../code/test/epsig.css", "../pages/epsig.css");
        UpdateIfDifferent::update("../code/test/epsig.css", "../pages_new/epsig.css");
    }
    catch (const std::exception& e)
    {
        std::cout << part << "\n";
        std::cout << e.what() << "\n";
        return -1;
    }

    return 0;
}
