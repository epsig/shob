#pragma once
#include <string>
#include "../shob.html/Settings.h"

namespace shob::main
{
    class HandleBookmarksPages
    {
    public:
        static void buildAllBookmarks(std::string& part, int dd, const html::Settings& settings);
    };
}
