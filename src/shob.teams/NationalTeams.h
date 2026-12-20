#pragma once
#include <string>
#include <map>
#include "../shob.readers/CsvReader.h"
#include "../shob.html/Settings.h"

namespace shob::teams
{
    class NationalTeams
    {
    public:
        void InitFromFile(const std::string& filename, const html::Language& lang);
        std::string expand(const std::string& landcode) const;
        static std::string shortName(const std::string& land);
        bool contains(const std::string& landcode) const;
        std::map<std::string, std::string>::const_iterator find(const std::string& landcode) const
        {
            return countries.find(landcode);
        }
        std::map<std::string, std::string>::const_iterator end() const
        {
            return countries.end();
        }

        bool empty() const { return countries.empty(); }
    private:
        void Init(const readers::CsvContent& data, const html::Language& lang);
        std::map<std::string, std::string, std::less<>> countries;
    };
}
