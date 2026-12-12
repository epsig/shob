#include "FormatNlBuilder.h"

#include <algorithm>
#include <filesystem>

#include "../shob.general/Glob.h"
#include "TopMenu.h"

    namespace shob::pages
{
    namespace fs = std::filesystem;

    namespace
    {
        general::Translations loadTranslations(const std::string& dataFolder)
        {
            auto translations = general::Translations();
            const auto base = fs::path(dataFolder);
            const auto candidates = std::vector<fs::path>{
                base / "../translations",
                base / "../../translations",
                fs::path("../data/translations"),
                fs::path("data/translations")
            };

            for (const auto& candidate : candidates)
            {
                const auto folder = candidate.lexically_normal();
                const auto en = folder / "translations.en.xml";
                const auto nl = folder / "translations.nl.xml";
                if (fs::exists(en) && fs::exists(nl))
                {
                    translations.loadFile("en", en.string());
                    translations.loadFile("nl", nl.string());
                    break;
                }
            }

            return translations;
        }
    }

    // TODO move to string utils
    void replace_first(
        std::string& s,
        std::string const& toReplace,
        std::string const& replaceWith
    ) {
        std::size_t pos = s.find(toReplace);
        if (pos == std::string::npos) return;
        s.replace(pos, toReplace.length(), replaceWith);
    }

    bool FormatNlBuilder::cmpFunc(const std::string& a, const std::string& b)
    {
        const auto num1 = a.substr(11, 4);
        const auto num2 = b.substr(11, 4);
        return num1 < num2;
    }

    FormatNl FormatNlBuilder::build(const std::string& dataFolder, const html::Settings& settings)
    {
        auto extras = readers::CsvAllSeasonsReader();
        extras.init(dataFolder + "/eredivisie/eredivisie_u2s.csv");

        auto remarks = readers::CsvAllSeasonsReader();
        remarks.init(dataFolder + "/eredivisie/eredivisie_remarks.csv");

        auto archive = general::Glob::list(dataFolder + "/eredivisie", "eredivisie_[0-9].*csv");
        archive.erase(archive.begin()); // there is one more csv input file than html output
        std::sort(archive.begin(), archive.end(), cmpFunc);
        for (auto& row : archive)
        {
            replace_first(row, "eredivisie", "nl");
        }
        auto menu = TopMenu(archive, 'K');

        auto teams = teams::ClubTeams();
        auto file2 = dataFolder + "/clubs.csv";
        teams.InitFromFile(file2, teams::ClubsOrCountries::clubs);

        auto translations = loadTranslations(dataFolder);
        auto format = FormatNl(dataFolder, extras, remarks, menu, teams, settings, std::move(translations));
        return format;
    }
}
