#include "TestTranslations.h"

#include <gtest/gtest.h>
#include <chrono>
#include <filesystem>
#include <fstream>

#include "../shob.general/ShobException.h"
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

	namespace
	{
		class TranslationLoaderTest : public ::testing::Test
		{
		protected:
			std::filesystem::path folder;
			bool ownsFolder = false;

			void SetUp() override
			{
				folder = std::filesystem::temp_directory_path() / ("shob-translation-loader-" +
					std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
				ownsFolder = std::filesystem::create_directory(folder);
				ASSERT_TRUE(ownsFolder);
			}

			void TearDown() override
			{
				if (ownsFolder) std::filesystem::remove_all(folder);
			}

			void writeLocale(const std::filesystem::path& directory, const std::string& locale, const std::string& value)
			{
				std::filesystem::create_directories(directory);
				std::ofstream file(directory / ("translations." + locale + ".xml"));
				ASSERT_TRUE(file.is_open());
				file << "<translations><text key=\"example\">" << value << "</text></translations>";
				file.close();
				ASSERT_TRUE(file.good());
			}
		};
	}

	TEST_F(TranslationLoaderTest, SelectsFirstCompleteFolderAndLoadsBothLocales)
	{
		writeLocale(folder / "incomplete", "en", "incomplete");
		writeLocale(folder / "first", "en", "first English");
		writeLocale(folder / "first", "nl", "first Dutch");
		writeLocale(folder / "second", "en", "second English");
		writeLocale(folder / "second", "nl", "second Dutch");

		const auto translations = TranslationLoader::loadFromFolders({ folder / "incomplete", folder / "first", folder / "second" });
		EXPECT_EQ("first English", translations.translate("en", "example"));
		EXPECT_EQ("first Dutch", translations.translate("nl", "example"));
	}

	TEST_F(TranslationLoaderTest, DataFolderSearchAndPreferredFolderPrecedence)
	{
		const auto dataFolder = folder / "sport" / "eredivisie";
		writeLocale(folder / "sport" / "translations", "en", "near English");
		writeLocale(folder / "sport" / "translations", "nl", "near Dutch");
		writeLocale(folder / "preferred", "en", "preferred English");
		writeLocale(folder / "preferred", "nl", "preferred Dutch");

		const auto nearby = TranslationLoader::loadForDataFolder(dataFolder);
		const auto preferred = TranslationLoader::loadForDataFolder(dataFolder, { folder / "preferred" });
		EXPECT_EQ("near Dutch", nearby.translate("nl", "example"));
		EXPECT_EQ("preferred Dutch", preferred.translate("nl", "example"));
	}

	TEST_F(TranslationLoaderTest, UsesSecondDataRelativeFolderWhenFirstIsIncomplete)
	{
		const auto dataFolder = folder / "sport" / "eredivisie";
		writeLocale(folder / "sport" / "translations", "en", "incomplete");
		writeLocale(folder / "translations", "en", "root English");
		writeLocale(folder / "translations", "nl", "root Dutch");

		const auto translations = TranslationLoader::loadForDataFolder(dataFolder);
		EXPECT_EQ("root English", translations.translate("en", "example"));
		EXPECT_EQ("root Dutch", translations.translate("nl", "example"));
	}

	TEST_F(TranslationLoaderTest, ReportsMissingCompletePair)
	{
		writeLocale(folder / "incomplete", "en", "English");
		try
		{
			TranslationLoader::loadFromFolders({ folder / "missing", folder / "incomplete" });
			FAIL() << "Expected missing translations to be reported";
		}
		catch (const ShobException& error)
		{
			EXPECT_NE(std::string(error.what()).find((folder / "missing").string()), std::string::npos);
			EXPECT_NE(std::string(error.what()).find((folder / "incomplete").string()), std::string::npos);
		}
	}

	TEST_F(TranslationLoaderTest, InvalidXmlDoesNotFallBackToAnotherFolder)
	{
		writeLocale(folder / "invalid", "nl", "Dutch");
		{
			std::ofstream file(folder / "invalid" / "translations.en.xml");
			ASSERT_TRUE(file.is_open());
			file << "<translations>";
		}
		writeLocale(folder / "valid", "en", "English");
		writeLocale(folder / "valid", "nl", "Dutch");

		EXPECT_THROW(TranslationLoader::loadFromFolders({ folder / "invalid", folder / "valid" }), std::exception);
	}
}
