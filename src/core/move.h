#pragma once
#include "geometry.h"
#include <cstring>

struct MoveInf {
    enum Mode : unsigned { Linear, Mode1, Circle, Ellipse, Wave };

    FVector position, waveCenter;
    float speed = 0;
    Radian angle;
    float radius = 0, rate = 0;
    Radian axis;
    float aspect = 0;
    Radian phase;
    float drag = 0;
    // Circular and elliptical motion use this vector as the orbit center.
    FVector velocity;
    struct {
        Mode mode : 4;
        unsigned turning : 1;
        unsigned fixed : 1;
    } flags = {};

    void Init() { std::memset(this,0,sizeof(*this)); }
    void SetPosition(const FVector &value) { position = value; }
    void SetX(float x) { position.x = x; }
    void addPositionX(float x) { position.x += x; }
    void addSpeed(float n) { speed += n; }
    void addPosition(const FVector &p) { position += p; }
    void setVelocityFixed(int n) { flags.fixed = n; }
    void setPosY(float y) { position.y = y; }
    MoveInf &operator=(const FVector &value) { position = value; return *this; }
    float GetX() { return position.x; }
    float getPositionY() { return position.y; }
    float getVelocityX() { return velocity.x; }
    float getVelocityY() { return velocity.y; }
    float VelocityAngle() {
        return getPolarAngle(velocity);
    }
    float getRadius() { return radius; }
    FVector &getPosition() { return position; }
    operator FVector() { return position; }
    void setLinear() { flags.mode = Linear; }
    void setCircle() { flags.mode = Circle; }
    void setEllipseMode() { flags.mode = Ellipse; }
    int isCircle() { return flags.mode == Circle; }
    int isEllipse() { return flags.mode == Ellipse; }
    float getRadialSpeed() { return rate; }
    float getEllipseAspect() { return aspect; }
    float getEllipseAngle() noexcept { return axis; }
    void setEllipseAngle(float value) noexcept { axis = normalizeAngle(value); }
    void SetAspect(float value) { aspect = value; }
    void setVectorX(float value) { velocity.x = value; }
    void setVectorY(float value) { velocity.y = value; }
    void setSpeed(float n) { speed = n; }
    float getSpeed() { return speed; }
    void setRadius(float n) { radius = n; }
    void setRadialSpeed(float n) { rate = n; }
    Radian &GetAngle() { return angle; }
    void setRotation(float v) noexcept { angle = v; }
    int isOutside(float x, float y, float w, float h) {
        return position.x < x-w/2 || position.x > x+w/2 ||
               position.y < y-h/2 || position.y > y+h/2;
    }
    FVector &getVelocity() { return velocity; }
    void setVelocity(const FVector &value) { velocity = value; }
    void setVelocityZ(float value) { velocity.z = value; }
    void addRadius(float delta) { radius += delta; }
    void addRotation(float delta) noexcept { angle += delta; }
    int isWave() { return flags.mode == Wave; }
    void UpdatePosition();
    void UpdateVelocity();
    void UpdatePositionFromCenter();
    void Update() {
        UpdateVelocity();
        UpdatePosition();
    }
};
