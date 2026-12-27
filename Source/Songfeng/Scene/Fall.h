#pragma once
#include "Battle/Battle.h"
namespace Pine::Motion
{
    inline double Unit(double T0){return FMath::Clamp(T0,0.,1.);}
    inline double Ease(double T0){double U=Unit(T0);return U*U*(3.-2.*U);}
    inline double Deck(P Point,double Center){
        // Each bridge consists of thirteen cambered, 25 cm wide planks.
        const double X=FMath::Abs(Point.X+1192);
        if(X>166. || FMath::Abs(Point.Y-Center)>108.)return 1.;
        return 10.+12.*cos(FMath::Min(6.,X/25.)*.24);
    }
    // A section records only the beginning of a part. Work on the contiguous
    // range just emitted, in place, with no extra mesh component or actor.
    struct Section
    {
        int Vertex,Index;
        explicit Section(const Mesh& M):Vertex(M.Vertices.Num()),Index(M.I.Num()){}
        void Pose(Mesh& M,V Pivot,FQuat Turn,V Travel)const;
        double Clearance(const Mesh& M,double Center=-410.)const;
        void Raise(Mesh& M,double Z)const;
        void Retire(Mesh& M,double Progress,bool Frost,V Drift)const;
    };
    struct Parts
    {
        Section Core,Light,Sparks;
        explicit Parts(const Layer& L):Core(L.Solid),Light(L.Light),Sparks(L.Glow){}
        void Pose(Layer& L,V Pivot,FQuat Turn,V Travel=V::ZeroVector)const;
        void Rest(Layer& L,double Lift,double Weight,double Center)const;
        void Retire(Layer& L,const Collapse& Fall)const;
    };
    enum class Gear { Spear,Shield,Hammer };
    struct Rig
    {
        const Collapse* Fall;
        V Front,Side,Heading;
        double U=0,Shock=0,Kneel=0,Lean=0,Hand=1;
        double Bridge;
        Rig(const Collapse* Data,V Forward,double Center);
        void Limb(Layer& L,const Parts& Part,V Hinge,int Sign,bool Arm)const;
        void Head(Layer& L,const Parts& Part,V Neck)const;
        void Body(Layer& L,const Parts& Part,V Hip)const;
        void LetGo(Layer& L,const Parts& Part,Gear Item,V Pivot,V Axis)const;
    };
}
