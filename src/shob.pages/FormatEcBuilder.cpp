#include "FormatEcBuilder.h"

#include <algorithm>
#include <filesystem>

#include "TopMenu.h"
#include "../shob.general/Glob.h"

namespace shob::pages
{
    namespace fs = std::filesystem;

    namespace
    {
        general::Translations loadTranslations(const std::string& dataFolder)
        {
            auto translations = general::Translations();
            const auto base = fs::path(dataFolder);
            const auto candidates = std::vector<fs::path>{
                base / "../translations",
                base / "../../translations",
                fs::path("../data/translations"),
                fs::path("data/translations")
            };

            for (const auto& candidate : candidates)
            {
                const auto folder = candidate.lexically_normal();
                const auto en = folder / "translations.en.xml";
                const auto nl = folder / "translations.nl.xml";
                if (fs::exists(en) && fs::exists(nl))
                {
                    translations.loadFile("en", en.string());
                    translations.loadFile("nl", nl.string());
                    break;
                }
            }

            return translations;
        }
    }

    bool FormatEcBuilder::cmpFunc(const std::string& a, const std::string& b)
    {
        const auto num1 = a.substr(10, 4);
        const auto num2 = b.substr(10, 4);
        return num1 < num2;
    }

    FormatEc FormatEcBuilder::build(const std::string& dataFolder, const html::Settings& settings)
    {
        auto remarks = readers::CsvAllSeasonsReader();
        remarks.init(dataFolder + "/europacup/europacup_remarks.csv");

        auto national_teams = teams::NationalTeams();
        national_teams.InitFromFile(dataFolder + "/landcodes.csv");

        auto teams = teams::ClubTeams();
        auto file2 = dataFolder + "/clubs.csv";
        teams.InitFromFile(file2, teams::ClubsOrCountries::clubs);
        teams.AddLandCodes(national_teams);

        auto archive = general::Glob::list(dataFolder + "/europacup", "europacup_[0-9].*csv");
        std::sort(archive.begin(), archive.end(), cmpFunc);
        auto menu = TopMenu(archive, 'K');

        auto leagueNames = football::LeagueNames(dataFolder + "/europacup/league_names.csv");

        auto translations = loadTranslations(dataFolder);
        auto format = FormatEc(dataFolder, remarks, teams, settings, menu, leagueNames, std::move(translations));
        return format;
    }
}
