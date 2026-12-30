#pragma once

class EnemyInf;
class FVector;

class EnemyID {
    int id = 0;
public:
    EnemyID() noexcept = default;
    EnemyID(int n) noexcept : id(n) {}
    unsigned getID() { return id; }
    operator unsigned() const { return id; }
    void operator=(int n) { id = n; }
    EnemyInf *getEnemy();
    const FVector &getPosition();
};
