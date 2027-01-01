/* SPDX-License-Identifier: 0BSD */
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
