#pragma once
#include "Battle/Battle.h"

namespace Pine::Motion
{
    // Distance between consecutive landings and fraction of a full cycle
    // spent on one foot. Only the courier has a flight phase.
    struct Stride
    {
        double Step,Support,Offset;
        explicit Stride(const Mob& A){
            constexpr double Steps[]={45.,63.,50.,106.};
            constexpr double Contacts[]={.535,.345,.58,.61};
            const double Seed=FMath::Frac(A.Tag*.61803398875);
            Step=Steps[A.Kind]*(1.+(Seed-.5)*(A.Kind==3?0.:.073));
            Support=Contacts[A.Kind];
            Offset=Seed*2.;
        }
        double Beats(double Distance)const{return Distance/Step+Offset;}
        int Landing(double Distance)const{return FMath::FloorToInt(Beats(Distance));}
    };
}
