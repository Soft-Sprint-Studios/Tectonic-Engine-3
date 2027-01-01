/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <glm/glm.hpp>

// Save game api was heavily inspired by pathos

enum class FieldType
{
    Float,
    Int32,
    Bool,
    Vec3,
    String
};

struct SaveField
{
    FieldType type;
    std::string name;
    size_t offset;
    size_t size;
};

#define DATA_FIELD(cls, member, type) {type, #member, (size_t)(&((cls*)0)->member), sizeof(((cls*)0)->member)}

namespace Save
{
    void Write(const std::string& name);
    void Read(const std::string& name);
} // namespace Save