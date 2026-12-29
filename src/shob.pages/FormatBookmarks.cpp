#include "FormatBookmarks.h"
#include "HeadBottom.h"
#include "../shob.bookmarks/ConfigurableBookmarks.h"
#include "../shob.bookmarks/CurrentEvents.h"
#include "../shob.bookmarks/OwnSportPages.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.html/List.h"
#include "../shob.html/Table.h"
#include "../shob.general/ShobException.h"
#include <format>

namespace shob::pages
{
    using namespace shob::bookmarks;
    using namespace shob::general;
    using namespace shob::html;

    FormatBookmarks::FormatBookmarks(const std::string& folder, const int dd, const html::Settings& settings)
        : bookmarks(folder), dd(dd), folder(folder), settings(settings), translations(TranslationLoader::loadForDataFolder(folder))
    {
        output_folder = (settings.lang == shob::html::Language::Dutch ? "../pages/" : "../pages/en/");
    }

    std::string FormatBookmarks::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    void FormatBookmarks::rebuildBookmarks(const std::string& page, const bool is_tmp) const
    {
        auto pageContent = getBookmarks(page, is_tmp);

        if (is_tmp)
        {
            UpdateIfDifferent::update(output_folder + "tmp_bookmarks_" + page + ".html", pageContent);
        }
        else
        {
            UpdateIfDifferent::update(output_folder + "bookmarks_" + page + ".html", pageContent);
        }
    }

    MultipleStrings FormatBookmarks::getBookmarks(const std::string& page, const bool is_tmp) const
    {
        auto props = PageProperties();
        if (!bookmarks.getProperties(props, page))
        {
            throw ShobException("Error: page " + page + " not found in config.csv");
        }
        auto content = bookmarks.getAllParts(page);

        auto blocks = std::vector<MultipleStrings>();

        for (int i = 0; i < content.size(); i+= 2)
        {
            MultipleStrings left, row;
            if (content[i].title == "reserved")
            {
                left = currentEventsLinks();
                content[i].title = tr("bookmarks.current");
            }
            else
            {
                left = List::inUnorderedList(bookmarks.getEventsForBlock(content[i].name).printAll());
            }
            if (i + 1 >= static_cast<int>(content.size()))
            {
                row = Table::yellowRed(left, content[i].title);
            }
            else
            {
                auto right = List::inUnorderedList(bookmarks.getEventsForBlock(content[i + 1].name).printAll());
                row = Table::yellowRed(left, right, content[i].title, content[i + 1].title);
            }
            blocks.push_back(row);
        }

        int dd_page = props.dd;
        if (dd_page == 0)
        {
            dd_page = dd;
        }
        auto hb = HeadBottomInput(dd_page);
        hb.lang = settings.lang;
        hb.title = props.title;
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        if (!blocks.empty())
        {
            std::swap(hb.body, blocks[0]);
            for (size_t i = 1; i < blocks.size(); i++)
            {
                hb.body.addContent(blocks[i]);
            }
        }
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }

    MultipleStrings FormatBookmarks::currentEventsLinks() const
    {
        auto currentEvents = CurrentEvents::getCurrentBookmarks(folder, dd);

        auto events = currentEvents.printAll();
        if (events.length() == 0)
        {
            events.addContent(tr("home.events.empty"));
        }

        return List::inUnorderedList(events);
    }

    void FormatBookmarks::AddPunctuation(MultipleStrings& extra) const
    {
        if (extra.data.empty()) return;

        for (int i = static_cast<int>(extra.data.size()) - 1; i >= 2; i--)
        {
            extra.data[i] += ",";
        }
        if (extra.data.size() > 1)
        {
            extra.data[1] += " " + tr("bookmarks.list.and") + " ";
        }
        extra.data[0] += ".";
    }

    SportLinks FormatBookmarks::FillSportLinks() const
    {
        const auto os = OwnSportPages::getOlympicIceSkating();
        const auto ekwk = OwnSportPages::getEkWkSoccer();
        const auto ekwk_D = OwnSportPages::getEkWkSoccerWoman();
        const auto eredivisie = OwnSportPages::getDutchSoccer(true);
        const auto europacup = OwnSportPages::getEuropacupSoccer(true);

        SportLinks links;
        links.os = os.printAll();
        links.ekwk = ekwk.printAll();
        links.ekwk_D = ekwk_D.printAll();
        links.eredivisie = eredivisie.printAll();
        links.europacup = europacup.printAll();

        AddPunctuation(links.os);
        AddPunctuation(links.ekwk);
        AddPunctuation(links.ekwk_D);
        AddPunctuation(links.eredivisie);
        AddPunctuation(links.europacup);

        return links;
    }

    void FormatBookmarks::rebuildOwnSportLinks() const
    {
        auto pageContent = getOwnSportLinks();
        UpdateIfDifferent::update(output_folder + "sport.html", pageContent);
    }

    MultipleStrings FormatBookmarks::getOwnSportLinks() const
    {
        auto links = FillSportLinks();

        MultipleStrings content;
        content.addContent("<ul> <li> " + tr("bookmarks.sport.menMatches") + ": <br> ");
        content.addContentReversed(links.ekwk);
        content.addContent("</li> <li> " + tr("bookmarks.sport.womenMatches") + ": <br> ");
        content.addContentReversed(links.ekwk_D);
        content.addContent("</li> <li> " + tr("bookmarks.sport.dutchFootballStandings") + "; <br> " + tr("bookmarks.sport.seasons") + ":");
        content.addContentReversed(links.eredivisie);
        content.addContent("</li> <li> " + tr("bookmarks.sport.dutchClubsEuropeanCup") + "; <br> " + tr("bookmarks.sport.seasons") + ":");
        content.addContentReversed(links.europacup);
        content.addContent("</li> <li> <a href=\"sport_voetbal_nl_stats.html\">" + tr("bookmarks.sport.eredivisieStats") + "</a>");
        content.addContent(tr("bookmarks.list.and") + " <a href=\"sport_voetbal_nl_stats_more.html\">" + tr("bookmarks.sport.moreStats") + "</a>.");
        content.addContent("</li> <li> <a href=\"sport_voetbal_nl_jaarstanden.html\">" + tr("bookmarks.sport.winterChampionAndYearStandings") + "</a> |");
        content.addContent("<a href=\"sport_voetbal_nl_uit_thuis.html\">" + tr("bookmarks.sport.homeAwayStandings") + "</a>.");
        content.addContent("</li> <li> " + tr("bookmarks.sport.olympicSkatingResults") + ":");
        content.addContentReversed(links.os);
        if (settings.lang == html::Language::Dutch)
        {
            content.addContent("</li> <li>" + tr("bookmarks.sport.seeAlso") + ": <a href=\"bookmarks_sport.html\">" + tr("bookmarks.sport.links") + "</a> </li> </ul>");
        }
        else
        {
            // In English, we do not have the other links, so we only show the sport links.
            content.addContent("</li> </ul>");
        }

        auto hb = HeadBottomInput(last_dd);
        hb.lang = settings.lang;
        hb.title = tr("bookmarks.sport.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(content, hb.title);
        hb.pageInFooter = "sport";
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }

    void FormatBookmarks::rebuildOverzicht() const
    {
        auto pageContent = getOverzicht();
        UpdateIfDifferent::update(output_folder + "overzicht.html", pageContent);
    }

    MultipleStrings FormatBookmarks::getOverzicht() const
    {
        auto links = FillSportLinks();

        MultipleStrings content;
        content.addContent("<ol> <li>" + tr("bookmarks.overview.general") + ": <a href=\"../pages//index.html\">" + tr("bookmarks.overview.homePage") + "</a> </li>");
        content.addContent("<ol> <li><a href=\"klaverjas_faq.html\">" + tr("bookmarks.overview.klaverjasGame") + "</a></li>");
        if (settings.lang == html::Language::Dutch)
        {
            content.addContent("<li><a href=\"anybrowser.html\">" + tr("bookmarks.overview.specialCharacters") + "</a> " + tr("bookmarks.list.and") + " <a href=\"tmp_ascii_codes.html\">" + tr("bookmarks.overview.asciiCodes") + "</a></li>");
            content.addContent("<li><a href=\"cv.html\">" + tr("bookmarks.overview.myCv") + "</a></li>");
        }

        const std::string filename_phd = settings.lang == html::Language::Dutch ? "samenvatting_proefschrift" : "summary_phd_thesis";
        content.addContent("<li><a href=\"" + filename_phd + ".html\">" + tr("bookmarks.overview.thesisSummary") + "</a></li>");
        content.addContent("<li><a href=\"reactie.html\">" + tr("bookmarks.overview.feedbackRequest") + "</a></li>");
        content.addContent("<li>" + tr("bookmarks.overview.technicalDocumentation") + ": <a href=\"tech_doc_kj_" + settings.langCode() + ".html\">" + tr("bookmarks.overview.klaverjas") + "</a> " + tr("bookmarks.list.and") + " <a href=\"tech_doc_shob_" + settings.langCode() + ".html\">shob</a>.</li> </ol>");

        content.addContent("<li>" + tr("bookmarks.overview.sport") + ": <a href=\"sport.html\">" + tr("bookmarks.overview.sportPages") + "</a></li> ");
        content.addContent("<ol> <li>" + tr("bookmarks.overview.football") + ": <a href=\"sport_voetbal_nl_stats.html\">" + tr("bookmarks.overview.eredivisieStats") + "</a> " + tr("bookmarks.list.and") + " <a href=\"sport_voetbal_nl_stats_more.html\">" + tr("bookmarks.sport.moreStats") + "</a> </li>");
        content.addContent("<li>" + tr("bookmarks.overview.dutchProfessionalFootballSeasons") + ":<br> ");
        content.addContentReversed(links.eredivisie);
        content.addContent("</li>");
        content.addContent("<li>" + tr("bookmarks.overview.europeanCupFootballSeasons") + ":<br>");
        content.addContentReversed(links.europacup);
        content.addContent("</li>");
        content.addContent("<li>" + tr("bookmarks.overview.olympicSkatingResults") + ":<br>");
        content.addContentReversed(links.os);
        content.addContent("</li>");
        content.addContent("<li>" + tr("bookmarks.sport.menMatches") + ":<br>");
        content.addContentReversed(links.ekwk);
        content.addContent("</li>");
        content.addContent("<li>" + tr("bookmarks.sport.womenMatches") + ":<br>");
        content.addContentReversed(links.ekwk_D);
        content.addContent("</li> </ol>");

        content.addContent("<li>" + tr("bookmarks.overview.bookmarks") + ": <ol> <li> <a href=\"bookmarks_sport.html\">" + tr("bookmarks.overview.sportCategory") + "</a> ");
        if (settings.lang == html::Language::Dutch)
        {
            content.addContent(", <a href=\"bookmarks_treinen.html\">" + tr("bookmarks.overview.trains") + "</a>, ");
            content.addContent("<a href=\"bookmarks_media.html\">" + tr("bookmarks.overview.media") + "</a> " + tr("bookmarks.list.and") + " ");
            content.addContent("<a href=\"bookmarks_computers.html\">" + tr("bookmarks.overview.computersAndInternet") + "</a>");
        }
        content.addContent(".</li> </ol>");
        auto language_switch = std::format("<a href=\"{}\"> {} </a> </li>", tr("bookmarks.switch.language2"), tr("bookmarks.switch.language1"));
        content.addContent("<li> " + language_switch + " </li>");
        content.addContent("</ol>");

        auto hb = HeadBottomInput(last_dd);
        hb.lang = settings.lang;
        hb.title = tr("bookmarks.overview.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(content, hb.title);
        auto pageContent = HeadBottom::getPage(hb);

        return pageContent;
    }
}
