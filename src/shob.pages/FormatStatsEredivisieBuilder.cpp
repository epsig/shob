#include "FormatStatsEredivisieBuilder.h"
#include "../shob.general/Glob.h"
#include "../shob.general/Translations.h"
#include <algorithm>
#include <filesystem>

namespace shob::pages
{
    namespace fs = std::filesystem;

    namespace
    {
        std::string getEredivisieFolder(const std::string& dataFolder)
        {
            const auto base = fs::path(dataFolder);
            const auto candidate = (base / "sport" / "eredivisie").lexically_normal();
            if (fs::exists(candidate))
            {
                return candidate.string();
            }
            return base.lexically_normal().string();
        }

        std::string getClubsFile(const std::string& dataFolder, const std::string& sportDataFolder)
        {
            const auto base = fs::path(dataFolder);
            const auto fromDataRoot = (base / "sport" / "clubs.csv").lexically_normal();
            if (fs::exists(fromDataRoot))
            {
                return fromDataRoot.string();
            }
            return (fs::path(sportDataFolder) / "../clubs.csv").lexically_normal().string();
        }

    }

    FormatStatsEredivisie FormatStatsEredivisieBuilder::build(const std::string& dataFolder, const html::Settings& settings)
    {
        const auto sportDataFolder = getEredivisieFolder(dataFolder);

        auto teams = teams::ClubTeams();
        const auto file = getClubsFile(dataFolder, sportDataFolder);
        teams.InitFromFile(file, teams::ClubsOrCountries::clubs, settings.lang);

        auto fileSummary = StatFilesSummary();

        fileSummary.list_matches = general::Glob::list(sportDataFolder, "eredivisie_[12][90].*");
        fileSummary.list_standings = general::Glob::list(sportDataFolder, "eindstand_eredivisie_[12][90].*");

        std::sort(fileSummary.list_matches.begin(), fileSummary.list_matches.end(),
            [](const std::string& val1, const std::string& val2) {return val1 < val2; });
        std::sort(fileSummary.list_standings.begin(), fileSummary.list_standings.end(),
            [](const std::string& val1, const std::string& val2) {return val1 < val2; });

        fileSummary.last_year_matches = std::stoi(fileSummary.list_matches.back().substr(11, 4));
        fileSummary.first_year_matches = std::stoi(fileSummary.list_matches.front().substr(11, 4));

        if (!fileSummary.list_standings.empty())
        {
            fileSummary.first_year_standings = std::stoi(fileSummary.list_standings.front().substr(21, 4));
        }

        auto translations = general::TranslationLoader::loadForDataFolder(sportDataFolder,
            { fs::path(dataFolder) / "translations" });
        auto fmt_stats_eredivisie = FormatStatsEredivisie(sportDataFolder, teams, fileSummary, settings, std::move(translations));
        return fmt_stats_eredivisie;
    }
}
