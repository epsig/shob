#include "FormatHomePage.h"
#include "HeadBottom.h"
#include <filesystem>
#include "../shob.bookmarks/CurrentEvents.h"
#include "../shob.bookmarks/OwnSportPages.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.html/List.h"

namespace shob::pages
{
    using namespace shob::bookmarks;
    using namespace shob::general;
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

    FormatHomePage::FormatHomePage(const std::string& data_folder, const html::Settings& settings)
        : data_folder(data_folder), settings(settings), translations(loadTranslations(data_folder))
    {
    }

    std::string FormatHomePage::tr(const std::string& key) const
    {
        const auto locale = settings.lang == html::Language::English ? "en" : "nl";
        return translations.translate(locale, key);
    }

    void FormatHomePage::rebuildHomePage(const int dd) const
    {
        const auto page = getHomePage(dd);
        html::UpdateIfDifferent::update("../pages/index.html", page);
    }

    MultipleStrings FormatHomePage::getHomePage(const int dd) const
    {
        auto content = ownSportLinks();
        auto current_events = currentEventsLinks(dd);
        auto block_top_left = blockTopLeft();
        auto block_bottom_right = blockBottomRight();

        auto top = html::Table::yellowRed(block_top_left, current_events, tr("home.section.thisSite"), tr("home.section.current"));
        auto bottom = html::Table::yellowRed(content, block_bottom_right, tr("home.section.sportAndGames"), tr("home.section.links"));

        auto hb = HeadBottomInput(dd);
        hb.lang = settings.lang;
        hb.title = tr("home.page.title");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.withFooter = false;
        std::swap(hb.body, top);
        hb.body.addContent(bottom);

        auto page = HeadBottom::getPage(hb);
        return page;
    }

    void FormatHomePage::AddPunctuation(MultipleStrings& extra)
    {
        if (extra.data.empty()) return;

        extra.data.back() += ".";
    }

    MultipleStrings FormatHomePage::ownSportLinks() const
    {
        const auto os = OwnSportPages::getOlympicIceSkating();
        const auto ekwk = OwnSportPages::getEkWkSoccer();
        const auto ekwk_D = OwnSportPages::getEkWkSoccerWoman();
        const auto eredivisie = OwnSportPages::getDutchSoccer();
        const auto europacup = OwnSportPages::getEuropacupSoccer();

        auto os_links = os.printFirstAndLast();
        auto ekwk_links = ekwk.printFirstAndLast();
        auto ekwk_D_links = ekwk_D.printFirstAndLast();
        auto eredivisie_links = eredivisie.printFirstAndLast();
        auto europacup_links = europacup.printFirstAndLast();

        AddPunctuation(os_links);
        AddPunctuation(ekwk_links);
        AddPunctuation(ekwk_D_links);
        AddPunctuation(eredivisie_links);
        AddPunctuation(europacup_links);

        auto content = MultipleStrings();
        content.addContent("<ul> <li> " + tr("home.sport.one") + " <a href=\"klaverjas_faq.html\">" + tr("home.sport.klaverjasGame") + "</a>. </li>");
        content.addContent("<li> " + tr("home.sport.one") + " <a href=\"sport.html\">" + tr("home.sport.archive") + "</a> " + tr("home.sport.including") + ": </li>");
        content.addContent("<ul> <li> " + tr("home.sport.speedSkatingAtOlympics") + ": ");
        content.addContent(os_links);
        content.addContent("</li> <li> " + tr("home.sport.europeanAndWorldCupFootball") + ": <br> " + tr("home.sport.menFrom") + ": ");
        content.addContent(ekwk_links);
        content.addContent("<br> " + tr("home.sport.womenFrom") + ": ");
        content.addContent(ekwk_D_links);
        content.addContent("</li> <li> " + tr("home.sport.dutchClubsInEuropeanFootball") + ": ");
        content.addContent(europacup_links);
        content.addContent("</li> <li> " + tr("home.sport.professionalFootballInNetherlands") + ": ");
        content.addContent(eredivisie_links);
        content.addContent("</li> </ul> </ul>");

        return content;
    }

    MultipleStrings FormatHomePage::currentEventsLinks(const int dd) const
    {
        auto currentEvents = CurrentEvents::getCurrentBookmarks(data_folder, dd);

        auto events = currentEvents.printAll();
        if (events.length() == 0)
        {
            events.addContent(tr("home.events.empty"));
        }

        return html::List::inUnorderedList(events);
    }

    MultipleStrings FormatHomePage::blockTopLeft() const
    {
        auto return_value = MultipleStrings();
        return_value.addContent("<ul><li> <a href=\"reactie.html\">" + tr("home.site.respond") + "</a> </li>");
        return_value.addContent("<li> " + tr("home.site.whatIs") + " <a href=\"epsig.html\">epsig?</a> </li>");
        return_value.addContent("<li> " + tr("home.site.many") + " <a href=\"stats.html\">" + tr("home.site.hits") + "?</a> </li>");
        return_value.addContent("<li>");
        return_value.addContent("<form action=\"https://www.google.com/search\" class=\"searchform\" method=\"get\" name=\"searchform\" target=\"_blank\">");
        return_value.addContent("<input name=\"sitesearch\" type=\"hidden\" value=\"epsig.nl\">");
        return_value.addContent("<input autocomplete=\"on\" class=\"form-control search\" name=\"q\" placeholder=\"" + tr("home.search.placeholder") + "\" required=\"required\" type=\"text\">");
        return_value.addContent("<button class=\"button\" type=\"submit\">" + tr("home.search.button") + "</button>");
        return_value.addContent("</form>");
        return_value.addContent("</li>");
        return_value.addContent("</ul>");
        return return_value;
    }

    MultipleStrings FormatHomePage::blockBottomRight() const
    {
        auto return_value = MultipleStrings();
        return_value.addContent("<ul> <li> <a href=\"bookmarks_sport.html\">" + tr("home.links.sport") + "</a> </li>");
        return_value.addContent("<li> <a href=\"bookmarks_treinen.html\">" + tr("home.links.trains") + "</a> </li>");
        return_value.addContent("<li> <a href=\"bookmarks_computers.html\">" + tr("home.links.computers") + "</a> </li>");
        return_value.addContent("</ul>");
        return return_value;
    }

}
