#pragma once

class HitInf;
class FVector;

class HitID {
    int number = 0;
public:
    HitID() noexcept {}
    HitID(int n) noexcept : number(n) {}
    int getID() { return number; }
    void operator=(int n) { number = n; }
    int operator==(const HitID &other) const { return number == other.number; }
    HitInf *getHit();
    HitID setBomb();
    void setPosition(const FVector &pos);
    void setFree();
};
