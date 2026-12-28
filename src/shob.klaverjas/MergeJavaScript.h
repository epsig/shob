#pragma once

#include "../shob.html/Settings.h"
#include <string>

namespace shob::klaverjas
{
    class MergeJavaScript
    {
    public:
        static void mergeFiles(const std::string& displayType, const shob::html::Settings& settings);
    };
}
