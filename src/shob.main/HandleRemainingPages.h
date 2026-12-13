#pragma once
#include <string>

namespace shob::main
{
    class HandleRemainingPages
    {
    public:
        static void buildAllRemaining(std::string& part, int dd, const std::string& stats_folder);
    };
}
