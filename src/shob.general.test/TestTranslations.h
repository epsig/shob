#pragma once

namespace shob::general::test
{
	class TestTranslations
	{
	public:
		static void testLoadAndTranslate();
		static void testFallbackToEnglish();
		static void testMissingReturnsKey();
	};
}
