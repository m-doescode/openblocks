#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>

#include "base.h"
#include "error/data.h"

class Vector3 {
    AUTOGEN_PREAMBLE_DATA
    glm::vec3 vector;

public:
    Vector3();
    Vector3(float x, float y, float z);
    explicit inline Vector3(float value) : Vector3(value, value, value) {}
    Vector3(const glm::vec3&);
    virtual ~Vector3();

    static Vector3 ZERO;
    static Vector3 ONE;

    virtual const std::string ToString() const;
    virtual void Serialize(pugi::xml_node node) const;

    static result<Vector3, DataParseError> Deserialize(pugi::xml_node node);
    static result<Vector3, DataParseError> FromString(std::string);

    static void PushLuaLibrary(lua_State*);

    operator glm::vec3() const;

    inline float X() const { return vector.x; }
    inline float Y() const { return vector.y; }
    inline float Z() const { return vector.z; }
    inline float Magnitude() const { return glm::length(vector); }
    inline Vector3 Unit() const { return glm::normalize(vector); }
    inline Vector3 Abs() const { return glm::abs(vector); }
    Vector3 Lerp(Vector3 goal, float alpha);

    Vector3 Cross(Vector3) const;
    float Dot(Vector3) const;

    // Operators
    Vector3 operator*(float) const;
    Vector3 operator/(float) const;
    Vector3 operator*(Vector3) const; // Component-wise
    Vector3 operator/(Vector3) const; // Component-wise
    Vector3 operator+(Vector3) const;
    Vector3 operator-(Vector3) const;
    Vector3 operator-() const;

    bool operator<(Vector3) const;
    bool operator<=(Vector3) const;
    bool operator>(Vector3) const;
    bool operator>=(Vector3) const;
    bool operator==(Vector3) const;

    // Augmented shorthands
    inline Vector3 operator*=(float factor) { return *this = *this * factor; }
    inline Vector3 operator/=(float factor) { return *this = *this / factor; }
    inline Vector3 operator*=(Vector3 factor) { return *this = *this * factor; }
    inline Vector3 operator/=(Vector3 factor) { return *this = *this / factor; }
    inline Vector3 operator+=(Vector3 vector) { return *this = *this + vector; }
    inline Vector3 operator-=(Vector3 vector) { return *this = *this + vector; }
};

inline void printVec(Vector3 vec) {
    printf("(%f, %f, %f)\n", vec.X(), vec.Y(), vec.Z());
}