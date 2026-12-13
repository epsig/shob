#include "ReadEnvironment.h"
#include <cstdlib>
#include <filesystem>
#include "../shob.general/ShobException.h"

namespace shob::main
{
    namespace fs = std::filesystem;

    std::string ReadEnvironment::readStatsFolder()
    {
        auto env_p = std::getenv("SHOB_STATS_FOLDER");
        if (env_p != nullptr)
        {
            if (fs::exists(env_p))
            {
                return fs::path(env_p).lexically_normal().string();
            }
            else
            {
                throw general::ShobException("Environment variable SHOB_STATS_FOLDER is set to a non-existing folder: " + std::string(env_p));
            }
        }
        return "";
    }
}