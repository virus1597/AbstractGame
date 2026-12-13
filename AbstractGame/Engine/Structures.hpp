#pragma once
#include <cmath>
#include <algorithm>
#include <array>
namespace Struct {
    enum LOG_Type : uint32_t {
        EngineInfo = 1 << 0,
        EngineWarn = 1 << 1,
        EngineError = 1 << 2,
        RenderInfo = 1 << 3,
        RenderError = 1 << 4,
        LogAll = 0xFFFF
    };


    struct Vec2 {
        union {
            double Data[2];
            struct { float x, y; };
        };
        Vec2() : x(0.0), y(0.0) {};
        Vec2(double x, double y) : x(x), y(y) {};

        double& operator[](size_t index) { return Data[index]; }
        double operator[](size_t index) const { return Data[index]; }

        Vec2 operator+(const Vec2& other) const {
            return Vec2(x + other.x, y + other.y);
        }

        Vec2 operator-(const Vec2& other) const {
            return Vec2(x - other.x, y - other.y);
        }

        Vec2 operator*(double scalar) const {
            return Vec2(x * scalar, y * scalar);
        }
        Vec2 operator*(const Vec2& other) const {
            return Vec2(x * other.x, y * other.y);
        }

        Vec2 operator/(double scalar) const {
            double inv = 1.0f / scalar;
            return Vec2(x * inv, y * inv);
        }

        Vec2& operator+=(const Vec2& other) {
            x += other.x; y += other.y;
            return *this;
        }

        Vec2& operator-=(const Vec2& other) {
            x -= other.x; y -= other.y;
            return *this;
        }

        double lengthSquared() const {
            return x * x + y * y;
        }

        double length() const {
            return std::sqrt(lengthSquared());
        }

        Vec2 normalized() const {
            double len = length();
            if (len > 0.0f) {
                return *this / len;
            }
            return Vec2(0.0f, 0.0f);
        }

        void normalize() {
            float len = length();
            if (len > 0.0f) {
                *this = *this / len;
            }
        }

        bool isEqual(const Vec2& other, double epsilon = 1e-5f) const {
            double error_x = std::abs(x - other.x);
            double error_y = std::abs(y - other.y);

            double max_error = std::max({ error_x, error_y });

            return max_error <= epsilon;
        }
    };

    struct Vec3 {
        union {
            double data[3];
            struct { double x, y, z; };
        };

        Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
        Vec3(double _x, double _y, double _z) : x(_x), y(_y), z(_z) {}

        double& operator[](size_t index) { return data[index]; }
        double operator[](size_t index) const { return data[index]; }

        Vec3 operator+(const Vec3& other) const {
            return Vec3(x + other.x, y + other.y, z + other.z);
        }

        Vec3 operator-(const Vec3& other) const {
            return Vec3(x - other.x, y - other.y, z - other.z);
        }

        Vec3 operator*(double scalar) const {
            return Vec3(x * scalar, y * scalar, z * scalar);
        }
        Vec3 operator*(const Vec3& other) const {
            return Vec3(x * other.x, y * other.y, z * other.z);
        }

        Vec3 operator/(double scalar) const {
            double inv = 1.0f / scalar;
            return Vec3(x * inv, y * inv, z * inv);
        }

        Vec3& operator+=(const Vec3& other) {
            x += other.x; y += other.y; z += other.z;
            return *this;
        }

        Vec3& operator-=(const Vec3& other) {
            x -= other.x; y -= other.y; z -= other.z;
            return *this;
        }

        double lengthSquared() const {
            return x * x + y * y + z * z;
        }

        double length() const {
            return std::sqrt(lengthSquared());
        }

        Vec3 normalized() const {
            double len = length();
            if (len > 0.0f) {
                return *this / len;
            }
            return Vec3(0.0f, 0.0f, 0.0f);
        }

        void normalize() {
            double len = length();
            if (len > 0.0f) {
                *this = *this / len;
            }
        }

        bool isEqual(const Vec3& other, double epsilon = 1e-5f) const {
            double error_x = std::abs(x - other.x);
            double error_y = std::abs(y - other.y);
            double error_z = std::abs(z - other.z);

            double max_error = std::max({ error_x, error_y, error_z });

            return max_error <= epsilon;
        }
        double dot(const Vec3& other) const {
            return x * other.x + y * other.y + z * other.z;
        }

        Vec3 cross(const Vec3& other) const {
            return Vec3(
                y * other.z - z * other.y,
                z * other.x - x * other.z,
                x * other.y - y * other.x
            );
        }
    };
}