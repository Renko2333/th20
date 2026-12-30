#pragma once

class Radian;

class FVector {
public:
    float x, y, z;
    constexpr FVector() noexcept : x(0), y(0), z(0) {}
    FVector(float x, float y, float z) : x(x), y(y), z(z) {}
    FVector(float x, float y) : FVector(x, y, 0) {}
    float &operator[](int index) { return ((float *)this)[index]; }
    FVector operator+(const FVector &p) const { return FVector(x + p.x, y + p.y, z + p.z); }
    FVector operator-(const FVector &p) const { return FVector(x - p.x, y - p.y, z - p.z); }
    FVector operator*(float t) const { return FVector(x * t, y * t, z * t); }
    FVector operator/(float t) const { return FVector(x / t, y / t, z / t); }
    FVector &operator+=(const FVector &p) {
        x += p.x;
        y += p.y;
        z += p.z;
        return *this;
    }
    FVector &operator-=(const FVector &p) {
        x -= p.x;
        y -= p.y;
        z -= p.z;
        return *this;
    }
    FVector &operator*=(float n) {
        x *= n;
        y *= n;
        z *= n;
        return *this;
    }
    FVector &operator/=(float n) {
        x /= n;
        y /= n;
        z /= n;
        return *this;
    }
    FVector &operator*=(Radian angle);
    void clipXY();
    void clipXY(int digits);
};

struct Vector2 {
    float x = 0, y = 0;
    constexpr Vector2() noexcept {}
    Vector2(float x, float y) : x(x), y(y) {}
    Vector2 operator+(const Vector2 &p) const { return Vector2(x + p.x, y + p.y); }
    Vector2 operator/(float t) const { return Vector2(x / t, y / t); }
    Vector2 operator*(float t) const { return Vector2(x * t, y * t); }
    Vector2 operator-(const Vector2 &p) const { return Vector2(x - p.x, y - p.y); }
    Vector2 operator+=(const Vector2 &p) {
        x += p.x;
        y += p.y;
        return *this;
    }
    Vector2 operator*=(float factor) {
        x *= factor;
        y *= factor;
        return *this;
    }
};

struct ColorChannels {
    unsigned char b, g, r, a;
};

class RGBColor {
public:
    unsigned char b, g, r;
    RGBColor() : b(0), g(0), r(0) {}
    RGBColor(unsigned char r, unsigned char g, unsigned char b) : b(b), g(g), r(r) {}
};

constexpr FVector zeroVector;
constexpr Vector2 zeroVector2;
float getLengthSq(const FVector &v);
float getLength(const FVector &v);

struct RGBInt {
    int b = 0, g = 0, r = 0;
    RGBInt() {}
    RGBInt(const RGBColor &color) {
        r = color.r;
        g = color.g;
        b = color.b;
    }
    RGBInt(int r, int g, int b) : b(b), g(g), r(r) {}
    RGBInt operator+(RGBInt p) const { return RGBInt(r + p.r, g + p.g, b + p.b); }
    RGBInt operator-(RGBInt p) const { return RGBInt(r - p.r, g - p.g, b - p.b); }
    RGBInt operator*(float t) const { return RGBInt(int(r * t), int(g * t), int(b * t)); }
};

class Vector4 {
public:
    float x = 0, y = 0, z = 0, w = 0;
    Vector4() noexcept = default;
};

class Radian {
public:
    float value = 0;
    Radian() noexcept {}
    Radian(float angle);
    float *Data() { return &value; }
    operator float() const { return value; }
    Radian operator+(const Radian &a) const { return Radian(value + a.value); }
    Radian operator-(const Radian &a) const;
    Radian operator+(float angle) const { return Radian(value + angle); }
    Radian operator-(float angle) const;
    Radian operator*(float scale) const { return Radian(value * scale); }
    Radian operator/(float scale) const { return Radian(value / scale); }
    Radian &operator=(float angle);
    Radian &operator=(const Vector2 &v);
    Radian &operator+=(const Radian &angle);
    Radian &operator+=(float angle);
    Radian &operator-=(float angle);
    Radian &operator*=(float scale);
    void getVector(FVector &out, const FVector *base, float radius);
};
