#include "FormatNL.h"
#include <array>
#include <filesystem>
#include <format>

#include "PageBlock.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.football/RouteToFinalFactory.h"
#include "../shob.pages/HeadBottom.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.html/Funcs.h"
#include "../shob.football/FilterResults.h"
#include "../shob.general/ShobException.h"
#include "../shob.general/CurrentDateTime.h"

namespace shob::pages
{
    namespace fs = std::filesystem;
    using namespace shob::general;

    std::string FormatNl::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    bool FormatNl::isValidSeason(const Season& season) const
    {
        std::string file_eredivisie = sportDataFolder + "/eredivisie/eredivisie_" + season.toPartFilename() + ".csv";
        std::string file_1e_divisie = sportDataFolder + "/eerste_divisie/eerste_divisie_" + season.toPartFilename() + ".csv";
        std::string file_beker      = sportDataFolder + "/beker/beker_" + season.toPartFilename() + ".csv";
        return fs::exists(file_eredivisie) || fs::exists(file_1e_divisie) || fs::exists(file_beker);
    }

    std::string FormatNl::getOutputFilename(const std::string& folder, const Season& season)
    {
        return std::format("{}/sport_voetbal_nl_{}.html", folder, season.toPartFilename());
    }

    Season FormatNl::getLastSeason() const
    {
        auto y = CurrentDateTime::getCurrentYear();
        auto s = Season(y);
        if (isValidSeason(s)) return s;
        auto s2 = Season(y - 1);
        if (isValidSeason(s2)) return s2;
        throw ShobException("Season not found for NL");
    }

    int FormatNl::get_dd() const
    {
        const auto last_season = getLastSeason();
        int dd = 0;
        getSeason(last_season, dd);
        return dd;
    }

    MultipleStrings FormatNl::getSeason(const Season& season) const
    {
        int dd = 19920101;
        return getSeason(season, dd);
    }

    MultipleStrings FormatNl::getSeason(const Season& season, int& dd) const
    {
        auto file1 = sportDataFolder + "/eredivisie/eredivisie_" + season.toPartFilename() + ".csv";
        auto competition = football::FootballCompetition();
        if (fs::exists(file1))
        {
            competition.readFromCsv(file1);
        }

        auto out = MultipleStrings();

        auto Table = html::Table(settings);

        // beker/supercup:
        const std::string bekerFilename = sportDataFolder + "/beker/beker_" + season.toPartFilename() + ".csv";
        readers::CsvContent dataBekerAndSupercup;
        if (fs::exists(bekerFilename))
        {
            dataBekerAndSupercup = readers::CsvReader::readCsvFile(bekerFilename);
        }

        const auto currentRemarks = remarks.getSeason(season);
        int scoring = 3;
        for (const auto& row : currentRemarks)
        {
            if (row[0] == "scoring")
            {
                scoring = std::stoi(row[1]);
            }
        }

        dd = std::max(dd, competition.lastDate().toInt());

        auto pageBlocks = std::array<PageBlock, 7>();
        pageBlocks[0] = getSupercup(dataBekerAndSupercup, season, dd);
        pageBlocks[1] = getKlassiekers(competition);
        pageBlocks[2] = getStandEredivisie(competition, scoring, season, currentRemarks);
        pageBlocks[3] = getBeker(dataBekerAndSupercup, dd);
        pageBlocks[4] = getToEuropacup(season);
        pageBlocks[5] = getEersteDivisie(season);
        pageBlocks[6] = getBothTopScorers(season);

        auto menuOut = menu.getMenu(season);
        menuOut.data[0] = "<hr> " + tr("nl.menu.otherSeasons") + ": | " + menuOut.data[0];
        menuOut.data.push_back("<hr>| ");
        for (const auto& block : pageBlocks)
        {
            if (!block.data.data.empty())
            {
                menuOut.addContent(" <a href=\"#" + block.linkName + "\">" + block.description + "</a> |");
            }
        }
        constexpr int firstYear = 1993;
        std::string links = "<hr><a href=\"sport_voetbal_nl_stats.html\">" + std::vformat(tr("nl.menu.eredivisieStats"), std::make_format_args(firstYear)) + "</a> | ";
        links += "<a href=\"sport_voetbal_nl_jaarstanden.html\">" + std::vformat(tr("nl.menu.yearStandings"), std::make_format_args(firstYear)) + "</a> | ";
        links += "<a href=\"sport_voetbal_nl_uit_thuis.html\">" + std::vformat(tr("nl.menu.homeAwayStandings"), std::make_format_args(firstYear)) + "</a> <hr>";
        menuOut.data.push_back(links);
        out.addContent(menuOut);

        for (auto& block : pageBlocks)
        {
            if (!block.data.data.empty())
            {
                out.addContent(block.data);
            }
        }

        auto hb = HeadBottomInput(dd);
        hb.title = tr("nl.page.title") + " " + season.toString();
        hb.lang = settings.lang;
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, out);

        return HeadBottom::getPage(hb);
    }

    PageBlock FormatNl::getSupercup(const readers::CsvContent& dataBekerAndSupercup, const Season& season, int& dd) const
    {
        PageBlock retval;
        if (dataBekerAndSupercup.body.empty()) return retval;

        auto Table = html::Table(settings);
        auto filter = football::FilterInputList();
        const std::string part = "supercup";
        filter.filters.push_back({ 0, part });
        const auto matches = football::FilterResults::readFromCsvData(dataBekerAndSupercup, filter);
        if (!matches.matches.empty())
        {
            auto prepTable = matches.prepareTable(teams, settings, translations);
            prepTable.title = std::format("{} {}", tr("nl.supercup.title"), season.getFirstYear());
            Table.id = "JC";
            retval.data = Table.buildTable(prepTable);
            retval.linkName = "JC";
            retval.description = tr("nl.block.supercup");
            dd = std::max(dd, matches.lastDate().toInt());
        }
        return retval;
    }

    PageBlock FormatNl::getKlassiekers(const football::FootballCompetition& competition) const
    {
        PageBlock retval;
        const std::set<std::string> toppers = { "ajx", "fyn", "psv" };
        const auto filtered = competition.filter(toppers);
        if ( ! filtered.matches.empty())
        {
            auto Table = html::Table(settings);
            Table.id = "klassiekers";
            auto prepTable = filtered.prepareTable(teams, settings, translations);
            prepTable.title = tr("nl.block.classics");
            auto content = Table.buildTable(prepTable);
            retval.data.addContent("<p> </p>");
            retval.data.addContent(content);
            retval.linkName = "klassiekers";
            retval.description = tr("nl.block.classics");
        }
        return retval;
    }

    PageBlock FormatNl::getStandEredivisie(const football::FootballCompetition& competition, int scoring, const Season& season,
        const std::vector<std::vector<std::string>>& remarks_this_season) const
    {
        PageBlock retval;
        auto Table = html::Table(settings);
        Table.id = "eredivisie";

        std::string title = tr("nl.competition.eredivisie");
        for (const auto& row : remarks_this_season)
        {
            if (row[0] == "title")
            {
                title = html::Funcs::acronym("Eredivisie", row[1]);
            }
        }

        auto table = football::ResultsToStandings::u2s(competition, scoring);

        table.addExtras(extras, season);

        auto prepTable = table.prepareTable(teams, settings, translations);
        if (table.isFinished())
        {
            prepTable.title = std::format("{} {} {}", tr("nl.standings.title"), title, season.toString());
        }
        else
        {
            const auto date = competition.lastDate().toString();
            prepTable.title = std::format("{} {} ({} {})", tr("nl.standings.title"), title, tr("nl.standings.asOf"), date);
        }

        auto content = Table.buildTable(prepTable);
        retval.data.addContent("<p> </p>");
        retval.data.addContent(content);

        auto opms = MultipleStrings();
        const std::string key = (settings.lang == html::Language::Dutch ? "opm":  "remark");
        for (const auto& row: remarks_this_season)
        {
            if (row[0] == key) opms.addContent(row[1]);
        }
        if (!opms.data.empty())
        {
            retval.data.addContent("<p>");
            retval.data.addContent(opms);
            retval.data.addContent("</p>");
        }

        retval.linkName = "eredivisie";
        retval.description = tr("nl.competition.eredivisie");
        return retval;
    }

    PageBlock FormatNl::getEersteDivisie(const Season& season) const
    {
        PageBlock retval;
        const auto filename = sportDataFolder + "/eerste_divisie/eerste_divisie_" + season.toPartFilename() + ".csv";
        if (fs::exists(filename))
        {
            auto remarks_1e_div = readers::CsvAllSeasonsReader();
            remarks_1e_div.init(sportDataFolder + "/eerste_divisie/eerste_divisie_remarks.csv");
            const auto currentRemarks = remarks_1e_div.getSeason(season);

            std::string title = tr("nl.competition.firstDivision");
            for (const auto& row : currentRemarks)
            {
                if (row[0] == "title")
                {
                    title = html::Funcs::acronym("Eerste Divisie", row[1]);
                }
            }

            auto standing_1e_div = football::Standings();
            standing_1e_div.initFromFile(filename);

            auto prepTable = standing_1e_div.prepareTable(teams, settings, translations);
            prepTable.title = std::format("Stand {}", title);

            auto Table = html::Table(settings);
            Table.id = "1ste_div";
            auto content = Table.buildTable(prepTable);

            retval.data.addContent("<p> </p>");
            retval.data.addContent(content);
            retval.linkName = "1ste_div";
            retval.description = tr("nl.competition.firstDivision");
        }
        return retval;
    }

    PageBlock FormatNl::getBothTopScorers(const Season& season) const
    {
        PageBlock retval;
        const auto file_tp_eredivisie = sportDataFolder + "/eredivisie/topscorers_eredivisie.csv";
        const auto file_tp_eerste_divisie = sportDataFolder + "/eerste_divisie/topscorers_eerste_divisie.csv";
        if (fs::exists(file_tp_eredivisie) || fs::exists(file_tp_eerste_divisie))
        {
            auto players = teams::Footballers();
            const std::string filename = sportDataFolder + "/voetballers.csv";
            players.initFromFile(filename);

            auto tpL = getTopScorers(file_tp_eredivisie, tr("nl.competition.eredivisie"), season, players);
            auto tpR = getTopScorers(file_tp_eerste_divisie, tr("nl.competition.firstDivision"), season, players);
            if (tpL.data.empty() && tpR.data.empty())
            {
                return retval;
            }
            retval.data.addContent("<p id=\"topscorers\"> </p>");
            if (tpL.data.empty()|| tpR.data.empty())
            {
                retval.data.addContent(tpL);
                retval.data.addContent(tpR);
            }
            else
            {
                retval.data.addContent(R"(<div class="row"><div class="column">)");
                retval.data.addContent(tpL);
                retval.data.addContent("</div>");
                retval.data.addContent(R"(<div class="column">)");
                retval.data.addContent(tpR);
                retval.data.addContent("</div> </div>");
            }
            retval.description = tr("nl.block.topscorers");
            retval.linkName = "topscorers";
        }
        return retval;
    }

    MultipleStrings FormatNl::getTopScorers(const std::string& file, const std::string& name_competition, const Season& season,
        const teams::Footballers& players) const
    {
        auto allTp = readers::CsvAllSeasonsReader();
        allTp.init(file);

        auto tp = football::Topscorers(allTp);
        tp.initFromFile(season);
        if (tp.getSizeList() > 0)
        {
            auto table = tp.prepareTable(teams, players, settings, translations);
            table.title = "Topscorers " + name_competition;
            auto Table = html::Table(settings);
            auto out = Table.buildTable(table);
            return out;
        }
        else
        {
            return {};
        }
    }

    PageBlock FormatNl::getBeker(const readers::CsvContent& dataBekerAndSupercup, int& dd) const
    {
        PageBlock retval;
        auto Table = html::Table(settings);
        Table.withBorder = false;
        if (!dataBekerAndSupercup.body.empty())
        {
            const auto r2f = football::RouteToFinalFactory::create(dataBekerAndSupercup);
            if (!r2f.empty())
            {
                auto prepTable = r2f.prepareTable(teams, settings, translations);
                prepTable[0].header.addContent(tr("nl.cup.last16Title"));
                auto content = Table.buildTable(prepTable);
                retval.data.addContent("<p id=\"beker\"> </p>");
                retval.data.addContent(content);
                retval.linkName = "beker";
                retval.description = tr("nl.block.cupTournament");
                dd = std::max(dd, r2f.lastDate().toInt());
            }
        }
        return retval;
    }

    PageBlock FormatNl::getToEuropacup(const Season& season) const
    {
        PageBlock retval;
        const auto extraU2s = extras.getSeason(season);
        if (extraU2s.size() == 1) return retval;

        auto mapEcClubs = std::map<std::string, std::vector<std::string>, std::less<>>();
        const std::vector<std::string> tournements = { "CL", "vCL", "EL", "vEL", "vCF", "UEFA", "EC2" };

        for (const auto& row : extraU2s)
        {
            auto splittedTeams = readers::CsvReader::split(row[0], ";").column;
            auto splittedBatches = readers::CsvReader::split(row[1], ";").column;

            for (const auto& t : tournements)
            {
                for (const auto& b : splittedBatches)
                {
                    if (b == t)
                    {
                        auto it = mapEcClubs.find(t);
                        if (it == mapEcClubs.end())
                        {
                            const auto result = mapEcClubs.insert({ t, {} });
                            it = result.first;
                        }
                        for (const auto& team : splittedTeams)
                        {
                            it->second.push_back(team);
                        }
                    }
                }
            }
        }

        retval.data.addContent(std::format("<h2 id=\"ec\"> {} </h2>", tr("nl.europaCup.qualifiedTitle")));
        retval.linkName = "ec";
        retval.description = tr("nl.europaCup.link");
        const auto tournamentKeys = std::array<std::string, 7>{ "nl.europaCup.championsLeague", "nl.europaCup.championsLeagueQualifying",
            "nl.europaCup.europaLeague", "nl.europaCup.europaLeagueQualifying", "nl.europaCup.conferenceLeagueQualifying",
            "nl.europaCup.uefaCup", "nl.europaCup.cupWinnersCup" };
        for (size_t i = 0; i < tournements.size(); i++)
        {
            const auto& t = tournements[i];
            const auto f = tr(tournamentKeys[i]);
            if (mapEcClubs.contains(t))
            {
                std::string clubs;
                for (const auto& c : mapEcClubs.at(t))
                {
                    if (!clubs.empty()) clubs += ", ";
                    clubs += teams.expand(c);
                }
                retval.data.addContent(f + ": " + clubs + "<br/>");
            }
        }
        return retval;
    }

}
