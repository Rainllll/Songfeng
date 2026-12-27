#include "Tests/Strategies.h"
#include "Battle/Debrief.h"

namespace Pine::Tests
{
    // Reach the last deployment through four legal waves. One fixture buys a
    // mixed formation, the other reuses the six-cannon playtest (case 3064).
    bool FinalPosition(Pass& G,int Strategy)
    {
        Pass Src;static_cast<Rules&>(Src)=static_cast<const Rules&>(G);
        Src.Dry=true;Src.Init();
        for(int I=0;I<60*250&&Src.End==Playing;I++){
            if(Src.Round==WaveCount-1&&(Strategy==8||!Src.Fighting)){
                if(Strategy==8)break;
                Order O;
                if(!NextOrder(Src,Strategy,O))break;
                const int Cost=Src.Towers[O.Id].Kind<0?Src.Types[O.Kind].Cost:Src.Price(O.Id);
                if(Src.Coins<Cost)break;
            }
            Controls Ctl;Ctl.Simulated=true;
            if(Decision(Src,Strategy,Ctl,false))Src.Actions(Ctl);
            Src.Update(TickStep);Src.Changed=Event::None;
        }
        if(Src.Round!=4||Src.Lives!=12||Src.Casts||Src.Fighting)return false;
        if(Strategy==8){
            for(int I=0;I<SiteCount;++I)if(Src.Towers[I].Kind>=0){Src.Selected=I;Src.Sell();}
            if(Src.Coins!=986)return false;
            for(int I:{1,2,4,5,6,8}){
                Src.Pick(1);Src.Build(I);
                if(I==2){Src.Selected=I;Src.Upgrade(1);Src.Upgrade(1);Src.Selected=-1;}
            }
            if(Src.Coins!=90||!Src.Towers[2].Is(1,1))return false;
        }
        G.ResetBoard(Src);
        return true;
    }

    bool CheckTactics(const Rules& Data)
    {
        int Count=0;
#define EXPECT_FIELD(Expr) do{++Count;if(!(Expr)){UE_LOG(LogTemp,Error,TEXT("PINE_FIELD failure line=%d"),__LINE__);return false;}}while(0)
        Pass G;static_cast<Rules&>(G)=Data;G.Dry=true;
        for(int Wave=0;Wave<G.Waves.Num();++Wave){
            G.Init();G.Round=Wave;G.Lives=9999;
            const auto& W=G.Waves[Wave];
            int Visits[4]{};
            G.Launch();
            for(int I=0;I<60*360&&G.Fighting&&G.Spawned<W.Units.Len();I++){
                const int Sent=G.Spawned;
                G.Update(TickStep);
                if(G.Spawned==Sent)continue;
                const int Kind=W.Units[Sent]-'0';
                if(!Visits[Kind]++){
                    EXPECT_FIELD(W.FirstOrder[Kind]==Sent+1);
                    EXPECT_FIELD(FMath::IsNearlyEqual(W.FirstTime[Kind],G.Elapsed,.00001));
                }
            }
            for(int Kind=0;Kind<4;++Kind)EXPECT_FIELD(Visits[Kind]==W.Counts[Kind]);
        }
        G.Init();G.Pick(2);G.Build(2);G.Pick(2);G.Build(4);G.Launch();
        const P Target=G.Road[0];
        G.Spawn(0);G.Spawn(0);
        for(auto& A:G.Army){A.Pos=Target;A.HP=A.MaxHP=3000;}
        G.Army[1].HP=32.;
        auto Fog=[&](int I){
            G.Hit({Target,Target,0,0,.1,I,G.Towers[I].Serial,2,2,0,1});
        };
        Fog(2);Fog(4);
        G.Spawn(1);G.Army.Last().Pos=Target+P(G.SkillRadius,0);
        G.Spawn(0);G.Army.Last().Pos=Target+P(G.SkillRadius+.01,0);
        const auto Predict=G.Forecast(Target);
        EXPECT_FIELD(Predict.Hits==3&&Predict.Iced==2&&Predict.Kills==2);
        EXPECT_FIELD(Predict.Hits==G.StrikeCount(Target)&&Predict.Boost>0);
        G.Cast(Target);
        EXPECT_FIELD(G.Notes.Impact.Hits==3&&G.Notes.Impact.Iced==2&&G.Kills==Predict.Kills);
        EXPECT_FIELD(FMath::IsNearlyEqual(G.DamageBy[MeteorSource],Predict.Damage,.001));
        EXPECT_FIELD(FMath::IsNearlyEqual(G.Notes.ShatterDamage,Predict.Boost,.001));
        EXPECT_FIELD(G.Towers[2].Wave.Assists==0&&G.Towers[4].Wave.Assists==2&&G.Combos==2);
        G.Selected=4;G.Sell(true);G.Pick(2);G.Build(4);
        EXPECT_FIELD(G.Towers[4].Kind==2&&G.Towers[4].Serial!=G.Army[0].FrostSerial);
        G.Hit({Target,Target,0,0,.1,1,-1,1,2,0,32});
        EXPECT_FIELD(G.Combos==3&&G.Towers[4].Wave.Assists==0);
        G.ResetBoard(G.Opening);
        EXPECT_FIELD(!G.Notes.Impact.Hits&&G.Combos==0&&!G.Towers[4].Wave.Assists);
        EXPECT_FIELD(FinalPosition(G,8));
        const auto Original=G.Encode(G);
        G.Launch();
        for(int K=0;K<60*90&&G.Fighting;++K)G.Update(TickStep);
        EXPECT_FIELD(G.End==Defeat&&G.LostKind==3&&G.Notes.LastHP>0&&G.Towers[2].Wave.BossShots>0);
        const Advice Tip=EvaluateOpening(G,G.Opening,G.LostKind);
        EXPECT_FIELD(Tip.Action==Adjustment::Target&&Tip.Site==2&&Tip.Choice==Heavy);
        EXPECT_FIELD(Tip.Price==0&&Tip.Lives==12&&G.Opening.Encode(G)==Original);
        G.ResetBoard(G.Opening);G.Selected=Tip.Site;G.SetFocus(Tip.Choice);G.Launch();
        for(int K=0;K<60*90&&G.Fighting;++K)G.Update(TickStep);
        EXPECT_FIELD(G.End==Victory&&G.Lives==Tip.Lives&&G.Notes.BossFall>0);
        const Advice Keep=EvaluateOpening(G,G.Opening,3);
        EXPECT_FIELD(!Keep.Useful()&&Keep.Lives==12);
        G.Init();G.Round=1;G.Lives=1;
        const Advice Blank=EvaluateOpening(G,G,1);
        EXPECT_FIELD(Blank.Action==Adjustment::Build&&Blank.Price<=G.Coins&&Blank.Site>=0);
        G.Coins=0;
        EXPECT_FIELD(!EvaluateOpening(G,G,1).Useful());
        // Enough for one bow upgrade, too little for another tower.
        G.Init();G.Pick(0);G.Build(2);G.Coins=G.Types[0].Up;
        const auto Before=G.Encode(G);
        const Advice Raise=EvaluateOpening(G,G,0);
        EXPECT_FIELD(Raise.Action==Adjustment::Raise&&Raise.Site==2&&Raise.Price==G.Coins);
        EXPECT_FIELD(G.Encode(G)==Before&&G.Towers[2].Rank==1);
        G.Selected=Raise.Site;G.Upgrade(Raise.Choice);
        EXPECT_FIELD(G.Towers[2].Rank==2&&G.Coins==0);
        G.Launch();
        for(int K=0;K<60*90&&G.Fighting;++K)G.Update(TickStep);
        EXPECT_FIELD(!G.Fighting&&Raise.Lives==G.Lives);
        UE_LOG(LogTemp,Display,TEXT("PINE_FIELD rules PASS assertions=%d"),Count);
#undef EXPECT_FIELD
        return true;
    }
}
