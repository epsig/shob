#pragma once

#include "../shob.html/Table.h"
#include "../shob.html/Language.h"
#include "../shob.general/ItDate.h"
#include "../shob.bookmarks/ListOfEvents.h"
#include <string>

namespace shob::pages
{
    enum class StyleSheetType
    {
        InlineInHead,
        SeparateFile,
        InlineForKlaverjas,
        InlineForKlaverjasKlein
    };

    enum class JavaScriptType
    {
        None,
        SortTable,
        KlaverjasGfx,
        KlaverjasTxt
    };

    enum class FooterStyle
    {
        Old,
        New,
        Klaverjas,
        PhDThesis
    };

    enum class FooterSubStyle
    {
        KlaverjasAdamGfx,
        KlaverjasAdamTxt,
        KlaverjasRdamGfx,
        KlaverjasRdamTxt,
        KlaverjasAdamKlein,
        KlaverjasRdamKlein
    };

    /// <summary>
    /// Input struct for class HeadBottom
    /// </summary>
    struct HeadBottomInput
    {
        HeadBottomInput(int d) : dd(general::ItDate(d)) {}
        general::MultipleStrings body;
        std::string title;
        html::Language lang = html::Language::Dutch;
        StyleSheetType css = StyleSheetType::InlineInHead;
        JavaScriptType js = JavaScriptType::None;
        general::ItDate dd;
        bool copyTitleToH1 = true;
        bool withFooter = true;
        FooterStyle footerStyle = FooterStyle::Old;
        FooterSubStyle footerSubStyle = FooterSubStyle::KlaverjasAdamGfx;
        std::string pageInFooter;
    };

    /// <summary>
    /// Class for adding the head and bottom to the main part of the web page
    /// </summary>
    class HeadBottom
    {
    public:
        static general::MultipleStrings getPage(HeadBottomInput& input);
    private:
        static general::MultipleStrings getStyleSheet();
        static general::MultipleStrings getStyleSheetKlaverjas();
        static general::MultipleStrings getStyleSheetKlaverjasKlein();
        static general::MultipleStrings getLinkToStyleSheet();
        static general::MultipleStrings getFooter(const general::ItDate& dd, FooterStyle footerStyle, FooterSubStyle footerSubStyle, const std::string& pageInFooter);
        static general::MultipleStrings getJsSortTable();
        static bookmarks::ListOfEvents getFooterLinks(const general::ItDate& dd, const std::string& pageInFooter, bool minimal=false);
        static bookmarks::ListOfEvents getFooterKlaverjasLinks(FooterSubStyle footerSubStyle);
    };
}

