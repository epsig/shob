#include "TestTranslations.h"

#include <gtest/gtest.h>

#include "../shob.general/Translations.h"
#include "../shob.test.utils/TestUtils.h"

namespace shob::general::test
{
	void TestTranslations::testLoadAndTranslate()
	{
		Translations translations;
		translations.loadFile("en", readers::test::TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.en.xml"));
		translations.loadFile("nl", readers::test::TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.nl.xml"));

		ASSERT_TRUE(translations.hasLocale("en"));
		ASSERT_TRUE(translations.hasLocale("nl"));

		EXPECT_EQ("No result", translations.translate("en", "standings.noResult"));
		EXPECT_EQ("Geen uitslag", translations.translate("nl", "standings.noResult"));
		EXPECT_EQ("Punten", translations.translate("nl", "standings.points"));
	}

	void TestTranslations::testFallbackToEnglish()
	{
		Translations translations;
		translations.loadFile("en", readers::test::TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.en.xml"));

		EXPECT_EQ("No result", translations.translate("nl", "standings.noResult"));
	}

	void TestTranslations::testMissingReturnsKey()
	{
		Translations translations;
		translations.loadFile("en", readers::test::TestUtils::refFileWithPath(__FILE__, "../../data/translations/translations.en.xml"));

		EXPECT_EQ("standings.unknown", translations.translate("nl", "standings.unknown"));
	}
}
