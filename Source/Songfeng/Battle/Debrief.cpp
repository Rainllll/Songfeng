#include "Battle/Debrief.h"

namespace Pine
{
    int Standout(const Pass& Game)
    {
        int Site=-1;
        double Most=0.;
        for(int I=0;I<Game.Towers.Num();++I){
            const auto& W=Game.Towers[I].Wave;
            const double Value=W.Damage+W.Boost;
            if(Value>Most){Most=Value;Site=I;}
        }
        return Site;
    }

    namespace
    {
        struct Result
        {
            int Lives=-1,Defeated=0;
            double GateLife=-1;
        };
        bool Better(const Result& A,const Result& B)
        {
            if(A.Lives!=B.Lives)return A.Lives>B.Lives;
            if(A.Lives>0)return false;
            if(A.Defeated!=B.Defeated)return A.Defeated>B.Defeated;
            return A.GateLife>0&&B.GateLife>0&&A.GateLife+.1<B.GateLife;
        }
    }

    Advice EvaluateOpening(const Rules& Layout,const Plan& Opening,int BreachKind)
    {
        // Compare only a single legal action to replaying the saved deployment.
        // Both sides are hands-off from launch, without meteor or further purchases.
        Pass Sim;
        static_cast<Rules&>(Sim)=Layout;
        Sim.Dry=true;
        auto Evaluate=[&](Adjustment Kind,int Slot,int Choice){
            Sim.ResetBoard(Opening);
            if(Kind==Adjustment::Build){Sim.Pick(Choice);Sim.Build(Slot);}
            if(Kind==Adjustment::Raise){Sim.Selected=Slot;Sim.Upgrade(Choice);}
            if(Kind==Adjustment::Target){Sim.Selected=Slot;Sim.SetFocus(Choice);}
            Sim.Launch();
            for(int Step=0;Step<60*180&&Sim.Fighting;++Step)Sim.TickBattle(TickStep);
            Result Out;
            if(!Sim.Fighting){
                Out.Lives=Sim.Lives;
                Out.Defeated=Sim.Kills-Opening.Kills;
                if(Sim.End==Defeat&&Sim.LostKind==BreachKind)Out.GateLife=Sim.Notes.LastHP;
            }
            return Out;
        };
        const Result Baseline=Evaluate(Adjustment::None,-1,-1);
        Result Best=Baseline;
        Advice Pick;
        Pick.Lives=Baseline.Lives;
        if(Baseline.Lives<0||Baseline.Lives==Opening.Lives)return Pick;

        auto Try=[&](Adjustment What,int Slot,int Option,int Cost){
            if(Cost>Opening.Coins)return;
            const Result Out=Evaluate(What,Slot,Option);
            const bool Tie=!Better(Best,Out)&&!Better(Out,Best)&&Out.Lives>0;
            if(!Better(Out,Best)&&!(Tie&&Pick.Useful()&&Cost<Pick.Price))return;
            // An improvement must be intelligible: more lives, more stops, or
            // less residual life on the same giant. Avoid comparing two grunts.
            if(Out.Lives==0&&Out.Defeated<=Baseline.Defeated&&BreachKind!=3)return;
            Best=Out;
            Pick.Action=What;Pick.Site=Slot;Pick.Choice=Option;Pick.Price=Cost;
            Pick.Lives=Out.Lives;Pick.FurtherKills=Out.Defeated-Baseline.Defeated;Pick.GateLife=Out.GateLife;
        };
        // Test the highest-level towers and the natural counter first.
        const int Preferred=BreachKind==1?Swift:BreachKind>=2?Heavy:Cluster;
        for(int Rank=MaxTowerLevel;Rank>0;--Rank){
            for(int I=0;I<Opening.Towers.Num();++I){
                const auto& A=Opening.Towers[I];
                if(A.Rank!=Rank)continue;
                for(int J=0;J<ModeCount;J++){
                    const int Mode=(Preferred+J)%ModeCount;
                    if(Mode!=A.Focus)Try(Adjustment::Target,I,Mode,0);
                    if(Pick.Lives==Opening.Lives)return Pick;
                }
            }
        }
        for(int I=0;I<Opening.Towers.Num();++I){
            const auto& A=Opening.Towers[I];
            if(A.Kind<0){
                for(int K=0;K<TowerCount;K++)Try(Adjustment::Build,I,K,Layout.Types[K].Cost);
            }else if(A.Rank<MaxTowerLevel){
                const int Price=Layout.LevelFee(A.Kind,A.Rank+1);
                Try(Adjustment::Raise,I,1,Price);
                if(A.Rank==2)Try(Adjustment::Raise,I,2,Price);
            }
        }
        return Pick;
    }
}
