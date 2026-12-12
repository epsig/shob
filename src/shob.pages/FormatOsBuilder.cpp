#include "FormatOsBuilder.h"
#include "../shob.general/Glob.h"
#include "../shob.general/UniqueStrings.h"
#include <algorithm>
#include <filesystem>

namespace shob::pages
{
    using namespace shob::readers;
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

    bool FormatOsBuilder::cmpFunc(const std::string& a, const std::string& b)
    {
        const auto num1 = a.substr(2, 4);
        const auto num2 = b.substr(2, 4);
        return num1 < num2;
    }

    TopMenu FormatOsBuilder::prepareTopMenu(const std::string& dataFolder)
    {
        auto archive = general::Glob::list(dataFolder, "OS_[0-9]{4}.csv");
        std::sort(archive.begin(), archive.end(), cmpFunc);

        auto filenames = general::UniqueStrings();
        for (const auto& name : archive)
        {
            const auto shortName = "sport_schaatsen_" + name.substr(0, 7);
            filenames.insert(shortName);
        }

        auto menu = TopMenu(filenames.list(), 'S');

        return menu;
    }

    FormatOs FormatOsBuilder::build(const std::string& folder, const html::Settings& settings)
    {
        auto remarks = CsvAllSeasonsReader();
        remarks.init(folder + "schaatsen_remarks.csv");

        const auto dames = CsvReader::readCsvFile(folder + "schaatsersD.csv");
        const auto heren = CsvReader::readCsvFile(folder + "schaatsersH.csv");

        auto national_teams = teams::NationalTeams();
        national_teams.InitFromFile(folder + "../landcodes.csv");

        auto menu = prepareTopMenu(folder);
        auto translations = loadTranslations(folder);

        auto os = FormatOs(folder, remarks, dames, heren, menu, national_teams, settings, std::move(translations));
        return os;
    }
}

