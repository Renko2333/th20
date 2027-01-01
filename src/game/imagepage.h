#pragma once

struct ImagePageInf {
    enum State { Setup, Menu, Reading, Loaded, Display, Change, StartExtra, DisplayExtra };

    void *data = nullptr;
    State state = Setup;
    char file[128] = {};
    unsigned size = 0;
};
