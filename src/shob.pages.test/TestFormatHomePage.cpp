#include "TestFormatHomePage.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatHomePage.h"
#include "../shob.pages/HeadBottom.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    const std::string data_map = "../../data/bookmarks/";
    const std::string data_folder = TestUtils::refFileWithPath(__FILE__, data_map);

    void TestFormatHomePage::test_1()
    {
        const auto format_home_page = FormatHomePage(data_folder);

        const auto lines = format_home_page.getHomePage(20260913);
        ASSERT_EQ(lines.data.size(), 74);
        EXPECT_GE(lines.findString("<html lang=\"NL\">"), 0);
        EXPECT_GE(lines.findString("US Open"), 0) << "check event US Open is found";
        EXPECT_GE(lines.findString("Prinsjesdag"), 0) << "check event Prinsjesdag is found";
        EXPECT_GE(lines.findString("Vuelta"), 0) << "check event Vuelta is found";

        auto settings = html::Settings();
        settings.lang = html::Language::English;
        const auto english = FormatHomePage(data_folder, settings).getHomePage(20260913);
        EXPECT_GE(english.findString("<html lang=\"EN\">"), 0);

        auto input = HeadBottomInput(20260913);
        const auto default_page = HeadBottom::getPage(input);
        EXPECT_GE(default_page.findString("<html lang=\"NL\">"), 0);
    }
}
