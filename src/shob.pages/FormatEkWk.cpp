#include "FormatEkWk.h"
#include "HeadBottom.h"
#include "EkWkOneYear.h"
#include "EkWkOneYearBuilder.h"
#include <format>
#include <filesystem>

namespace shob::pages
{
    namespace fs = std::filesystem;
    using namespace shob::general;

    std::string FormatEkWk::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    bool FormatEkWk::isValidYear(const int year) const
    {
        const std::string ek_file = std::format("{}{}{}{}", data_sport_folder, "/ekwk/ek", year, ".csv");
        const std::string wk_file = std::format("{}{}{}{}", data_sport_folder, "/ekwk/wk", year, ".csv");
        return fs::exists(ek_file) || fs::exists(wk_file);
    }

    std::string FormatEkWk::getOutputFilename(const std::string& folder, const int year) const
    {
        constexpr auto fmt_out_file = "{}/sport_voetbal_{}_{}.html";

        switch (year % 4)
        {
        case 0:
            return std::format(fmt_out_file, folder, "EK", year);
        case 2:
            return std::format(fmt_out_file, folder, "WK", year);
        default:
            return "";
        }
    }

    std::string FormatEkWk::getOutputFilename(const std::string& folder) const
    {
        return "";
    }

    int FormatEkWk::getLastYear() const
    {
        return 2026;
    }

    MultipleStrings FormatEkWk::getPages(const int year) const
    {
        const auto ekwk = EkWkDate(year);
        auto retVal = MultipleStrings();
        retVal.addContent("<hr>");
        auto topMenu = top_menu.getMenu(std::to_string(year));
        retVal.addContent(topMenu);
        retVal.addContent("<hr>");

        int dd = 19920101;

        const auto current_remarks = remarks.getSeason(ekwk.shortNameWithYear());
        auto helper = EkWkOneYearBuilder::build(ekwk, settings, teams, top_scorers, players, current_remarks, data_sport_folder);

        auto pageBlocks = helper.getAllPageBlocks(dd);

        retVal.addContent("<ul>");
        retVal.addContent("<li> <a href=\"sport_voetbal_" + ekwk.shortNameUpper() + "_" + std::to_string(year)
            + "_voorronde.html\">" + tr("ekwk.menu.qualifiersAndFriendlies") + "</a> </li>");
        for (const auto& block : pageBlocks)
        {
            if (!block.data.data.empty())
            {
                retVal.addContent("<li> <a href=\"#" + block.linkName + "\">" + block.description + "</a> </li>");
            }
        }
        retVal.addContent("</ul> <hr>");

        for (auto& block : pageBlocks)
        {
            if (!block.data.data.empty())
            {
                retVal.addContent(block.data);
            }
        }

        auto hb = HeadBottomInput(dd);
        std::string organizing_country;
        const std::string organizing_country_key = (settings.lang == html::Language::English) ? "organising_country" : "organiserend_land";
        for (const auto& row: current_remarks)
        {
            if (row[0] == organizing_country_key) organizing_country = row[1];
        }
        hb.title = ekwk.shortNameUpper() + " " + tr("ekwk.page.football") + " " + std::to_string(year)
            + " " + tr("ekwk.page.location") + " " + organizing_country;
        hb.lang = settings.lang;
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, retVal);

        return HeadBottom::getPage(hb);
    }

}
