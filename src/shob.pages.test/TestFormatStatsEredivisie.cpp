#include "TestFormatStatsEredivisie.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatStatsEredivisieBuilder.h"
#include "../shob.test.utils/TestUtils.h"
#include "../shob.html/Settings.h"

#include <algorithm>

namespace shob::pages::test
{
    using namespace readers::test;

    void TestFormatStatsEredivisie::test1()
    {
        const std::string dataMap = "../../data";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_stats_eredivisie = FormatStatsEredivisieBuilder::build(dataFolder, settings);
        const auto lines = fmt_stats_eredivisie.getStats(false);
        EXPECT_GE(lines.findString("Klaas-Jan Huntelaar"), 0);
        EXPECT_EQ(lines.findString("Marco van Basten"), -1);
    }

    void TestFormatStatsEredivisie::test2()
    {
        const std::string dataMap = "../../data";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_stats_eredivisie = FormatStatsEredivisieBuilder::build(dataFolder, settings);
        const auto lines = fmt_stats_eredivisie.getStats(true);
        EXPECT_GE(lines.findString("Marco van Basten"), 0);
    }

    void TestFormatStatsEredivisie::test3()
    {
        const std::string dataMap = "../testdata/yearstandings1/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_stats_eredivisie = FormatStatsEredivisieBuilder::build(dataFolder, settings);
        const auto lines = fmt_stats_eredivisie.getStats(false);
        EXPECT_EQ(lines.data.size(), 87);
    }

    void TestFormatStatsEredivisie::test4()
    {
        const std::string dataMap = "../testdata/yearstandings2/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_stats_eredivisie = FormatStatsEredivisieBuilder::build(dataFolder, settings);
        const auto lines = fmt_stats_eredivisie.getStats(false);
        EXPECT_EQ(lines.data.size(), 85);
    }

    void TestFormatStatsEredivisie::test5()
    {
        const std::string dataMap = "../testdata/yearstandings2/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_stats_eredivisie = FormatStatsEredivisieBuilder::build(dataFolder, settings);
        const auto lines = fmt_stats_eredivisie.getStats(true);
        EXPECT_EQ(lines.data.size(), 92);
    }

    void TestFormatStatsEredivisie::test_matches_per_season_translations()
    {
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, "../../data");
        auto settings = html::Settings();
        for (const auto language : { html::Language::Dutch, html::Language::English })
        {
            settings.lang = language;
            const auto formatter = FormatStatsEredivisieBuilder::build(dataFolder, settings);
            const auto compact = formatter.getStats(false);
            const auto extra = formatter.getStats(true);
            if (language == html::Language::Dutch)
            {
                EXPECT_GE(compact.findString("<p>seizoen 2019-2020 is over 232 wedstrijden; overige over 306.</p>"), 0);
                EXPECT_GE(extra.findString("<p>seizoen 2019-2020 is over 232 wedstrijden; seizoenen 1962-1963 t/m 1965-1966 over 240 wedstrijden en de overige seizoenen over 306 wedstrijden.</p>"), 0);
            }
            else
            {
                EXPECT_GE(compact.findString("<p>season 2019-2020 has 232 matches; other seasons have 306.</p>"), 0);
                EXPECT_GE(extra.findString("<p>season 2019-2020 has 232 matches; seasons 1962-1963 up to and including 1965-1966 have 240 matches and the other seasons have 306 matches.</p>"), 0);
            }
        }
    }

    /// <summary>
    /// check that tied number of goals falls back on season
    /// </summary>
    void TestFormatStatsEredivisie::test_sorting_all_time_topscorers()
    {
        auto list_top_scorers = std::vector<tpSummary>();
        list_top_scorers.push_back(tpSummary{ "2022", "Player A", 30 });
        list_top_scorers.push_back(tpSummary{ "2020", "Player B", 30 });
        list_top_scorers.push_back(tpSummary{ "2021", "Player C", 30 });
        std::ranges::sort(list_top_scorers, [](const tpSummary& val1, const tpSummary& val2) {return val1.compare(val2); });
        EXPECT_EQ(list_top_scorers[0].season, "2020");
        EXPECT_EQ(list_top_scorers[1].season, "2021");
        EXPECT_EQ(list_top_scorers[2].season, "2022");
    }
}

