#pragma once
#include "../shob.general/MultipleStrings.h"
#include <string_view>
#include "../shob.html/Settings.h"

namespace shob::pages
{
    class FormatKlaverjas
    {
    public:
        explicit FormatKlaverjas(shob::html::Settings settings) : settings(settings)
        {
            output_folder = (settings.lang == shob::html::Language::Dutch ? "../pages/" : "../pages_new/");
        }
        void rebuildKlaverjas(std::string_view type, std::string_view location);
        general::MultipleStrings getKlaverjas(std::string_view type, std::string_view location);
        general::MultipleStrings getKlaverjasKleinScherm(std::string_view location);
        void rebuildFaq();
        general::MultipleStrings getFaq();
    private:
        shob::html::Settings settings;
        std::string output_folder;
    };
}
