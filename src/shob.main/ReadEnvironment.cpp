#include "ReadEnvironment.h"
#include <cstdlib>

namespace shob::main
{
    std::string ReadEnvironment::readStatsFolder()
    {
        return std::getenv("SHOB_STATS_FOLDER") ? std::getenv("SHOB_STATS_FOLDER") : "";
    }
}