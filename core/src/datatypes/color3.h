#pragma once

#include <glm/ext/vector_float3.hpp>

#include "base.h"
#include "error/data.h"

class Color3 {
    AUTOGEN_PREAMBLE_DATA

    float r;
    float g;
    float b;

public:
    Color3(float r, float g, float b);
    Color3();
    Color3(const glm::vec3&);
    virtual ~Color3();

    static Color3 FromHex(std::string hex);

    virtual const std::string ToString() const;
    std::string ToHex() const;
    virtual void Serialize(pugi::xml_node node) const;
    static result<Color3, DataParseError> Deserialize(pugi::xml_node node);

    static void PushLuaLibrary(lua_State*);

    operator glm::vec3() const;

    inline float R() const { return r; }
    inline float G() const { return g; }
    inline float B() const { return b; }

    bool operator==(Color3) const;
};