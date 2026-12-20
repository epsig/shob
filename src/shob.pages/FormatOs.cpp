#include "FormatOs.h"
#include "HeadBottom.h"
#include "../shob.html/Funcs.h"
#include "../shob.general/ShobException.h"
#include <format>

namespace shob::pages
{
    FormatOs::FormatOs(std::string folder, readers::CsvAllSeasonsReader reader, readers::CsvContent dames,
        readers::CsvContent heren, TopMenu menu, teams::NationalTeams teams, html::Settings settings,
        general::Translations translations) :
        folder(std::move(folder)), seasons_reader(std::move(reader)),
        dames(std::move(dames)), heren(std::move(heren)), menu(std::move(menu)), land_codes(std::move(teams)),
        settings(settings), translations(std::move(translations)) {  }

    std::string FormatOs::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    bool FormatOs::isValidYear(const int year) const
    {
        return year % 4 == 2 && year <= 2026;
    }

    std::string FormatOs::getOutputFilename(const std::string& output_folder, const int year) const
    {
        return std::format("{}/sport_schaatsen_OS_{}.html", output_folder, year);
    }

    std::string FormatOs::getOutputFilename(const std::string& folder) const
    {
        return "";
    }

    int FormatOs::getLastYear() const
    {
        return 2026; // TODO make function of available csv input files
    }

    general::MultipleStrings FormatOs::getPages(const int year) const
    {
        auto return_value = general::MultipleStrings();
        return_value.addContent("<hr> " + tr("os.menu.otherWinterOlympics") + ": |");
        auto topMenu = menu.getMenu(std::to_string(year));
        return_value.addContent(topMenu);
        return_value.addContent("<hr>");

        const auto remarks = seasons_reader.getSeason( std::to_string(year));

        const auto allData = readMatchesData(year);

        auto part1 = getNumbersOne(allData);
        return_value.addContent(part1);

        auto part2 = getAllDistances('H', allData);
        return_value.addContent(part2);

        auto part3 = getAllDistances('D', allData);
        return_value.addContent(part3);

        auto hb = HeadBottomInput(findDate(remarks));
        hb.lang = settings.lang;
        hb.title = findTitle(remarks);
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, return_value);

        return HeadBottom::getPage(hb);
    }

    readers::CsvContent FormatOs::readMatchesData(const int year) const
    {
        const auto csv_input = std::format("{}/OS_{}.csv", folder, year);
        const auto csv_data = readers::CsvReader::readCsvFile(csv_input);
        return csv_data;
    }

    general::MultipleStrings FormatOs::getNumbersOne(const readers::CsvContent& all_data) const
    {
        auto return_value = general::MultipleStrings();
        html::TableContent content;
        content.header.data = { tr("os.table.distance"), tr("os.table.name"), tr("os.table.time") };
        content.title = tr("os.table.goldenMedalWinners");

        const auto gender_column = all_data.findColumn("DH");
        const auto distance_column = all_data.findColumn("distance");
        const auto ranking_column = all_data.findColumn("ranking");
        const auto name_column = all_data.findColumn("name");
        const auto team_column = all_data.findColumn("team");
        const auto result_column = all_data.findColumn("result");
        const auto remark_column = all_data.findColumn("remark");

        for (const auto& row : all_data.body)
        {
            const auto rank = row.column[ranking_column];
            if (rank == "1")
            {
                const auto DH = row.column[gender_column];
                const auto distance = row.column[distance_column];
                const auto name = row.column[name_column];
                const auto team = (team_column < row.column.size() ? row.column[team_column] : "");
                const auto country = name.substr(0, 2);
                const auto full_name = (DH == "D" ? findName(name, dames) : findName(name, heren));
                const auto land_code_and_name = html::Funcs::acronym(country, land_codes.expand(country));
                std::string name_with_country;
                if (team.empty())
                {
                    name_with_country = std::format("{} ({})", full_name, land_code_and_name);
                }
                else
                {
                    name_with_country = land_codes.expand(country) + " (" + adjustTeam(team) + ")";
                }
                const auto time = row.column[result_column];
                const auto linkName = std::format("{}{}", DH, distance);
                const auto description = std::format("{} - {}", DH, distance);
                const auto link = "<a href=\"#" + linkName + "\">" + description + "</a>";
                general::MultipleStrings body;
                const auto remark = (remark_column < row.column.size() ? row.column[remark_column] : "");
                body.data = { link, name_with_country, formatResult(time, remark, tr("os.time.minutes"), tr("os.time.seconds"))};
                content.body.push_back(body);
            }
        }
        const auto Table = html::Table(settings);
        auto table = Table.buildTable(content);
        return_value.addContent(table);
        return return_value;
    }

    general::MultipleStrings FormatOs::getOneDistance(const std::string& distance, const char gender, const readers::CsvContent& all_data) const
    {
        auto return_value = general::MultipleStrings();
        return_value.addContent(std::format("<p id=\"{}{}\"> </p>", gender, distance));
        html::TableContent content;

        const auto gender_column = all_data.findColumn("DH");
        const auto distance_column = all_data.findColumn("distance");
        const auto ranking_column = all_data.findColumn("ranking");
        const auto name_column = all_data.findColumn("name");
        const auto team_column = all_data.findColumn("team");
        const auto result_column = all_data.findColumn("result");
        const auto remark_column = all_data.findColumn("remark");

        bool found_points = false;
        for (const auto& row : all_data.body)
        {
            const auto cur_gender = row.column[gender_column];
            const auto cur_distance = row.column[distance_column];
            if (cur_gender.find(gender) != std::string::npos && cur_distance == distance)
            {
                auto rank = row.column[ranking_column];
                const auto name = row.column[name_column];
                const auto team = (team_column < row.column.size() ? row.column[team_column] : "");
                const auto country = name.substr(0, 2);
                const auto full_name = (gender == 'D' ? findName(name, dames) : findName(name, heren));
                const auto land_code_and_name = html::Funcs::acronym(country, land_codes.expand(country));
                std::string name_with_country;
                if (team.empty())
                {
                    name_with_country = std::format("{} ({})", full_name, land_code_and_name);
                }
                else
                {
                    name_with_country = land_codes.expand(country) + " (" + adjustTeam(team) + ")";
                }
                const auto time = row.column[result_column];
                if (time.ends_with(" p")) found_points = true;
                general::MultipleStrings body;
                if (rank == "-1") { rank = ""; }
                const auto remark = (remark_column < row.column.size() ? row.column[remark_column] : "");
                body.data = { rank, name_with_country, formatResult(time, remark, tr("os.time.minutes"), tr("os.time.seconds")) };
                content.body.push_back(body);
            }
        }

        content.header.data = { tr("os.table.rank"), tr("os.table.name"),
            tr(found_points ? "os.table.points" : "os.table.time") };
        content.title = distance + " " + tr(gender == 'H' ? "os.gender.men" : "os.gender.women");

        const auto Table = html::Table(settings);
        auto table = Table.buildTable(content);
        return_value.addContent(table);
        return return_value;
    }

    general::MultipleStrings FormatOs::getAllDistances(const char gender, const readers::CsvContent& all_data) const
    {
        auto return_value = general::MultipleStrings();
        const auto distances = findDistances(gender, all_data);
        for (const auto& distance : distances)
        {
            auto d = getOneDistance(distance, gender, all_data);
            return_value.addContent(d);
        }
        return return_value;
    }

    std::string FormatOs::findName(const std::string& name, const readers::CsvContent& listNames)
    {
        for (const auto& row : listNames.body)
        {
            if (row.column[0] == name) return row.column[1];
        }
        return name;
    }

    int FormatOs::findDate(const std::vector<std::vector<std::string>>& remarks)
    {
        for (const auto& row : remarks)
        {
            if (row[0] == "dd") return std::stoi(row[1]);
        }
        throw general::ShobException("Date not found in remarks");
    }

    std::string FormatOs::findTitle(const std::vector<std::vector<std::string>>& remarks) const
    {
        const auto key = std::format("title_{}", settings.langCode());
        for (const auto& row : remarks)
        {
            if (row[0] == key) return row[1];
        }
        return "";
    }

    std::vector<std::string> FormatOs::findDistances(const char gender, const readers::CsvContent& all_data)
    {
        auto return_value = std::vector<std::string>();
        std::string previous;
        for (const auto& row : all_data.body)
        {
            if (row.column[0].find(gender) != std::string::npos)
            {
                if (row.column[1] != previous)
                {
                    previous = row.column[1];
                    return_value.push_back(row.column[1]);
                }
            }
        }
        return return_value;
    }

    std::string FormatOs::printResult(const std::string& time_as_string, const std::string& remark)
    {
        return formatResult(time_as_string, remark, "min", "s");
    }

    std::string FormatOs::formatResult(const std::string& time_as_string, const std::string& remark,
        const std::string& minutes, const std::string& seconds)
    {
        const auto remark_with_par = remark.empty() ? "" : " (" + remark + ")";
        const auto pos_colon = time_as_string.find(':');
        if (time_as_string.ends_with(" p"))
        {
            return time_as_string + remark_with_par;
        }
        else if (pos_colon != std::string::npos)
        {
            const auto time_minutes = time_as_string.substr(0, pos_colon);
            const auto time_seconds = time_as_string.substr(1+pos_colon, 5);
            return std::format("{} {} {} {}{}", time_minutes, minutes, time_seconds, seconds, remark_with_par);
        }
        else if (time_as_string.find(';') != std::string::npos)
        {
            const auto times_as_strings = readers::CsvReader::split(time_as_string, ";");
            const auto first_500m = times_as_strings.column[0];
            const auto second_500m = times_as_strings.column[1];
            const auto parts1 = readers::CsvReader::split(first_500m, " ");
            const auto parts2 = readers::CsvReader::split(second_500m, " ");
            const auto remark1 = (parts1.column.size() > 1 ? " (" + parts1.column[1] + ")" : "");
            const auto remark2 = (parts2.column.size() > 1 ? " (" + parts2.column[1] + ")" : "");
            try
            {
                const auto sum = std::stod(parts1.column[0]) + std::stod(parts2.column[0]);
                return std::format("{} {}{} + {} {}{} = {:.2f} {}{}", parts1.column[0], seconds, remark1,
                    parts2.column[0], seconds, remark2, sum, seconds, remark_with_par);
            }
            catch (const std::exception&)
            {
                return std::format("{} ; {}{}", first_500m, second_500m, remark_with_par);
            }
        }
        try
        {
            const auto time = std::stod(time_as_string);
            const auto number_minutes = static_cast<int>(time) / 60;
            const auto number_seconds = time - 60.0 * static_cast<double>(number_minutes);
            if (number_minutes > 0)
            {
                return std::format("{} {} {:05.2f} {}{}", number_minutes, minutes, number_seconds, seconds, remark_with_par);
            }
            else
            {
                return std::format("{} {}{}", time_as_string, seconds, remark_with_par);
            }
        }
        catch (const std::exception&)
        {
            return time_as_string;
        }
    }

    std::string FormatOs::adjustTeam(const std::string& team)
    {
        auto return_value = team;
        for (size_t i = 0; i < return_value.size(); i++)
        {
            if (return_value.find("; ") == i)
            {
                return_value.replace(i, 1, ",");
            }
        }
        return return_value;
    }

}
