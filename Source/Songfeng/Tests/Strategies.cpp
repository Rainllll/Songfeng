#include "Tests/Strategies.h"

namespace Pine::Tests
{
    namespace
    {
        constexpr int SitesByValue[]={2,4,6,5,1,8,0,9,3,7};
        // Reuse purchasing patterns across maps. The same tactical role can
        // belong to another pad (junction, crossfire, last line, etc.).
        constexpr int FordSites[SiteCount]={0,1,7,2,6,4,5,8,9,3};
        constexpr Order Mixed[]={
            {2,1,1},{4,0,1},{6,2,1},{4,0,2},{2,1,2},{5,0,1},{4,0,3,1},{2,1,3,2},
            {6,2,2},{5,0,2},{6,2,3,2},{5,0,3,2},{8,1,1},{8,1,2},{1,0,1},{1,0,2}
        };
        constexpr Order Winter[]={
            {2,1,1},{4,2,1},{6,0,1},{2,1,2},{4,2,2},{6,0,2},{2,1,3,1},
            {6,0,3,2},{4,2,3,2},{5,1,1},{5,1,2},{5,1,3,2},{8,0,1},{8,0,2}
        };
        constexpr Order East[]={
            {1,0,1},{4,0,1},{2,2,1},{1,0,2},{6,1,1},{4,0,2},{2,2,2},{1,0,3,1},
            {4,0,3,2},{6,1,2},{2,2,3,1},{6,1,3,2},{5,1,1},{8,0,1},{5,1,2}
        };
        constexpr Order Wide[]={
            {2,1,1},{4,0,1},{5,0,1},{6,2,1},{0,0,1},{1,1,1},{8,0,1},{9,1,1},{3,0,1},{7,0,1},
            {2,1,2},{4,0,2},{6,2,2},{5,0,2},{8,0,2},{0,0,2},{1,1,2}
        };
    }
    bool NextOrder(const Pass& G,int Policy,Order& Out)
    {
        if(Policy<0)return false;
        auto Accept=[&](Order O){
            if(G.Twin())O.Id=FordSites[O.Id];
            if(!G.Towers.IsValidIndex(O.Id))return false;
            const auto& A=G.Towers[O.Id];
            if(A.Rank>=O.Rank || (A.Kind>=0 && A.Kind!=O.Kind))return false;
            Out=O;return true;
        };
        if(Policy==0){for(const auto& O:Mixed)if(Accept(O))return true;}
        else if(Policy==1){for(const auto& O:Winter)if(Accept(O))return true;}
        else if(Policy==2){for(const auto& O:East)if(Accept(O))return true;}
        else if(Policy==3){for(const auto& O:Wide)if(Accept(O))return true;}
        else if(Policy>=10&&Policy<=14){
            // Control groups for the new arsenal. Try each exclusive branch
            // on its own, then a mixed build with the old support towers.
            auto KindAt=[&](int I){
                constexpr int Mix[]={LightningTower,BladeTower,2,0,1};
                return Policy==14?Mix[I%5]:Policy<=11?LightningTower:BladeTower;
            };
            for(int I=0;I<3;++I)if(Accept({SitesByValue[I],KindAt(I),1}))return true;
            for(int I=0;I<SiteCount;++I)for(int Rank=1;Rank<=3;++Rank){
                const int Branch=Policy==14?1+(I%2):1+(Policy%2);
                if(Accept({SitesByValue[I],KindAt(I),Rank,Branch}))return true;
            }
        }
        else if(Policy>=4&&Policy<=9){
            int Kind=(Policy-4)%3;
            if(Policy<7){
                for(int Rank=1;Rank<=3;Rank++)for(int Id:SitesByValue)if(Accept({Id,Kind,Rank}))return true;
            }else{
                for(int i=0;i<3;i++)if(Accept({SitesByValue[i],Kind,1}))return true;
                for(int i=0;i<SiteCount;i++)for(int Rank=1;Rank<=3;Rank++)
                    if(Accept({SitesByValue[i],Kind,Rank,i%2?1:2}))return true;
            }
        }
        return false;
    }
    bool Decision(const Pass& G,int Policy,Controls& In,bool Skill)
    {
        if(G.End!=Playing)return false;
        if(G.Fighting){
            if(!Skill||Policy<0||G.CD>0||G.Army.IsEmpty())return false;
            const Mob* Best=nullptr;double Priority=-1;
            for(const auto& A:G.Army){
                if(A.HP<=0)continue;
                int Hit=G.StrikeCount(A.Pos);
                if(A.Kind!=3&&Hit<3&&A.Dist<G.RouteLength(A.Entry)*.85)continue;
                double Value=Hit+2.*A.Dist/G.RouteLength(A.Entry)+(A.Slow>0?1.:0.)+(A.Kind==3?12.:0.);
                if(Value>Priority){Best=&A;Priority=Value;}
            }
            if(Best){if(!G.Casting)In.Press(EKeys::E);else In.ClickAt(Best->Pos);return true;}
            if(G.Casting){In.Right=true;return true;}
            return false;
        }
        Order O{};
        if(NextOrder(G,Policy,O)){
            const auto& A=G.Towers[O.Id];
            int Cost=A.Kind<0?G.Types[O.Kind].Cost:G.Price(O.Id);
            if(G.Coins>=Cost){
                if(A.Kind<0){
                    if(!G.Armed||G.Shop!=O.Kind)In.Button=Action::Shop(O.Kind);
                    else In.ClickAt(G.Sites[O.Id]);
                }else if(G.Selected!=O.Id)In.ClickAt(G.Sites[O.Id]);
                else In.Press(O.Path==1?EKeys::U:EKeys::I);
                return true;
            }
        }
        In.Press(EKeys::SpaceBar);
        return true;
    }
    bool CheckRules(const Rules& Data)
    {
        Pass G;
        static_cast<Rules&>(G)=Data;
        G.Dry=true;G.Init();
        int Checks=0;
#define VERIFY_SF(expr) do { ++Checks; if(!(expr)){UE_LOG(LogTemp,Error,TEXT("PINE_ASSERT line=%d"),__LINE__);return false;} } while(0)
        const auto Empty=G.Encode(G);
        G.SiteClick(2);
        VERIFY_SF(G.SiteMenu==2&&G.Encode(G)==Empty&&!G.Armed);
        G.SiteClick(4);
        VERIFY_SF(G.SiteMenu==4&&G.Encode(G)==Empty);
        G.Choose(1);
        const auto CannonBuilt=G.Encode(G);
        VERIFY_SF(G.Towers[4].Kind==1&&G.SiteMenu<0&&!G.Armed);
        G.Restore();VERIFY_SF(G.Encode(G)==Empty&&G.Redo.Num()==1);
        G.Restore(true);VERIFY_SF(G.Encode(G)==CannonBuilt&&G.Redo.IsEmpty());
        G.SiteClick(4);G.SetFocus(Heavy);
        VERIFY_SF(G.Towers[4].Focus==Heavy&&G.Undo.Num()==2);
        G.SetFocus(Heavy);VERIFY_SF(G.Undo.Num()==2);
        G.Restore();G.Restore();G.Choose(2);G.SiteClick(3);
        VERIFY_SF(G.Redo.IsEmpty()&&G.Armed&&G.Towers[3].Kind==2);
        G.Cancel();G.SiteClick(2);G.Choose(1);
        VERIFY_SF(!G.Armed&&G.Towers[2].Kind==1);
        auto BuiltPair=G.Encode(G);G.SiteClick(6);G.Choose(1);
        VERIFY_SF(G.Encode(G)==BuiltPair&&G.SiteMenu==6);
        G.Cancel();G.Restore();G.Launch();
        VERIFY_SF(G.Redo.IsEmpty()&&G.Undo.IsEmpty()&&G.SiteMenu<0&&!G.Armed);
        G.Init();
        G.Pick(1);G.Build(2);
        VERIFY_SF(G.Towers[2].Kind==1&&G.Coins==G.Budget-G.Types[1].Cost);
        G.Restore(); VERIFY_SF(G.Encode(G)==Empty);
        for(int Kind=0;Kind<3;Kind++)for(int Path=1;Path<=2;Path++){
            G.Init();G.Coins=1500;G.Pick(Kind);G.Build(3);G.Build(3);
            G.SetFocus();
            const auto Second=G.Offer(3,Path);
            VERIFY_SF(Second.Level==2&&Second.Path==0&&Second.Cost==G.Types[Kind].Up&&Second.Available());
            G.Upgrade(1);
            VERIFY_SF(Second.Power==G.Attack(3)&&Second.Interval==G.Cycle(3)&&Second.Range==G.Reach(3));
            const auto Final=G.Offer(3,Path);
            VERIFY_SF(Final.Level==3&&Final.Path==Path&&Final.Cost==G.Types[Kind].Master&&Final.Available());
            G.Upgrade(Path);int Pay=G.Refund(3);
            VERIFY_SF(Final.Power==G.Attack(3)&&Final.Interval==G.Cycle(3)&&Final.Range==G.Reach(3));
            const auto Maxed=G.Encode(G);int Entries=G.Undo.Num();
            G.Upgrade(3-Path);
            VERIFY_SF(!G.CanUpgrade(3)&&!G.Offer(3).Available()&&G.Encode(G)==Maxed&&G.Undo.Num()==Entries);
            G.Restore();VERIFY_SF(G.Towers[3].Rank==2&&G.Towers[3].Path==0);
            G.Restore(true);VERIFY_SF(G.Encode(G)==Maxed);
            G.SiteClick(3);
            VERIFY_SF(G.Towers[3].Path==Path&&G.Towers[3].Rank==3);
            VERIFY_SF(G.Coins+Pay==1500);
            G.Sell(); VERIFY_SF(G.Coins==1500);
            G.Restore(); VERIFY_SF(G.Towers[3].Path==Path);
            G.Launch(); G.Build(3); G.Sell();
            VERIFY_SF(G.Towers[3].Kind==Kind);
            G.Sell();VERIFY_SF(G.Coins==1500-Pay+Pay*72/100);
        }
        G.Init();G.Build(2);G.Launch();const auto Start=G.Opening.Encode(G);
        G.Update(.25);G.Hold=true;
        VERIFY_SF(G.Army.Num()==1);const double Travel=G.Army[0].Dist;
        G.Update(2);VERIFY_SF(G.Army[0].Dist==Travel);
        G.Cast({9900,9900});VERIFY_SF(G.CD==0&&G.Casts==0);
        G.Cast(G.Army[0].Pos);VERIFY_SF(G.CD>0&&G.Casts==1);
        G.Update(.2);VERIFY_SF(G.CD==G.SkillDelay);
        Plan Saved;VERIFY_SF(Saved.Decode(Start,G));
        auto Broken=Start;Broken[4]=100000;
        VERIFY_SF(!Saved.Decode(Broken,G));
        Broken=Start;Broken.Pop();VERIFY_SF(!Saved.Decode(Broken,G));
        Broken=Start;Broken[1]++;VERIFY_SF(!Saved.Decode(Broken,G));
        G.ResetBoard(G.Opening);VERIFY_SF(G.Encode(G)==Start&&G.Army.IsEmpty()&&G.Casts==0);
        G.Init();G.Build(0);G.Build(0);int Old=G.Towers[0].Focus;
        for(int i=0;i<ModeCount;i++)G.SetFocus();
        VERIFY_SF(G.Towers[0].Focus==Old);
        G.Init();G.Build(2);G.Launch();G.Fast=true;G.Update(.25);
        VERIFY_SF(G.Elapsed>.499&&G.Elapsed<.501);
        G.Sprint=true;G.Update(.25);
        VERIFY_SF(G.Elapsed>1.499&&G.Elapsed<1.501);
        G.Casting=true;G.Update(.625);
        VERIFY_SF(G.Elapsed>1.699&&G.Elapsed<1.701);
        G.Hold=true;G.Update(.625);
        VERIFY_SF(G.Elapsed>1.699&&G.Elapsed<1.701);
        G.Init();G.Build(2);G.Launch();G.Update(.25);G.Hold=true;
        G.Army[0].Slow=1;G.Army[0].HP=G.Army[0].MaxHP=2000;
        G.Cast(G.Army[0].Pos);
        VERIFY_SF(G.Combos==1&&FMath::IsNearlyEqual(G.DamageBy[MeteorSource],G.SkillDamage*(1.+G.Bonus),.001));
        G.Init();G.Pick(2);G.Build(3);G.Launch();G.Update(.25);
        G.Army[0].HP=G.Army[0].MaxHP=2000;
        const P O=G.Army[0].Pos;
        G.Hit({G.Sites[3],O,150.,.25,.25,3,G.Towers[3].Serial,2,2,1,10});
        VERIFY_SF(G.Army[0].Slow>0&&G.Army[0].Mark>0);
        G.Hit({G.Sites[3],O,150.,.25,.25,0,72,1,2,1,100});
        VERIFY_SF(G.Combos==1&&G.Army[0].Stun>0&&FMath::IsNearlyEqual(G.DamageBy[1],130.*(1.+G.Bonus+.46),.01));
        G.Init();G.Spawn(3);auto& Boss=G.Army[0];
        G.DamageUnit(Boss,Boss.MaxHP*.56,0,-1,-1);VERIFY_SF(!Boss.Angry);
        G.DamageUnit(Boss,Boss.MaxHP*.02,0,-1,-1);VERIFY_SF(Boss.Angry&&Boss.Pace(G)>G.Troops[3].Speed);
        G.Init();G.Spawn(1);G.Spawn(2);
        G.Build(4);G.Army[0].Pos=G.Sites[4]+P(115,0);G.Army[1].Pos=G.Sites[4]+P(-115,0);
        G.Army[0].Dist=140;G.Army[1].Dist=30;
        G.Towers[4].Focus=Heavy;G.AimTower(4,.01);
        VERIFY_SF(G.Towers[4].Tracking==G.Army[1].Tag);
        G.Towers[4].Focus=Swift;G.AimTower(4,.01);
        VERIFY_SF(G.Towers[4].Tracking==G.Army[0].Tag);
        int Shares[DamageCount]{};
        G.Init();G.DamageShares(Shares);
        VERIFY_SF(Shares[0]+Shares[1]+Shares[2]+Shares[MeteorSource]==0);
        G.DamageBy[0]=284;G.DamageBy[1]=7564;G.DamageBy[2]=270;G.DamageBy[MeteorSource]=1882;
        G.DamageShares(Shares);
        VERIFY_SF(Shares[0]==3&&Shares[1]==75&&Shares[2]==3&&Shares[MeteorSource]==19);
        G.DamageBy[0]=1;G.DamageBy[1]=1;G.DamageBy[2]=1;G.DamageBy[MeteorSource]=0;
        G.DamageShares(Shares);
        VERIFY_SF(Shares[0]==34&&Shares[1]==33&&Shares[2]==33&&Shares[MeteorSource]==0);
        UE_LOG(LogTemp,Display,TEXT("PINE_RULES PASS assertions=%d"),Checks);
#undef VERIFY_SF
        return true;
    }
    static bool MeasureChapter(const Rules& Data)
    {
        const TCHAR* Prefix=Data.Twin()?TEXT("FROST"):TEXT("PINE");
        bool OK=true;
        for(int Policy=-1;Policy<=9;Policy++)for(int Skill=0;Skill<2;Skill++){
            Pass G;
            static_cast<Rules&>(G)=Data;
            G.Init();G.Dry=true;
            FString Trail;
            for(int tick=0;tick<60*350&&G.End==Playing;tick++){
                Controls In;In.Simulated=true;
                if(Decision(G,Policy,In,Skill!=0))G.Actions(In);
                G.Update(TickStep);
                if(G.Changed!=Event::None){
                    Trail+=FString::Printf(TEXT("%d/"),G.Lives);
                    if(G.Changed==Event::Wave){
                        Plan Snap;
                        if(!Snap.Decode(G.Encode(G),G)){UE_LOG(LogTemp,Error,TEXT("PINE_SAVE invalid round=%d"),G.Round);OK=false;}
                    }
                    G.Changed=Event::None;
                }
            }
            int Split[DamageCount]{};G.DamageShares(Split);
            int Sum=0;for(int Value:Split)Sum+=Value;
            if(Sum!=(Policy<0?0:100))OK=false;
            UE_LOG(LogTemp,Display,TEXT("%s_BENCH policy=%d skill=%d trail=%s %s"),Prefix,Policy,Skill,*Trail,*G.Audit());
            if(G.End==Playing || (Policy<0 && G.End!=Defeat))OK=false;
        }
        TArray<int32> Reference;
        for(int Hz:{30,60,120})for(int Speed:{1,2,4}){
            Pass G;static_cast<Rules&>(G)=Data;
            G.Init();G.Dry=true;G.Fast=Speed==2;
            for(int frame=0;frame<Hz*350&&G.End==Playing;frame++){
                Controls In;In.Simulated=true;
                if(Decision(G,1,In,false))G.Actions(In);
                G.Sprint=Speed==4;
                G.Update(1./Hz);
            }
            auto EndState=G.Encode(G);
            if(Reference.IsEmpty())Reference=EndState;
            bool Same=EndState==Reference&&G.End==Victory;
            UE_LOG(LogTemp,Display,TEXT("%s_PACE fps=%d speed=%d identical=%d %s"),Prefix,Hz,Speed,int(Same),*G.Audit());
            OK&=Same;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("SFSweep"))){
            for(int Value=1300;Value<=2300;Value+=100){
                FString Row;
                for(int Policy=0;Policy<=9;Policy++){
                    Row+=TEXT(" ");
                    for(int Skill=0;Skill<2;Skill++){
                        Pass G;static_cast<Rules&>(G)=Data;
                        G.Troops[3].Health=Value;
                        G.Init();G.Dry=true;
                        for(int tick=0;tick<60*350&&G.End==Playing;tick++){
                            Controls In;In.Simulated=true;
                            if(Decision(G,Policy,In,Skill!=0))G.Actions(In);
                            G.Update(TickStep);
                        }
                        Row+=G.End==Victory?G.Lives==G.MaxLives?TEXT("+"):TEXT("o"):TEXT("·");
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("%s_SWEEP HP=%d%s"),Prefix,Value,*Row);
            }
        }
        return OK;
    }
    bool Benchmark(const Rules& Data)
    {
        if(!CheckRules(Data)||!CheckCollapses(Data)||!CheckTactics(Data))return false;
        Rules Ford;
        if(!Ford.Load(1)||!CheckCrossing(Data,Ford)||!CheckMotion(Data)||!CheckMotion(Ford)||!CheckArsenal(Data)||!CheckArsenal(Ford))return false;
        const bool Original=MeasureChapter(Data);
        return MeasureChapter(Ford)&&Original;
    }
}
