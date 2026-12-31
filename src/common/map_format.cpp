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
#include "map_format.h"
#include <cctype>
#include <iomanip>
#include <sstream>

namespace MapFormat
{
    namespace
    {
        struct Block
        {
            std::string name;
            std::vector<std::pair<std::string, std::string>> props;
            std::vector<Block> children;

            std::string Get(const std::string& key, const std::string& def = "") const
            {
                for (const auto& [k, v] : props)
                    if (k == key)
                        return v;
                return def;
            }
        };

        class Lexer
        {
        public:
            explicit Lexer(const std::string& src) : m_src(src)
            {
            }

            bool Next(std::string& tok)
            {
                SkipWhitespaceAndComments();
                if (m_pos >= m_src.size())
                    return false;

                char c = m_src[m_pos];
                if (c == '{' || c == '}')
                {
                    tok.assign(1, c);
                    ++m_pos;
                    return true;
                }

                if (c == '"')
                {
                    ++m_pos;
                    tok.clear();
                    while (m_pos < m_src.size() && m_src[m_pos] != '"')
                    {
                        if (m_src[m_pos] == '\\' && m_pos + 1 < m_src.size())
                            ++m_pos;
                        tok.push_back(m_src[m_pos++]);
                    }
                    if (m_pos >= m_src.size())
                        return false;
                    ++m_pos;
                    return true;
                }

                tok.clear();
                while (m_pos < m_src.size() && !std::isspace(static_cast<unsigned char>(m_src[m_pos])) && m_src[m_pos] != '{' &&
                       m_src[m_pos] != '}')
                {
                    tok.push_back(m_src[m_pos++]);
                }
                return !tok.empty();
            }

        private:
            void SkipWhitespaceAndComments()
            {
                while (m_pos < m_src.size())
                {
                    char c = m_src[m_pos];
                    if (std::isspace(static_cast<unsigned char>(c)))
                    {
                        ++m_pos;
                        continue;
                    }
                    if (c == '/' && m_pos + 1 < m_src.size() && m_src[m_pos + 1] == '/')
                    {
                        m_pos += 2;
                        while (m_pos < m_src.size() && m_src[m_pos] != '\n')
                            ++m_pos;
                        continue;
                    }
                    break;
                }
            }

            const std::string& m_src;
            size_t m_pos = 0;
        };

        bool ParseBlockBody(Lexer& lex, Block& out, std::string& err)
        {
            std::string tok;
            while (lex.Next(tok))
            {
                if (tok == "}")
                    return true;
                std::string nextTok;
                if (!lex.Next(nextTok))
                {
                    err = "Unexpected EOF inside block '" + out.name + "'";
                    return false;
                }
                if (nextTok == "{")
                {
                    Block child;
                    child.name = tok;
                    if (!ParseBlockBody(lex, child, err))
                        return false;
                    out.children.push_back(std::move(child));
                }
                else
                {
                    out.props.push_back({tok, nextTok});
                }
            }
            err = "Unclosed block '" + out.name + "'";
            return false;
        }

        glm::vec2 ParseVec2(const std::string& s, const glm::vec2& def)
        {
            std::stringstream ss(s);
            glm::vec2 v = def;
            ss >> v.x >> v.y;
            return v;
        }

        glm::vec3 ParseVec3(const std::string& s, const glm::vec3& def)
        {
            std::stringstream ss(s);
            glm::vec3 v = def;
            ss >> v.x >> v.y >> v.z;
            return v;
        }

        glm::ivec3 ParseIVec3(const std::string& s, const glm::ivec3& def)
        {
            std::stringstream ss(s);
            glm::ivec3 v = def;
            ss >> v.x >> v.y >> v.z;
            return v;
        }

        std::vector<float> ParseFloats(const std::string& s)
        {
            std::vector<float> out;
            std::stringstream ss(s);
            float f = 0.0f;
            while (ss >> f)
                out.push_back(f);
            return out;
        }

        std::vector<glm::vec3> ParseVerts(const std::string& s)
        {
            std::vector<glm::vec3> out;
            std::stringstream ss(s);
            std::string part;
            while (std::getline(ss, part, ','))
            {
                std::stringstream ps(part);
                glm::vec3 v;
                if (ps >> v.x >> v.y >> v.z)
                    out.push_back(v);
            }
            return out;
        }

        MapSolid ConvertSolid(const Block& b)
        {
            MapSolid solid;
            if (auto s = b.Get("ID"); !s.empty())
                solid.id = static_cast<uint32_t>(std::stoul(s));
            if (auto v = b.Get("VisgroupID"); !v.empty())
                solid.visgroupId = static_cast<uint32_t>(std::stoul(v));
            if (auto g = b.Get("GroupID"); !g.empty())
                solid.groupId = static_cast<uint32_t>(std::stoul(g));

            for (const auto& fb : b.children)
            {
                if (fb.name != "Face")
                    continue;
                MapFace face;
                face.normal = ParseVec3(fb.Get("Normal"), face.normal);
                if (auto dist = fb.Get("Distance"); !dist.empty())
                    face.distance = std::stof(dist);
                face.material = fb.Get("Material", "null");
                face.uAxis = ParseVec3(fb.Get("UAxis"), face.uAxis);
                face.vAxis = ParseVec3(fb.Get("VAxis"), face.vAxis);
                face.scale = ParseVec2(fb.Get("Scale"), face.scale);
                face.shift = ParseVec2(fb.Get("Shift"), face.shift);
                if (auto rot = fb.Get("Rotation"); !rot.empty())
                    face.rotation = std::stof(rot);
                if (auto lms = fb.Get("LightmapScale"); !lms.empty())
                    face.lightmapScale = std::stof(lms);
                if (auto flags = fb.Get("Flags"); !flags.empty())
                    face.flags = static_cast<uint32_t>(std::stoul(flags));
                if (auto verts = fb.Get("Verts"); !verts.empty())
                    face.vertices = ParseVerts(verts);

                for (const auto& child : fb.children)
                {
                    if (child.name == "Displacement")
                    {
                        face.hasDisplacement = true;
                        if (auto pwr = child.Get("Power"); !pwr.empty())
                            face.displacement.power = std::stoi(pwr);
                        face.displacement.material2 = child.Get("Material2");
                        face.displacement.distances = ParseFloats(child.Get("Distances"));
                        face.displacement.alphas = ParseFloats(child.Get("Alphas"));
                    }
                }
                solid.faces.push_back(std::move(face));
            }
            return solid;
        }

        std::string Fmt(const glm::vec3& v)
        {
            std::ostringstream os;
            os << std::setprecision(6) << v.x << " " << v.y << " " << v.z;
            return os.str();
        }

        std::string Fmt(const glm::vec2& v)
        {
            std::ostringstream os;
            os << std::setprecision(6) << v.x << " " << v.y;
            return os.str();
        }

        void WriteSolid(std::ostringstream& os, const MapSolid& s, const std::string& indent)
        {
            os << indent << "Solid\n" << indent << "{\n";
            os << indent << "    \"ID\" \"" << s.id << "\"\n";
            if (s.visgroupId != 0)
                os << indent << "    \"VisgroupID\" \"" << s.visgroupId << "\"\n";
            if (s.groupId != 0)
                os << indent << "    \"GroupID\" \"" << s.groupId << "\"\n";
            for (const auto& f : s.faces)
            {
                os << indent << "    Face\n" << indent << "    {\n";
                os << indent << "        \"Normal\" \"" << Fmt(f.normal) << "\"\n";
                os << indent << "        \"Distance\" \"" << f.distance << "\"\n";
                os << indent << "        \"Material\" \"" << f.material << "\"\n";
                os << indent << "        \"UAxis\" \"" << Fmt(f.uAxis) << "\"\n";
                os << indent << "        \"VAxis\" \"" << Fmt(f.vAxis) << "\"\n";
                os << indent << "        \"Scale\" \"" << Fmt(f.scale) << "\"\n";
                os << indent << "        \"Shift\" \"" << Fmt(f.shift) << "\"\n";
                os << indent << "        \"Rotation\" \"" << f.rotation << "\"\n";
                os << indent << "        \"LightmapScale\" \"" << f.lightmapScale << "\"\n";
                os << indent << "        \"Flags\" \"" << f.flags << "\"\n";
                if (!f.vertices.empty())
                {
                    os << indent << "        \"Verts\" \"";
                    for (size_t i = 0; i < f.vertices.size(); ++i)
                    {
                        if (i > 0)
                            os << ", ";
                        os << Fmt(f.vertices[i]);
                    }
                    os << "\"\n";
                }
                if (f.hasDisplacement)
                {
                    os << indent << "        Displacement\n" << indent << "        {\n";
                    os << indent << "            \"Power\" \"" << f.displacement.power << "\"\n";
                    os << indent << "            \"Material2\" \"" << f.displacement.material2 << "\"\n";
                    os << indent << "            \"Distances\" \"";
                    for (size_t i = 0; i < f.displacement.distances.size(); ++i)
                    {
                        if (i > 0)
                            os << ' ';
                        os << f.displacement.distances[i];
                    }
                    os << "\"\n";
                    os << indent << "            \"Alphas\" \"";
                    for (size_t i = 0; i < f.displacement.alphas.size(); ++i)
                    {
                        if (i > 0)
                            os << ' ';
                        os << f.displacement.alphas[i];
                    }
                    os << "\"\n";
                    os << indent << "        }\n";
                }
                os << indent << "    }\n";
            }
            os << indent << "}\n";
        }
    } // namespace

    bool Parse(const std::string& text, MapFile& outMap, std::string& outError)
    {
        outMap = MapFile{};
        std::string clean = text;
        if (clean.size() >= 3 && static_cast<unsigned char>(clean[0]) == 0xEF && static_cast<unsigned char>(clean[1]) == 0xBB &&
            static_cast<unsigned char>(clean[2]) == 0xBF)
        {
            clean.erase(0, 3);
        }

        Lexer lex(clean);
        std::string rootName, openBrace;
        if (!lex.Next(rootName) || rootName != "Map" || !lex.Next(openBrace) || openBrace != "{")
        {
            outError = "Expected root block 'Map { ... }'";
            return false;
        }

        Block root;
        root.name = rootName;
        if (!ParseBlockBody(lex, root, outError))
            return false;

        if (auto ver = root.Get("Version"); !ver.empty())
            outMap.version = std::stoi(ver);

        for (const auto& child : root.children)
        {
            if (child.name == "Properties")
            {
                for (const auto& [k, v] : child.props)
                    outMap.properties[k] = v;
            }
            else if (child.name == "Visgroup")
            {
                MapVisgroup vg;
                if (auto s = child.Get("ID"); !s.empty())
                    vg.id = static_cast<uint32_t>(std::stoul(s));
                vg.name = child.Get("Name", "Visgroup");
                vg.color = ParseIVec3(child.Get("Color"), vg.color);
                vg.visible = child.Get("Visible", "1") != "0";
                outMap.visgroups.push_back(std::move(vg));
            }
            else if (child.name == "Solid")
            {
                outMap.worldSolids.push_back(ConvertSolid(child));
            }
            else if (child.name == "Entity")
            {
                MapEntity ent;
                if (auto s = child.Get("ID"); !s.empty())
                    ent.id = static_cast<uint32_t>(std::stoul(s));
                if (auto v = child.Get("VisgroupID"); !v.empty())
                    ent.visgroupId = static_cast<uint32_t>(std::stoul(v));
                if (auto g = child.Get("GroupID"); !g.empty())
                    ent.groupId = static_cast<uint32_t>(std::stoul(g));
                ent.className = child.Get("ClassName");
                ent.origin = ParseVec3(child.Get("Origin"), ent.origin);
                ent.angles = ParseVec3(child.Get("Angles"), ent.angles);

                for (const auto& ec : child.children)
                {
                    if (ec.name == "KeyValues")
                    {
                        for (const auto& [k, v] : ec.props)
                            ent.keyvalues[k] = v;
                    }
                    else if (ec.name == "Output")
                    {
                        std::string name = ec.Get("Name");
                        EntityIO io;
                        io.targetEntity = ec.Get("Target");
                        io.input = ec.Get("Input");
                        io.parameter = ec.Get("Parameter");
                        if (auto d = ec.Get("Delay"); !d.empty())
                            io.delay = std::stof(d);
                        if (auto t = ec.Get("Times"); !t.empty())
                            io.timesToFire = std::stoi(t);
                        ent.outputs.push_back({name, io});
                    }
                    else if (ec.name == "Solid")
                    {
                        ent.solids.push_back(ConvertSolid(ec));
                    }
                }
                outMap.entities.push_back(std::move(ent));
            }
        }
        return true;
    }

    std::string Serialize(const MapFile& map)
    {
        std::ostringstream os;
        os << "Map\n{\n";
        os << "    \"Version\" \"" << map.version << "\"\n";

        if (!map.properties.empty())
        {
            os << "    Properties\n    {\n";
            for (const auto& [k, v] : map.properties)
                os << "        \"" << k << "\" \"" << v << "\"\n";
            os << "    }\n";
        }

        for (const auto& vg : map.visgroups)
        {
            os << "    Visgroup\n    {\n";
            os << "        \"ID\" \"" << vg.id << "\"\n";
            os << "        \"Name\" \"" << vg.name << "\"\n";
            os << "        \"Color\" \"" << vg.color.x << " " << vg.color.y << " " << vg.color.z << "\"\n";
            os << "        \"Visible\" \"" << (vg.visible ? "1" : "0") << "\"\n";
            os << "    }\n";
        }

        for (const auto& e : map.entities)
        {
            os << "    Entity\n    {\n";
            os << "        \"ID\" \"" << e.id << "\"\n";
            if (e.visgroupId != 0)
                os << "        \"VisgroupID\" \"" << e.visgroupId << "\"\n";
            if (e.groupId != 0)
                os << "        \"GroupID\" \"" << e.groupId << "\"\n";
            os << "        \"ClassName\" \"" << e.className << "\"\n";
            os << "        \"Origin\" \"" << Fmt(e.origin) << "\"\n";
            os << "        \"Angles\" \"" << Fmt(e.angles) << "\"\n";

            if (!e.keyvalues.empty())
            {
                os << "        KeyValues\n        {\n";
                for (const auto& [k, v] : e.keyvalues)
                    os << "            \"" << k << "\" \"" << v << "\"\n";
                os << "        }\n";
            }

            for (const auto& [name, io] : e.outputs)
            {
                os << "        Output\n        {\n";
                os << "            \"Name\" \"" << name << "\"\n";
                os << "            \"Target\" \"" << io.targetEntity << "\"\n";
                os << "            \"Input\" \"" << io.input << "\"\n";
                os << "            \"Parameter\" \"" << io.parameter << "\"\n";
                os << "            \"Delay\" \"" << io.delay << "\"\n";
                os << "            \"Times\" \"" << io.timesToFire << "\"\n";
                os << "        }\n";
            }

            for (const auto& s : e.solids)
                WriteSolid(os, s, "        ");
            os << "    }\n";
        }

        for (const auto& s : map.worldSolids)
            WriteSolid(os, s, "    ");

        os << "}\n";
        return os.str();
    }
} // namespace MapFormat
