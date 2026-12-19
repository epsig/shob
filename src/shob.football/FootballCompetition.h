
#pragma once

#include "FootballMatch.h"
#include "../shob.html/Table.h"
#include "../shob.html/Settings.h"
#include "../shob.readers/CsvReader.h"
#include "../shob.general/ItDate.h"
#include "../shob.general/Translations.h"
#include <set>
#include <map>
#include <vector>

namespace shob::football
{
    struct coupledMatchesData
    {
        std::map<size_t, size_t> couples;
        std::vector<bool> isSecondMatch;
    };

    struct linkInfo
    {
        std::string link_name;
        std::string match_name;
        std::string ko_phase;
    };

    struct strikingResults
    {
        std::vector<FootballMatch> biggestVictory;
        std::vector<FootballMatch> mostGoalsPerTeam;
        std::vector<FootballMatch> mostGoalsPerMatch;
    };

    class FootballCompetition
    {
    public:
        std::string id;
        std::vector<FootballMatch> matches;
        void readFromCsv(const std::string & filename);
        void readFromCsvData(const readers::CsvContent& csvData);
        coupledMatchesData getReturns() const;
        FootballCompetition filter(const std::set<std::string>& clubs) const;
        FootballCompetition filterNL() const;
        std::pair<FootballCompetition, FootballCompetition> split_matches(const std::string& team) const;
        FootballCompetition filterDate(const general::ItDate& date1, const general::ItDate& date2) const;
        html::TableContent prepareTable(const teams::ClubTeams& teams, const html::Settings& settings,
            const general::Translations& translations) const;
        bool onlyKO = false;
        general::ItDate lastDate(bool all=false) const;
        std::vector<linkInfo> getLinks(const teams::ClubTeams& teams) const;
        strikingResults getStrikingResults() const;
        bool doCoupleMatches = true;
        std::pair<int, int> getStatsSpectators() const;
    private:
        bool equalTeams(size_t i, size_t j) const;
    };

}

