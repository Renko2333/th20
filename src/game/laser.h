#pragma once
#include "bullet.h"

class CollisionDataInf
{
  public:
    FVector position;
    FVector end;
    Vector2 size;
    float value20 = 0;
    float angle = 0;
    float direction = 0;
    float speed = 0;
    int state30 = 0;
    // Only copied or cleared together with state30.
    void *context = nullptr;
    struct
    {
        unsigned bit0 : 1, bit1 : 1, rect : 1, active : 1;
    } flags = {};
    CollisionDataInf() noexcept
    {
    }
};
using LaserHitDataInf = CollisionDataInf;

class LaserDataInf
{
  public:
    LinkInf<LaserDataInf *> link;
    struct
    {
        unsigned clearable : 1;
        unsigned cancelled : 2;
        unsigned grazeOnly : 1, freezeCurve : 1;
        unsigned updated : 1;
        unsigned hitReady : 1;
        unsigned trimHitWidth : 1;
    } flags = {};
    enum State { Inactive, Removed, Active, Standby, Expanding, Shrinking } state = Inactive;
    LaserType type = LASER_LINE;
    CTimer timer;
    CTimer grazeTimer;
    CTimer age;
    FVector position;
    FVector velocity;
    float angle = 0;
    float length = 0;
    float width = 0;
    float speed = 0;
    float travelled = 0;
    float value84 = 0;
    float value88 = 0;
    int id = 0;
    std::array<EtamaFuncInf, 24> actions;
    int step = 0;
    EtamaFuncFlags mask = {};
    EtamaFuncFlags mask2 = {};
    int loopCount = 0;
    CTimer offscreenDelay;
    CTimer keepTime;
    int protectedTime = 0;
    DWORD color = 0;
    int grazeCount = 0;
    LaserHitDataInf *hit = nullptr;
    int hitCapacity = 0;
    int hitCount = 0;
    int bulletType = 0;
    int variant = -1;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    LaserDataInf() noexcept;
    void setSlot(int i)
    {
        player = i;
        slot = g_GameData.GetSlot(player);
    }
    void setID(int n)
    {
        id = n;
    }
    void setSpeed(float n)
    {
        speed = n;
    }
    void setWidth(float n)
    {
        width = n;
    }
    void setRotation(float n)
    {
        angle = n;
    }
    virtual void setPosition(const FVector &v)
    {
        position = v;
    }
    virtual void getPositionAt(float, FVector &)
    {
    }
    virtual void Exec()
    {
    }
    virtual void setBeam(int)
    {
    }
    virtual int getHits(LaserHitDataInf *)
    {
        return 0;
    }
    virtual int Init(void *)
    {
        return 0;
    }
    virtual int move()
    {
        return 0;
    }
    virtual int Calc()
    {
        return 0;
    }
    virtual int Draw()
    {
        return 0;
    }
    virtual int Finish()
    {
        link.Cut();
        return 0;
    }

    virtual int BreakCount(const FVector &, const FVector &, float, int, int, int *)
    {
        return 0;
    }
    virtual int BreakBox(const FVector &, const FVector &, float, int, int)
    {
        return 0;
    }
    virtual int BreakCircle(const FVector &, float, int, int)
    {
        return 0;
    }
    virtual int BreakPolygon(const FVector &, float, float, int, int, int)
    {
        return 0;
    }
    virtual int BreakSplit(unsigned char *, int)
    {
        return 0;
    }
    virtual int BreakEllipse(const FVector &, float, float, float, int, int)
    {
        return 0;
    }
    virtual int BreakStar(const FVector &, float, float, float, int, int, int)
    {
        return 0;
    }
    virtual int BreakAll(int, int)
    {
        return 0;
    }
    virtual int MatchCircle(const FVector &, float)
    {
        return 0;
    }
    virtual int HitCheck(int)
    {
        return 0;
    }

    virtual int RunInitialSpeed()
    {
        return 0;
    }
    virtual int RunAccel()
    {
        return 0;
    }
    virtual int RunAccel2()
    {
        return 0;
    }
    virtual int ResetAngleStep()
    {
        return 0;
    }
    virtual int ResetAngle()
    {
        return 0;
    }
    virtual int ResetAngle4()
    {
        return 0;
    }
    virtual int ResetAngle1()
    {
        return 0;
    }
    virtual int Rebound()
    {
        return 0;
    }
    virtual int Wrap()
    {
        return 0;
    }
    virtual int Func29()
    {
        return 0;
    }
    virtual int Guide()
    {
        return 0;
    }
    virtual int Keep()
    {
        return 0;
    }
    virtual LaserDataInf *Copy()
    {
        return nullptr;
    }
    virtual ~LaserDataInf();
};

struct LaserLineParam
{
    FVector position;
    float angle = 0;
    float length = 0;
    float initialLength = 0;
    float maxDistance = 0;
    float width = 0;
    float speed = 0;
    int type = 0;
    int color = 0;
    float radius = 0;
    int firstStep = 0;
    union {
        struct
        {
            unsigned active : 1, fullLength : 1;
        } state;
        int flags = 0;
    };
    std::pmr::vector<EtamaCmdInf> steps;
    int sound = 0;
    int sound2 = 0;
    int player = 0;
};

class LaserLineInf : public LaserDataInf
{
  public:
    LaserLineParam arg;
    SprtInf body;
    SprtInf glow;
    SprtInf head;

    void getPositionAt(float dist, FVector &v) override
    {
        setSpeedXY(v, angle, dist);
        v += position;
    }
    void getWorldEnd(FVector &v)
    {
        setSpeedXY(v, angle, length);
        v.z = 0;
        v.x += position.x;
        v.y += position.y;
    }
    int MatchCircle(const FVector &p, float r) override;
    int BreakAll(int drop, int mode) override;
    int BreakBox(const FVector &center,
                 const FVector &extent,
                 float rotation,
                 int drop,
                 int mode) override;
    int BreakCircle(const FVector &center,
                    float radius,
                    int drop,
                    int mode) override;
    int BreakPolygon(const FVector &center,
                     float radius,
                     float rotation,
                     int sides,
                     int drop,
                     int mode) override;
    int BreakEllipse(const FVector &center,
                     float rx,
                     float ry,
                     float rotation,
                     int drop,
                     int mode) override;
    int BreakStar(const FVector &center,
                  float radius,
                  float inner,
                  float rotation,
                  int sides,
                  int drop,
                  int mode) override;
    int BreakSplit(unsigned char *mask, int count) override;
    int BreakCount(const FVector &center,
                   const FVector &extent,
                   float rotation,
                   int drop,
                   int mode,
                   int *boss) override;
    LaserDataInf *Copy() override
    {
        auto laser = NEW_OBJECT(LaserLineInf);
        std::memcpy(laser, this, sizeof(LaserLineInf));
        return laser;
    }
    int Init(void *data) override;
    int getHits(LaserHitDataInf *out) override;
    int Finish() override
    {
        return 0;
    }
    void Exec() override;
    int Rebound() override;
    int RunAccel() override;
    int RunAccel2() override;
    int ResetAngle() override;
    int move() override;
    int Draw() override;
    int Calc() override;
    int HitCheck(int grazeOnly) override;
};

struct CurveEquationInf
{
    CurveEquationInf *next = nullptr;
    CurveEquationInf *prev = nullptr;
    float begin = 0;
    float end = 0;
    enum Mode { Linear, Accelerate, Turn } mode = Linear;
    FVector direction;
    FVector origin;
    Radian angle{0};
    float speed = 0;
    float acceleration = 0;
    union { float accelerationAngle = 0; float turnRate; };

    CurveEquationInf() noexcept
    {
    }
    void getPoint(FVector *pos,
                  float *speed,
                  float *angle,
                  const FVector &last,
                  float previousSpeed,
                  float previousAngle,
                  float t,
                  int previous) const;
    void getPositionAt(FVector *pos, float *speed, float *angle, float t) const;
    void getPrevious(FVector *pos,
                     float *speed,
                     float *angle,
                     const FVector &last,
                     float previousSpeed,
                     float previousAngle,
                     float t) const;
};

struct LaserCurveVtxInf
{
    FVector position;
    FVector velocity;
    float angle;
    float speed;
};

struct LaserCurveParam
{
    FVector position;
    float angle = 0;
    float width = 0;
    float speed = 0;
    int type = 0;
    int color = 0;
    int count = 0;
    float radius = 0;
    struct
    {
        unsigned active : 1;
    } flags = {};
    std::pmr::vector<EtamaCmdInf> steps;
    int sound = 0;
    int sound2 = 0;
    int firstStep = 0;
    const CurveEquationInf *equation = nullptr;
    float time = 0;
    int state50 = 0;
    int followHead = 0;
    int player = 0;

    LaserCurveParam operator=(const LaserCurveParam &arg)
    {
        position = arg.position;
        angle = arg.angle;
        width = arg.width;
        speed = arg.speed;
        type = arg.type;
        color = arg.color;
        count = arg.count;
        radius = arg.radius;
        flags = arg.flags;
        steps = arg.steps;
        sound = arg.sound;
        sound2 = arg.sound2;
        firstStep = arg.firstStep;
        equation = arg.equation;
        time = arg.time;
        state50 = arg.state50;
        followHead = arg.followHead;
        player = arg.player;
        return *this;
    }
};

class LaserCurveInf : public LaserDataInf
{
  public:
    ~LaserCurveInf() override;
    int Finish() override;
    int Init(void *data) override;
    int getHits(LaserHitDataInf *out) override;

    void Exec() override;
    int RunAccel() override;
    int ResetAngle() override;
    int ResetAngleStep() override;
    int Keep() override;
    int Guide() override;
    int move() override;
    int Draw() override;
    int Calc() override;
    int HitCheck(int grazeOnly) override;

    LaserCurveParam arg;
    SprtInf body;
    SprtInf glow;
    float hitWidthScale = 1.1f;
    int state1320 = 0;
    int followHead = 0;
    LaserCurveVtxInf *points = nullptr;
    sprtVERTEXC *vertices = nullptr;
    CurveEquationInf equation;

    void getPositionAt(float dist, FVector &v) override
    {
        setSpeedXY(v, angle, dist);
        v += position;
    }
    CurveEquationInf *addEquation(float t)
    {
        auto eq = &equation;
        while (eq->next)
        {
            eq = eq->next;
        }
        auto next = NEW_OBJECT(CurveEquationInf);
        if (next)
        {
            eq->end = t;
            next->begin = t;
            next->next = nullptr;
            next->prev = eq;
        }
        eq->next = next;
        return eq->next;
    }
    int MatchCircle(const FVector &p, float r) override;
    int BreakAll(int drop, int mode) override;
    int BreakBox(const FVector &center,
                 const FVector &extent,
                 float rotation,
                 int drop,
                 int mode) override;
    int BreakCircle(const FVector &center,
                    float radius,
                    int drop,
                    int mode) override;
    int BreakPolygon(const FVector &center,
                     float radius,
                     float rotation,
                     int sides,
                     int drop,
                     int mode) override;
    int BreakEllipse(const FVector &center,
                     float rx,
                     float ry,
                     float rotation,
                     int drop,
                     int mode) override;
    int BreakStar(const FVector &center,
                  float radius,
                  float inner,
                  float rotation,
                  int sides,
                  int drop,
                  int mode) override;
    int BreakSplit(unsigned char *mask, int count) override;
    int BreakCount(const FVector &center,
                   const FVector &extent,
                   float rotation,
                   int drop,
                   int mode,
                   int *boss) override;
};

struct LaserInfiniteParam
{
    FVector position;
    FVector offset;
    float angle = 0;
    float rotation = 0;
    float length = 0;
    float initialLength = 0;
    float width = 0;
    float speed = 8;
    int delay = 0;
    int expandTime = 0;
    int activeTime = 0;
    int shrinkTime = 0;
    int sound = 0;
    int sound2 = 0;
    int id = 0;
    float radius = 0;
    int firstStep = 0;
    int type = 0;
    int color = 0;
    union {
        struct
        {
            unsigned followBoss : 1, active : 1;
        } state;
        int flags = 0;
    };
    std::pmr::vector<EtamaCmdInf> steps;
    int player = 0;
};

class LaserInfiniteInf : public LaserDataInf
{
  public:
    void Exec() override;
    int move() override;
    int Draw() override;
    int Calc() override;
    int HitCheck(int grazeOnly) override;
    LaserInfiniteParam arg;
    int phase = 0;
    SprtInf body;
    SprtInf glow;
    void getPositionAt(float dist, FVector &v) override
    {
        setSpeedXY(v, angle, dist);
        v += position;
    }
    int MatchCircle(const FVector &p, float r) override;
    int BreakAll(int drop, int mode) override;
    int BreakBox(const FVector &center,
                 const FVector &extent,
                 float rotation,
                 int drop,
                 int mode) override;
    int BreakCircle(const FVector &center,
                    float radius,
                    int drop,
                    int mode) override;
    int BreakPolygon(const FVector &center,
                     float radius,
                     float rotation,
                     int sides,
                     int drop,
                     int mode) override;
    int BreakEllipse(const FVector &center,
                     float rx,
                     float ry,
                     float rotation,
                     int drop,
                     int mode) override;
    int BreakStar(const FVector &center,
                  float radius,
                  float inner,
                  float rotation,
                  int sides,
                  int drop,
                  int mode) override;
    int BreakSplit(unsigned char *mask, int count) override;
    int BreakCount(const FVector &center,
                   const FVector &extent,
                   float rotation,
                   int drop,
                   int mode,
                   int *boss) override;
    int Init(void *data) override;
    int getHits(LaserHitDataInf *out) override;
    int Finish() override
    {
        return 0;
    }
    void setPosition(const FVector &v) override
    {
        position = v;
        arg.position = position;
    }
    void setPositionOffset(const FVector &v)
    {
        arg.offset = v;
    }
    void setRotationOffset(float v)
    {
        arg.rotation = v;
    }
};

struct LaserBeamParam
{
    FVector position;
    FVector offset;
    float angle = 0;
    float value1c = 0;
    float length = 0;
    float width = 0;
    int id = 0;
    int color = 0;
    float radius = 0;
    int flags = 0;
    union {
        struct
        {
            unsigned active : 1;
        } state;
        int control = 0;
    };
    std::pmr::vector<EtamaCmdInf> steps;
    int player = 0;
};

class LaserBeamInf : public LaserDataInf
{
  public:
    LaserBeamParam arg;
    SprtInf body;
    void getPositionAt(float dist, FVector &v) override
    {
        setSpeedXY(v, angle, dist);
        v += position;
    }
    // A beam can be cleared as a whole but never contributes to the boss count.
    int BreakCount(const FVector &, const FVector &, float, int, int, int *)
        override
    {
        return 0;
    }
    int BreakAll(int drop, int mode) override;
    float valueD2c = 0;
    float lengths[512] = {};
    float values[512] = {};
    int Init(void *data) override;
    int Finish() override
    {
        return 0;
    }
    void setBeam(int enabled) override
    {
        arg.state.active = enabled;
    }
};

int BulletValue(SprtInf *spr, int index);

class LaserInf : public TaskInf
{
  public:
    LinkListInf<LaserDataInf *> live;
    int count = 0;
    int nextID = 0x10000;
    FVector position;
    FVector size;
    SprtGroupInf *group = nullptr;
    int state4c = 0;
    int player = 0;
    PlayerSlotInf *slot = nullptr;

    LaserInf() noexcept;
    ~LaserInf() override;
    void setSlot(int i);
    int Init(int index);
    static int calcFunc(void *p);
    static int drawFunc(void *p);
    int Calc();
    int Draw();
    void Delete(LaserDataInf *laser);
    int New(LaserType type, void *args);
    void Add(LaserDataInf *laser);
    LaserDataInf *getLaser(int id)
    {
        for (auto node : live)
        {
            if (node->getData()->id == id)
            {
                return node->getData();
            }
        }
        return nullptr;
    }
    int FinishAll();
    int BreakBox(const FVector &pos,
                 const FVector &extent,
                 float angle,
                 int drop,
                 int mode);
    int BreakCircle(const FVector &pos, float radius, int drop, int mode);
    int BreakAll(int drop, int mode);
    void Reset()
    {
        for (auto item : live)
        {
            item->getData()->link.Cut();
            DELETE_OBJECT_NO_CLEAR(item->getData());
        }
        count = 0;
    }
};

LaserInf *startLaser(int index);
void endLaser(int index);
