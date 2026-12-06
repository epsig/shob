#include "FormatStatsEredivisie.h"

#include "HeadBottom.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.football/Topscorers.h"
#include "../shob.general/MathSupport.h"
#include <format>
#include <filesystem>
#include <unordered_map>
#include <algorithm>

namespace shob::pages
{
    namespace fs = std::filesystem;

    namespace
    {
        std::string getTranslationsFolder(const std::string& sportDataFolder)
        {
            const auto base = fs::path(sportDataFolder);
            const auto candidates = std::vector<fs::path>{
                base / "../translations",
                base / "../../translations",
                base / "../../data/translations",
                fs::path("../data/translations"),
                fs::path("data/translations")
            };

            for (const auto& candidate : candidates)
            {
                if (fs::exists(candidate / "translations.en.xml") && fs::exists(candidate / "translations.nl.xml"))
                {
                    return candidate.lexically_normal().string();
                }
            }

            return "";
        }
    }

    using namespace shob::general;

    FormatStatsEredivisie::FormatStatsEredivisie(std::string folder, teams::ClubTeams& teams, StatFilesSummary& list_matches,
        const html::Settings& settings) :
        sportDataFolder(std::move(folder)), teams(std::move(teams)), list_matches(std::move(list_matches)),
        settings(settings)
    {
        const auto translationsFolder = getTranslationsFolder(sportDataFolder);
        if (!translationsFolder.empty())
        {
            translations.loadFile("en", translationsFolder + "/translations.en.xml");
            translations.loadFile("nl", translationsFolder + "/translations.nl.xml");
        }
    }

    std::string FormatStatsEredivisie::tr(const std::string& key) const
    {
        const std::string locale = settings.lang == html::Language::English ? "en" : "nl";
        return translations.translate(locale, key);
    }

    void FormatStatsEredivisie::getPagesToFile(const bool extraStats, const std::string& filename) const
    {
        const auto output = getStats(extraStats);
        html::UpdateIfDifferent::update(filename, output);
    }

    MultipleStrings FormatStatsEredivisie::getStats(const bool extraStats) const
    {
        auto table1 = std::vector<std::pair<Season, goalsSummary>>();
        auto table2 = std::vector<std::pair<Season, sumGoalsAndMatches>>();
        auto table2b = std::vector<std::pair<Season, football::Numbers1>>();
        auto table3 = std::vector<std::pair<Season, football::strikingResults>>();
        auto table4 = std::vector<std::pair<Season, SpectatorResults>>();
        int dd = 0;

        auto players = teams::Footballers();
        const std::string filename3 = sportDataFolder + "/../voetballers.csv";
        players.initFromFile(filename3);

        const auto file_tp_eredivisie = sportDataFolder + "/topscorers_eredivisie.csv";
        auto allTp = readers::CsvAllSeasonsReader();
        allTp.init(file_tp_eredivisie);

        const auto file_remarks = sportDataFolder + "/eredivisie_remarks.csv";
        auto remarks = readers::CsvAllSeasonsReader();
        remarks.init(file_remarks);

        const int startYear = list_matches.last_year_matches;
        int lastYear = list_matches.first_year_matches;
        if (extraStats && list_matches.first_year_standings > 0) lastYear = list_matches.first_year_standings;
        for (int year = startYear; year >= lastYear; year--)
        {
            const auto season = Season(year);
            football::Standings table;
            const auto file1 = sportDataFolder + "/eredivisie_" + season.toPartFilename() + ".csv";
            const auto file2 = sportDataFolder + "/eindstand_eredivisie_" + season.toPartFilename() + ".csv";
            auto competition = football::FootballCompetition();
            if (fs::exists(file1))
            {
                competition.readFromCsv(file1);
                dd = std::max(dd, competition.lastDate().toInt());
                table = football::ResultsToStandings::u2s(competition);
            }
            else if (fs::exists(file2))
            {
                table = football::Standings();
                table.initFromFile(file2);
            }
            else
            {
                continue;
            }

            if (year != startYear || table.isFinished())
            {
                const auto summary = getGoalsSummary(table);
                table1.emplace_back(season, summary);
                const auto summary2 = getSumGoalsAndMatches(table);
                table2.emplace_back(season, summary2);

                auto tp = football::Topscorers(allTp);
                tp.initFromFile(season);
                const auto tpSummary = tp.getNumbers1(teams, players);
                table2b.emplace_back(season, tpSummary);
            }

            const auto current_remarks = remarks.getSeason(season);
            auto spectatorsStats = SpectatorResults();
            if ( ! competition.matches.empty())
            {
                const auto striking_results = competition.getStrikingResults();
                table3.emplace_back(season, striking_results);
                spectatorsStats = getSpectatorStats(competition);
                if (year == startYear && ! table.isFinished())
                {
                    spectatorsStats.estimateSpectators(table.list.size());
                }
            }
            updateStatsFromRemarks(spectatorsStats, current_remarks);
            if (spectatorsStats.totalSpectators > 0)
            {
                table4.emplace_back(season, spectatorsStats);
            }
        }

        auto topmenu = MultipleStrings();
        topmenu.addContent(std::format("<hr>| <a href=\"#extr_goals\">{}</a>", tr("stats.menu.mostLeastGoals")));
        topmenu.addContent(std::format("| <a href=\"#tot_goals\">{}</a>", tr("stats.menu.totalGoalsTopscorers")));
        topmenu.addContent(std::format("| <a href=\"#extr_uitsl\">{}</a>", tr("stats.menu.strikingResults")));
        topmenu.addContent(std::format("| <a href=\"#toesch\">{}</a>", tr("stats.menu.spectators")));
        if (extraStats)
        {
            topmenu.addContent(std::format("| <a href=\"#all_time_tp\">{}</a>", tr("stats.menu.allTimeTopscorers")));
            topmenu.addContent(std::format("| <a href=\"sport_voetbal_nl_stats.html\">{}</a>", tr("stats.menu.summary")));
        }
        else
        {
            topmenu.addContent(std::format("| <a href=\"sport_voetbal_nl_stats_more.html\">{}</a>", tr("stats.menu.moreStats")));
        }
        topmenu.addContent("|<hr>");

        auto return_value1 = table1_to_html(table1);
        auto return_value2 = table2_to_html(table2, table2b);
        auto return_value3 = table3_to_html(table3);
        auto return_value4a = table4a_to_html(table4);
        auto return_value4b = table4b_to_html(table4);

        auto hb = HeadBottomInput(dd);
        hb.title = tr("stats.pageTitle");
        hb.js = JavaScriptType::SortTable;
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, topmenu);
        hb.body.addContent(return_value1);
        hb.body.addContent(return_value2);
        hb.body.addContent(return_value3);
        hb.body.addContent(return_value4a);
        hb.body.addContent(return_value4b);
        if (extraStats)
        {
            auto return_value5 = table5_to_html(table2b);
            hb.body.addContent(return_value5);
        }

        return HeadBottom::getPage(hb);
    }

    std::string FormatStatsEredivisie::getOutputFilename(const std::string& folder, const bool extraStats)
    {
        if (extraStats)
        {
            return folder + "sport_voetbal_nl_stats_more.html";
        }
        else
        {
            return folder + "sport_voetbal_nl_stats.html";
        }
    }

    void FormatStatsEredivisie::updateOneResult(teamWithMinMaxResults& result, const int x, const std::string& team)
    {
        if (result.max.teams.empty() || result.max.result < x)
        {
            result.max.result = x;
            result.max.teams = { team };
        }
        else if (result.max.result == x)
        {
            result.max.teams.push_back(team);
        }

        if (result.min.teams.empty() || result.min.result > x)
        {
            result.min.result = x;
            result.min.teams = { team };
        }
        else if (result.min.result == x)
        {
            result.min.teams.push_back(team);
        }
    }

    goalsSummary FormatStatsEredivisie::getGoalsSummary(const football::Standings& table) const
    {
        auto summary = goalsSummary();
        for (const auto& result : table.list)
        {
            auto team = teams.expand(result.team);
            updateOneResult(summary.goals, result.goals, team);
            updateOneResult(summary.goals_against, result.goalsAgainst, team);
            updateOneResult(summary.difference, result.goalDifference(), team);
        }
        return summary;
    }

    sumGoalsAndMatches FormatStatsEredivisie::getSumGoalsAndMatches(const football::Standings& table)
    {
        auto summary = sumGoalsAndMatches();
        for (const auto& result : table.list)
        {
            summary.sumGoals += result.goals;
            summary.sumMatches += result.totalGames;
        }
        summary.sumMatches /= 2; // the sum counts everything double
        return summary;
    }

    SpectatorResults FormatStatsEredivisie::getSpectatorStats(const football::FootballCompetition& competition)
    {
        SpectatorResults results;
        int total = 0;
        int nMatches = 0;
        auto resultsPerTeam = std::unordered_map<std::string, std::pair<int, int>>();
        for (const auto& match : competition.matches)
        {
            if (!match.withSpectator()) continue;

            total += match.spectators;
            nMatches++;

            if (results.mostSpectators.empty() || results.mostSpectators[0].spectators < match.spectators)
            {
                results.mostSpectators = { match };
            }
            else if (results.mostSpectators[0].spectators == match.spectators)
            {
                results.mostSpectators.push_back(match);
            }

            if (results.leastSpectators.empty() || results.leastSpectators[0].spectators > match.spectators)
            {
                results.leastSpectators = { match };
            }
            else if (results.leastSpectators[0].spectators == match.spectators)
            {
                results.leastSpectators.push_back(match);
            }

            if (const auto it = resultsPerTeam.find(match.team1); it == resultsPerTeam.end())
            {
                resultsPerTeam.insert({ match.team1, { match.spectators, 1 } });
            }
            else
            {
                it->second.first += match.spectators;
                it->second.second++;
            }
        }

        for (const auto& result : resultsPerTeam)
        {
            results.meanSpectatorsPerTeam.insert({ result.first, MathSupport::divide(result.second.first, result.second.second) });
        }

        results.totalSpectators = total;
        results.meanSpectators = MathSupport::divide(total, nMatches);
        results.findExtremesValueInMap();
        return results;
    }

    void FormatStatsEredivisie::updateStatsFromRemarks(SpectatorResults& spectatorsStats, const std::vector<std::vector<std::string>>& current_remarks)
    {
        for (const auto& line: current_remarks)
        {
            if (line[0] == "max_spectators")
            {
                auto parts = readers::CsvReader::split(line[1], ":");
                auto spectators = std::stoi(parts.column[1]);
                spectatorsStats.teamsWithMostSpectators.clear();
                spectatorsStats.teamsWithMostSpectators.emplace_back(parts.column[0], spectators);
            }
            else if (line[0] == "min_spectators")
            {
                auto parts = readers::CsvReader::split(line[1], ":");
                auto spectators = std::stoi(parts.column[1]);
                spectatorsStats.teamsWithLeastSpectators.clear();
                spectatorsStats.teamsWithLeastSpectators.emplace_back(parts.column[0], spectators);
            }
            else if (line[0] == "tot_spectators")
            {
                auto spectators = std::stoi(line[1]);
                spectatorsStats.totalSpectators = spectators;
                spectatorsStats.meanSpectators = MathSupport::divide(spectators, 306);
            }
        }
    }

    std::string FormatStatsEredivisie::getButton(const std::string& id, const int col, const int updown)
    {
        const std::string arrow = updown == 1 ? "&darr;" : "&uarr;";
        return std::format("<button onclick=\"sortTable('{}', {}, 1, {})\"> <b> {} </b> </button>", id, col, updown, arrow);
    }

    MultipleStrings FormatStatsEredivisie::table1_to_html(const std::vector<std::pair<Season, goalsSummary>>& data) const
    {
        html::TableContent content1;

        if (settings.lang == html::Language::English)
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table1.mostGoals"), tr("stats.table1.leastGoals"),
                tr("stats.table1.mostGoalsAgainst"), tr("stats.table1.leastGoalsAgainst"),
                tr("stats.table1.highestGoalDifference"), tr("stats.table1.lowestGoalDifference") };
        }
        else
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table1.mostGoals"), tr("stats.table1.leastGoals"),
                tr("stats.table1.mostGoalsAgainst"), tr("stats.table1.leastGoalsAgainst"),
                tr("stats.table1.highestGoalDifference"), tr("stats.table1.lowestGoalDifference") };
        }

        for (int updown = 1; updown <= 2; updown++)
        {
            for (int i = 1; i < static_cast<int>(content1.header.data.size()); i++)
            {
                if (updown == 1) content1.header.data[i] += "<br>";
                content1.header.data[i] += getButton("id2", 2 * i, updown);
            }
        }

        content1.colWidths = { 1, 2, 2, 2, 2, 2, 2 };

        html::TableContent content;
        content.header.data = {};

        for (const auto& [szn, summary] : data)
        {
            MultipleStrings body;
            body.data = { szn.toString(),
                summary.goals.max.to_string(), std::format("{:3}", summary.goals.max.result),
                summary.goals.min.to_string(), std::format("{:3}",summary.goals.min.result),
                summary.goals_against.max.to_string(), std::format("{:3}",summary.goals_against.max.result),
                summary.goals_against.min.to_string(), std::format("{:3}",summary.goals_against.min.result),
                summary.difference.max.to_string(), "+" + std::format("{:2}",summary.difference.max.result),
                summary.difference.min.to_string(), std::format("{:2}",summary.difference.min.result)
            };
            content.body.push_back(body);
        }
        auto Table = html::Table(settings);
        Table.id = "id2";
        auto return_value = MultipleStrings();
        return_value.addContent(std::format("<p id=\"extr_goals\">{}</p>", tr("stats.table.sortHint")));
        auto table = Table.buildTable({ content1, content });
        return_value.addContent(table);
        if (data.back().first.getFirstYear() == 1956)
        {
            return_value.addContent(std::format("<p>{}</p>", tr("stats.table1.matchesPerSeason.long")));
        }
        else
        {
            return_value.addContent(std::format("<p>{}</p>", tr("stats.table1.matchesPerSeason.short")));
        }
        return return_value;
    }


    MultipleStrings FormatStatsEredivisie::table2_to_html(const std::vector<std::pair<Season, sumGoalsAndMatches>>& data,
        const std::vector<std::pair<Season, football::Numbers1>>& topscorers) const
    {
        html::TableContent content;

        if (settings.lang == html::Language::English)
        {
            content.header.data = { tr("stats.common.season"), tr("stats.table2.goals"), tr("stats.table2.average"),
                tr("stats.table2.nameTopscorer"), tr("stats.table2.numberOfGoals") };
        }
        else
        {
            content.header.data = { tr("stats.common.season"), tr("stats.table2.goals"), tr("stats.table2.average"),
                tr("stats.table2.nameTopscorer"), tr("stats.table2.numberOfGoals") };
        }

        for (int updown = 1; updown <= 2; updown++)
        {
            for (const int i : {1, 2, 4})
            {
                if (updown == 1) content.header.data[i] += "<br>";
                content.header.data[i] += getButton("id3", i, updown);
            }
        }

        for (size_t i = 0; i < data.size(); i++)
        {
            const auto& szn = data[i].first;
            const auto& summary = data[i].second;
            const auto& tp = topscorers[i].second;
            if ( ! tp.ListNamesWithClubs.empty())
            {
                MultipleStrings body;
                auto names = tp.ListNamesWithClubs[0];
                if (tp.ListNamesWithClubs.size() > 1)
                {
                    names += "<br>" + tp.ListNamesWithClubs[1];
                }
                body.data = { szn.toString(),
                    std::format("{:4}", summary.sumGoals),
                    std::format("{:5.03f}", MathSupport::divide(summary.sumGoals, summary.sumMatches)),
                    names, std::format("{:2}", tp.goals)
                };
                content.body.push_back(body);
            }
        }

        auto return_value = MultipleStrings();
        return_value.addContent("<p id=\"tot_goals\"> </p>");
        auto Table = html::Table(settings);
        Table.id = "id3";
        auto table = Table.buildTable( content);
        return_value.addContent(table);
        return return_value;
    }

    void FormatStatsEredivisie::getFieldsTable3(const std::vector<football::FootballMatch>& matches, std::string& matchNames, std::string& results) const
    {
        for (size_t i = 0; i < matches.size(); i++)
        {
            if (i > 0)
            {
                matchNames += "<br>";
                results += "<br>";
            }
            matchNames += matches[i].matchName(teams);
            results += matches[i].result;
        }
    }

    MultipleStrings FormatStatsEredivisie::table3_to_html(const std::vector<std::pair<Season, football::strikingResults>>& results) const
    {
        html::TableContent content1;

        if (settings.lang == html::Language::English)
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table3.biggestVictory"),
                tr("stats.table3.mostGoalsPerTeam"), tr("stats.table3.mostGoalsPerMatch") };
        }
        else
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table3.biggestVictory"),
                tr("stats.table3.mostGoalsPerTeam"), tr("stats.table3.mostGoalsPerMatch") };
        }

        content1.colWidths = { 1, 2, 2, 2 };

        html::TableContent content;
        content.header.data = {};

        for (const auto& result : results)
        {
            const auto& szn = result.first;
            const auto& data = result.second;

            MultipleStrings body;
            body.data = std::vector<std::string>(7);
            body.data[0] = szn.toString();
            getFieldsTable3(data.biggestVictory, body.data[1], body.data[2]);
            getFieldsTable3(data.mostGoalsPerTeam, body.data[3], body.data[4]);
            getFieldsTable3(data.mostGoalsPerMatch, body.data[5], body.data[6]);
            content.body.push_back(body);
        }

        auto Table = html::Table(settings);
        Table.id = "id4";
        auto return_value = MultipleStrings();
        return_value.addContent("<p id=\"extr_uitsl\"> </p>");
        auto table = Table.buildTable({ content1, content });
        return_value.addContent(table);
        return return_value;
    }

    MultipleStrings FormatStatsEredivisie::table4a_to_html(const std::vector<std::pair<Season, SpectatorResults>>& results) const
    {
        html::TableContent content1;

        if (settings.lang == html::Language::English)
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table4a.totalSpectators"),
                tr("stats.table4a.meanPerMatch"), tr("stats.table4a.highestMeanPerTeam"),
                tr("stats.table4a.lowestMeanPerTeam")};
        }
        else
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table4a.totalSpectators"),
                tr("stats.table4a.meanPerMatch"), tr("stats.table4a.highestMeanPerTeam"),
                tr("stats.table4a.lowestMeanPerTeam") };
        }

        for (int updown = 1; updown <= 2; updown++)
        {
            for (const int i : {1, 2, 3, 4})
            {
                if (updown == 1) content1.header.data[i] += "<br>";

                auto ii = i;
                if (i == 3) ii = 4;
                if (i == 4) ii = 6;
                content1.header.data[i] += getButton("id5", ii, updown);
            }
        }

        content1.colWidths = { 1, 1, 1, 2, 2 };

        html::TableContent content;
        content.header.data = {};

        for (const auto& result : results)
        {
            const auto& szn = result.first;
            const auto& data = result.second;

            MultipleStrings body;
            body.data = std::vector<std::string>(7);
            body.data[0] = szn.toString();
            if (data.estimateSpectatorsCurrentSeason)
            {
                body.data[1] = std::format("{:3.1f} M", static_cast<double>(data.totalSpectators) * 1e-6);
            }
            else
            {
                body.data[1] = std::format("{:4.2f} M", static_cast<double>(data.totalSpectators) * 1e-6);
            }
            body.data[2] = std::format("{:04.1f} k", data.meanSpectators * 1e-3);
            if (!data.teamsWithMostSpectators.empty())
            {
                body.data[3] = teams.expand(data.teamsWithMostSpectators[0].first);
                body.data[4] = std::format("{:04.1f} k", data.teamsWithMostSpectators[0].second * 1e-3);
            }
            if (!data.teamsWithLeastSpectators.empty())
            {
                body.data[5] = teams.expand(data.teamsWithLeastSpectators[0].first);
                body.data[6] = std::format("{:3.1f} k", data.teamsWithLeastSpectators[0].second * 1e-3);
            }
            content.body.push_back(body);
        }

        auto Table = html::Table(settings);
        Table.id = "id5";
        auto return_value = MultipleStrings();
        return_value.addContent("<p id=\"toesch\"> </p>");
        if (results.front().second.estimateSpectatorsCurrentSeason)
        {
            auto szn = results.front().first;
            return_value.addContent(std::format("<p>{} {}: {:.1f} {}.</p>",
                tr("stats.table4a.estimateTotalForSeason"),
                szn.toString(),
                static_cast<double>(results.front().second.totalSpectators) * 1e-6,
                tr("stats.table4a.million")));
        }
        else
        {
            return_value.addContent("<p> </p>");
        }
        auto table = Table.buildTable({ content1, content });
        return_value.addContent(table);
        return return_value;
    }

    MultipleStrings FormatStatsEredivisie::table4b_to_html(const std::vector<std::pair<Season, SpectatorResults>>& results) const
    {
        html::TableContent content1;

        if (settings.lang == html::Language::English)
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table4b.mostVisitors"), tr("stats.table4b.leastVisitors")};
        }
        else
        {
            content1.header.data = { tr("stats.common.season"), tr("stats.table4b.mostVisitors"), tr("stats.table4b.leastVisitors")};
        }

        for (int updown = 1; updown <= 2; updown++)
        {
            for (const int i : {1, 2})
            {
                if (updown == 1) content1.header.data[i] += "<br>";

                auto ii = i*2;
                content1.header.data[i] += getButton("id6", ii, updown);
            }
        }

        content1.colWidths = { 1, 2, 2 };

        html::TableContent content;
        content.header.data = {};

        for (const auto& result : results)
        {
            const auto& szn = result.first;
            const auto& data = result.second;
            if ( data.leastSpectators.empty() && data.mostSpectators.empty()) continue;

            MultipleStrings body;
            body.data = std::vector<std::string>(5);
            body.data[0] = szn.toString();
            for (size_t i = 0 ; i < data.mostSpectators.size(); i++)
            {
                if (i > 0) body.data[1] += "<br>";
                body.data[1] += data.mostSpectators[i].matchName(teams);
            }
            body.data[2] = std::format("{:04.1f} k", static_cast<double>(data.mostSpectators[0].spectators) * 1e-3);
            if (data.leastSpectators.size() > 3 && data.leastSpectators[0].spectators == 0)
            {
                body.data[3] = std::format("{} {} {}.",
                    tr("stats.table4b.noSpectatorsAt"),
                    data.leastSpectators.size(),
                    tr("stats.table4b.matches"));
            }
            else
            {
                for (size_t i = 0; i < data.leastSpectators.size(); i++)
                {
                    if (i > 0) body.data[3] += "<br>";
                    body.data[3] += data.leastSpectators[i].matchName(teams);
                }
            }
            body.data[4] = std::format("{:03.1f} k", static_cast<double>(data.leastSpectators[0].spectators)*1e-3);
            content.body.push_back(body);
        }

        auto Table = html::Table(settings);
        Table.id = "id6";
        auto return_value = MultipleStrings();
        return_value.addContent("<p id=\"toesch2\"> </p>");
        auto table = Table.buildTable({ content1, content });
        return_value.addContent(table);
        return return_value;
    }

    MultipleStrings FormatStatsEredivisie::table5_to_html(const std::vector<std::pair<Season, football::Numbers1>>& topscorers) const
    {
        constexpr int threshold = 30;

        auto sortedTp = std::vector<tpSummary>();
        for (const auto & tp : topscorers)
        {
            // copy into a more simple data structure; sort does not work on vector<pair<Season, football::numbers1>>
            // related a missing default constructor in Season
            // side effect : input topscorers is still const and the filtering before sort gives a shorter vector to sort
            if (tp.second.goals > threshold)
            {
                tpSummary newTp;
                newTp.season = tp.first.toString();
                newTp.name = tp.second.ListNamesWithClubs[0];
                newTp.goals = tp.second.goals;
                sortedTp.push_back(newTp);
            }
        }

        html::TableContent content;

        if (settings.lang == html::Language::English)
        {
            content.header.data = { tr("stats.table5.rank"), tr("stats.common.season"), tr("stats.table2.nameTopscorer"), tr("stats.table2.numberOfGoals") };
        }
        else
        {
            content.header.data = { tr("stats.table5.rank"), tr("stats.common.season"), tr("stats.table2.nameTopscorer"), tr("stats.table2.numberOfGoals") };
        }

        std::ranges::sort(sortedTp, [](const tpSummary& val1, const tpSummary& val2) {return val1.compare(val2); });

        sortedTp[0].rank = 1;
        for (int i = 1; i < static_cast<int>(sortedTp.size()); i++)
        {
            if (sortedTp[i-1].goals == sortedTp[i].goals)
            {
                sortedTp[i].rank = sortedTp[i - 1].rank;
            }
            else
            {
                sortedTp[i].rank = i+1;
            }
        }

        for (const auto& data : sortedTp)
        {
            MultipleStrings body;
            body.data = { std::to_string(data.rank), data.season,
                std::format("{:}", data.name),
                std::format("{:}", data.goals),
            };
            content.body.push_back(body);
        }

        auto return_value = MultipleStrings();
        return_value.addContent(std::format("<h2 id=\"all_time_tp\"> {} </h2>", tr("stats.table5.title")));
        auto Table = html::Table(settings);
        Table.id = "id3";
        auto table = Table.buildTable(content);
        return_value.addContent(table);
        return return_value;
    }

}
