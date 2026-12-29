#include "TestTopscorers.h"

#include <gtest/gtest.h>

#include "../shob.test.utils/TestUtils.h"
#include "../shob.football/Topscorers.h"
#include "../shob.teams/ClubTeams.h"
#include "../shob.readers/CsvAllSeasonsReader.h"

namespace shob::football::test
{
    using namespace readers::test;

    const std::string eredivisie = "../../data/sport/eredivisie/topscorers_eredivisie.csv";
    const std::string filename = TestUtils::refFileWithPath(__FILE__, eredivisie);
    const std::string clubs = "../../data/sport/clubs.csv";
    const std::string voetballers = "../../data/sport/voetballers.csv";

    void TestTopscorers::test1()
    {
        auto allTp = readers::CsvAllSeasonsReader();
        allTp.init(filename);

        auto tp = Topscorers(allTp);
        tp.initFromFile(general::Season(2019));

        auto players = teams::Footballers();
        const std::string filename3 = TestUtils::refFileWithPath(__FILE__, voetballers);
        players.initFromFile(filename3);

        auto settings = html::Settings();
        auto reader = teams::ClubTeams();
        const std::string filename2 = TestUtils::refFileWithPath(__FILE__, clubs);

        reader.InitFromFile(filename2, teams::ClubsOrCountries::clubs, html::Language::Dutch);
        general::Translations translations;
        translations.loadFile("en", TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.en.xml"));
        translations.loadFile("nl", TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.nl.xml"));

        const auto table = tp.prepareTable(reader, players, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "positie", "naam (club)", "doelpunten" }), table.header.data);
        ASSERT_EQ(2, table.body.size());
        EXPECT_EQ("1", table.body[0].data[0]);
        EXPECT_EQ("15", table.body[0].data[2]);
        EXPECT_TRUE(table.body[0].data[1].starts_with("<b>"));
        EXPECT_EQ("1", table.body[1].data[0]);
        EXPECT_EQ("15", table.body[1].data[2]);
        EXPECT_TRUE(table.body[1].data[1].starts_with("<b>"));

        settings.lang = html::Language::English;
        const auto englishTable = tp.prepareTable(reader, players, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "rank", "player (club)", "goals" }), englishTable.header.data);
        ASSERT_EQ(table.body.size(), englishTable.body.size());
        for (size_t i = 0; i < table.body.size(); ++i)
        {
            EXPECT_EQ(table.body[i].data, englishTable.body[i].data);
        }

        teams::ClubTeams countries;
        countries.InitFromFile(TestUtils::refFileWithPath(__FILE__, "../../data/sport/landcodes.csv"), teams::ClubsOrCountries::countries, html::Language::Dutch);
        readers::CsvAllSeasonsReader tournamentData;
        tournamentData.init(TestUtils::refFileWithPath(__FILE__, "../../data/sport/ekwk/topscorers_ekwk.csv"));
        Topscorers tournament(tournamentData);
        tournament.initFromFile("wk1998");
        const auto englishCountries = tournament.prepareTable(countries, players, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "rank", "player (country)", "goals" }), englishCountries.header.data);
        ASSERT_GE(englishCountries.body.size(), 2);
        EXPECT_EQ("1", englishCountries.body[0].data[0]);
        EXPECT_EQ("6", englishCountries.body[0].data[2]);
        EXPECT_TRUE(englishCountries.body[0].data[1].starts_with("<b>"));
        EXPECT_EQ("2", englishCountries.body[1].data[0]);
        EXPECT_EQ("5", englishCountries.body[1].data[2]);
        EXPECT_FALSE(englishCountries.body[1].data[1].starts_with("<b>"));
        settings.lang = html::Language::Dutch;
        const auto countryTable = tournament.prepareTable(countries, players, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "positie", "naam (land)", "doelpunten" }), countryTable.header.data);
        ASSERT_EQ(englishCountries.body.size(), countryTable.body.size());
        for (size_t i = 0; i < countryTable.body.size(); ++i)
        {
            EXPECT_EQ(englishCountries.body[i].data, countryTable.body[i].data);
        }
        EXPECT_TRUE(Topscorers(allTp).prepareTable(countries, players, settings, translations).body.empty());
    }
}
