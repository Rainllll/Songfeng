#pragma once
#include "Battle/Battle.h"

namespace Pine::Garden
{
    inline double Creek(double Y){return -1194.-131.*sin((Y+410.)*.0036);}
    inline double Glacier(double Y){return -1192.+32.*sin((Y+605.)*UE_DOUBLE_PI/975.);}
    inline double Saturate(double A){return FMath::Clamp(A,0.,1.);}
    inline double Ramp(double A,double B,double X){
        double W=Saturate((X-A)/(B-A));return W*W*(3.-2.*W);
    }
    struct Shade
    {
        P Center;double Radius,Weight;
    };
    // Everything in this builder is static, split across the existing material batches.
    // Decorations place local ambient shadows before the meadow grid is generated.
    struct Landscape
    {
        const Pass& Board;
        Layer& Art;
        Mesh& M;
        TArray<Shade> Stamps;
        FRandomStream Rand{5489};
        Landscape(const Pass& World,Layer& Target):Board(World),Art(Target),M(Target.Solid){}
        double R(double Lo,double Hi){return Lo+(Hi-Lo)*Rand.FRand();}
        double RoadGap(P Q)const;
        double TowerGap(P Q)const;
        double Rise(P Q)const;
        void Shadow(P Center,double Radius,double Amount=.42){Stamps.Add({Center,Radius,Amount});}
        void Stone(V O,double W,double H,double Angle,Col Base);
        void Vegetation();
        double River(double Y)const{return Board.Twin()?Glacier(Y):Creek(Y);}
        void WinterWoods();
        void Junction();
        void Meadow();
        void MountainPath(int Entry);
        void Stream();
        void Crossing(int Entry);
        void Footings();
        void Build();
    };
}
