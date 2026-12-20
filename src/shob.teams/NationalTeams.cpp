#include "NationalTeams.h"
#include "../shob.readers/CsvReader.h"

namespace shob::teams
{
    void NationalTeams::InitFromFile(const std::string& filename, const html::Language& lang)
    {
        using namespace shob::readers;

        auto data = CsvReader::readCsvFile(filename);
        Init(data, lang);
    }

    std::string NationalTeams::expand(const std::string& landcode) const
    {
        return countries.at(landcode);
    }

    void NationalTeams::Init(const readers::CsvContent& data, const html::Language& lang)
    {
        const int row_number = (lang == html::Language::Dutch ? 2 : 3);
        for (const auto& row : data.body)
        {
            countries.insert({ row.column[0], row.column[row_number] });
        }
    }

    bool NationalTeams::contains(const std::string& landcode) const
    {
        return countries.contains(landcode);
    }

    std::string NationalTeams::shortName(const std::string& land)
    {
        auto shortName = land;
        if (land == "G1") shortName = "ENG";
        else if (land == "G2") shortName = "SCT";
        else if (land == "G3") shortName = "WLS";
        else if (land == "G4") shortName = "ULS";
        return shortName;
    }

}
