#include "FormatKlaverjas.h"
#include "HeadBottom.h"

#include "../shob.klaverjas/KlaverjasTable.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.general/FileIO.h"
#include "../shob.general/StringUtils.h"
#include "../shob.html/Table.h"

namespace shob::pages
{
    using namespace shob::general;
    using namespace shob::html;

    void FormatKlaverjas::rebuildKlaverjas(std::string_view type, std::string_view location)
    {
        const auto content = type == "klein" ? getKlaverjasKleinScherm(location) : getKlaverjas(type, location);
        const auto filename = "../pages/kj_" + std::string(type) + "_" + std::string(location) + ".html";
        UpdateIfDifferent::update(filename, content);
    }

    general::MultipleStrings FormatKlaverjas::getKlaverjas(std::string_view type, std::string_view location)
    {
        const auto content = klaverjas::KlaverjasTable::kjTable(type);
        auto ret = general::MultipleStrings();
        ret.addContent(content);

        auto hb = HeadBottomInput(-1);
        hb.title = "Klaverjassen";
        hb.css = StyleSheetType::InlineForKlaverjas;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::Klaverjas;

        if (type == "gfx")
        {
            hb.js = JavaScriptType::KlaverjasGfx;
            hb.footerSubStyle = location == "rdam" ? FooterSubStyle::KlaverjasRdamGfx : FooterSubStyle::KlaverjasAdamGfx;
        }
        else if (type == "txt")
        {
            hb.js = JavaScriptType::KlaverjasTxt;
            hb.footerSubStyle = location == "rdam" ? FooterSubStyle::KlaverjasRdamTxt : FooterSubStyle::KlaverjasAdamTxt;
        }

        hb.body.addContent(ret);
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }

    general::MultipleStrings FormatKlaverjas::getKlaverjasKleinScherm(std::string_view location)
    {
        auto content = FileIO::readFile("../code/Klaverjas/palmtop_scherm.html");
        for (auto& line : content.data)
        {
            const auto pos = line.find("InfoHelp");
            if (pos != std::string::npos)
            {
                line.replace(pos, 8, "nL");
            }
            line = StringUtils::trim(line, " ");
        }

        auto hb = HeadBottomInput(-1);
        hb.title = "Klaverjassen";
        hb.css = StyleSheetType::InlineForKlaverjasKlein;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::Klaverjas;

        hb.js = JavaScriptType::KlaverjasTxt;
        hb.footerSubStyle = location == "rdam" ? FooterSubStyle::KlaverjasRdamKlein : FooterSubStyle::KlaverjasAdamKlein;

        hb.body.addContent(content);
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }

    void FormatKlaverjas::rebuildFaq()
    {
        auto pageContent = getFaq();
        UpdateIfDifferent::update("../pages/klaverjas_faq.html", pageContent);
    }

    general::MultipleStrings FormatKlaverjas::getFaq()
    {
        MultipleStrings content;
        if (settings.lang == Language::Dutch)
        {
            content = FileIO::readFile("include/klaverjas_faq.html");
        }
        else
        {
            content = FileIO::readFile("include/klaverjas_faq_en.html");
        }

        auto ml = MultipleStrings();
        ml.addContent(content);
        auto hb = HeadBottomInput(20261010);
        hb.title = "Klaverjas FAQ";
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(ml, hb.title);
        hb.pageInFooter = "klaverjassen";
        hb.lang = settings.lang;
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }
}
