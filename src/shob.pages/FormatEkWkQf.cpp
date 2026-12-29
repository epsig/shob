#include "FormatEkWkQf.h"
#include "HeadBottom.h"
#include "PageBlock.h"
#include "../shob.football/FilterResults.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.football/RouteToFinalFactory.h"
#include "../shob.general/Glob.h"

#include <filesystem>
#include <format>
#include <array>
#include <set>

namespace shob::pages
{
    using namespace shob::football;
    using namespace shob::general;
    namespace fs = std::filesystem;

    std::string FormatEkWkQf::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    bool FormatEkWkQf::isValidYear(const int year) const
    {
        return year >= 1996 && year % 2 == 0;
    }

    std::string FormatEkWkQf::getOutputFilename(const std::string& folder, const int year) const
    {
        const auto fmt_outfile = folder + "/sport_voetbal_{}_{}_voorronde.html";

        switch (year % 4)
        {
        case 0:
            return std::vformat(fmt_outfile, std::make_format_args("EK", year));
        case 2:
            return std::vformat(fmt_outfile, std::make_format_args("WK", year));
        default:
            return "";
        }
    }

    std::string FormatEkWkQf::getOutputFilename(const std::string& folder) const
    {
        return "";
    }

    int FormatEkWkQf::getLastYear() const
    {
        return 2028; // TODO for the time being
    }

    int FormatEkWkQf::get_dd() const
    {
        int dd = 0;
        getPages(getLastYear(), dd);
        return dd;
    }

    int FormatEkWkQf::findStar(const std::vector<std::vector<std::string>>& remarks)
    {
        for(const auto& remark : remarks)
        {
            if (remark[1].starts_with("star"))
            {
                const auto number = remark[1].substr(5, 1);
                return std::stoi(number);
            }
        }
        return 0;
    }

    int FormatEkWkQf::findNatLeagueGroupStar(const std::vector<std::vector<std::string>>& remarks)
    {
        for (const auto& remark : remarks)
        {
            if (remark[0].starts_with("NatLeagueGroupSter"))
            {
                const auto number = remark[1];
                return std::stoi(number);
            }
        }
        return 0;
    }

    MultipleStrings FormatEkWkQf::getPages(const int year) const
    {
        int dd = 0;
        return getPages(year, dd);
    }

    MultipleStrings FormatEkWkQf::getPages(const int year, int& dd) const
    {
        const auto ekwk = EkWkDate(year);

        auto remarks = seasonsReader.getSeason(ekwk.shortNameWithYear());
        auto star = findStar(remarks);
        auto natLeagueGroupStar = findNatLeagueGroupStar(remarks);

        auto retVal = MultipleStrings();
        retVal.addContent("<hr>");
        auto topMenu = menu.getMenu(std::to_string(year));
        retVal.addContent(topMenu);
        retVal.addContent("<hr>");

        const auto matches_data = read_matches_data(ekwk, 'u');

        auto pageBlocks = std::array<PageBlock, 8>();

        auto opms_beslissend = filter_remarks(remarks, "beslissend");
        pageBlocks[0].data = get_group_nl(dd, star, matches_data, opms_beslissend);
        pageBlocks[0].linkName = "groepNL";
        pageBlocks[0].description = tr("qf.block.groupNl");
        const bool EKinBE_NL = pageBlocks[0].data.data.empty();

        auto title = std::format("<h2 id=\"standen\"> {} {}{}: </h2>",
            EKinBE_NL ? tr("qf.standings.all") : tr("qf.standings.other"),
            ekwk.isWk() ? tr("qf.standings.european") + " " : "",
            tr("qf.standings.groups"));
        pageBlocks[1].data = get_other_standings(ekwk, title);
        pageBlocks[1].linkName = "standen";
        pageBlocks[1].description = std::format("{} {} {}", tr("qf.standings.standings"),
            EKinBE_NL ? tr("qf.standings.allLower") : tr("qf.standings.otherLower"), tr("qf.standings.groups"));

        pageBlocks[2].data = get_nationsLeagueFinals(year-1, dd);
        pageBlocks[2].linkName = "natleaguefinals";
        pageBlocks[2].description = tr("qf.block.nationsLeagueFinal");

        pageBlocks[3].data = get_nationsLeagueGroupPhase(year-2, dd, natLeagueGroupStar);
        pageBlocks[3].linkName = "natleague";
        pageBlocks[3].description = tr("qf.block.nationsLeagueGroup");

        auto opms_vstand = filter_remarks(remarks, "vstand");
        pageBlocks[4].data = get_virtual_standings(ekwk, opms_vstand);
        pageBlocks[4].linkName = "vstandings";
        pageBlocks[4].description = tr("qf.block.virtualStandings");

        pageBlocks[5].data = get_play_offs(dd, matches_data);
        pageBlocks[5].linkName = "playoffs";
        pageBlocks[5].description = tr("qf.block.toPlayoffs");

        const auto title_qualified = std::format("{} {}-{}", tr("qf.block.qualifiedOverview"), ekwk.shortNameUpper(), year);
        pageBlocks[6].data = get_list_qualified_countries(ekwk, title_qualified);
        pageBlocks[6].linkName = "deelnemers";
        pageBlocks[6].description = title_qualified;

        pageBlocks[7].data = get_friendlies(year, remarks, dd);
        pageBlocks[7].linkName = "keizersbaard";
        pageBlocks[7].description = tr("qf.block.friendliesOranje");

        const auto csvMainTournament = std::format("{}{}{}{}.csv", dataSportFolder, "../ekwk/", ekwk.shortName(), ekwk.year);
        auto submenu = MultipleStrings();
        submenu.addContent("<ul>");
        if (fs::exists(csvMainTournament))
        {
            submenu.addContent("<li> <a href=\"sport_voetbal_" + ekwk.shortNameUpper() + "_" + std::to_string(year)
                + ".html\">" + tr("qf.submenu.mainTournament") + " " + std::to_string(year) + " " + tr("qf.submenu.in") + " " + organizingCountries.at(ekwk.shortNameWithYear()) + "</a> </li>");
        }
        for (const auto& block : pageBlocks)
        {
            if ( ! block.data.data.empty())
            {
                submenu.addContent("<li> <a href=\"#" + block.linkName + "\">" + block.description + "</a> </li>");
            }
        }
        submenu.addContent("</ul> <hr>");

        retVal.addContent(submenu);

        for (auto& block : pageBlocks)
        {
            if ( ! block.data.data.empty())
            {
                retVal.addContent(block.data);
            }
        }

        auto hb = HeadBottomInput(dd);
        hb.title = tr("qf.page.title") + " " + ekwk.shortNameUpper() + " " + tr("qf.page.football") + " " + std::to_string(year) + " " + tr("qf.submenu.in") + " " + organizingCountries.at(ekwk.shortNameWithYear());
        hb.css = StyleSheetType::SeparateFile;
        hb.lang = settings.lang;
        std::swap(hb.body, retVal);

        return HeadBottom::getPage(hb);
    }

    MultipleStrings FormatEkWkQf::print_splitted(const Standings& stand, const FootballCompetition& matches,
        const MultipleStrings& remarks, const std::string& title, const std::string& title2) const
    {
        auto prepTableStandings = stand.prepareTable(teams, settings, translations);
        prepTableStandings.title = title;

        html::TableContent beslissend;
        if ( ! remarks.data.empty())
        {
            auto splitted_countries = readers::CsvReader::split(remarks.data[0], ";");
            std::set<std::string> top3;
            for (const auto& field : splitted_countries.column)
            {
                top3.insert(field);
            }
            const auto filtered = matches.filter(top3);
            beslissend = filtered.prepareTable(teams, settings, translations);
            beslissend.title = tr("qf.table.decisiveMatches");
        }

        auto splitted = matches.split_matches("NL");

        auto prepTableMatchesNL = splitted.first.prepareTable(teams, settings, translations);
        prepTableMatchesNL.title = tr("qf.table.resultsDutchTeam");
        const auto Table = html::Table(settings);
        auto leftPart = Table.buildTable({ prepTableStandings, beslissend, prepTableMatchesNL });

        auto prepTableMatchesWithoutNL = splitted.second.prepareTable(teams, settings, translations);
        prepTableMatchesWithoutNL.title = title2;
        auto rightPart = Table.buildTable(prepTableMatchesWithoutNL);

        const auto retVal = Table.tableOfTwoTables(leftPart, rightPart);
        return retVal;
    }

    readers::CsvContent FormatEkWkQf::read_matches_data(const EkWkDate& ekwk, const char type) const
    {
        const auto csvInput = std::format("{}{}{}{}.csv", dataSportFolder, ekwk.shortName(), ekwk.year, type);
        const auto csvData = readers::CsvReader::readCsvFile(csvInput);
        return csvData;
    }

    MultipleStrings FormatEkWkQf::get_group_nl(int& dd, const int star, const readers::CsvContent& matches_data, const MultipleStrings& remarks) const
    {
        if (matches_data.body.empty()) return {};

        const auto parts = matches_data.getParts();
        const std::string part = parts.list()[0];

        if (part.starts_with("g"))
        {
            auto filter = FilterInputList();
            filter.filters.push_back({ 0, part });
            const auto matches = FilterResults::readFromCsvData(matches_data, filter);

            dd = matches.lastDate().toInt();

            auto stand = ResultsToStandings::u2s(matches);
            stand.wns_cl = star;

            auto retVal = MultipleStrings();
            retVal.addContent(std::format("<h2 id=\"groepNL\"> {} </h2>", tr("qf.block.groupNl")));
            auto standing_and_matches = print_splitted(stand, matches, remarks,
                std::format("{} {}", tr("qf.table.standGroup"), part.back()) ,
                std::format("{} {}", tr("qf.table.otherResultsGroup"), part.back()) );
            retVal.addContent(standing_and_matches);
            return retVal;
        }
        dd = 20000101;
        return MultipleStrings();
    }

    MultipleStrings FormatEkWkQf::filter_remarks(const std::vector<std::vector<std::string>>& remarks, const std::string& key)
    {
        auto retVal = MultipleStrings();
        for (const auto& row : remarks)
        {
            if (row[0] == key) retVal.addContent(row[1]);
        }
        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_virtual_standings(const EkWkDate& ekwk, MultipleStrings& opms_vstand) const
    {
        const auto standings_data = read_matches_data(ekwk, 'v');
        auto retVal = MultipleStrings();
        if ( ! standings_data.body.empty())
        {
            retVal.addContent("<p id=\"vstandings\"> </p>");
            auto standing = Standings();
            standing.initFromData(standings_data);
            auto prepTableStandings = standing.prepareTable(teams, settings, translations);
            prepTableStandings.title = tr("qf.block.virtualStandings");
            auto table = html::Table(settings);
            auto lines = table.buildTable(prepTableStandings);
            retVal.addContent(lines);
            if ( ! opms_vstand.data.empty())
            {
                retVal.addContent("<br/>");
                retVal.addContent(opms_vstand);
            }
        }
        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_play_offs(int& dd, const readers::CsvContent& matches_data) const
    {
        if (matches_data.body.empty()) return {};

        const auto parts = matches_data.getParts();
        const std::string part = parts.list().back();

        MultipleStrings retVal;
        if (part == "po")
        {
            auto filter = FilterInputList();
            filter.filters.push_back({ 0, part });
            auto matches = FilterResults::readFromCsvData(matches_data, filter);
            matches.doCoupleMatches = false;

            dd = std::max(dd, matches.lastDate().toInt());

            auto prepTableMatchesNL = matches.prepareTable(teams, settings, translations);
            prepTableMatchesNL.title = tr("qf.block.toPlayoffs");
            const auto Table = html::Table(settings);
            auto playoffs = Table.buildTable(prepTableMatchesNL);
            retVal.addContent("<p id=\"playoffs\"> </p>");
            retVal.addContent(playoffs);
            return retVal;
        }

        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_nationsLeagueFinals(const int& year, int& dd) const
    {
        auto retVal = MultipleStrings();
        const auto csvInput = std::format("{}{}{}.csv", dataSportFolder, "../nationsLeague/NL_", year);
        if (fs::exists(csvInput))
        {
            const auto finals = RouteToFinalFactory::create(csvInput);
            auto prepTable = finals.prepareTable(teams, settings, translations);
            prepTable[0].header.addContent(tr("qf.block.nationsLeagueFinals"));
            auto Table = html::Table(settings);
            Table.withBorder = false;
            retVal.addContent("<p id=\"natleaguefinals\"> </p>");
            auto matches = Table.buildTable(prepTable);
            retVal.addContent(matches);
            dd = std::max(dd, finals.lastDate().toInt());
        }

        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_nationsLeagueGroupPhase(const int& year, int& dd, int natLeagueGroupStar) const
    {
        auto retVal = MultipleStrings();
        const auto csvInput = std::format("{}{}.*.csv", "NL_", year);
        auto list = Glob::list(dataSportFolder + "../nationsLeague/", csvInput);
        if ( ! list.empty())
        {
            auto competition = FootballCompetition();
            competition.readFromCsv(dataSportFolder + "../nationsLeague/" + list[0]);

            dd = std::max(dd, competition.lastDate().toInt());

            auto stand = ResultsToStandings::u2s(competition, 3, 9);
            stand.wns_cl = natLeagueGroupStar;
            retVal.addContent("<p id=\"natleague\"> </p>");
            auto matches = print_splitted(stand, competition, MultipleStrings(),
                tr("qf.table.nationsLeagueGroupNl"), tr("qf.table.otherResults"));
            retVal.addContent(matches);
        }
        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_friendlies(const int& year, const std::vector<std::vector<std::string>>& remarks, int& dd) const
    {
        auto retVal = MultipleStrings();

        // default dates for start and stop:
        int dd1kzb = (year - 2) * 10000 + 700;
        int dd2kzb = year * 10000 + 700;

        // adjust defaults, needed for postponed EK-2020 (due to Corona)
        for(const auto& key_value : remarks)
        {
            if (key_value[0] == "dd1kzb") dd1kzb = std::stoi(key_value[1]);
            if (key_value[0] == "dd2kzb") dd2kzb = std::stoi(key_value[1]);
        }
        const auto date1 = ItDate(dd1kzb);
        const auto date2 = ItDate(dd2kzb);
        const auto filtered = allFriendlies.filterDate(date1, date2);

        auto prepTableMatchesNL = filtered.prepareTable(teams, settings, translations);
        if (!prepTableMatchesNL.empty())
        {
            dd = std::max(dd, filtered.lastDate().toInt());
            prepTableMatchesNL.title = tr("qf.table.friendliesResultsNl");
            const auto Table = html::Table(settings);
            retVal.addContent("<p id=\"keizersbaard\"> </p>");
            auto matches = Table.buildTable(prepTableMatchesNL);
            retVal.addContent(matches);
        }

        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_other_standings(const EkWkDate& ekwk, const std::string& title) const
    {
        const auto csvData = read_matches_data(ekwk, 's');

        auto retVal = MultipleStrings();
        if ( ! csvData.body.empty())
        {
            retVal.addContent(title);
            const auto parts = csvData.getParts();
            auto tablesLeft = std::vector<html::TableContent>();
            auto tablesRight = std::vector<html::TableContent>();
            int i = 0;
            for (const auto& part : parts.list())
            {
                if ( part.find('_') == std::string::npos)
                {
                    auto csvStand = readers::CsvContent();
                    csvStand.header = csvData.header;
                    for (auto line : csvData.body)
                    {
                        if (line.column[0] == part)
                        {
                            csvStand.body.push_back(line);
                        }
                    }
                    auto standing = Standings();
                    standing.initFromData(csvStand);
                    auto prepTableStandings = standing.prepareTable(teams, settings, translations);
                    prepTableStandings.title = std::format("{} {}", tr("qf.table.group"), part[1]);
                    if (i % 2 == 0)
                    {
                        tablesLeft.push_back(prepTableStandings);
                    }
                    else
                    {
                        tablesRight.push_back(prepTableStandings);
                    }
                    i++;
                }
            }
            const auto table = html::Table(settings);
            auto leftPart = table.buildTable(tablesLeft);
            auto rightPart = table.buildTable(tablesRight);
            auto all = table.tableOfTwoTables(leftPart, rightPart);
            retVal.addContent(all);
        }

        return retVal;
    }

    MultipleStrings FormatEkWkQf::get_list_qualified_countries(const EkWkDate& ekwk, const std::string& title_qualified) const
    {
        const auto csvData = read_matches_data(ekwk, 'q');
        auto retVal = MultipleStrings();
        if (!csvData.body.empty())
        {
            retVal.addContent(std::format("<h2 id=\"deelnemers\"> {} </h2>", title_qualified));
            html::TableContent content;
            content.header.data = { tr("qf.qualified.nr"), tr("qf.qualified.country"), tr("qf.qualified.note") };
            for (size_t i = 0; i < csvData.body.size(); i++)
            {
                const auto& row = csvData.body[i];
                const auto country = teams.expand(row.column[1]);
                MultipleStrings body;
                body.data = { std::format("{}", i+1), country, row.column[2]};
                content.body.push_back(body);
            }
            const auto Table = html::Table(settings);
            auto table = Table.buildTable(content);
            retVal.addContent(table);
        }
        return retVal;
    }

}
