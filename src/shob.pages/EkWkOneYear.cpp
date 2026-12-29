#include "EkWkOneYear.h"

#include <format>

#include "../shob.general/MathSupport.h"
#include "../shob.football/Topscorers.h"
#include "../shob.general/StringUtils.h"

namespace shob::pages
{
    using namespace shob::general;

    EkWkOneYear::EkWkOneYear(const EkWkDate ekwk, const html::Settings settings, const teams::ClubTeams& teams,
        const readers::CsvAllSeasonsReader& top_scorers, const teams::Footballers& players,
        const std::vector<std::vector<std::string>>& current_remarks,
        football::RouteToFinal r2f, groupList groups, football::FootballCompetition round2, readers::XmlReader reader,
        general::Translations translations)
        : ekwk(ekwk), settings(settings), teams(teams), top_scorers(top_scorers), players(players), current_remarks(current_remarks),
        r2f(std::move(r2f)), groups(std::move(groups)), round2(std::move(round2)), reader(std::move(reader)),
        translations(std::move(translations))
    {
    }

    std::string EkWkOneYear::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    std::vector<PageBlock> EkWkOneYear::getAllPageBlocks(int& dd)
    {
        auto pageBlocks = std::vector<PageBlock>(6);
        pageBlocks[0] = getSummary();
        pageBlocks[1] = getLast16(dd);
        pageBlocks[2] = getRound2(dd);
        pageBlocks[3] = getGroupResults(dd);
        pageBlocks[4] = getStats();
        pageBlocks[5] = getTopscorers();
        if (reader.isReady())
        {
            pageBlocks.push_back(printExtras());
        }
        return pageBlocks;
    }

    PageBlock EkWkOneYear::getSummary()
    {
        auto key = "summary_" + settings.langCode();
        auto lines = MultipleStrings();
        for (const auto& row : current_remarks)
        {
            if (row[0] == key)
            {
                lines.addContent(row[1]);
            }
        }
        
        auto ret_val = PageBlock();
        if (!lines.data.empty())
        {
            ret_val.data.addContent("<p id=\"summary\"> </p>");
            ret_val.data.addContent("<h2> " + tr("ekwk.summary.title") + " </h2>");
            ret_val.data.addContent(lines);
            ret_val.data.addContent("<hr>");
            ret_val.linkName = "summary";
            ret_val.description = tr("ekwk.summary.description");
        }
        return ret_val;
    }

    PageBlock EkWkOneYear::getRound2(int& dd) const
    {
        PageBlock ret_val;

        auto prepTable = round2.prepareTable(teams, settings, translations);
        prepTable.title = tr("ekwk.round.intermediate");
        dd = std::max(dd, round2.lastDate().toInt());

        auto Table = html::Table(settings);
        auto content = Table.buildTable(prepTable);
        ret_val.data.addContent(content);
        ret_val.linkName = "round2";
        ret_val.description = tr("ekwk.round.intermediateLower");
        return ret_val;
    }

    PageBlock EkWkOneYear::getLast16(int& dd) const
    {
        PageBlock return_value;
        auto Table = html::Table(settings);
        Table.withBorder = false;
        if (!r2f.empty())
        {
            auto prepTable = r2f.prepareTable(teams, settings, translations);
            const std::string title = r2f.has_round("last16") ? tr("ekwk.round.title.last16") : tr("ekwk.round.title.last8");
            prepTable[0].header.addContent(title);
            auto content = Table.buildTable(prepTable);
            return_value.data.addContent("<p id=\"r2f\"> </p>");
            return_value.data.addContent(content);
            return_value.linkName = "r2f";
            return_value.description = title;
            dd = std::max(dd, r2f.lastDate().toInt());
        }
        return return_value;
    }

    PageBlock EkWkOneYear::getGroupResults(int& dd) const
    {
        auto tables = std::vector<html::TableContent>();

        for (const auto& g : groups.data)
        {
            auto group = g.name;
            auto prepTable = g.standings.prepareTable(teams, settings, translations);
            prepTable.title = std::format("{} {}", tr("ekwk.group"), group.back());
            const auto prepTable2 = g.matches.prepareTable(teams, settings, translations);
            tables.push_back(prepTable);
            tables.push_back(prepTable2);
            dd = std::max(dd, g.matches.lastDate().toInt());
        }

        auto Table = html::Table(settings);
        auto ret_val = PageBlock();
        if (!groups.data.empty())
        {
            ret_val.data.addContent("<p id=\"groepsfase\"> </p>");
        }

        MultipleStrings content;
        for (size_t i = 0; i < tables.size() / 4; i++)
        {
            auto left = Table.buildTable({ tables[4 * i] , tables[4 * i + 1] });
            auto right = Table.buildTable({ tables[4 * i + 2] , tables[4 * i + 3] });
            auto combined = html::Table::tableOfTwoTables(left, right);
            content.addContent(combined);
        }
        if (tables.size() % 4 != 0)
        {
            auto last = Table.buildTable({ tables[tables.size() - 2], tables.back() });
            content.addContent(last);
        }

        ret_val.data.addContent(content);
        ret_val.linkName = "groepsfase";
        ret_val.description = tr("ekwk.block.groupMatches");
        return ret_val;
    }

    PageBlock EkWkOneYear::getStats() const
    {
        auto ret_val = PageBlock();

        auto all_matches = r2f.getAllMatches();
        for (const auto& group : groups.data)
        {
            for (auto& m : group.matches.matches)
            {
                all_matches.matches.push_back(m);
            }
        }
        for (const auto& m : round2.matches)
        {
            all_matches.matches.push_back(m);
        }

        const auto [total, matches] = all_matches.getStatsSpectators();

        ret_val.data.addContent(std::format("<h2 id=\"stats\"> {} </h2>", tr("ekwk.stats.title")));

        const auto results = all_matches.getStrikingResults();
        auto lines = table3_to_html(results);
        ret_val.data.addContent(lines);

        if (matches > 0)
        {
            const auto mean = MathSupport::divide(total, matches);
            const auto spectators = std::format("<p> {} {} {}: {:.2f} {} {}; {} = {:.0f} {}.</p>",
                tr("ekwk.stats.after"), matches, tr("ekwk.stats.matches"), 1e-6 * static_cast<double>(total),
                tr("ekwk.stats.million"), tr("ekwk.stats.spectators"), tr("ekwk.stats.average"),
                1e-3 * mean, tr("ekwk.stats.thousand"));
            ret_val.data.addContent(spectators);
        }

        ret_val.linkName = "stats";
        ret_val.description = tr("ekwk.stats.titleLower");

        return ret_val;
    }

    void EkWkOneYear::getFieldsTable3(const std::vector<football::FootballMatch>& matches, std::string& matchNames, std::string& results) const
    {   // copied from getFieldsTable3 in FormatStatsEredivisie
        // TODO avoid duplication
        const std::string sp = "&nbsp;";

        for (size_t i = 0; i < matches.size(); i++)
        {
            if (i > 0)
            {
                matchNames += "<br/>";
                results += "<br/>";
            }
            matchNames += sp + matches[i].matchName(teams) + sp;
            results += sp + matches[i].result + sp;
        }
    }

    MultipleStrings EkWkOneYear::table3_to_html(const football::strikingResults& data) const
    {   // based on table3_to_html in FormatStatsEredivisie
        html::TableContent content1;

        content1.header.data = { tr("ekwk.stats.biggestVictory"), tr("ekwk.stats.mostGoalsPerTeam"),
            tr("ekwk.stats.mostGoalsPerMatch") };

        content1.colWidths = { 2, 2, 2 };

        html::TableContent content;
        content.header.data = {};

        MultipleStrings body;
        body.data = std::vector<std::string>(6);
        getFieldsTable3(data.biggestVictory, body.data[0], body.data[1]);
        getFieldsTable3(data.mostGoalsPerTeam, body.data[2], body.data[3]);
        getFieldsTable3(data.mostGoalsPerMatch, body.data[4], body.data[5]);
        content.body.push_back(body);

        auto Table = html::Table(settings);
        auto return_value = MultipleStrings();
        auto table = Table.buildTable({ content1, content });
        return_value.addContent(table);
        return return_value;
    }

    PageBlock EkWkOneYear::getTopscorers() const
    {
        auto return_value = PageBlock();
        auto tp = football::Topscorers(top_scorers);
        tp.initFromFile(ekwk.shortNameWithYear());
        if (tp.getSizeList() > 0)
        {
            auto table = tp.prepareTable(teams, players, settings, translations);
            table.title = tr("ekwk.topscorers.title");
            auto Table = html::Table(settings);
            auto out = Table.buildTable(table);
            return_value.data.addContent("<p id=\"topscorers\"> </p>");
            return_value.data.addContent(out);
            return_value.description = tr("ekwk.topscorers.titleLower");
            return_value.linkName = "topscorers";
        }
        return return_value;
    }

    MultipleStrings EkWkOneYear::getExtraForOneMatch(const groupData& g, const football::linkInfo& link, const std::string& ko_phase)
    {
        auto return_value = MultipleStrings();

        return_value.addContent("<p id=\"" + link.link_name + "\">");
        std::string base_path;
        if (ko_phase.empty())
        {
            return_value.addContent(std::format("{} {}: {}<br>", tr("ekwk.group"), g.name.back(), link.match_name));
            base_path = "games.group_phase." + g.long_name + "." + link.link_name;
        }
        else
        {
            const auto phaseKey = "ekwk.round." + ko_phase;
            const auto translatedPhase = tr(phaseKey);
            const auto phase = translatedPhase == phaseKey ? ko_phase : translatedPhase;
            return_value.addContent(std::format("{}: {}<br>", phase, link.match_name));
            base_path = "games.ko." + ko_phase + "." + link.link_name;
        }
        std::string path = base_path + ".stats.stadium";
        auto stadium = reader.loadSingleValue(path);

        path = base_path + ".stats.arbiter";
        auto arbiter = reader.loadSingleValue(path);

        path = base_path + ".stats.spectators";
        auto spectators = reader.loadSingleValue(path);

        if (!stadium.empty() && !spectators.empty())
        {
            stadium = StringUtils::trim(stadium, " ");
            stadium = tr(stadium);
            spectators = StringUtils::trim(spectators, " ");
            return_value.addContent(std::format("{} {} {} {} {}. <br>", tr("ekwk.extra.playedAt"), stadium,
                tr("ekwk.extra.for"), spectators, tr("ekwk.extra.spectators")));
        }
        if (!arbiter.empty())
        {
            arbiter = StringUtils::trim(arbiter, " ");
            return_value.addContent(std::format("{}: {}. <br>", tr("ekwk.extra.referee"), arbiter));
        }

        path = base_path + ".stats.chronological";
        const auto games = reader.loadPairs(path, "min");
        MultipleStrings red_cards;
        for (const auto& [time, remark] : games)
        {
            const auto trimmed = StringUtils::trim(remark, " ");
            auto splitted = readers::CsvReader::split(trimmed, " ");
            if (trimmed.starts_with("Rood"))
            {
                splitted.column[0] = tr("ekwk.extra.red2");
                std::string line = time + "'";
                for (size_t i = 1; i < splitted.column.size(); i++)
                {
                    line += " " + players.expand(splitted.column[i]);
                }
                line += "<br>";
                red_cards.addContent(line);
            }
            else
            {
                if (splitted.column.size() == 2)
                {
                    auto expanded = players.expand(splitted.column[1]);
                    return_value.addContent(std::format("{}' {} {}<br>", time, splitted.column[0], expanded));
                }
                else if (splitted.column.back() == "(ed)")
                {
                    std::string scorer;
                    for (size_t i = 1; i + 1 < splitted.column.size(); ++i)
                    {
                        if (i > 1)
                        {
                            scorer += " ";
                        }
                        scorer += splitted.column[i];
                    }
                    auto expanded = players.expand(scorer);
                    auto owngoal = tr("ekwk.extra.ownGoal");
                    return_value.addContent(std::format("{}' {} {} ({}) <br>", time, splitted.column[0], expanded, owngoal));
                }
                else if (splitted.column.back() == "(p)")
                {
                    auto expanded = players.expand(splitted.column[1]);
                    return_value.addContent(std::format("{}' {} {} (p) <br>", time, splitted.column[0], expanded));
                }
                else
                {
                    return_value.addContent(std::format("{}'{}<br>", time, remark));
                }
            }
        }

        if ( ! red_cards.data.empty())
        {
            return_value.addContent(std::format("<font color=\"red\">{}:</font> <br>", tr("ekwk.extra.red")));
            return_value.addContent(red_cards);
        }

        path = base_path + ".stats.wns_short";
        const auto wns_short = reader.loadSingleValue(path);
        if ( !wns_short.empty())
        {
            return_value.addContent(tr("ekwk.extra.penaltyShootout") + ":" + wns_short);
        }

        return_value.addContent("</p>");
        return return_value;
    }

    PageBlock EkWkOneYear::printExtras()
    {
        auto sub_blocks = std::vector<MultipleStrings>();
        for (const auto& g : groups.data)
        {
            auto links = g.matches.getLinks(teams);
            for (const auto& link : links)
            {
                sub_blocks.push_back(getExtraForOneMatch(g, link, ""));
            }
        }

        const auto links2 = round2.getLinks(teams);
        for (const auto& link : links2)
        {
            sub_blocks.push_back(getExtraForOneMatch(groupData(), link, "last32"));
        }

        const auto m = r2f.getAllMatches();
        const auto links = m.getLinks(teams);
        for (const auto& link : links)
        {
            sub_blocks.push_back(getExtraForOneMatch(groupData(), link, link.ko_phase));
        }

        if (sub_blocks.empty()) return {};

        auto retval = PageBlock();
        retval.description = tr("ekwk.block.details");
        retval.linkName = "details";
        retval.data.addContent(std::format("<h2 id=\"details\"> {} </h2> <hr>", tr("ekwk.block.detailsTitle")));
        for (auto& subBlock : sub_blocks)
        {
            retval.data.addContent(subBlock);
            retval.data.addContent("<hr>");
        }

        return retval;
    }

}
