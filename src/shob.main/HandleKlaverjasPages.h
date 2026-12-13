#pragma once
#include <string>
#include "../shob.html/Settings.h"

namespace shob::main
{
    class HandleKlaverjasPages
    {
    public:
        static void buildAllKJ(std::string& part, bool skip_kj, shob::html::Settings settings);
    };
}
