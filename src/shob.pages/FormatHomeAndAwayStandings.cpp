#include "FormatHomeAndAwayStandings.h"
#include "HeadBottom.h"
#include "../shob.football/FootballCompetition.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.general/Glob.h"

#include <format>
#include <filesystem>
#include <algorithm>

namespace shob::pages
{
    namespace fs = std::filesystem;

    std::string FormatHomeAndAwayStandings::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    int FormatHomeAndAwayStandings::getScoring(const general::Season& season) const
    {
        const auto currentRemarks = all_seasons_reader.getSeason(season);
        int scoring = 3;
        for (const auto& row : currentRemarks)
        {
            if (row[0] == "scoring")
            {
                scoring = std::stoi(row[1]);
                break;
            }
        }
        return scoring;
    }

    general::MultipleStrings FormatHomeAndAwayStandings::getSeason(const general::Season& season) const
    {
        auto return_value = general::MultipleStrings();
        const int scoring = getScoring(season);

        const auto matches_csv = readMatchesData(season);

        auto matches = football::FootballCompetition();
        matches.readFromCsvData(matches_csv);

        const auto dd = matches.lastDate().toInt();

        auto stand1 = football::Standings();
        auto stand2 = football::Standings();
        football::ResultsToStandings::u2s_home_away(matches, stand1, stand2, scoring);
        const auto stand3 = football::ResultsToStandings::u2s(matches, scoring);

        auto prep_table1 = stand1.prepareTable(teams, settings, translations);
        prep_table1.title = tr("homeAwayStandings.home") + " " + season.toString();
        auto prep_table2 = stand2.prepareTable(teams, settings, translations);
        prep_table2.title = tr("homeAwayStandings.away") + " " + season.toString();
        auto prep_table3 = stand3.prepareTable(teams, settings, translations);
        prep_table3.title = tr("homeAwayStandings.combined") + " " + season.toString();

        const auto table = html::Table(settings);
        auto part1 = table.buildTable(prep_table1);
        auto part2 = table.buildTable(prep_table2);
        auto part3 = table.buildTable(prep_table3);

        auto joined = table.tableOfThreeTables(part1, part2, part3);

        auto topMenu = menu.getMenu(season);
        return_value.addContent("<hr> " + tr("homeAwayStandings.menu.otherSeasons") + ": ");
        return_value.addContent(topMenu);
        return_value.addContent("<hr>");

        return_value.addContent(joined);

        auto hb = HeadBottomInput(dd);
        hb.title = tr("homeAwayStandings.pageTitle");
        hb.lang = settings.lang;
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, return_value);

        return HeadBottom::getPage(hb);
    }

    std::string FormatHomeAndAwayStandings::getOutputFilename(const std::string& folder, const general::Season& season)
    {
        return std::format("{}/sport_voetbal_nl_uit_thuis_{}.html", folder, season.toPartFilename());
    }

    std::string FormatHomeAndAwayStandings::getOutputFilename(const std::string& folder) const
    {
        return std::format("{}/sport_voetbal_nl_uit_thuis.html", folder);
    }

    general::Season FormatHomeAndAwayStandings::getLastSeason() const
    {
        auto archive = general::Glob::list(folder, "eredivisie_[0-9]{4}_[0-9]{4}.csv");
        sortArchive(archive);
        auto last_year_in_filename = archive.back().substr(11, 4); // TODO with regex
        return std::stoi(last_year_in_filename);
    }

    bool FormatHomeAndAwayStandings::isValidSeason(const general::Season& season) const
    {
        const auto csv_input = std::format("{}/eredivisie_{}.csv", folder, season.toPartFilename());
        return fs::exists(csv_input);
    }

    readers::CsvContent FormatHomeAndAwayStandings::readMatchesData(const general::Season& season) const
    {
        const auto csv_input = std::format("{}/eredivisie_{}.csv", folder, season.toPartFilename());
        const auto csv_data = readers::CsvReader::readCsvFile(csv_input);
        return csv_data;
    }

}

