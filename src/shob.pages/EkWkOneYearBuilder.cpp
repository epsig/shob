#include "EkWkOneYearBuilder.h"

#include <format>
#include <filesystem>

#include "../shob.football/RouteToFinalFactory.h"
#include "../shob.football/RouteToFinal.h"
#include "../shob.football/FilterResults.h"
#include "../shob.football/ResultsToStandings.h"

namespace shob::pages
{
    namespace fs = std::filesystem;

    namespace
    {
        general::Translations loadTranslations(const std::string& dataSportFolder)
        {
            auto translations = general::Translations();
            const auto base = fs::path(dataSportFolder);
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

    EkWkOneYear EkWkOneYearBuilder::build(const EkWkDate ekwk, const html::Settings settings, const teams::ClubTeams& teams,
            const readers::CsvAllSeasonsReader& top_scorers, const teams::Footballers& players,
            const std::vector<std::vector<std::string>>& current_remarks, const std::string& data_sport_folder)
    {
        int year = ekwk.year;
        const std::string filename = data_sport_folder + "/ekwk/" + ekwk.shortName() + std::to_string(year) + ".csv";
        auto csv_content = readers::CsvReader::readCsvFile(filename);

        auto r2f = football::RouteToFinalFactory::create(csv_content);

        auto groups = getGroupData(csv_content, current_remarks);
        auto round2 = getRound2data(csv_content);

        auto filename_xml = data_sport_folder + "/ekwk/" + ekwk.shortNameUpper() + "_" + std::to_string(year) + ".xml";
        readers::XmlReader reader;
        if (fs::exists(filename_xml))
        {
            reader = readers::XmlReader(filename_xml);
        }

        auto translations = loadTranslations(data_sport_folder);
        auto result = EkWkOneYear(ekwk, settings, teams, top_scorers, players, current_remarks,
            r2f, groups, round2, reader, std::move(translations));
        return result;
    }

    football::FootballCompetition EkWkOneYearBuilder::getRound2data(const readers::CsvContent& csv_content)
    {
        auto filter = football::FilterInputList();
        filter.filters.push_back({ 0, "round2" });
        const auto round2 = football::FilterResults::readFromCsvData(csv_content, filter);

        return round2;
    }

    general::UniqueStrings EkWkOneYearBuilder::getGroups(const readers::CsvContent& csv_content)
    {
        auto groups = general::UniqueStrings();
        for (const auto& row : csv_content.body)
        {
            if (row.column[0].at(0) == 'g')
            {
                groups.insert(row.column[0]);
            }
        }
        return groups;
    }

    groupList EkWkOneYearBuilder::getGroupData(const readers::CsvContent& csv_content, const std::vector<std::vector<std::string>>& current_remarks)
    {
        const auto groups = getGroups(csv_content).list();
        auto retval = groupList();

        int ster_default = 0;
        int sort_rule = 5;
        for (const auto& cur_rem : current_remarks)
        {
            if (cur_rem[0] == "allgroups")
            {
                ster_default = std::stoi(cur_rem[1].substr(5, 1));
            }
            else if (cur_rem[0] == "sort_rule")
            {
                sort_rule = std::stoi(cur_rem[1]);
            }
        }

        for (const auto& group : groups)
        {
            auto filter = football::FilterInputList();
            filter.filters.push_back({ 0, group });
            const auto groupsPhase = football::FilterResults::readFromCsvData(csv_content, filter);
            auto stand = football::ResultsToStandings::u2s(groupsPhase, 3, sort_rule);
            int ster_cur_group = ster_default;
            for (const auto& cur_rem : current_remarks)
            {
                if (cur_rem[0] == group) ster_cur_group = std::stoi(cur_rem[1].substr(5, 1));
            }
            stand.wns_cl = ster_cur_group;
            std::string long_name = std::format("group{}", group.back());
            retval.data.push_back({ group, long_name, groupsPhase, stand });
        }
        return retval;
    }

}

