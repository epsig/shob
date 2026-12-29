#include "FootballCompetition.h"

#include "../shob.readers/CsvReader.h"
#include "../shob.general/DateFactory.h"
#include "../shob.general/StringUtils.h"
#include "../shob.html/Funcs.h"

namespace shob::football
{
    using namespace shob::readers;
    using namespace shob::general;

    void FootballCompetition::readFromCsv(const std::string& filename)
    {
        auto csvData = CsvReader::readCsvFile(filename);
        readFromCsvData(csvData);
    }

    void FootballCompetition::readFromCsvData(const CsvContent& csvData)
    {
        matches = std::vector<FootballMatch>();

        const auto clubNames = csvData.findColumnNamesTeams();
        const auto team1Column = csvData.findColumn(clubNames[0]);
        const auto team2Column = csvData.findColumn(clubNames[1]);
        const auto ddColumn = csvData.findColumn("dd");
        const auto resultColumn = csvData.findColumn("result");
        const auto spectatorsColumn = csvData.findColumn("spectators");
        const auto remarksColumn = csvData.findColumn("remark");

        for (const auto& col : csvData.body)
        {
            const auto& line = col.column;
            int spectators = -1;
            if (spectatorsColumn < line.size())
            {
                if (!line[spectatorsColumn].empty())
                {
                    const auto spectatorsAsStr = StringUtils::trim(line[spectatorsColumn], " ");
                    if (DateFactory::allDigits(spectatorsAsStr))
                    {
                        spectators = std::stoi(spectatorsAsStr);
                    }
                }
            }
            const std::string remarks=  (remarksColumn < line.size() ? line[remarksColumn] : "");
            const auto date = DateFactory::getDate(line[ddColumn]);
            const auto match = FootballMatch(line[team1Column], line[team2Column], date,
                line[resultColumn], spectators, remarks);
            matches.push_back(match);
        }
    }

    FootballCompetition FootballCompetition::filter(const std::set<std::string>& clubs) const
    {
        auto filtered = FootballCompetition();
        for (const auto& match : matches)
        {
            if (clubs.contains(match.team1) && clubs.contains(match.team2))
            {
                filtered.matches.push_back(match);
            }
        }
        return filtered;
    }

    FootballCompetition FootballCompetition::filterNL() const
    {
        auto filtered = FootballCompetition();
        for (const auto& match : matches)
        {
            if (match.team1.starts_with("NL") || match.team2.starts_with("NL"))
            {
                filtered.matches.push_back(match);
            }
        }
        return filtered;
    }

    std::pair<FootballCompetition, FootballCompetition>
        FootballCompetition::split_matches(const std::string& team) const
    {
        auto withTeam = FootballCompetition();
        auto withoutTeam = FootballCompetition();
        for (const auto& match : matches)
        {
            if (match.team1 == team || match.team2 == team)
            {
                withTeam.matches.push_back(match);
            }
            else
            {
                withoutTeam.matches.push_back(match);
            }
        }
        return { withTeam, withoutTeam };
    }

    FootballCompetition FootballCompetition::filterDate(const ItDate& date1, const ItDate& date2) const
    {
        auto retVal = FootballCompetition();
        for (const auto& match : matches)
        {
            if (match.dd->toInt() >= date1.toInt() && match.dd->toInt() <= date2.toInt())
            {
                retVal.matches.push_back(match);
            }
        }
        return retVal;
    }

    html::TableContent FootballCompetition::prepareTable(const teams::ClubTeams& teams, const html::Settings& settings,
        const general::Translations& translations) const
    {
        auto table = html::TableContent();
        if ( matches.empty()) { return table; }

        const auto tr = [&settings, &translations](const std::string& key)
        {
            return translations.translate(settings.langCode(), key);
        };

        bool withRemarks = false;
        for (const auto& row : matches)
        {
            if (!row.remark.empty()) withRemarks = true;
        }

        const auto dateHeader = tr("footballCompetition.header.date");
        const auto resultHeader = tr("footballCompetition.header.result");
        if (teams.getClubsOrCountries() == teams::ClubsOrCountries::clubs)
        {
            table.header.data = { dateHeader, tr("footballCompetition.header.teams"), resultHeader };
        }
        else
        {
            table.header.data = { dateHeader, tr("footballCompetition.header.countries"), resultHeader };
        }
        if (withRemarks) table.header.data.emplace_back(tr("footballCompetition.header.remark"));
        if (onlyKO)
        {
            table.colWidths = { 1, 1, 1 };
        }
        else
        {
            table.colWidths = { 1, 2, 1 };
        }
        if (withRemarks)
        {
            table.colWidths.push_back(1);
            table.colWidths[1] = 1;
        }

        auto returns = getReturns();

        for (int i = 0; i < static_cast<int>(matches.size()); i++)
        {
            auto& row = matches[i];
            auto out = MultipleStrings();
            std::string dd = settings.dateFormatShort ? row.dd->toShortString() : row.dd->toString();
            if ( ! row.stadium.empty())
            {
                const auto stadium_full_name = tr(row.stadium);
                dd = html::Funcs::acronym(dd, tr("footballCompetition.match.stadiumPrefix") + stadium_full_name);
            }
            auto addCountry = settings.addCountry;
            std::vector<std::string> stars = { "", "" };
            auto index = row.winner();
            if (returns.isSecondMatch[i])
            {
                addCountry = html::AddCountryType::notAtAll;
                if (index >= 0) stars[1-index] = "&nbsp;*";
            }
            else
            {
                if (index >= 0) stars[index] = "&nbsp;*";
            }
            auto result = row.result;
            if (row.star == StarEnum::homeWinsXt || row.star == StarEnum::awayWinsXt) result += tr("footballCompetition.match.extraTimeSuffix");
            if (row.star == StarEnum::homeWinsPenalties || row.star == StarEnum::awayWinsPenalties) result += tr("footballCompetition.match.penaltiesSuffix");
            const auto match_name = teams.expand(row.team1, addCountry) + stars[0] + " - " + teams.expand(row.team2, addCountry) + stars[1];
            if (row.link_name.empty())
            {
                out.data = { dd, match_name, result };
            }
            else
            {
                const auto with_link = "<a href=#" + row.link_name + ">" + match_name + "</a>";
                out.data = { dd, with_link, result};
            }
            if (withRemarks)
            {
                auto remark_text = row.remark;
                if (!remark_text.empty() && remark_text.find(" ") == std::string::npos)
                {
                    remark_text = tr(remark_text);
                }
                out.data.emplace_back(remark_text);
            }
            table.body.push_back(out);
        }

        return table;
    }

    std::pair<int, int> FootballCompetition::getStatsSpectators() const
    {
        int total_spectators = 0;
        int total_matches = 0;
        for (const auto& match : matches)
        {
            if (match.withSpectator())
            {
                total_spectators += match.spectators;
                total_matches++;
            }
        }
        return { total_spectators, total_matches };
    }

    bool FootballCompetition::equalTeams(size_t i, size_t j) const
    {
        if (matches[i].team1 == matches[j].team2 && matches[i].team2 == matches[j].team1) return true;
        if (matches[i].team1 == matches[j].team1 && matches[i].team2 == matches[j].team2) return true;
        return false;
    }

    coupledMatchesData FootballCompetition::getReturns() const
    {
        coupledMatchesData coupledMatches;
        coupledMatches.isSecondMatch = std::vector(matches.size(), false);
        if (doCoupleMatches)
        {
            for (size_t i = 0; i < matches.size(); i++)
            {
                for (size_t j = i + 1; j < matches.size(); j++)
                {
                    if (equalTeams(i, j))
                    {
                        coupledMatches.couples.insert({ i,j });
                        coupledMatches.isSecondMatch[j] = true;
                    }
                }
            }
        }
        return coupledMatches;
    }

    ItDate FootballCompetition::lastDate(bool all) const
    {
        int date = 19000101;
        for (const auto& match : matches)
        {
            if (all || match.result != "-")
            {
                date = std::max(date, match.dd->toInt());
            }
        }
        auto dd = ItDate(date);
        return dd;
    }

    std::vector<linkInfo> FootballCompetition::getLinks(const teams::ClubTeams& teams) const
    {
        auto retval = std::vector<linkInfo>();

        for (const auto& match : matches)
        {
            if (match.link_name.empty()) continue;
            retval.push_back({ match.link_name, match.matchName(teams), match.ko_phase });
        }

        return retval;
    }

    strikingResults FootballCompetition::getStrikingResults() const
    {
        strikingResults results;
        int maxDiff = 0;
        int maxMax = 0;
        int maxSum = 0;
        for (const auto& match : matches)
        {
            if (match.team2 == "straf") continue;
            if (match.result == "-") continue;
            const auto parts = readers::CsvReader::split(match.result, "-").column;
            const auto goals1 = std::stoi(parts[0]);
            const auto goals2 = std::stoi(parts[1]);

            const auto diff = abs(goals1 - goals2);
            if (diff > maxDiff)
            {
                results.biggestVictory = { match };
                maxDiff = diff;
            }
            else if (diff == maxDiff)
            {
                results.biggestVictory.push_back(match);
            }

            const auto maxGoals = std::max(goals1, goals2);
            if (maxGoals > maxMax)
            {
                results.mostGoalsPerTeam = { match };
                maxMax = maxGoals;
            }
            else if (maxGoals == maxMax)
            {
                results.mostGoalsPerTeam.push_back(match);
            }

            const auto sum = goals1 + goals2;
            if (sum > maxSum)
            {
                results.mostGoalsPerMatch = { match };
                maxSum = sum;
            }
            else if (sum == maxSum)
            {
                results.mostGoalsPerMatch.push_back(match);
            }
        }
        return results;
    }

}
