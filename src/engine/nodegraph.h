/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>

// NavHull idea inspired by pathos ai_nodegraph
enum class NavHull
{
    Small,
    Human,
    Large,
    Fly
};

struct AINode
{
    int index;
    glm::vec3 origin;
    std::vector<int> links;
};

class AINodeGraph
{
public:
    void Init();
    void Clear();

    int AddNode(const glm::vec3& pos);
    void BuildLinks();

    int GetNearestNode(const glm::vec3& pos, NavHull hull);
    std::vector<glm::vec3> FindPath(const glm::vec3& startPos, const glm::vec3& endPos, NavHull hull);

    const std::vector<AINode>& GetNodes() const
    {
        return m_nodes;
    }

private:
    struct PathNode
    {
        int nodeIdx;
        float gScore;
        float fScore;
        int parentIdx = -1;
    };

    bool IsPathValid(const glm::vec3& start, const glm::vec3& end, NavHull hull);
    std::vector<AINode> m_nodes;
};

namespace Nodegraph
{
    AINodeGraph* Get();
}