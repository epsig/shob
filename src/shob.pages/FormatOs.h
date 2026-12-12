#pragma once
#include <string>

#include "TopMenu.h"
#include "FormatOnePageEachYear.h"
#include "../shob.readers/CsvAllSeasonsReader.h"
#include "../shob.html/Settings.h"
#include "../shob.general/MultipleStrings.h"
#include "../shob.general/Translations.h"
#include "../shob.teams/ClubTeams.h"

namespace shob::pages
{
    /// <summary>
    /// class for generating the OS (Olympic games in Dutch) ice skating pages
    /// </summary>
    class FormatOs : public FormatOnePageEachYear
    {
    public:
        FormatOs(std::string folder, readers::CsvAllSeasonsReader reader, readers::CsvContent dames,
            readers::CsvContent heren, TopMenu menu, teams::NationalTeams teams, html::Settings settings,
            general::Translations translations);
        general::MultipleStrings getPages(const int year) const override;
        bool isValidYear(const int year) const override;
        std::string getOutputFilename(const std::string& output_folder, const int year) const override;
        std::string getOutputFilename(const std::string& folder) const override;
        int getLastYear() const override;
        // public for unit testing only:
        static std::string printResult(const std::string& time_as_string, const std::string& remark);
    private:
        const std::string folder;
        const readers::CsvAllSeasonsReader seasons_reader;
        const readers::CsvContent dames;
        const readers::CsvContent heren;
        const TopMenu menu;
        const teams::NationalTeams land_codes;
        const html::Settings settings;
        const general::Translations translations;
        std::string tr(const std::string& key) const;
        readers::CsvContent readMatchesData(const int year) const;
        static std::string formatResult(const std::string& time_as_string, const std::string& remark,
            const std::string& minutes, const std::string& seconds);
        general::MultipleStrings getNumbersOne(const readers::CsvContent& all_data) const;
        general::MultipleStrings getAllDistances(const char gender, const readers::CsvContent& all_data) const;
        general::MultipleStrings getOneDistance(const std::string& distance, const char gender, const readers::CsvContent& all_data) const;
        static int findDate(const std::vector<std::vector<std::string>>& remarks);
        static std::string findTitle(const std::vector<std::vector<std::string>>& remarks);
        static std::string findName(const std::string& name, const readers::CsvContent& listNames);
        static std::vector<std::string> findDistances(const char gender, const readers::CsvContent& all_data);
        static std::string adjustTeam(const std::string& team);
    };
}
