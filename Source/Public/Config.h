#pragma once

#include "BountyBoard.h"

#include <fstream>
#include <stdexcept>

namespace BountyBoard
{
    inline void ReadConfig()
    {
        const std::string path = AsaApi::Tools::GetCurrentDir() + "/ArkApi/Plugins/" + PROJECT_NAME + "/config.json";
        std::ifstream file{ path };
        if (!file.is_open())
            throw std::runtime_error("I could not read the config file at " + path);
        file >> config;
        file.close();
        isDebug = section("General").value("Debug", false);
    }
}
