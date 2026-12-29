#include "TestFormatEkWkQf.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatEkWkQfBuilder.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    const std::string data_map = "../../data/sport/";
    const std::string data_folder = TestUtils::refFileWithPath(__FILE__, data_map);
    constexpr auto settings = html::Settings();
    const auto format_ek_wk_qf = FormatEkWkQfBuilder::build(data_folder, settings);

    void TestFormatEkWkQf::test_ek_2000()
    {
        const auto lines = format_ek_wk_qf.getPages(2000);
        ASSERT_EQ(lines.data.size(), 183);
        EXPECT_GE(lines.findString("Alle groepen:"), 0);
        EXPECT_GE(lines.findString("<tr><td>Andorra -</td><td>10</td>"), 0);
    }

    void TestFormatEkWkQf::test_ek_2024()
    {
        const auto lines = format_ek_wk_qf.getPages(2024);
        EXPECT_EQ(lines.data.size(), 123);
        EXPECT_GE(lines.findString("18 jun 2023 <b>Spanje</b> - Kroati&euml; 0-0 n.s."), 0);
    }

    void TestFormatEkWkQf::test_ek_2028()
    {
        const auto lines = format_ek_wk_qf.getPages(2028);
        const auto germany = lines.findString("<tr><td>Duitsland *</td>");
        const auto netherlands = lines.findString("<tr><td>Nederland *</td>");
        const auto greece = lines.findString("<tr><td>Griekenland</td>");
        ASSERT_GE(germany, 0);
        ASSERT_GT(netherlands, germany);
        ASSERT_GT(greece, netherlands);
    }

}
