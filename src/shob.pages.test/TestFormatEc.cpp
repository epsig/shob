#include "TestFormatEc.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatEcBuilder.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    const std::string data_map = "../../data/sport/";
    const std::string data_folder = TestUtils::refFileWithPath(__FILE__, data_map);
    constexpr auto settings = html::Settings();
    const auto format_ec = FormatEcBuilder::build(data_folder, settings);

    void TestFormatEc::test_2024_2025()
    {
        const auto lines = format_ec.getSeason(general::Season(2024));
        ASSERT_EQ(lines.data.size(), 283);
        EXPECT_GE(lines.findString("Atalanta Bergamo (Itali&euml;) +"), 0) << "check + after team name";
    }

    void TestFormatEc::test_2023_2024()
    {
        const auto lines = format_ec.getSeason(general::Season(2023));
        EXPECT_EQ(lines.data.size(), 183);
    }

    void TestFormatEc::test_1994_1995()
    {
        const auto lines = format_ec.getSeason(general::Season(1994));
        ASSERT_EQ(lines.data.size(), 122);
        EXPECT_GE(lines.findString("4 x w, 2 x g en 0 x v => 10 pnt"), 0) << "check 2 points for a win";
    }

    void TestFormatEc::test_1994_1995_UK()
    {
        constexpr auto settingsUK = html::Settings(html::Language::English);
        const auto fmt_ec_uk = FormatEcBuilder::build(data_folder, settingsUK);
        const auto lines = fmt_ec_uk.getSeason(general::Season(1994));
        EXPECT_GE(lines.findString("Ajax win the Champions League!"), 0) << "check English summary";
        EXPECT_GE(lines.findString("being hit by a plastic bottle thrown from the stands."), 0) << "check English remark";
        EXPECT_LT(lines.findString("hij geraakt was door een vanaf de tribunes gegooide plastic fles."), 0) << "do not show Dutch remark";
    }

    void TestFormatEc::test_2019_2020_UK()
    {
        constexpr auto settingsUK = html::Settings(html::Language::English);
        const auto fmt_ec_uk = FormatEcBuilder::build(data_folder, settingsUK);
        const auto lines = fmt_ec_uk.getSeason(general::Season(2019));
        ASSERT_EQ(lines.data.size(), 169);
        EXPECT_GE(lines.findString("Due to the Covid-19 pandemic, the tournament was suspended"), 0) << "check reading comma between quotes";
        EXPECT_GE(lines.findString("<br>Sevilla wins the Europa League with two goals of Luuk de Jong."), 0) << "check UK summary";
        EXPECT_GE(lines.findString("<b>F I N A L:</b>"), 0) << "check language in route2final";
    }

    void TestFormatEc::test_last_dd()
    {
        int dd = format_ec.get_dd();
        EXPECT_GE(dd, 20260101);
    }
}

