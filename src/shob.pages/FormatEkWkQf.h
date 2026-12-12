#pragma once

#include "FormatOnePageEachYear.h"
#include "../shob.teams/ClubTeams.h"
#include "../shob.readers/CsvAllSeasonsReader.h"
#include "../shob.html/Settings.h"
#include "../shob.general/Translations.h"
#include "../shob.football/FootballCompetition.h"
#include "../shob.football/Standings.h"
#include "EkWkDate.h"
#include "TopMenu.h"
#include <map>

namespace shob::pages
{
    class FormatEkWkQf : public FormatOnePageEachYear
    {
    public:
        FormatEkWkQf(std::string folder, teams::ClubTeams teams, readers::CsvAllSeasonsReader reader, html::Settings settings,
            TopMenu menu, std::map<std::string, std::string> organizingCountries, football::FootballCompetition allFriendlies,
            general::Translations translations) :
            dataSportFolder(std::move(folder)), teams(std::move(teams)), seasonsReader(std::move(reader)),
            settings(settings), menu(std::move(menu)), organizingCountries(std::move(organizingCountries)),
            allFriendlies(std::move(allFriendlies)), translations(std::move(translations)) {}
        general::MultipleStrings getPages(const int year) const override;
        general::MultipleStrings getPages(const int year, int& dd) const;
        bool isValidYear(const int year) const override;
        std::string getOutputFilename(const std::string& folder, const int year) const override;
        std::string getOutputFilename(const std::string& folder) const override;
        int getLastYear() const override;
        int get_dd() const override;
    private:
        std::string dataSportFolder;
        teams::ClubTeams teams;
        readers::CsvAllSeasonsReader seasonsReader;
        html::Settings settings;
        TopMenu menu;
        std::map<std::string, std::string> organizingCountries;
        football::FootballCompetition allFriendlies;
        general::Translations translations;
        std::string tr(const std::string& key) const;
        readers::CsvContent read_matches_data(const EkWkDate& ekwk, const char type) const;
        static general::MultipleStrings filter_remarks(const std::vector<std::vector<std::string>>& remarks, const std::string& key);
        general::MultipleStrings get_group_nl(int& dd, const int star, const readers::CsvContent& matches_data, const general::MultipleStrings& remarks) const;
        general::MultipleStrings get_virtual_standings(const EkWkDate& ekwk, general::MultipleStrings& opms_vstand) const;
        general::MultipleStrings get_play_offs(int& dd, const readers::CsvContent& matches_data) const;
        general::MultipleStrings print_splitted(const football::Standings& stand, const football::FootballCompetition& matches,
            const general::MultipleStrings& remarks, const std::string& title, const std::string& title2) const;
        general::MultipleStrings get_nationsLeagueFinals(const int& year, int& dd) const;
        general::MultipleStrings get_nationsLeagueGroupPhase(const int& year, int& dd, int natLeagueGroupStar) const;
        general::MultipleStrings get_friendlies(const int& year, const std::vector<std::vector<std::string>>& remarks, int& dd) const;
        general::MultipleStrings get_other_standings(const EkWkDate& ekwk, const std::string& title) const;
        general::MultipleStrings get_list_qualified_countries(const EkWkDate& ekwk, const std::string& title_qualified) const;
        static int findStar(const std::vector<std::vector<std::string>>& remarks);
        static int findNatLeagueGroupStar(const std::vector<std::vector<std::string>>& remarks);
    };
}
