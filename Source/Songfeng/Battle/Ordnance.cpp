#include "Battle/Battle.h"

namespace Pine
{
    namespace
    {
        double GapSquared(P Point,P A,P B)
        {
            const P Line=B-A;
            const double T=FMath::Clamp(((Point-A)|Line)/FMath::Max(1.e-9,Line.SizeSquared()),0.,1.);
            return (Point-A-Line*T).SizeSquared();
        }
        double CutRadius(const Mob& A,double Width)
        {
            return Width+(A.Kind==3?42.:A.Kind==2?12.:4.);
        }
    }

    int Pass::ChainPath(int Id,int Target,int (&Ids)[ChainLimit])const
    {
        const Tower& A=Towers[Id];
        const double R2=FMath::Square(ChainRange(A.Rank,A.Path));
        const int Limit=ChainTargets(A.Rank,A.Path);
        Ids[0]=Target;
        int Count=1;
        while(Count<Limit){
            int NextId=-1;
            double BestGap=R2;
            const P Center=Army[Ids[Count-1]].Pos;
            for(int I=0;I<Army.Num();++I){
                if(Army[I].HP<=0.)continue;
                const double Dist2=(Center-Army[I].Pos).SizeSquared();
                if(Dist2>BestGap)continue;
                if(NextId>=0&&Dist2==BestGap&&Army[I].Tag>Army[NextId].Tag)continue;
                int J=0;
                while(J<Count&&Ids[J]!=I)++J;
                if(J!=Count)continue;
                NextId=I;BestGap=Dist2;
            }
            if(NextId<0)break;
            Ids[Count++]=NextId;
        }
        return Count;
    }

    void Pass::Chain(int Id,int Target)
    {
        const Tower& A=Towers[Id];
        int TargetsInOrder[ChainLimit];
        const int Count=ChainPath(Id,Target,TargetsInOrder);
        const int Spare=A.Path==2?ChainTargets(A.Rank,A.Path)-Count:0;
        double Power=Attack(Id);
        V Start=At(Sites[Id],189.+18.*A.Rank);
        for(int I=0;I<Count;++I){
            Mob& Enemy=Army[TargetsInOrder[I]];
            const V EndPoint=At(Enemy.Pos,UnitHeight(Enemy.Kind)*.57);
            const double Damage=Power*(I==0?1.+.35*Spare:1.);
            DamageUnit(Enemy,Damage,LightningTower,Id,A.Serial,true,Enemy.Pos-Flat(Start));
            if(!Dry){
                Lightning.Add({Start,EndPoint,I,Enemy.Tag+Id*47});
                Pop(Enemy.Pos,Spark,C(Hues[LightningTower]),38,.19);
            }
            Start=EndPoint;
            Power*=.73;
        }
        if(Count>=3)Label(Flat(Start),TEXT("连雷 ×")+N(Count),C(0xE8CFFF),154,17,.55);
        else if(Spare>0)Label(Army[Target].Pos,TEXT("聚霆 +")+N(Spare*35)+TEXT("%"),C(0xE8CFFF),185,17,.59);
    }

    P Pass::BladeEnd(int Id,const Mob& Target)const
    {
        // Aim ahead at launch, then keep the same chord on both passes.
        // A wheel on its way home can catch completely different soldiers.
        const P Site=Sites[Id];
        const double Reach0=Reach(Id);
        P Goal=Target.Pos;
        for(int I=0;I<2;++I){
            const double Fraction=FMath::Min(1.,(Goal-Site).Size()/Reach0);
            const double Time=BladeLeg*asin(Fraction)/(.25*Tau);
            const double D=Target.Dist+Target.Pace(*this)*Time;
            const P Forward=PathDirection(D,Target.Entry);
            Goal=Locate(D,Target.Entry)+P(-Forward.Y,Forward.X)*Target.Lane;
        }
        return Site+(Goal-Site).GetSafeNormal()*Reach0;
    }

    int Pass::BladeCount(int Id,const Mob& Target)const
    {
        const Tower& A=Towers[Id];
        const P Destination=BladeEnd(Id,Target);
        const double Width=BladeWidth(A.Rank,A.Path);
        int Count=0;
        for(const auto& Unit:Army)if(Unit.HP>0.&&GapSquared(Unit.Pos,Sites[Id],Destination)<=FMath::Square(CutRadius(Unit,Width)))++Count;
        return Count;
    }

    void Pass::ThrowBlade(int Id,int Target)
    {
        Tower& A=Towers[Id];
        auto& Flight=Blades.AddDefaulted_GetRef();
        Flight.A=Sites[Id];Flight.B=BladeEnd(Id,Army[Target]);
        Flight.From=Id;Flight.Source=A.Serial;Flight.Rank=A.Rank;Flight.Path=A.Path;
        Flight.Power=Attack(Id);
        A.Aim=(Flight.B-Flight.A).GetSafeNormal();
    }

    void Pass::MoveBlades(double Dt)
    {
        for(int I=Blades.Num()-1;I>=0;--I){
            WheelFlight& B=Blades[I];
            const double Width=BladeWidth(B.Rank,B.Path);
            auto Sweep=[&](P Start,P Finish,bool Inward){
                for(auto& A:Army){
                    if(A.HP<=0.||B.HitTags.Contains(A.Tag))continue;
                    if(GapSquared(A.Pos,Start,Finish)>FMath::Square(CutRadius(A,Width)))continue;
                    B.HitTags.Add(A.Tag);
                    const double Armor=B.Path==1?0.:Troops[A.Kind].Armor*.5;
                    const double Multiplier=Inward&&B.Path==2?1.90:1.;
                    DamageUnit(A,B.Power*(1.-Armor)*Multiplier,BladeTower,B.From,B.Source,true,Finish-Start);
                    if(!Dry){
                        Pop(A.Pos,Spark,C(Hues[BladeTower]),Inward?56.:36.,.18);
                        CueAt(A.Kind>=2?ArmorHit:BoltHit,A.Pos);
                        if(Inward&&B.HitTags.Num()==1)Label(A.Pos,B.Path==2?TEXT("反锋"):TEXT("回斩"),C(0x91FFC6),152,16,.43);
                    }
                }
            };
            const double EndTime=FMath::Min(BladeLeg*2.,B.Time+Dt);
            // A fixed tick may straddle the turnaround. Split the two sweeps
            // exactly at the tip, with independent hit sets and directions.
            if(!B.Returning()){
                Sweep(B.AtTime(B.Time),B.AtTime(FMath::Min(BladeLeg,EndTime)),false);
                if(EndTime>=BladeLeg){
                    B.HitTags.Reset();
                    CueAt(BladeTurn,B.B,B.Rank);
                }
            }
            if(EndTime>BladeLeg)Sweep(B.AtTime(FMath::Max(B.Time,BladeLeg)),B.AtTime(EndTime),true);
            B.Time=EndTime;
            if(EndTime>=BladeLeg*2.)Blades.RemoveAtSwap(I,1,EAllowShrinking::No);
        }
    }
}
