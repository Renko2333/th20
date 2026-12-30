#pragma once
#include "timer.h"

// The BACK suffix gives the turning point of the inward curve as a percentage.
enum InterpolationMode : int {
    INTERP_LINEAR,
    INTERP_IN_QUAD, INTERP_IN_CUBIC, INTERP_IN_QUART,
    INTERP_OUT_QUAD, INTERP_OUT_CUBIC, INTERP_OUT_QUART,
    INTERP_ADD, INTERP_HERMITE,
    INTERP_IN_OUT_QUAD, INTERP_IN_OUT_CUBIC, INTERP_IN_OUT_QUART,
    INTERP_OUT_IN_QUAD, INTERP_OUT_IN_CUBIC, INTERP_OUT_IN_QUART,
    INTERP_HOLD, INTERP_IMMEDIATE, INTERP_ACCELERATE,
    INTERP_OUT_SINE, INTERP_IN_SINE, INTERP_OUT_IN_SINE, INTERP_IN_OUT_SINE,
    INTERP_IN_BACK_25, INTERP_IN_BACK_30, INTERP_IN_BACK_35,
    INTERP_IN_BACK_38, INTERP_IN_BACK_40,
    INTERP_OUT_BACK_25, INTERP_OUT_BACK_30, INTERP_OUT_BACK_35,
    INTERP_OUT_BACK_38, INTERP_OUT_BACK_40
};

// ADD, ACCELERATE and HERMITE are evaluated by the interpolators themselves.
float getCurveValue(InterpolationMode mode, float time, float duration);

template<class T>
class InterpolateInf {
public:
    T from = {};
    T to = {};
    T startSpeed = {};
    T endSpeed = {};
    T value = {};
    CTimer timer;
    int duration = 0;
    InterpolationMode mode = INTERP_LINEAR;

    void Init() { duration = 0; }
    void setLength(int frames) { duration = frames; }
    int length() { return duration; }
    InterpolationMode setType(int type) { return mode = InterpolationMode(type); }
    void setStart(const T &p) { from = p; }
    void setDest(const T &p) { to = p; }
    void setStartSpeed(const T &p) { startSpeed = p; }
    void setDestSpeed(const T &p) { endSpeed = p; }
    void start() { timer = 0; }
    void start(int frames, int type, const T &begin, const T &end) {
        setLength(frames);
        setType(type);
        setStart(begin);
        setDest(end);
        value = begin;
        timer = 0;
    }
    T &getSmoothValue() { return value; }
    void start(int frames, int type, const T &begin, const T &end, const T &v0, const T &v1) {
        setLength(frames);
        setType(type);
        setStart(begin);
        setDest(end);
        setStartSpeed(v0);
        setDestSpeed(v1);
        value = begin;
        timer = 0;
    }
    float getRate() { return getCurveValue(mode, timer.GetFloat(), float(duration)); }
    bool isRunning() { return timer < duration; }
    operator T() {
        if (mode == INTERP_ADD) {
            from = T(from) + to;
            value = from;
        }
        else if (mode == INTERP_ACCELERATE) {
            from = T(from) + endSpeed;
            endSpeed = endSpeed + to;
            value = from;
        }
        else if (mode == INTERP_HERMITE) {
            float t = timer.GetFloat() / duration;
            float h00 = (t - 1) * (t - 1) * (2 * t + 1);
            float h01 = t * t * (3 - 2 * t);
            float h10 = (1 - t) * (1 - t) * t;
            float h11 = (t - 1) * t * t;
            value = T(from * h00 + to * h01 + startSpeed * h10 + endSpeed * h11);
        }
        else {
            float rate = getRate();
            value = T((to - from) * rate + from);
        }
        return value;
    }
    T Update() {
        if (duration > 0) {
            ++timer;
            if (timer >= duration) {
                timer = duration;
                Init();
                if (mode != INTERP_ADD && mode != INTERP_ACCELERATE)
                    return to;
                else
                    return from;
            }
        }
        else if (duration == 0) {
            if (mode != INTERP_ADD && mode != INTERP_ACCELERATE)
                return to;
            else
                return from;
        }
        if (mode == INTERP_ADD) {
            from = T(from) + to;
            value = from;
        }
        else if (mode == INTERP_ACCELERATE) {
            from = T(from) + endSpeed;
            endSpeed = endSpeed + to;
            value = from;
        }
        else if (mode == INTERP_HERMITE) {
            float t = timer.GetFloat() / duration;
            float h00 = (t - 1) * (t - 1) * (2 * t + 1);
            float h01 = t * t * (3 - 2 * t);
            float h10 = (1 - t) * (1 - t) * t;
            float h11 = (t - 1) * t * t;
            value = T(from * h00 + to * h01 + startSpeed * h10 + endSpeed * h11);
        }
        else {
            float rate = getRate();
            value = T((to - from) * rate + from);
        }
        return value;
    }
};

template<class T, int N>
struct AxisInterpolateInf {
    T value, from, to, startSpeed, endSpeed;
    CTimer timer;
    int duration = 0;
    InterpolationMode methods[N] = {};
    InterpolationMode mode = INTERP_LINEAR;
    struct { unsigned individual : 1; } state = {};

    void Init() { duration = 0; }
    void setLength(int n) { duration = n; }
    int length() { return duration; }
    void setStart(const T &p) { from = p; }
    void setDest(const T &p) { to = p; }
    void setStartSpeed(const T &p) { startSpeed = p; }
    void setDestSpeed(const T &p) { endSpeed = p; }
    InterpolationMode setType(int type) {
        state.individual = 0;
        return mode = InterpolationMode(type);
    }
    InterpolationMode setType(int axis, int type) {
        state.individual = 1;
        return methods[axis] = InterpolationMode(type);
    }
    void start() { timer = 0; }
    float getFactor() { return getCurveValue(mode,timer.GetFloat(),float(duration)); }
    float getFactor(int axis) { return getCurveValue(methods[axis],timer.GetFloat(),float(duration)); }
    T Update() {
        if (duration > 0) {
            ++timer;
            if (timer >= duration) {
                timer = duration;
                Init();
                if (mode != INTERP_ADD && mode != INTERP_ACCELERATE)
                    return to;
                else
                    return from;
            }
        } else if (duration == 0) {
            if (mode != INTERP_ADD && mode != INTERP_ACCELERATE)
                return to;
            else
                return from;
        }
        if (!state.individual) {
            if (mode == INTERP_ADD) {
                from = T(from)+to;
                value = from;
            } else if (mode == INTERP_ACCELERATE) {
                from = T(from)+endSpeed;
                endSpeed = endSpeed+to;
                value = from;
            } else if (mode == INTERP_HERMITE) {
                float t = timer.GetFloat()/duration;
                float h00 = (t-1)*(t-1)*(2*t+1);
                float h01 = t*t*(3-2*t);
                float h10 = (1-t)*(1-t)*t;
                float h11 = (t-1)*t*t;
                value = from*h00+to*h01+startSpeed*h10+endSpeed*h11;
            } else {
                float rate = getFactor();
                value = (to-from)*rate+from;
            }
            return value;
        } else {
            for (int i = 0; i < N; ++i) {
                if (methods[i] == INTERP_ADD) {
                    from[i] = from[i]+to[i];
                    value[i] = from[i];
                } else if (methods[i] == INTERP_ACCELERATE) {
                    from[i] = from[i]+endSpeed[i];
                    endSpeed[i] = endSpeed[i]+to[i];
                    value[i] = from[i];
                } else if (methods[i] == INTERP_HERMITE) {
                    float t = timer.GetFloat()/duration;
                    float h00 = (t-1)*(t-1)*(2*t+1);
                    float h01 = t*t*(3-2*t);
                    float h10 = (1-t)*(1-t)*t;
                    float h11 = (t-1)*t*t;
                    value[i] = from[i]*h00+to[i]*h01+startSpeed[i]*h10+endSpeed[i]*h11;
                } else {
                    float rate = getFactor(i);
                    value[i] = (to[i]-from[i])*rate+from[i];
                }
            }
            return value;
        }
    }
};
