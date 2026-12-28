#include "TestFormatUnOfficial.h"

#include <gtest/gtest.h>

#include "../shob.html/Settings.h"
#include "../shob.pages/FormatSemestersAndYearStandingsBuilder.h"
#include "../shob.pages/FormatHomeAndAwayStandingsBuilder.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    void TestFormatUnOfficial::testYearStanding2010()
    {
        const std::string dataMap = "../../data/sport/eredivisie/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_un_off = FormatSemestersAndYearStandingsBuilder().build(dataFolder, settings);
        const auto lines = fmt_un_off.getPages(2010);
        ASSERT_EQ(lines.data.size(), 99);
    }

    void TestFormatUnOfficial::testHomeAndAway2010()
    {
        const std::string dataMap = "../../data/sport/eredivisie/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_home_away = FormatHomeAndAwayStandingsBuilder::build(dataFolder, settings);
        const auto season = general::Season(2010);
        const bool exists = fmt_home_away.isValidSeason(season);
        ASSERT_TRUE(exists);
        const auto lines = fmt_home_away.getSeason(season);
        ASSERT_EQ(lines.data.size(), 97);
        EXPECT_GE(lines.findString("thuis 2010-2011"), 0);
        EXPECT_GE(lines.findString("uit 2010-2011"), 0);
        EXPECT_GE(lines.findString("uit + thuis 2010-2011"), 0);
        EXPECT_GE(lines.findString("<hr> Ga naar andere seizoenen: "), 0);
        EXPECT_GE(lines.findString("Uit- en thuis standen eredivisie"), 0);

        constexpr auto settingsUK = html::Settings(html::Language::English);
        const auto fmt_home_away_uk = FormatHomeAndAwayStandingsBuilder::build(dataFolder, settingsUK);
        const auto linesUK = fmt_home_away_uk.getSeason(season);
        EXPECT_GE(linesUK.findString("home 2010-2011"), 0);
        EXPECT_GE(linesUK.findString("away 2010-2011"), 0);
        EXPECT_GE(linesUK.findString("away + home 2010-2011"), 0);
        EXPECT_GE(linesUK.findString("<hr> Go to other seasons: "), 0);
        EXPECT_GE(linesUK.findString("Eredivisie home and away standings"), 0);
        EXPECT_LT(linesUK.findString("Ga naar andere seizoenen"), 0);
        EXPECT_LT(linesUK.findString("uit + thuis 2010-2011"), 0);
    }

    void TestFormatUnOfficial::testYearStandingTestData1()
    {
        const std::string dataMap = "../testdata/yearstandings1/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_un_off = FormatSemestersAndYearStandingsBuilder().build(dataFolder, settings);
        const auto last_year = fmt_un_off.getLastYear();
        EXPECT_EQ(last_year, 2014);
        const auto lines = fmt_un_off.getPages(2011);
        ASSERT_EQ(lines.data.size(), 89);
    }

    void TestFormatUnOfficial::testYearStandingTestData2()
    {
        const std::string dataMap = "../testdata/yearstandings2/";
        const std::string dataFolder = TestUtils::refFileWithPath(__FILE__, dataMap);
        constexpr auto settings = html::Settings();
        const auto fmt_un_off = FormatSemestersAndYearStandingsBuilder().build(dataFolder, settings);
        const auto last_year = fmt_un_off.getLastYear();
        EXPECT_EQ(last_year, 2013);
        const auto lines = fmt_un_off.getPages(2011);
        ASSERT_EQ(lines.data.size(), 88);
    }
}
