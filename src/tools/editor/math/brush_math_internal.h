/*
 * MIT License
 *
 * Copyright (c) 2025-2027 Soft Sprint Studios
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#pragma once
#include "map_format.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace Editor::BrushMathDetail
{
    std::vector<glm::dvec3> ClipPolygonHalfSpace(const std::vector<glm::dvec3>& poly, const glm::dvec3& n, double d);
    std::vector<glm::vec3> BuildWindingFromPlanes(const MapFormat::MapSolid& solid, size_t faceIdx);
    void RecomputePlane(MapFormat::MapFace& f);
    void DefaultUVAxes(const glm::vec3& n, glm::vec3& outU, glm::vec3& outV);
    MapFormat::MapFace MakeFace(std::vector<glm::vec3> verts, const std::string& mat);
    std::vector<glm::vec3> DedupeAndSortCCW(const std::vector<glm::dvec3>& pts, const glm::dvec3& n);
} // namespace Editor::BrushMathDetail
