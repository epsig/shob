#include "FormatRest.h"
#include "HeadBottom.h"
#include "../shob.html/UpdateIfNewer.h"
#include "../shob.general/FileIO.h"
#include "../shob.html/Table.h"
#include "../shob.general/ShobException.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <regex>

namespace shob::pages
{
    using namespace shob::general;
    using namespace shob::html;
    FormatRest::FormatRest(const std::string& data_folder, const html::Settings& settings)
        : data_folder(data_folder), settings(settings),
          translations(TranslationLoader::loadForDataFolder(data_folder,
              { std::filesystem::path(data_folder) / "translations" }, {
              "../../data/translations", "../../../data/translations", "../../../../data/translations" }))
    {
        output_folder = (settings.lang == shob::html::Language::Dutch ? "../pages/" : "../pages_new/");
    }

    std::string FormatRest::tr(const std::string& key) const
    {
        return translations.translate(settings.langCode(), key);
    }

    void FormatRest::rebuildAsciiCodes() const
    {
        const auto page = getAsciiCodes();
        html::UpdateIfDifferent::update(output_folder + "tmp_ascii_codes.html", page);
    }

    general::MultipleStrings FormatRest::getAsciiCodes() const
    {
        html::TableContent content;
        content.title = tr("rest.ascii.title");
        for (int i = 3; i < 26; ++i)
        {
            general::MultipleStrings row;
            for (int j = 0; j < 10; ++j)
            {
                const auto code = 10 * i + j;
                const auto character = (code <= 32 || code > 255)
                    ? "&nbsp;" : "&#" + std::to_string(code) + ";";
                row.addContent(std::to_string(code) + ": " + character);
            }
            content.body.push_back(std::move(row));
        }

        auto hb = HeadBottomInput(20261023);
        hb.title = tr("rest.ascii.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.lang = settings.lang;
        hb.body = html::Table(settings).buildTable(std::vector<html::TableContent>{ content });
        return HeadBottom::getPage(hb);
    }

    void FormatRest::rebuildLetters() const
    {
        const auto page = getLetters();
        html::UpdateIfDifferent::update(output_folder + "anybrowser.html", page);
    }

    general::MultipleStrings FormatRest::getLetters() const
    {
        auto hb = HeadBottomInput(20261023);
        hb.title = tr("rest.letters.pageTitle");
        hb.lang = settings.lang;
        auto content = FileIO::readFile(std::format("{}/include/anybrowser_{}.html", data_folder, settings.langCode()));
        hb.body.addContent(content);

        const std::array<std::string, 6> accents = { "acute", "circ", "grave", "tilde", "uml", "slash" };
        const std::array<char, 7> letters = { 'A', 'E', 'I', 'N', 'O', 'U', 'Y' };
        const std::array<std::array<bool, 6>, 7> masks = {{
            { true, true, true, true, true, true },
            { true, true, true, false, true, false },
            { true, true, true, false, true, false },
            { false, false, false, true, false, false },
            { true, true, true, true, true, true },
            { true, true, true, false, true, false },
            { true, false, false, false, true, false }
        }};

        for (size_t i = 0; i < letters.size(); ++i)
        {
            const auto upper = letters[i];
            const auto lower = static_cast<char>(upper - 'A' + 'a');
            for (const auto letter : { upper, lower })
            {
                std::string row = "<tr>";
                for (size_t j = 0; j < accents.size(); ++j)
                {
                    if (masks[i][j])
                    {
                        const auto accent = (upper == 'A' && accents[j] == "slash") ? "ring" : accents[j];
                        const auto entity = letter + accent;
                        row += "<td> &amp;" + entity + "; = &" + entity + "; </td>";
                    }
                    else
                    {
                        row += "<td>&nbsp;</td>";
                    }
                }
                row += "</tr>";
                hb.body.addContent(row);
            }
        }
        hb.body.addContent("</table>");
        hb.css = StyleSheetType::SeparateFile;
        hb.lang = settings.lang;
        return HeadBottom::getPage(hb);
    }

    void FormatRest::rebuildTechDoc(const TechDocType type, const int dd) const
    {
        const auto type_str = std::map<TechDocType, std::string>{
            { TechDocType::Klaverjas, std::format("tech_doc_kj_{}.html", settings.langCode()) },
            { TechDocType::Shob, std::format("tech_doc_shob_{}.html", settings.langCode()) },
        } [type] ;

        const auto page = getTechDoc(type_str, type, dd);
        html::UpdateIfDifferent::update(output_folder + type_str, page);
    }

    general::MultipleStrings FormatRest::getTechDoc(const std::string& type_str, const TechDocType type, const int dd) const
    {
        const auto title = std::map<TechDocType, std::string>{
            { TechDocType::Klaverjas, tr("rest.techDoc.klaverjas") },
            { TechDocType::Shob, tr("rest.techDoc.shob") },
        } [type] ;

        auto content = general::FileIO::readFile("doc/" + type_str);

        auto hb = HeadBottomInput(dd);
        hb.lang = settings.lang;
        hb.title = tr("rest.techDoc.title") + " " + title;
        hb.css = StyleSheetType::SeparateFile;
        std::swap(hb.body, content);

        auto page = HeadBottom::getPage(hb);
        return page;
    }

    void FormatRest::rebuildEpsig(const int dd) const
    {
        const auto page = getEpsig(dd);
        html::UpdateIfDifferent::update(output_folder + "epsig.html", page);
    }

    general::MultipleStrings FormatRest::getEpsig(const int dd) const
    {
        auto content = FileIO::readFile(std::format("{}/include/epsig_{}.html", data_folder, settings.langCode()));

        auto hb = HeadBottomInput(dd);
        hb.lang = settings.lang;
        hb.title = tr("rest.epsig.pageTitle");
        hb.css = StyleSheetType::SeparateFile;

        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(content, hb.title);

        auto page = HeadBottom::getPage(hb);
        return page;
    }

    void FormatRest::rebuildStats(const int dd) const
    {
        const auto page = getStats(dd);
        html::UpdateIfDifferent::update(output_folder + "stats.html", page);
    }

    general::MultipleStrings FormatRest::getStats(const int dd) const
    {
        const std::array<std::string, 12> months = {
            "Jan", "Feb", "Mar", "Apr", "May", "Jun",
            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
        };
        const std::array<std::string, 12> monthNames = {
            tr("rest.stats.monthJan"), tr("rest.stats.monthFeb"), tr("rest.stats.monthMar"), tr("rest.stats.monthApr"), tr("rest.stats.monthMay"), tr("rest.stats.monthJun"),
            tr("rest.stats.monthJul"), tr("rest.stats.monthAug"), tr("rest.stats.monthSep"), tr("rest.stats.monthOct"), tr("rest.stats.monthNov"), tr("rest.stats.monthDec")
        };
        const std::regex datePattern(R"(^ *(\d+) ([A-Za-z]{3}) (\d{4}))", std::regex::icase);
        const std::regex trafficPattern(R"(traffickb = (\d+\.\d);)", std::regex::icase);
        const std::regex hitPattern(R"((http\S*)\s+(\d+)\s*\((\d+.\d)Kb\))", std::regex::icase);
        const std::regex excludedPattern("include|jpg|gif|ico|robots", std::regex::icase);
        const std::regex sportPattern("sport", std::regex::icase);
        const std::regex klaverjasPattern("kj_code", std::regex::icase);

        TableContent stats;
        stats.header.data = { tr("rest.stats.period"), tr("rest.stats.traffic"), tr("rest.stats.millionHits"), tr("rest.stats.pageviewsTotal"),
            tr("rest.stats.pageviewsKlaverjas"), tr("rest.stats.pageviewsSport") };
        int lastDate = -1;
        const auto root = std::filesystem::path(data_folder);
        for (int year = 2003; year <= dd / 10000; ++year)
        {
            for (size_t monthIndex = 0; monthIndex < months.size(); ++monthIndex)
            {
                const auto& month = months[monthIndex];
                const auto suffix = month + std::to_string(year) + ".txt";
                const std::array<std::filesystem::path, 4> paths = {
                    root / std::to_string(year) / ("stats_epsig_" + suffix),
                    root / std::to_string(year) / ("stats_" + suffix),
                    root / ("stats_epsig_" + suffix),
                    root / ("stats_" + suffix)
                };
                std::ifstream input;
                std::filesystem::path filename;
                for (const auto& path : paths)
                {
                    input.open(path);
                    if (input.is_open())
                    {
                        filename = path;
                        break;
                    }
                    if (std::filesystem::exists(path))
                    {
                        throw ShobException("Cannot read statistics file: " + path.string());
                    }
                    input.clear();
                }
                if (!input.is_open()) continue;

                int days = 0;
                double traffic = 0;
                double hits = 0;
                std::array<long long, 3> pageviews = {};
                std::string line;
                std::smatch match;
                while (std::getline(input, line))
                {
                    if (std::regex_search(line, match, datePattern))
                    {
                        const auto dateMonthName = match[2].str();
                        const auto monthIt = std::find_if(months.begin(), months.end(),
                            [&](const std::string& name) {
                                return std::equal(name.begin(), name.end(), dateMonthName.begin(),
                                    [](unsigned char left, unsigned char right) {
                                        return std::tolower(left) == std::tolower(right);
                                    });
                            });
                        if (monthIt == months.end())
                        {
                            throw ShobException("Invalid date in statistics file: " + filename.string());
                        }
                        const auto day = std::stoi(match[1].str());
                        const auto dateYear = std::stoi(match[3].str());
                        const auto dateMonth = static_cast<int>(monthIt - months.begin()) + 1;
                        if (day < 1 || day > static_cast<int>(ShobDate::maxDays(dateYear, dateMonth)))
                        {
                            throw ShobException("Invalid date in statistics file: " + filename.string());
                        }
                        lastDate = dateYear * 10000 + dateMonth * 100 + day;
                        ++days;
                    }
                    else if (std::regex_search(line, match, trafficPattern))
                    {
                        traffic = std::stod(match[1].str()) / (1024 * 1024);
                    }
                    else if (std::regex_search(line, match, hitPattern))
                    {
                        const auto url = match[1].str();
                        const auto count = std::stoll(match[2].str());
                        hits += count;
                        if (!std::regex_search(url, excludedPattern))
                        {
                            pageviews[0] += count;
                            if (std::regex_search(url, sportPattern)) pageviews[2] += count;
                        }
                        if (std::regex_search(url, klaverjasPattern)) pageviews[1] += count;
                    }
                }
                if (input.bad())
                {
                    throw ShobException("Cannot read statistics file: " + filename.string());
                }
                if (days == 0)
                {
                    throw ShobException("No daily dates in statistics file: " + filename.string());
                }

                hits *= 1e-6;
                const bool estimated = days < 20;
                const double scale = estimated ? 30.0 / days : 1.0;
                MultipleStrings row;
                row.data = { monthNames[monthIndex] + " " + std::to_string(year),
                    std::format("{:.2f} Gb", traffic * scale), std::format("{:.2f}", hits * scale) };
                for (const auto count : pageviews)
                {
                    const auto value = estimated
                        ? std::to_string(static_cast<long long>(std::floor(0.5 + count * scale)))
                        : std::to_string(count);
                    row.addContent(estimated ? "<i>" + value + "</i>" : value);
                }
                stats.body.push_back(std::move(row));
            }
        }
        std::reverse(stats.body.begin(), stats.body.end());

        MultipleStrings content;
        content.addContent(tr("rest.stats.intro") + R"(<p>&nbsp;)");
        auto settings = html::Settings();
        auto statsTable = Table(settings).buildTable(stats);
        content.addContent(statsTable);
        content.addContent(tr("rest.stats.predecessor"));
        content.addContent(tr("rest.stats.estimatedNote"));

        auto hb = HeadBottomInput(lastDate);
        hb.lang = this->settings.lang;
        hb.title = tr("rest.stats.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(content, hb.title);
        return HeadBottom::getPage(hb);
    }

    void FormatRest::rebuildReactie()
    {
        auto pageContent = getReactie();
        UpdateIfDifferent::update(output_folder + "reactie.html", pageContent);
    }

    general::MultipleStrings FormatRest::getReactie()
    {
        auto content = FileIO::readFile(std::format("include/reactie_{}.html", settings.langCode()));

        auto ml = MultipleStrings();
        ml.addContent(content);
        auto hb = HeadBottomInput(20261224);
        hb.title = tr("rest.reactie.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::New;
        hb.body = Table::yellowRed(ml, hb.title);
        hb.pageInFooter = "mail-me";
        hb.lang = settings.lang;
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }

    void FormatRest::rebuildPhDThesis()
    {
        auto pageContent = getPhDThesis();
        const auto filename = settings.lang == html::Language::Dutch ? "samenvatting_proefschrift" : "summary_phd_thesis";
        UpdateIfDifferent::update(output_folder + filename + ".html", pageContent);
    }

    general::MultipleStrings FormatRest::getPhDThesis()
    {
        const auto filename = settings.lang == html::Language::Dutch ? "samenvatting_proefschrift" : "summary_phd_thesis";
        auto content = FileIO::readFile(std::format("include/{}.html", filename));

        auto ml = MultipleStrings();
        ml.addContent(content);
        auto hb = HeadBottomInput(20261225);
        hb.title = tr("rest.phd_thesis.pageTitle");
        hb.css = StyleSheetType::SeparateFile;
        hb.copyTitleToH1 = false;
        hb.footerStyle = FooterStyle::PhDThesis;
        hb.body = Table::yellowRed(ml, hb.title);
        hb.lang = settings.lang;
        auto pageContent = HeadBottom::getPage(hb);
        return pageContent;
    }
}
