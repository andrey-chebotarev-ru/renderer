#pragma once

#include <vector>
#include <string>

using BoolList = std::vector<bool>;
using MightSeeTable = std::vector<BoolList>;
using VisBitsTable = std::vector<BoolList>;
using PVSTable = std::vector<BoolList>;
using StringList = std::vector<std::string>;
using IndicesList = std::vector<uint32_t>;

constexpr uint32_t invalidIdx = UINT32_MAX;