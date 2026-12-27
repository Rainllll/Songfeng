#pragma once
#include "Scene/Fall.h"

namespace Pine::Motion
{
    struct Foot
    {
        V Sole,Forward;
        double Phase,Lift,Pitch;
        bool Planted;
        void Shade(Layer& L,double Size)const;
    };
    // Each pose is sampled directly from path distance. No inter-frame state
    // is lost on pause, time scaling, roster reordering or the death handoff.
    struct Gait
    {
        V Origin,F,S;
        Foot Feet[2];
        double Swing,Load,Pulse,Trail,Turn,Drive;
        FQuat Hips,Chest,Look;
        Gait(const Pass& Field,const Mob& A);
        const Foot& Shoe(int Sign)const{return Feet[Sign>0];}
    };
    // Analytic two-link hinge in a preferred bend plane.
    V Hinge(V Root,V Tip,V Pole,double Link);
}
