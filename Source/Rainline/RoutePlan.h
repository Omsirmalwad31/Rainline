#pragma once
// All distances are centimetres. Hub at the beginning of every block, plus a final receiver.
namespace RelayPlan
{
    enum class EProfile { Wall, Sign, Garden, Bridge, Plant, Scaffold };
    struct FBlock { int Length; int Offset; int Upper; EProfile Profile; };
    constexpr FBlock Blocks[] = {
        {8500,0,185,EProfile::Wall}, {9600,170,215,EProfile::Sign}, {9100,260,200,EProfile::Garden},
        {10500,110,225,EProfile::Scaffold}, {8800,-80,200,EProfile::Bridge}, {9800,-270,220,EProfile::Plant},
        {9700,-400,205,EProfile::Sign}, {10200,-270,215,EProfile::Wall}, {8900,-100,195,EProfile::Garden},
        {10800,100,220,EProfile::Bridge}, {9100,320,190,EProfile::Plant}, {9900,430,210,EProfile::Scaffold},
        {10000,280,230,EProfile::Garden}, {9800,80,220,EProfile::Wall}, {9500,-120,200,EProfile::Sign},
        {10500,-300,215,EProfile::Scaffold}, {9700,-160,205,EProfile::Plant}, {9200,0,225,EProfile::Bridge}
    };
    constexpr int Count = sizeof(Blocks) / sizeof(Blocks[0]);
    constexpr int Roof = 4600, Lane = 675, HalfLane = 275, Hub = 1600;
    constexpr int StartX(int Index) {
        int X = 0;
        for (int I = 0; I < Index && I < Count; ++I) X += Blocks[I].Length;
        return X;
    }
    constexpr int GoalX = StartX(Count) + 900;
    constexpr int Gap(EProfile P) {
        return P == EProfile::Wall ? 860 : P == EProfile::Bridge ? 560 : P == EProfile::Sign ? 490 : 410;
    }
    constexpr int DeckStepCount = 12;
    constexpr int StairRun = 570;
}
