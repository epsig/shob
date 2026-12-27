#include "Topscorers.h"
#include <format>

namespace shob::football
{
    using namespace shob::general;

    void Topscorers::initFromFile(const Season& season)
    {
        auto data = reader.getSeason(season);

        initFromFile(data);
    }

    void Topscorers::initFromFile(const std::string& season)
    {
        auto data = reader.getSeason(season);

        initFromFile(data);
    }

    void Topscorers::initFromFile(const std::vector<std::vector<std::string>>& data)
    {
        for (size_t i = 1; i < data.size(); i++)
        {
            const auto& row = data[i];
            auto tp = Topscorer();
            tp.rank = std::stoi(row[0]);
            tp.name = row[1];
            tp.club = row[2];
            tp.goals = std::stoi(row[3]);
            list_tp.push_back(tp);
        }
    }

    html::TableContent Topscorers::prepareTable(const teams::ClubTeams& teams, const teams::Footballers& players,
        const html::Settings& settings, const general::Translations& translations) const
    {
        const auto tr = [&settings, &translations](const std::string& key)
        {
            return translations.translate(settings.langCode(), key);
        };
        auto table = html::TableContent();
        const auto playerKey = teams.getClubsOrCountries() == teams::ClubsOrCountries::countries
            ? "topscorers.header.playerCountry" : "topscorers.header.playerClub";
        table.header.data = { tr("topscorers.header.rank"), tr(playerKey), tr("topscorers.header.goals") };
        for (const auto& row : list_tp)
        {
            MultipleStrings data;
            auto team = teams.expand(row.club);
            auto name = players.expand(row.name);
            if (row.rank == 1)
            {
                name = "<b>" + name + "</b>";
            }
            else if (name == "9 others")
            {
                constexpr int numOthers = 9; // TODO: this should be read from the data, but for now we hardcode it
                name = std::vformat(tr("topscorers.others.name"), std::make_format_args(numOthers));
                team = tr("topscorers.others.team");
            }
            data.data = { std::to_string(row.rank), name + " (" + team + ")", std::to_string(row.goals) };
            table.body.push_back(data);
        }

        return table;
    }

    Numbers1 Topscorers::getNumbers1(const teams::ClubTeams& teams, const teams::Footballers& players) const
    {
        auto table = Numbers1();
        for (const auto& row : list_tp)
        {
            if (row.rank == 1)
            {
                const auto team = teams.expand(row.club);
                const auto name = players.expand(row.name);
                const auto nameWithClub = name + " (" + team + ")";
                table.ListNamesWithClubs.push_back(nameWithClub);
                table.goals = row.goals;
            }
        }
        return table;
    }

}

