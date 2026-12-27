#pragma once
#include "Battle/Battle.h"

namespace Pine
{
    enum class Adjustment { None, Target, Raise, Build };
    struct Advice
    {
        Adjustment Action=Adjustment::None;
        int Site=-1,Choice=-1,Price=0;
        int Lives=-1,FurtherKills=0;
        double GateLife=-1;
        bool Useful()const{return Action!=Adjustment::None;}
    };

    // Independent replay. Never touches the real session, player controls, or save.
    Advice EvaluateOpening(const Rules& Layout,const Plan& Opening,int BreachKind);
    int Standout(const Pass& Game);
}
