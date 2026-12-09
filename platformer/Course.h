#pragma once

#include <vector>
#include "Mode.h"

namespace Dash {

enum Obstacle { Single, Double, Triple, Gate, Ledge, UpperColumn, LowerColumn, CeilingSpike, Patrol };

struct Placement {
    int tile;
    Obstacle kind;
};

struct Stage {
    const char* name;
    int finishTile;
    std::vector<Placement> obstacles;
    Mode mode = Mode::Runner;
    int portalTile = 0;
};

// Codex assisted with these course layouts (see the project prompt transcript)
inline const Stage kStages[] = {
    {"First Steps", 225, {
        {14, Single}, {25, Single}, {31, Ledge}, {38, Single}, {52, Double},
        {68, Single}, {77, Single}, {91, Double}, {105, Single},
        {119, Single}, {126, Single}, {141, Double}, {153, Single},
        {166, Double}, {180, Single}, {187, Single}, {203, Double}, {214, Single}
    }},
    {"Broken Rhythm", 260, {
        {13, Single}, {19, Single}, {33, Double}, {42, Single},
        {55, Single}, {60, Double}, {67, Ledge}, {75, Single}, {83, Single}, {89, Single},
        {105, Double}, {111, Ledge}, {113, Double}, {128, Single}, {135, Double},
        {150, Double}, {157, Single}, {162, Single}, {177, Double},
        {190, Single}, {195, Single}, {204, Double}, {218, Single},
        {229, Double}, {237, Single}, {243, Single}, {248, Double}
    }},
    {"Low Clearance", 262, {
        {14, Gate}, {23, Gate}, {34, Single}, {44, Gate},
        {57, Double}, {62, Gate}, {75, Gate}, {80, Single},
        {94, Gate}, {98, Gate}, {108, Double}, {121, Single},
        {126, Gate}, {133, Single}, {147, Gate}, {150, Double},
        {163, Single}, {167, Gate}, {179, Double}, {184, Gate},
        {196, Gate}, {200, Single}, {207, Gate}, {219, Double},
        {231, Gate}, {234, Single}, {238, Gate}, {247, Gate}, {251, Double}
    }},
    {"Long Jumps", 236, {
        {14, Double}, {25, Double}, {39, Triple}, {55, Single},
        {62, Double}, {76, Triple}, {91, Gate}, {98, Single},
        {112, Double}, {117, Single}, {123, Ledge}, {128, Ledge}, {132, Triple}, {142, Gate},
        {155, Double}, {164, Double}, {178, Triple}, {190, Single},
        {195, Single}, {207, Double}, {220, Triple}
    }},
    {"Switchbacks", 240, {
        {13, Gate}, {17, Single}, {23, Double}, {35, Gate}, {38, Single},
        {51, Double}, {55, Gate}, {60, Single}, {73, Triple},
        {82, Gate}, {85, Double}, {98, Gate}, {103, Single}, {108, Single},
        {122, Double}, {126, Gate}, {130, Double}, {144, Single},
        {150, Triple}, {163, Gate}, {167, Single}, {173, Gate},
        {187, Double}, {192, Single}, {201, Gate}, {205, Double},
        {217, Single}, {222, Double}, {228, Gate}
    }},
    {"Home Stretch", 282, {
        {14, Single}, {19, Double}, {31, Triple}, {44, Gate},
        {47, Single}, {53, Gate}, {64, Double}, {69, Single},
        {75, Double}, {88, Triple}, {95, Gate}, {99, Single},
        {105, Ledge}, {110, Ledge}, {112, Double}, {116, Gate}, {120, Double}, {133, Single},
        {138, Single}, {143, Triple}, {156, Gate}, {159, Double},
        {170, Triple}, {177, Gate}, {182, Single}, {193, Double},
        {199, Double}, {210, Gate}, {213, Single}, {219, Gate},
        {226, Double}, {234, Triple}, {245, Single}, {250, Double},
        {255, Gate}, {259, Single}, {265, Double}, {272, Triple}
    }},
    {"Updraft", 148, {
        {12, Single}, {33, LowerColumn}, {36, LowerColumn}, {43, UpperColumn},
        {46, Patrol}, {49, UpperColumn}, {56, LowerColumn}, {63, UpperColumn},
        {70, LowerColumn}, {73, Patrol}, {76, LowerColumn}, {83, UpperColumn},
        {90, LowerColumn}, {97, UpperColumn}, {100, Patrol}, {103, UpperColumn},
        {110, LowerColumn}, {116, UpperColumn}, {125, LowerColumn},
        {127, LowerColumn}, {135, UpperColumn}
    }, Mode::Flying, 22},
    {"Polarity", 145, {
        {12, Single}, {34, Double}, {43, CeilingSpike}, {47, CeilingSpike},
        {54, Single}, {56, Single}, {63, CeilingSpike}, {65, CeilingSpike},
        {73, Triple}, {79, CeilingSpike}, {86, Single}, {90, Double},
        {97, CeilingSpike}, {101, CeilingSpike}, {108, Double},
        {115, CeilingSpike}, {122, Single}, {124, Single},
        {130, CeilingSpike}, {136, Triple}
    }, Mode::SpikeBall, 22}
};

}
