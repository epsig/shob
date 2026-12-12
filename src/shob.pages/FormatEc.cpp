#include "FormatEC.h"
#include "../shob.general/CurrentDateTime.h"

#include "HeadBottom.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.football/RouteToFinalFactory.h"
#include "../shob.football/FilterResults.h"
#include "../shob.general/DateFactory.h"
#include "../shob.html/UpdateIfNewer.h"

#include <format>
#include <filesystem>

#include "../shob.general/ShobException.h"

namespace shob::pages
{
    using namespace shob::football;
    using namespace shob::readers;
    using namespace shob::html;
    using namespace shob::general;

    namespace fs = std::filesystem;

    std::string FormatEc::tr(const std::string& key) const
    {
        const auto locale = settings.lang == Language::English ? "en" : "nl";
        return translations.translate(locale, key);
    }

    bool FormatEc::isValidSeason(const Season& season) const
    {
        const auto file1 = sportDataFolder + "/europacup/europacup_" + season.toPartFilename() + ".csv";
        return fs::exists(file1);
    }

    std::string FormatEc::getOutputFilename(const std::string& folder, const Season& season)
    {
        return std::format( "{}/sport_voetbal_europacup_{}.html", folder, season.toPartFilename());
    }

    std::string FormatEc::getOutputFilename(const std::string& folder) const
    {
        return "";
    }

    Season FormatEc::getLastSeason() const
    {
        auto y = CurrentDateTime::getCurrentYear();
        auto s = Season(y);
        if (isValidSeason(s)) return s;
        auto s2 = Season(y - 1);
        if (isValidSeason(s2)) return s2;
        throw ShobException("Season not found for EC");
    }

    int FormatEc::get_dd() const
    {
        const auto last_season = getLastSeason();
        int dd = 0;
        getSeason(last_season, dd);        
        return dd;
    }

    UniqueStrings FormatEc::getQualifiers(const std::string& part, const CsvContent& data)
    {
        auto parts = UniqueStrings();
        for (const auto& row : data.body)
        {
            const auto& qf = row.column[1];
            if (row.column[0] == part && qf.at(0) != 'g' && !qf.ends_with("f") && !qf.starts_with("x") && !qf.starts_with("r"))
            {
                parts.insert(qf);
            }
            else if (row.column[0] == part && part == "UEFAcup" && qf == "round1")
            {
                parts.insert(qf);
            }
        }
        return parts;
    }

    UniqueStrings FormatEc::getXtra(const std::string& part, const CsvContent& data)
    {
        auto parts = UniqueStrings();
        for (const auto& row : data.body)
        {
            const auto& qf = row.column[1];
            if (row.column[0] == part && part == "UEFAcup" && qf == "round1")
            {
            }
            else if (row.column[0] == part && (qf == "xr" || qf == "8f" || qf == "16f" || qf.starts_with("round")))
            {
                parts.insert(qf);
            }
        }
        return parts;
    }

    UniqueStrings FormatEc::getGroups(const std::string& part, const CsvContent& data)
    {
        auto groups = UniqueStrings();
        for ( const auto& row : data.body)
        {
            if (row.column[0] == part && row.column[1].at(0) == 'g')
            {
                groups.insert(row.column[1]);
            }
        }
        return groups;
    }

    std::vector<std::vector<std::string>> FormatEc::readExtras(const Season& season, WnsEc& wns_cl, MultipleStrings& summary) const
    {
        std::vector<std::vector<std::string>> extraU2s = extras.getSeason(season);
        wns_cl.wns_cl = -1;
        wns_cl.wns_cf = -1;
        wns_cl.scoring = 3; // default since 1995

        std::string summary_key = (settings.lang == Language::Dutch ? "summary_NL" : "summary_UK");

        for (const auto& row : extraU2s)
        {
            if (row[0] == "wns_CF")
            {
                auto option = row[1];
                if (DateFactory::allDigits(option))
                {
                    wns_cl.wns_cf = std::stoi(option);
                }
            }
            else if (row[0] == "wns_CL")
            {
                auto option = row[1];
                if (DateFactory::allDigits(option))
                {
                    wns_cl.wns_cl = std::stoi(option);
                }
                else
                {
                    auto splitted = CsvReader::split(option, ";");
                    for (const auto & part: splitted.column)
                    {
                        auto splitted2 = CsvReader::split(part, ":");
                        auto group = "g" + splitted2.column[0];
                        auto wns = splitted2.column[1];
                        wns_cl.groups.insert({ group, std::stoi(wns) });
                    }
                }
            }
            else if (row[0] == summary_key)
            {
                summary.data.push_back(row[1]);
            }
            else if (row[0] == "scoring")
            {
                wns_cl.scoring = std::stoi(row[1]);
            }
        }
        return extraU2s;
    }

    MultipleStrings FormatEc::getSupercup(const CsvContent& data, int& dd) const
    {
        auto filter = FilterInputList();
        const std::string part = "supercup";
        filter.filters.push_back({ 0, part });
        const auto matches = FilterResults::readFromCsvData(data, filter);
        dd = std::max(dd, matches.lastDate().toInt());
        auto adjSettings = settings;
        adjSettings.addCountry = AddCountryType::withAcronym;
        auto prepTable = matches.prepareTable(teams, adjSettings);
        prepTable.title = tr("ec.supercup.title");
        auto table = Table(settings);
        return table.buildTable(prepTable);
    }

    std::string FormatEc::getRemarks(const std::string& part, const std::string& group, const std::vector<std::vector<std::string>>& extraU2s)
    {
        std::string remarks;
        std::string key = "remark_" + part + "_" + group;
        for (const auto& row : extraU2s)
        {
            if (row[0] == key)
            {
                if (!remarks.empty())
                {
                    remarks += "\n";
                }
                remarks += row[1];
            }
        }
        return remarks;
    }

    MultipleStrings FormatEc::getFirstHalfYear(const std::string& part, const CsvContent& data, const WnsEc& wns_cl,
        const std::vector<std::vector<std::string>>& extraU2s, const int sortRule, int& dd) const
    {
        auto tables = std::vector<TableContent>();

        auto adjSettings = settings;
        adjSettings.addCountry = AddCountryType::fullCountryName;

        // formatting depends on presence / absence of groups
        const auto groups = getGroups(part, data).list();

        const auto qualifiers = getQualifiers(part, data).list();
        for (const auto& qf : qualifiers)
        {
            auto filter = FilterInputList();
            filter.filters.push_back({ 0, part });
            filter.filters.push_back({ 1, qf });
            auto matches = FilterResults::readFromCsvData(data, filter);
            if (qf == "intertoto") matches = matches.filterNL();
            if (groups.empty()) matches.onlyKO = true;
            auto prepTable = matches.prepareTable(teams, adjSettings);
            if (qf == "po")
            {
                prepTable.title = tr("ec.round.playoffs") + " " + leagueNames.getFullName(part);
            }
            else if (qf == "itoto")
            {
                prepTable.title = tr("ec.round.intertotoLast16");
            }
            else if (qf == "intertoto")
            {
                prepTable.title = tr("ec.round.intertotoFinal");
            }
            else
            {
                prepTable.title = std::format("{}{} {}", qf.back(), tr("ec.round.preliminarySuffix"), leagueNames.getFullName(part));
            }
            tables.push_back(prepTable);
            dd = std::max(dd, matches.lastDate().toInt());
        }

        for (const auto& group : groups)
        {
            auto filter = FilterInputList();
            filter.filters.push_back({ 0, part });
            filter.filters.push_back({ 1, group });
            const auto groupsPhase = FilterResults::readFromCsvData(data, filter);
            auto stand = ResultsToStandings::u2s(groupsPhase, wns_cl.scoring, sortRule);
            stand.wns_cl = wns_cl.getWns(part, group, groupsPhase);
            auto prepTable = stand.prepareTable(teams, adjSettings);
            if (group.find('2') == std::string::npos)
            {
                prepTable.title = std::format("{}, {} {}", leagueNames.getFullName(part), tr("ec.group.group"), group.back());
            }
            else
            {
                prepTable.title = std::format("{}, {} {}", tr("ec.round.secondRound"), tr("ec.group.pool"), group.back());
            }
            const auto matchesNL = groupsPhase.filterNL();
            const auto prepTable2 = matchesNL.prepareTable(teams, settings);
            tables.push_back(prepTable);
            auto remarks = getRemarks(part, group, extraU2s);
            if ( ! remarks.empty())
            {
                auto prepTable3 = TableContent();
                prepTable3.colWidths.push_back(4);
                auto ms = MultipleStrings();
                ms.addContent(remarks);
                prepTable3.body.push_back(ms);
                tables.push_back(prepTable3);
            }
            tables.push_back(prepTable2);
            dd = std::max(dd, groupsPhase.lastDate().toInt());
        }

        const auto xtras = getXtra(part, data).list();
        int rounds = 0;
        for (const auto& qf : xtras)
        {
            auto filter = FilterInputList();
            filter.filters.push_back({ 0, part });
            filter.filters.push_back({ 1, qf });
            auto matches = FilterResults::readFromCsvData(data, filter).filterNL();
            if (groups.empty()) matches.onlyKO = true;
            if ( ! matches.matches.empty())
            {
                auto prepTable = matches.prepareTable(teams, adjSettings);
                if (qf == "xr")
                {
                    prepTable.title = tr("ec.round.intermediate") + " " + leagueNames.getFullName(part);
                }
                else if (qf.starts_with("round"))
                {
                    prepTable.title = std::format("{}{} {}", qf.back(), tr("ec.round.roundSuffix"), leagueNames.getShortName(part));
                    rounds++;
                }
                else if (qf == "16f")
                {
                    if (groups.empty() && rounds == 1)
                    {
                        rounds++;
                        prepTable.title = tr("ec.round.secondRound") + " " + leagueNames.getShortName(part);
                    }
                    else
                    {
                        prepTable.title = tr("ec.round.last16Final") + " " + leagueNames.getFullName(part);
                    }
                }
                else
                {
                    prepTable.title = tr("ec.round.last8Final") + " " + leagueNames.getFullName(part);
                }
                tables.push_back(prepTable);
                dd = std::max(dd, matches.lastDate().toInt());
            }
        }

        auto table = Table(settings);
        return table.buildTable(tables);
    }

    bool FormatEc::hasFinal(const std::string& part, const CsvContent& csvData)
    {
        const auto lookFor = { "4f", "2f", "f" };
        for (const auto& line : csvData.body)
        {
            if (line.column[0] == part)
            {
                for (const auto round : lookFor)
                {
                    if (round == line.column[1]) return true;
                }
            }
        }
        return false;
    }

    MultipleStrings FormatEc::getInternalLinks(const std::vector<std::string>& ECparts, const CsvContent& csvData) const
    {
        auto out = MultipleStrings();
        bool isFirst = true;
        for (const auto& part : ECparts)
        {
            if (leagueNames.contains(part))
            {
                if (part != "supercup")
                {
                    auto link1 = " | <a href=\"#" + leagueNames.getLinkName(part) + "\">" + leagueNames.getFullName(part) + "</a>";
                    if (isFirst)
                    {
                        link1 = "<hr>" + link1;
                        isFirst = false;
                    }
                    out.addContent(link1);
                    if (hasFinal(part, csvData))
                    {
                        auto link2 = " | <a href=\"#" + leagueNames.getLinkName(part) + "_last8\">" + tr("ec.menu.final") + " " + leagueNames.getShortName(part) + "</a>";
                        out.addContent(link2);
                    }
                }
            }
        }
        out.data.back() += " | <hr>";
        return out;
    }

    void FormatEc::readSortRule(int& sortRule, const std::vector<std::vector<std::string>>& extraU2s)
    {
        for(const auto& row : extraU2s)
        {
            if (row[0] == "sort_rule")
            {
                sortRule = std::stoi(row[1]);
                break;
            }
        }
    }

    MultipleStrings FormatEc::getSeason(const Season& season) const
    {
        int dd = 0;
        return getSeason(season, dd);
    }

    MultipleStrings FormatEc::getSeason(const Season& season, int& dd) const
    {
        const auto file1 = sportDataFolder + "/europacup/europacup_" + season.toPartFilename() + ".csv";
        const auto csvData = CsvReader::readCsvFile(file1);

        WnsEc wns_cl;
        MultipleStrings summary;
        auto extraU2s = readExtras(season, wns_cl, summary);
        auto out = MultipleStrings();
        auto menuOut = menu.getMenu(season);

        int sortRule = 0;
        readSortRule(sortRule, extraU2s);

        std::string title;
        if (settings.lang == Language::Dutch)
        {
            title = tr("ec.page.title") + " " + season.toString();
            menuOut.data[0] = "<hr> " + tr("ec.menu.otherSeasons") + ": | " + menuOut.data[0];
        }
        else
        {
            title = tr("ec.page.title") + " " + season.toString();
            menuOut.data[0] = "<hr> " + tr("ec.menu.otherSeasons") + ": | " + menuOut.data[0];
        }

        out.addContent(menuOut);

        const auto ECparts = csvData.getParts().list();
        auto internalMenu = getInternalLinks(ECparts, csvData);
        out.addContent(internalMenu);

        if ( ! summary.data.empty())
        {
            if (settings.lang == Language::Dutch)
                out.addContent("<h2>" + tr("ec.summary.title") + " " + season.toString() + "</h2>");
            else
                out.addContent("<h2>" + tr("ec.summary.title") + " " + season.toString() + "</h2>");
            out.addContent(summary);
            out.addContent("<hr>");
        }

        for (const auto& part : ECparts)
        {
            if (part == "supercup")
            {
                auto sc = getSupercup(csvData, dd);
                out.addContent(sc);
            }
            else
            {
                out.addContent("<a name=\"" + leagueNames.getLinkName(part) + "\"/>");
                auto content = getFirstHalfYear(part, csvData, wns_cl, extraU2s, sortRule, dd);
                out.addContent(content);
                if (hasFinal(part, csvData))
                {
                    const auto r2f = RouteToFinalFactory::createEC(csvData, part);
                    auto prepTable = r2f.prepareTable(teams, settings);
                    prepTable[0].header.addContent(leagueNames.getFullName(part) + tr("ec.final.lastEightSuffix"));
                    auto table = Table(settings);
                    table.withBorder = false;
                    content = table.buildTable(prepTable);
                    out.addContent("<p><a name=\"" + leagueNames.getLinkName(part) + "_last8\"/>");
                    out.addContent(content);
                    dd = std::max(dd, r2f.lastDate().toInt());
                }
            }
            out.addContent("<p/>");
        }

        auto hb = HeadBottomInput(dd);
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.title, title);
        std::swap(hb.body, out);

        return HeadBottom::getPage(hb);
    }

}
