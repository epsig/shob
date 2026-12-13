#pragma once
#include <string>
#include "../shob.html/Settings.h"

namespace shob::main
{
    class HandleRemainingPages
    {
    public:
        static void buildAllRemaining(std::string& part, int dd, const std::string& stats_folder, html::Settings settings);
    };
}
