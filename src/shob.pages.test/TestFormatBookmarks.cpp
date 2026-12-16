#include "TestFormatBookmarks.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatBookmarks.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    const std::string data_map = "../../data/bookmarks/";
    const std::string data_folder = TestUtils::refFileWithPath(__FILE__, data_map);

    void TestFormatBookmarks::test_1()
    {
        const auto format_bookmarks = FormatBookmarks(data_folder, 20260913);

        const auto lines = format_bookmarks.getBookmarks("media", false);
        ASSERT_EQ(lines.data.size(), 91);
        EXPECT_GE(lines.findString("US Open"), 0) << "check event US Open is found";
        EXPECT_GE(lines.findString("Prinsjesdag"), 0) << "check event Prinsjesdag is found";
        EXPECT_GE(lines.findString("Vuelta"), 0) << "check event Vuelta is found";
    }

    void TestFormatBookmarks::test_2()
    {
        const auto format_bookmarks = FormatBookmarks(data_folder, 20260913);
        const auto lines = format_bookmarks.getOwnSportLinks();
        ASSERT_EQ(lines.data.size(), 126);

        auto english_settings = html::Settings();
        english_settings.lang = html::Language::English;
        const auto english_lines = FormatBookmarks(data_folder, 20260913, english_settings).getOwnSportLinks();
        EXPECT_GE(english_lines.findString("Matches of the Netherlands men's team"), 0);
    }

    void TestFormatBookmarks::test_3()
    {
        const auto format_bookmarks = FormatBookmarks(data_folder, 20260913);
        const auto lines = format_bookmarks.getOverzicht();
        ASSERT_EQ(lines.data.size(), 139);
    }

}
