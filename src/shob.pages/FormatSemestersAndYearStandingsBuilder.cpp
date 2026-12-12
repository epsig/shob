#include "FormatSemestersAndYearStandingsBuilder.h"
#include "../shob.general/Glob.h"
#include "../shob.football/FootballCompetition.h"

#include <algorithm>
#include <filesystem>
#include <format>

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

    FormatSemestersAndYearStandings FormatSemestersAndYearStandingsBuilder::build(const std::string& folder, const html::Settings& settings)
    {
        getLastYear(folder);
        auto menu = prepareTopMenu(folder);

        auto teams = teams::ClubTeams();
        teams.InitFromFile(folder + "/../clubs.csv", teams::ClubsOrCountries::clubs);

        auto remarks = readers::CsvAllSeasonsReader();
        remarks.init(folder + "eredivisie_remarks.csv");

        auto translations = loadTranslations(folder);
        auto format = FormatSemestersAndYearStandings(folder, teams, menu, remarks, last_year, settings,
            std::move(translations));
        return format;
    }

    TopMenu FormatSemestersAndYearStandingsBuilder::prepareTopMenu(const std::string& dataFolder) const
    {
        auto archive = general::Glob::list(dataFolder, "eredivisie_[0-9]{4}_[0-9]{4}.csv");
        std::sort(archive.begin(), archive.end(), cmpFunc);

        auto filenames = general::UniqueStrings();
        bool is_first = true;
        auto yr = std::to_string(last_year);
        bool found_last_year = false;
        for (const auto& name : archive)
        {
            if (is_first)
            {
                is_first = false;
            }
            else
            {
                const auto shortName = "sport_voetbal_nl_jaarstanden_" + name.substr(11, 4);
                if (shortName.find(yr) != std::string::npos) found_last_year = true;
                filenames.insert(shortName);
            }
        }
        if ( ! found_last_year)
        {
            const auto shortName = "sport_voetbal_nl_jaarstanden_" + yr;
            filenames.insert(shortName);
        }

        auto menu = TopMenu(filenames.list(), 'n');

        return menu;
    }

    bool FormatSemestersAndYearStandingsBuilder::cmpFunc(const std::string& a, const std::string& b)
    {
        return a < b;
    }

    readers::CsvContent FormatSemestersAndYearStandingsBuilder::readMatchesData(const std::string& folder, const general::Season& season)
    {
        const auto csv_input = std::format("{}/eredivisie_{}.csv", folder, season.toPartFilename());
        const auto csv_data = readers::CsvReader::readCsvFile(csv_input);
        return csv_data;
    }

    bool cmpFunc2(const std::string& a, const std::string& b)
    {
        return a < b;
    }

    void FormatSemestersAndYearStandingsBuilder::getLastYear(const std::string& folder)
    {
        auto archive = general::Glob::list(folder, "eredivisie_[0-9]{4}_[0-9]{4}.csv");
        std::sort(archive.begin(), archive.end(), cmpFunc2);
        auto last_year_in_filename = archive.back().substr(11, 4); // TODO with regex
        auto lastyear = std::stoi(last_year_in_filename);
        auto season = general::Season(lastyear);
        auto matches = readMatchesData(folder, season);
        auto competition = football::FootballCompetition();
        competition.readFromCsvData(matches);
        auto date = competition.lastDate(true).toInt();
        last_year = date / 10000;
    }

}

