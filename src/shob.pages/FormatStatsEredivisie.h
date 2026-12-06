
#pragma once
#include "SpectatorResults.h"
#include "../shob.teams/ClubTeams.h"
#include "../shob.html/Settings.h"
#include "../shob.general/MultipleStrings.h"
#include "../shob.general/Translations.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.football/Topscorers.h"

namespace shob::pages
{
    struct teamWithResult
    {
        std::vector<std::string> teams;
        int result = 0;
        std::string to_string() const
        {
            std::string retval;
            for (const auto& s : teams)
            {
                if (!retval.empty()) retval += "; ";
                retval += s;
            }
            return retval;
        }
    };

    struct teamWithMinMaxResults
    {
        teamWithResult min;
        teamWithResult max;
    };

    struct goalsSummary
    {
        teamWithMinMaxResults goals;
        teamWithMinMaxResults goals_against;
        teamWithMinMaxResults difference;
    };

    struct sumGoalsAndMatches
    {
        int sumGoals = 0;
        int sumMatches = 0;
    };

    struct StatFilesSummary
    {
        std::vector<std::string> list_matches;
        std::vector<std::string> list_standings;
        int last_year_matches = 0;
        int first_year_matches = 0;
        int first_year_standings = 0;
    };

    struct tpSummary
    {
        std::string season;
        std::string name;
        int goals = 0;
        int rank = 0;
        bool compare(const tpSummary& other) const
        {
            if (goals == other.goals)
            {
                return season < other.season;
            }
            else
            {
                return goals > other.goals;
            }
        }
    };

    class FormatStatsEredivisie
    {
    public:
        FormatStatsEredivisie(std::string folder, teams::ClubTeams& teams, StatFilesSummary& list_matches,
            const html::Settings& settings, general::Translations translations);
        void getPagesToFile(const bool extraStats, const std::string& filename) const;
        general::MultipleStrings getStats(const bool extraStats) const;
        static std::string getOutputFilename(const std::string& folder, const bool extraStats);
    private:
        const std::string sportDataFolder;
        const teams::ClubTeams teams;
        const StatFilesSummary list_matches;
        const html::Settings settings;
        general::Translations translations;
        std::string tr(const std::string& key) const;
        static void updateOneResult(teamWithMinMaxResults& result, const int x, const std::string& team);
        goalsSummary getGoalsSummary(const football::Standings& table) const;
        static sumGoalsAndMatches getSumGoalsAndMatches(const football::Standings& table);
        static SpectatorResults getSpectatorStats(const football::FootballCompetition& competition);
        static void updateStatsFromRemarks(SpectatorResults& spectatorsStats,
                                    const std::vector<std::vector<std::string>>& current_remarks);
        static std::string getButton(const std::string& id, const int col, const int updown);
        general::MultipleStrings table1_to_html(const std::vector<std::pair<general::Season, goalsSummary>>& data) const;
        general::MultipleStrings table2_to_html(const std::vector<std::pair<general::Season, sumGoalsAndMatches>>& data,
            const std::vector<std::pair<general::Season, football::Numbers1>>& topscorers) const;
        void getFieldsTable3(const std::vector<football::FootballMatch>& matches, std::string& matchNames,
                             std::string& results) const;
        general::MultipleStrings table3_to_html(const std::vector<std::pair<general::Season, football::strikingResults>>& results) const;
        general::MultipleStrings table4a_to_html(
            const std::vector<std::pair<general::Season, SpectatorResults>>& results) const;
        general::MultipleStrings table4b_to_html(const std::vector<std::pair<general::Season, SpectatorResults>>& results) const;
        general::MultipleStrings table5_to_html(
            const std::vector<std::pair<general::Season, football::Numbers1>>& topscorers) const;
    };
}
