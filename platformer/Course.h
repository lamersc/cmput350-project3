#pragma once

#include <vector>
#include "Mode.h"

namespace Dash {

enum Obstacle { Single, Double, Triple, Gate, Ledge, UpperColumn, LowerColumn, CeilingSpike, Patrol };

struct Placement {
    int tile;
    Obstacle kind;
};

struct Portal {
    int tile;
    Mode mode;
};

struct Stage {
    const char* name;
    int finishTile;
    std::vector<Placement> obstacles;
    std::vector<Portal> portals;

    Mode ModeAt(int tile) const {
        Mode mode = Mode::Runner;
        for (const auto& portal : portals) {
            if (portal.tile > tile) break;
            mode = portal.mode;
        }
        return mode;
    }
};

// Codex assisted with these course layouts (see the project prompt transcript)
inline const Stage kStages[] = {
    {"First Steps", 225, {
        {14, Single}, {25, Single}, {31, Ledge}, {38, Single}, {52, Double},
        {74, LowerColumn}, {86, UpperColumn}, {105, Single},
        {119, Single}, {126, Single}, {141, Double}, {155, Single},
        {164, CeilingSpike}, {180, Single}, {187, Single}, {203, Double}, {214, Single}
    }, {{63, Mode::Flying}, {96, Mode::Runner}, {146, Mode::SpikeBall}, {174, Mode::Runner}}},
    {"Broken Rhythm", 260, {
        {13, Single}, {19, Single}, {33, Double}, {42, Single},
        {55, Single}, {60, Double}, {67, Ledge}, {75, Single}, {83, Single}, {89, Single},
        {105, Double}, {111, Ledge}, {113, Double}, {128, Single}, {135, Double},
        {150, Double}, {157, CeilingSpike}, {163, Single}, {177, Double},
        {190, Single}, {195, Single}, {204, Double}, {220, LowerColumn},
        {227, UpperColumn}, {234, LowerColumn}, {248, Double}
    }, {{142, Mode::SpikeBall}, {170, Mode::Runner}, {211, Mode::Flying}, {241, Mode::Runner}}},
    {"Low Clearance", 262, {
        {14, Gate}, {23, Gate}, {34, Single}, {44, Gate},
        {59, LowerColumn}, {68, UpperColumn}, {72, UpperColumn}, {79, LowerColumn},
        {94, Gate}, {98, Gate}, {108, Double}, {121, Single},
        {126, Gate}, {133, Single}, {150, Double}, {160, CeilingSpike},
        {164, CeilingSpike}, {174, Double},
        {196, Gate}, {200, Single}, {207, Gate}, {219, Double},
        {231, Gate}, {234, Single}, {238, Gate}, {247, Gate}, {251, Double}
    }, {{51, Mode::Flying}, {86, Mode::Runner}, {141, Mode::SpikeBall}, {182, Mode::Runner}}},
    {"Long Jumps", 236, {
        {14, Double}, {25, Double}, {39, Triple}, {55, Single},
        {62, CeilingSpike}, {73, Triple}, {81, CeilingSpike}, {91, Gate}, {98, Single},
        {112, Double}, {117, Single}, {123, Ledge}, {128, Ledge}, {132, Triple}, {142, Gate},
        {155, LowerColumn}, {164, UpperColumn}, {176, UpperColumn}, {190, Single},
        {195, Single}, {207, Double}, {220, Triple}
    }, {{44, Mode::SpikeBall}, {86, Mode::Runner}, {146, Mode::Flying}, {183, Mode::Runner}}},
    {"Switchbacks", 240, {
        {13, Gate}, {17, Single}, {23, Double}, {35, Gate}, {38, Single},
        {51, Double}, {58, CeilingSpike}, {67, Triple}, {75, CeilingSpike},
        {88, Double}, {98, Gate}, {103, Single}, {108, Single},
        {122, Double}, {126, Gate}, {130, Double}, {144, Single},
        {155, LowerColumn}, {164, UpperColumn}, {174, LowerColumn},
        {187, Double}, {192, Single}, {201, Gate}, {205, Double},
        {217, Single}, {222, Double}, {228, Gate}
    }, {{44, Mode::SpikeBall}, {81, Mode::Runner}, {147, Mode::Flying}, {181, Mode::Runner}}},
    {"Home Stretch", 282, {
        {14, Single}, {19, Double}, {31, Triple}, {44, Gate},
        {47, Single}, {64, LowerColumn}, {70, UpperColumn},
        {77, LowerColumn}, {84, UpperColumn}, {95, Gate}, {99, Single},
        {105, Ledge}, {110, Ledge}, {112, Double}, {116, Gate}, {120, Double}, {133, Single},
        {138, Single}, {143, Triple}, {156, Gate}, {159, Double},
        {170, Triple}, {177, Gate}, {182, Single}, {196, Double},
        {204, CeilingSpike}, {213, Single}, {220, CeilingSpike},
        {234, Triple}, {245, Single}, {250, Double},
        {255, Gate}, {259, Single}, {265, Double}, {272, Triple}
    }, {{54, Mode::Flying}, {90, Mode::Runner}, {188, Mode::SpikeBall}, {227, Mode::Runner}}},
    {"Updraft", 155, {
        {12, Single}, {33, LowerColumn}, {36, LowerColumn}, {43, UpperColumn},
        {46, Patrol}, {49, UpperColumn}, {56, LowerColumn}, {63, UpperColumn},
        {70, LowerColumn}, {73, Patrol}, {76, LowerColumn}, {83, UpperColumn},
        {90, LowerColumn}, {97, UpperColumn}, {100, Patrol}, {103, UpperColumn},
        {112, Single}, {127, Triple}, {134, CeilingSpike}, {147, Single}
    }, {{22, Mode::Flying}, {106, Mode::Runner}, {119, Mode::SpikeBall}, {140, Mode::Runner}}},
    {"Polarity", 154, {
        {12, Single}, {34, Double}, {43, CeilingSpike}, {47, CeilingSpike},
        {54, Single}, {56, Single}, {63, CeilingSpike}, {65, CeilingSpike},
        {73, Triple}, {88, Single}, {106, LowerColumn}, {115, UpperColumn},
        {123, LowerColumn}, {131, UpperColumn}, {145, Double}
    }, {{22, Mode::SpikeBall}, {79, Mode::Runner}, {96, Mode::Flying}, {137, Mode::Runner}}}
};

}
