#include <gtest/gtest.h>

#include "TestFormatNl.h"
#include "TestFormatEc.h"
#include "TestFormatEkWk.h"
#include "TestFormatEkWkQf.h"
#include "TestFormatOs.h"
#include "TestFormatUnOfficial.h"
#include "TestTopMenu.h"
#include "TestFormatStatsEredivisie.h"
#include "TestFormatBookmarks.h"
#include "TestFormatHomePage.h"
#include "TestFormatRest.h"

using namespace shob::pages::test;

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    //::testing::GTEST_FLAG(filter) = "IntegrationTest.testFormatNL";
    return RUN_ALL_TESTS();
}

TEST(IntegrationTest, testFormatNl)
{
    TestFormatNl::test1();
}

TEST(IntegrationTest, testFormatNlDate)
{
    TestFormatNl::test_last_dd();
}

TEST(IntegrationTest, testFormatEc_2024_2025)
{
    TestFormatEc::test_2024_2025();
}

TEST(IntegrationTest, testFormatEc_2023_2024)
{
    TestFormatEc::test_2023_2024();
}

TEST(IntegrationTest, testFormatEc_1994_1995)
{
    TestFormatEc::test_1994_1995();
}

TEST(IntegrationTest, testFormatEc_1994_1995_UK)
{
    TestFormatEc::test_1994_1995_UK();
}

TEST(IntegrationTest, test_2019_2020_UK)
{
    TestFormatEc::test_2019_2020_UK();
}

TEST(IntegrationTest, test_ec_last_dd)
{
    TestFormatEc::test_last_dd();
}

TEST(UnitTest, testTopMenuLeft)
{
    TestTopMenu::testLeft();
}

TEST(UnitTest, testTopMenuCenter)
{
    TestTopMenu::testCenter();
}

TEST(UnitTest, testTopMenuRight)
{
    TestTopMenu::testRight();
}

TEST(IntegrationTest, testWk2022)
{
    TestFormatEkWk::test_wk_2022();
}

TEST(IntegrationTest, testEkWkTranslations)
{
    TestFormatEkWk::test_translations();
}

TEST(IntegrationTest, testEkD2022)
{
    TestFormatEkWk::test_ekD_2022();
}

TEST(IntegrationTest, testEkQf2000)
{
    TestFormatEkWkQf::test_ek_2000();
}

TEST(IntegrationTest, testEkQf2024)
{
    TestFormatEkWkQf::test_ek_2024();
}

TEST(IntegrationTest, testEkQf2028)
{
    TestFormatEkWkQf::test_ek_2028();
}

TEST(IntegrationTest, testOsSchaatsen)
{
    TestFormatOs::testOs2002();
}

TEST(UnitTest, testOsPrintResultPoints)
{
    TestFormatOs::testPrintResultPoints();
}

TEST(UnitTest, testOsPrintWithColon)
{
    TestFormatOs::testPrintResultWithColon();
}

TEST(UnitTest, testOsPrintTwoRuns)
{
    TestFormatOs::testPrintResultWithTwoRuns();
}

TEST(UnitTest, testOsPrintHappyFlow)
{
    TestFormatOs::testPrintResultHappyFlow();
}

TEST(IntegrationTest, testHomeAndAway)
{
    TestFormatUnOfficial::testHomeAndAway2010();
}

TEST(IntegrationTest, testYearStandings)
{
    TestFormatUnOfficial::testYearStanding2010();
}

TEST(IntegrationTest, testYearStandingsExtra1)
{
    TestFormatUnOfficial::testYearStandingTestData1();
}

TEST(IntegrationTest, testYearStandingsExtra2)
{
    TestFormatUnOfficial::testYearStandingTestData2();
}

TEST(IntegrationTest, testStatsEredivisieCompact)
{
    TestFormatStatsEredivisie::test1();
}

TEST(IntegrationTest, testStatsEredivisieExtra)
{
    TestFormatStatsEredivisie::test2();
}

TEST(IntegrationTest, testStatsEredivisieCompactVirtualData)
{
    TestFormatStatsEredivisie::test3();
}

TEST(IntegrationTest, testStatsEredivisieCompactVirtualDataHalfSeason)
{
    TestFormatStatsEredivisie::test4();
}

TEST(IntegrationTest, testStatsEredivisieExtraVirtualDataHalfSeason)
{
    TestFormatStatsEredivisie::test5();
}

TEST(IntegrationTest, testStatsEredivisieMatchesPerSeasonTranslations)
{
    TestFormatStatsEredivisie::test_matches_per_season_translations();
}

TEST(UnitTest, test_sorting_all_time_topscorers)
{
    TestFormatStatsEredivisie::test_sorting_all_time_topscorers();
}

TEST(IntegrationTest, testBookmarks)
{
    TestFormatBookmarks::test_1();
}

TEST(IntegrationTest, testOwnSportLinks)
{
    TestFormatBookmarks::test_2();
}

TEST(IntegrationTest, testOverzicht)
{
    TestFormatBookmarks::test_3();
}

TEST(IntegrationTest, testHomePage)
{
    TestFormatHomePage::test_1();
}

TEST(UnitTest, testLettersPage)
{
    TestFormatRest::testLettersPage();
}

TEST(UnitTest, testLettersEntityRows)
{
    TestFormatRest::testLettersEntityRows();
}

TEST(UnitTest, testAsciiCodes)
{
    TestFormatRest::testAsciiCodes();
}
