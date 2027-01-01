/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct EntityIO
{
    std::string targetEntity;
    std::string input;
    std::string parameter;
    float delay = 0.0f;
    int timesToFire = -1;
};

struct EntityData
{
    std::string className;
    std::unordered_map<std::string, std::string> keyvalues;
    std::vector<std::pair<std::string, EntityIO>> outputs;
    int modelIndex = -1;
};
