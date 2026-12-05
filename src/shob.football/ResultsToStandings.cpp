#include "ResultsToStandings.h"
#include "../shob.readers/CsvReader.h"

namespace shob::football
{

    Standings ResultsToStandings::u2s(const FootballCompetition& matches, const int scoring, const int sortRule)
    {
        std::vector<compactMatch> matchList;

        auto table = Standings();
        table.scoring = scoring;

        for (const auto& match : matches.matches)
        {
            const auto& score = match.result;
            if (score == "-")
            {
                table.findIndex(match.team1); // ensure team is in table
                table.findIndex(match.team2); // idem
            }
            else if (match.team2 == "straf")
            {
                auto pnts = std::stoi(score);
                table.handlePunishment(match.team1, pnts);
            }
            else
            {
                const auto parts = readers::CsvReader::split(score, "-").column;
                const auto goals1 = std::stoi(parts[0]);
                const auto goals2 = std::stoi(parts[1]);
                table.addResult(match.team1, match.team2, goals1, goals2);
                if (sortRule == 3 || sortRule == 6 || sortRule == 9)
                {
                    auto m = compactMatch({ match.team1, match.team2, goals1, goals2 });
                    matchList.push_back(m);
                }
            }
        }

        if (sortRule == 3)
        {
            table.addNecessaryMutualResults(matchList);
        }
        else if (sortRule == 6)
        {
            table.addResultsOpponents(matchList);
        }


        if (sortRule == 9)
        {
            table.sortNationsLeague(matchList);
        }
        else
        {
            table.sort(sortRule);
        }

        return table;
    }

    void ResultsToStandings::u2s_home_away(const FootballCompetition& matches, Standings& home, Standings& away, const int scoring)
    {
        home.scoring = scoring;
        away.scoring = scoring;

        for (const auto& match : matches.matches)
        {
            const auto& score = match.result;
            if (score == "-" || match.team2 == "straf") continue;

            const auto parts = readers::CsvReader::split(score, "-").column;
            const auto goals1 = std::stoi(parts[0]);
            const auto goals2 = std::stoi(parts[1]);
            home.addResultHome(match.team1, goals1, goals2);
            away.addResultAway(match.team2, goals1, goals2);
        }

        home.sort();
        away.sort();
    }

}
