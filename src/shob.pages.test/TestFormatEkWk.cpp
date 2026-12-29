#include "TestFormatEkWk.h"

#include <gtest/gtest.h>

#include "../shob.pages/FormatEkWkBuilder.h"
#include "../shob.pages/FormatEkWkDBuilder.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::pages::test
{
    using namespace readers::test;

    const std::string data_map = "../../data/sport/";
    const std::string data_folder = TestUtils::refFileWithPath(__FILE__, data_map);
    constexpr auto settings = html::Settings();

    void TestFormatEkWk::test_wk_2022()
    {
        const auto format_ek_wk = FormatEkWkBuilder::build(data_folder, settings);
        const auto lines = format_ek_wk.getPages(2022);
        ASSERT_EQ(lines.data.size(), 238);
        EXPECT_GE(lines.findString("Scheidsrechter: Ghorbal (DZ). <br>"), 0);
        EXPECT_GE(lines.findString("81' 3-1 Denzel Dumfries<br>"), 0);
        EXPECT_GE(lines.findString("Na 64 wedstrijden: 3.45 miljoen toeschouwers; gemiddeld = 54 duizend."), 0);
        EXPECT_GE(lines.findString("<tr><td>&nbsp;Spanje - Costa Rica&nbsp;</td><td class=c>&nbsp;7-0&nbsp;</td><td>&nbsp;Spanje - Costa Rica&nbsp;</td><td class=c>&nbsp;7-0&nbsp;</td><td>&nbsp;Engeland - Iran&nbsp;</td><td class=c>&nbsp;6-2&nbsp;</td></tr>"), 0);
        EXPECT_GE(lines.findString("Strafschoppenserie: 3-4"), 0);
    }

    void TestFormatEkWk::test_translations()
    {
        const auto dutchSettings = html::Settings();
        const auto dutchFormat = FormatEkWkBuilder::build(data_folder, dutchSettings);
        const auto dutchLines = dutchFormat.getPages(2022);
        EXPECT_GE(dutchLines.findString("voorrondes en oefenduels"), 0);
        EXPECT_GE(dutchLines.findString("WK Voetbal 2022 te"), 0);

        auto englishSettings = html::Settings();
        englishSettings.lang = html::Language::English;
        const auto englishFormat = FormatEkWkBuilder::build(data_folder, englishSettings);
        const auto englishLines = englishFormat.getPages(2022);
        EXPECT_GE(englishLines.findString("qualifiers and friendlies"), 0);
        EXPECT_GE(englishLines.findString("WK Football 2022 in"), 0);
    }

    void TestFormatEkWk::test_ekD_2022()
    {
        const auto format_ek_wk_d = FormatEkWkDBuilder::build(data_folder, settings);
        const auto lines = format_ek_wk_d.getPages(2022);
        ASSERT_EQ(lines.data.size(), 126);
    }

}

