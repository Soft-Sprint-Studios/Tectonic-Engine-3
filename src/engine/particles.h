/* SPDX-License-Identifier: 0BSD */
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

struct ParticleDef
{
    std::string name;
    std::string textureName;
    float lifetime;
    float startSize, endSize;
    glm::vec4 startColor, endColor;
    float minSpeed = 1.0f, maxSpeed = 2.0f;
    float spread = 0.0f;
    float gravity;
    float rate;
    bool additive;
};

struct ParticleInstance
{
    glm::vec3 pos;
    glm::vec3 vel;
    glm::vec4 col;
    float size;
    float life;
    float maxLife;
};

class ParticleSystem
{
public:
    ParticleSystem(const ParticleDef& def, const glm::vec3& origin);
    void Update(float dt);

    bool IsDead() const;
    void SetActive(bool active);
    void SetOrigin(const glm::vec3& pos);
    void SetAngles(const glm::vec3& angles);

    ParticleDef& GetDef();
    const ParticleDef& GetDef() const;
    const std::vector<ParticleInstance>& GetParticles() const;

private:
    ParticleDef m_def;
    glm::vec3 m_origin;
    glm::mat3 m_rotationMatrix = glm::mat3(1.0f);
    std::vector<ParticleInstance> m_particles;
    float m_spawnAccum;
    bool m_active;
};

namespace Particles
{
    void LoadDefinitions(const std::string& path);
    void Update(float dt);
    void Shutdown();

    std::shared_ptr<ParticleSystem> CreateSystem(const std::string& name, const glm::vec3& origin);
    const std::vector<std::shared_ptr<ParticleSystem>>& GetActiveSystems();
} // namespace Particles