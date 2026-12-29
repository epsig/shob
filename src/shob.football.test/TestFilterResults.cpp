#include "TestFilterResults.h"

#include <gtest/gtest.h>

#include "../shob.football/FilterResults.h"
#include "../shob.test.utils/TestUtils.h"
#include "../shob.football/RouteToFinalFactory.h"
#include "../shob.general/DateFactory.h"

namespace shob::football::test
{
    using namespace shob::readers;
    using namespace shob::readers::test;

    namespace
    {
        general::Translations loadTranslations()
        {
            general::Translations translations;
            translations.loadFile("en", TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.en.xml"));
            translations.loadFile("nl", TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.nl.xml"));
            return translations;
        }
    }

    void TestFilterResults::testFilterWithRoute2Finale()
    {
        const std::string beker2425 = "../../data/sport/beker/beker_2024_2025.csv";
        const std::string filename = TestUtils::refFileWithPath(__FILE__, beker2425);

        const std::string clubs = "../../data/sport/clubs.csv";
        const std::string filename2 = TestUtils::refFileWithPath(__FILE__, clubs);
        auto reader = teams::ClubTeams();
        reader.InitFromFile(filename2, teams::ClubsOrCountries::clubs, html::Language::Dutch);

        const auto r2f = RouteToFinalFactory::create(filename);
        const auto prepTable = r2f.prepareTable(reader, html::Settings(), loadTranslations());

        EXPECT_EQ(16, prepTable[0].body.size());
        EXPECT_EQ(prepTable[0].body[8].data[3], "21 apr 2025 AZ - <b>Go Ahead Eagles</b> 1-1 n.s.") << "check bold for winner";
    }

    void TestFilterResults::testGetReturns()
    {
        const std::string beker0910 = "../../data/sport/beker/beker_2009_2010.csv";
        const std::string filename = TestUtils::refFileWithPath(__FILE__, beker0910);
        const auto data = CsvReader::readCsvFile(filename);

        auto filter = FilterInputList();
        filter.filters.push_back({ 0, "f" });
        const auto finale = FilterResults::readFromCsvData(data, filter);
        const auto coupledMatches = finale.getReturns();
        EXPECT_EQ(1, coupledMatches.couples.size());
    }

    void TestFilterResults::testFilterEuropacup()
    {
        const std::string ec2425 = "../../data/sport/europacup/europacup_2024_2025.csv";
        const std::string filename = TestUtils::refFileWithPath(__FILE__, ec2425);

        const std::string clubs = "../../data/sport/clubs.csv";
        const std::string filename2 = TestUtils::refFileWithPath(__FILE__, clubs);
        auto reader = teams::ClubTeams();
        reader.InitFromFile(filename2, teams::ClubsOrCountries::clubs, html::Language::Dutch);

        const auto data = CsvReader::readCsvFile(filename);
        const auto r2f = RouteToFinalFactory::createEC(data, "CL");
        const auto prepTable = r2f.prepareTable(reader, html::Settings(), loadTranslations());

        EXPECT_EQ(8, prepTable[0].body.size());
        EXPECT_EQ(prepTable[0].body[0].data[0], "8 apr 2025 Arsenal - Real Madrid 3-0<br>16 apr 2025 Real Madrid - Arsenal * 1-2")
            << "check star for winner and having two matches";
    }

    TEST(RouteToFinal, LocalizesBracketLabelsAndFinalRemark)
    {
        auto teams = teams::ClubTeams();
        teams.InitFromFile(TestUtils::refFileWithPath(__FILE__, "../../data/sport/clubs.csv"), teams::ClubsOrCountries::clubs, html::Language::Dutch);
        const auto translations = loadTranslations();
        const auto date = general::DateFactory::getDate("20250421");
        auto match = FootballMatch("ajx", "psv", date, "1-0", -1, StarEnum::homeWins, true);
        match.remark = "example";
        FootballCompetition final;
        final.matches.push_back(match);
        FootballCompetition bronze;
        bronze.matches.push_back(match);
        FootballCompetition last16;
        last16.matches = std::vector<FootballMatch>(8, match);
        const FootballCompetition empty;

        for (const bool withLast16 : { false, true })
        {
            const RouteToFinal route(final, empty, empty, withLast16 ? last16 : empty, bronze);
            for (const auto language : { html::Language::Dutch, html::Language::English })
            {
                html::Settings settings;
                settings.lang = language;
                const auto tables = route.prepareTable(teams, settings, translations);
                ASSERT_EQ(2, tables.size());
                const size_t labelRow = withLast16 ? 7 : 3;
                const size_t finalColumn = withLast16 ? 3 : 2;
                ASSERT_GT(tables[0].body.size(), labelRow);
                ASSERT_GT(tables[0].body[labelRow].data.size(), finalColumn);
                const bool dutch = language == html::Language::Dutch;
                EXPECT_EQ(dutch ? "<b>F I N A L E:</b>" : "<b>F I N A L:</b>", tables[0].body[labelRow].data[finalColumn]);
                EXPECT_EQ(dutch ? "<i>3e/4e plaats:</i>" : "<i>3rd/4th place:</i>", tables[0].body[labelRow].data[1]);
                ASSERT_EQ(1, tables[1].body.size());
                ASSERT_EQ(1, tables[1].body[0].data.size());
                if (dutch)
                {
                    EXPECT_GE(tables[1].body[0].findString("opm"), 0);
                }
                else
                {
                    EXPECT_GE(tables[1].body[0].findString("remark"), 0);
                }
                EXPECT_GE(tables[1].body[0].findString("example"), 0);
            }
        }

        final.matches[0].remark.clear();
        const RouteToFinal noRemark(final, empty, empty, empty);
        const auto tables = noRemark.prepareTable(teams, html::Settings(), translations);
        ASSERT_EQ(1, tables.size());
        ASSERT_EQ(3, tables[0].body[3].data.size());
        EXPECT_TRUE(tables[0].body[3].data[1].empty());
        EXPECT_EQ("<b>F I N A L E:</b>", tables[0].body[3].data[2]);
    }

}
