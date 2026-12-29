#include "TestResultsToStandings.h"

#include <gtest/gtest.h>

#include "../shob.test.utils/TestUtils.h"
#include "../shob.football/ResultsToStandings.h"
#include "../shob.teams/ClubTeams.h"
#include "../shob.football/FilterInput.h"
#include "../shob.football/FilterResults.h"

namespace shob::football::test
{
    using namespace readers::test;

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

    const std::string eredivisie_2023_2024 = "../../data/sport/eredivisie/eredivisie_2023_2024.csv";
    const std::string eredivisie_2021_2022 = "../../data/sport/eredivisie/eredivisie_2021_2022.csv";
    const std::string u2s = "../../data/sport/eredivisie/eredivisie_u2s.csv";
    const std::string filename1 = TestUtils::refFileWithPath(__FILE__, eredivisie_2023_2024);
    const std::string filename2 = TestUtils::refFileWithPath(__FILE__, eredivisie_2021_2022);
    const std::string clubs = "../../data/sport/clubs.csv";

    void TestResultsToStandings::test1()
    {
        auto competition = FootballCompetition();

        competition.readFromCsv(filename1);

        auto table = ResultsToStandings::u2s(competition);

        EXPECT_EQ(table.list.size(), 18);
    }

    void TestResultsToStandings::test2()
    {
        const std::string filename2 = TestUtils::refFileWithPath(__FILE__, clubs);
        auto competition = FootballCompetition();

        competition.readFromCsv(filename1);

        auto table = ResultsToStandings::u2s(competition);

        auto settings = html::Settings();
        auto reader = teams::ClubTeams();
        reader.InitFromFile(filename2, teams::ClubsOrCountries::clubs, html::Language::Dutch);
        auto table2 = table.prepareTable(reader, settings, loadTranslations());

        EXPECT_EQ(table2.body.size(), 18);
        EXPECT_EQ(table2.body[16].data[0], "FC Volendam");
        EXPECT_EQ(table2.body[17].data[0], "Vitesse (-18)");
    }

    void TestResultsToStandings::test3()
    {
        const std::string filename2 = TestUtils::refFileWithPath(__FILE__, clubs);
        auto competition = FootballCompetition();
    
        competition.readFromCsv(filename1);
    
        auto table = ResultsToStandings::u2s(competition);
        auto extras = readers::CsvAllSeasonsReader();
        const std::string filename3 = TestUtils::refFileWithPath(__FILE__, u2s);
        extras.init(filename3);
        table.addExtras(extras, general::Season(2023));

        auto settings = html::Settings();
        auto reader = teams::ClubTeams();
        reader.InitFromFile(filename2, teams::ClubsOrCountries::clubs, html::Language::Dutch);
        auto table2 = table.prepareTable(reader, settings, loadTranslations());

        EXPECT_EQ(table2.body.size(), 18);
        EXPECT_EQ(table2.body[16].data[0], "FC Volendam (degr.)");
        EXPECT_EQ(table2.body[17].data[0], "Vitesse (-18; degr.)");
    }

    void TestResultsToStandings::testMutualResults()
    {
        // set up test:
        const auto file1 = TestUtils::refFileWithPath(__FILE__, "../../data/sport/europacup/europacup_1996_1997.csv");
        const auto csvData = readers::CsvReader::readCsvFile(file1);
        auto filter = FilterInputList();
        filter.filters.push_back({ 0, "CL" });
        filter.filters.push_back({ 1, "gA" });
        const auto CL_gA = FilterResults::readFromCsvData(csvData, filter);

        // standing with mutual results:
        const auto stand = ResultsToStandings::u2s(CL_gA, 3, 3);
        EXPECT_EQ(stand.list[0].team, "FRaux");
        EXPECT_EQ(stand.list[1].team, "NLajx");

        // standing without mutual results:
        const auto stand2 = ResultsToStandings::u2s(CL_gA, 3, 0);
        EXPECT_EQ(stand2.list[1].team, "FRaux");
        EXPECT_EQ(stand2.list[0].team, "NLajx");
    }

    void TestResultsToStandings::testSortOnResultsOpponents()
    {
        // set up test:
        const auto file1 = TestUtils::refFileWithPath(__FILE__, "../../data/sport/europacup/europacup_2024_2025.csv");
        const auto csvData = readers::CsvReader::readCsvFile(file1);
        auto filter = FilterInputList();
        filter.filters.push_back({ 0, "CF" });
        filter.filters.push_back({ 1, "gA" });
        const auto CF_gA = FilterResults::readFromCsvData(csvData, filter);

        // standing with sort method = 6:
        const auto stand = ResultsToStandings::u2s(CF_gA, 3, 6);
        EXPECT_EQ(stand.list[4].team, "SEdjg");
        EXPECT_EQ(stand.list[5].team, "CHlgn");
        EXPECT_EQ(stand.list[4].goals, 11);
        EXPECT_EQ(stand.list[5].goals, 11);
        EXPECT_EQ(stand.list[4].sumPointsOpponents, 50);
        EXPECT_EQ(stand.list[5].sumPointsOpponents, 48);
    }

    void TestResultsToStandings::testSortOnResultsOpponent2Matches()
    {
        // set up test:
        auto comp = FootballCompetition();
        const auto date = std::make_shared<general::ItDate>(20251001);
        const auto match1 = FootballMatch("A", "B", date, "1-0", 12345, "");
        const auto match2 = FootballMatch("C", "D", date, "1-0", 12345, "");
        comp.matches.push_back(match1);
        comp.matches.push_back(match2);

        // standing with sort method = 6:
        const auto stand = ResultsToStandings::u2s(comp, 3, 6);
        // A and C have the same points (3) and other comparing data; fall back on alphabetical
        // B and D have the same points (0) and other comparing data; fall back on alphabetical
        EXPECT_EQ(stand.list[0].team, "A");
        EXPECT_EQ(stand.list[1].team, "C");
        EXPECT_EQ(stand.list[2].team, "B");
        EXPECT_EQ(stand.list[3].team, "D");
        EXPECT_EQ(stand.list[0].sumPointsOpponents, 0);
        EXPECT_EQ(stand.list[1].sumPointsOpponents, 0);
        EXPECT_EQ(stand.list[2].sumPointsOpponents, 3);
        EXPECT_EQ(stand.list[3].sumPointsOpponents, 3);
    }

    void TestResultsToStandings::test_deterministic_sort()
    {
        auto competition = FootballCompetition();

        competition.readFromCsv(filename2);

        auto table = ResultsToStandings::u2s(competition);

        EXPECT_EQ(table.list.size(), 18);

        // 11th place has 36 points, 12th place has 36 points, and equal goal difference,
        // but 11th place has more goals scored than 12th place,
        // so 11th place is grn and 12th place is gae
        EXPECT_EQ(table.list[11].team, "grn");
        EXPECT_EQ(table.list[12].team, "gae");
    }

    void TestResultsToStandings::testZeroMatches()
    {
        auto competition = FootballCompetition();
        auto match = FootballMatch("A", "B", std::make_shared<general::ItDate>(20240101), "-", 12345, "");
        competition.matches.push_back(match);
        auto table = ResultsToStandings::u2s(competition);
        ASSERT_EQ(table.list.size(), 2);
        EXPECT_EQ(table.list[0].team, "A");
        EXPECT_EQ(table.list[1].team, "B");
        for (const auto& row : table.list)
        {
            EXPECT_EQ(row.totalGames, 0);
            EXPECT_EQ(row.points, 0);
            EXPECT_EQ(row.wins, 0);
            EXPECT_EQ(row.draws, 0);
            EXPECT_EQ(row.losses, 0);
            EXPECT_EQ(row.goals, 0);
            EXPECT_EQ(row.goalsAgainst, 0);
        }
    }

    TEST(ResultsToStandings, LocalizesHeadersBreakdownAndExtras)
    {
        const auto translations = loadTranslations();
        auto clubs = teams::ClubTeams();
        clubs.InitFromFile(TestUtils::refFileWithPath(__FILE__, "../../data/sport/clubs.csv"), teams::ClubsOrCountries::clubs, html::Language::Dutch);
        auto countries = teams::ClubTeams();
        countries.InitFromFile(TestUtils::refFileWithPath(__FILE__, "../../data/sport/landcodes.csv"), teams::ClubsOrCountries::countries, html::Language::Dutch);

        readers::CsvContent input;
        input.header.column = { "club_id", "matches", "points", "goals_scored", "goals_against", "wins", "draws", "losses", "remark" };
        input.body.push_back({ { "ajx", "3", "4", "3", "2", "1", "1", "1", "PDD" } });
        auto stand = Standings();
        stand.initFromData(input);

        html::Settings settings;
        auto table = stand.prepareTable(clubs, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "club", "wedstrijden", "punten", "doelsaldo" }), table.header.data);
        ASSERT_EQ(1, table.body.size());
        EXPECT_EQ("Ajax (NC;degr.)", table.body[0].data[0]);
        EXPECT_EQ("<acronym title=\"1 x w, 1 x g en 1 x v => 4 pnt\">4</acronym>", table.body[0].data[2]);

        settings.lang = html::Language::English;
        table = stand.prepareTable(clubs, settings, translations);
        EXPECT_EQ((std::vector<std::string>{ "club", "games", "points", "goal difference" }), table.header.data);
        EXPECT_EQ("Ajax (play-offs;relegated)", table.body[0].data[0]);
        EXPECT_EQ("<acronym title=\"1 wins, 1 draws and 1 losses => 4 points\">4</acronym>", table.body[0].data[2]);
        EXPECT_EQ("country", Standings().prepareTable(countries, settings, translations).header.data[0]);

        const std::vector<std::vector<std::string>> extras = {
            { "PDD", "NC;degr.", "play-offs;relegated" },
            { "PDP", "NC;prom.", "play-offs;promoted" },
            { "PD", "NC", "play-offs" },
            { "RP", "prom.", "promoted" },
            { "RD", "degr.", "relegated" },
            { "vEL", "voorr. EL", "Europa League qualifying" },
            { "vCL", "voorr. CL", "Champions League qualifying" },
            { "vCF", "voorr. CF", "Conference League qualifying" },
            { "EC2", "ECII", "Cup Winners' Cup" },
            { "NP", "prom.", "promoted" },
            { "ND", "degr.", "relegated" },
            { "custom note", "custom note", "custom note" }
        };
        for (const auto& extra : extras)
        {
            input.body[0].column.back() = extra[0];
            Standings withExtra;
            withExtra.initFromData(input);
            settings.lang = html::Language::Dutch;
            EXPECT_EQ("Ajax (" + extra[1] + ")", withExtra.prepareTable(clubs, settings, translations).body[0].data[0]);
            settings.lang = html::Language::English;
            EXPECT_EQ("Ajax (" + extra[2] + ")", withExtra.prepareTable(clubs, settings, translations).body[0].data[0]);
        }
    }

    TEST(ResultsToStandings, NationsLeagueHeadToHeadBeforeOverallGoals)
    {
        auto competition = FootballCompetition();
        competition.readFromCsv(TestUtils::refFileWithPath(__FILE__, "../../data/sport/nationsLeague/NL_2026_grpA2.csv"));
        ASSERT_GE(competition.matches.size(), 10);
        competition.matches.erase(competition.matches.begin() + 10, competition.matches.end());

        auto stand = ResultsToStandings::u2s(competition, 3, 9);
        ASSERT_EQ(stand.list.size(), 4);
        EXPECT_EQ(stand.list[0].team, "NL");
        EXPECT_EQ(stand.list[1].team, "GR");
        EXPECT_EQ(stand.list[2].team, "DE");
        EXPECT_EQ(stand.list[1].points, stand.list[2].points);
        EXPECT_LT(stand.list[1].goalDifference(), stand.list[2].goalDifference());

        auto teams = teams::ClubTeams();
        teams.InitFromFile(TestUtils::refFileWithPath(__FILE__, "../../data/sport/landcodes.csv"),
            teams::ClubsOrCountries::countries, html::Language::Dutch);
        stand.wns_cl = 8;
        const auto table = stand.prepareTable(teams, html::Settings(), loadTranslations());
        EXPECT_EQ(table.body[1].data[0], "Griekenland *");
        EXPECT_EQ(table.body[2].data[0], "Duitsland");
    }

    TEST(ResultsToStandings, NationsLeagueReappliesHeadToHeadToRemainingTie)
    {
        auto stand = Standings();
        for (const auto& team : {"A", "B", "C"})
        {
            auto row = standingsRow();
            row.team = team;
            row.points = 6;
            row.goals = team == std::string("A") ? 10 : 0;
            stand.list.push_back(row);
        }
        stand.sortNationsLeague({{"A", "B", 0, 1}, {"B", "C", 1, 2}, {"C", "A", 1, 2}});

        ASSERT_EQ(stand.list.size(), 3);
        EXPECT_EQ(stand.list[0].team, "C");
        EXPECT_EQ(stand.list[1].team, "B");
        EXPECT_EQ(stand.list[2].team, "A");
    }

    TEST(ResultsToStandings, NationsLeagueFallsBackToOverallResults)
    {
        auto stand = Standings();
        for (const auto& team : {"A", "B", "C"})
        {
            auto row = standingsRow();
            row.team = team;
            row.points = 3;
            row.goals = team == std::string("B") ? 2 : 1;
            stand.list.push_back(row);
        }
        stand.sortNationsLeague({{"A", "B", 1, 0}, {"B", "C", 1, 0}, {"C", "A", 1, 0}});

        ASSERT_EQ(stand.list.size(), 3);
        EXPECT_EQ(stand.list[0].team, "B");
        EXPECT_EQ(stand.list[1].team, "A");
        EXPECT_EQ(stand.list[2].team, "C");
    }
}
