#pragma once
#include "Battle/Battle.h"

namespace Pine::Tests
{
    struct Order {int Id,Kind,Rank,Path=1,Focus=-1;};
    bool NextOrder(const Pass& G,int Policy,Order& Out);
    bool Decision(const Pass& G,int Policy,Controls& Ctrl,bool Skill=true);
    bool Benchmark(const Rules& Data);
    bool CheckCrossing(const Rules& Original,const Rules& Ford);
    bool CheckRules(const Rules& Data);
    bool CheckArsenal(const Rules& Data);
    bool CheckMotion(const Rules& Data);
    bool CheckCollapses(const Rules& Data);
    bool CheckTactics(const Rules& Data);
    bool FinalPosition(Pass& G,int Strategy);
}
