#include "Tests/Strategies.h"

namespace Pine::Tests
{
    bool CheckArsenal(const Rules& Data)
    {
        int Checks=0;
#define EXPECT_ARMS(expr) do { ++Checks; if(!(expr)){UE_LOG(LogTemp,Error,TEXT("PINE_ARMS_ASSERT line=%d"),__LINE__);return false;} } while(0)
        Pass G;static_cast<Rules&>(G)=Data;
        G.Init();
        auto Near=[](double A,double B){return FMath::Abs(A-B)<.001;};
        auto Input=[&](int Id){
            Controls In;In.Simulated=true;In.Button=Id;G.Actions(In);
        };
        // A legacy fourth amount belongs to the meteor, even on the second map.
        Plan Copy;
        G.DamageBy[MeteorSource]=170;
        const auto Old=G.Encode(G);
        EXPECT_ARMS(Old.Num()==23+SiteCount*8&&Old[0]==2&&Old[22]==170);
        EXPECT_ARMS(Copy.Decode(Old,G)&&Copy.Encode(G)==Old&&Copy.DamageBy[MeteorSource]==170&&Copy.DamageBy[LightningTower]==0.);
        Input(Action::Shop(LightningTower));Input(Action::Site+2);
        EXPECT_ARMS(G.Towers[2].Kind==LightningTower);
        G.Cancel();
        Input(Action::Site+4);Input(Action::Purchase+BladeTower);
        EXPECT_ARMS(G.Towers[4].Kind==BladeTower);
        G.Restore();EXPECT_ARMS(G.Towers[4].Kind<0);
        G.Restore(true);EXPECT_ARMS(G.Towers[4].Kind==BladeTower);
        G.DamageBy[LightningTower]=450;G.DamageBy[BladeTower]=380;
        const auto New=G.Encode(G);
        EXPECT_ARMS(New.Num()==25+SiteCount*8&&New[0]==3&&Copy.Decode(New,G)&&Copy.Encode(G)==New);
        EXPECT_ARMS(Copy.DamageBy[LightningTower]==450&&Copy.DamageBy[BladeTower]==380&&Copy.DamageBy[MeteorSource]==170);
        int Shares[DamageCount]{};Copy.DamageShares(Shares);
        EXPECT_ARMS(Shares[LightningTower]==45&&Shares[BladeTower]==38&&Shares[MeteorSource]==17);
        auto Bad=New;Bad[23]=-1;EXPECT_ARMS(!Copy.Decode(Bad,G));
        Bad=New;Bad[24]=100000001;EXPECT_ARMS(!Copy.Decode(Bad,G));
        Bad=New;Bad[25+2*8]=TowerCount;EXPECT_ARMS(!Copy.Decode(Bad,G));
        Bad=New;Bad[0]=2;EXPECT_ARMS(!Copy.Decode(Bad,G));
        Bad=New;Bad.Pop();EXPECT_ARMS(!Copy.Decode(Bad,G));
        EXPECT_ARMS(!Copy.Decode({},G));

        G.Budget=1000;
        auto Prepare=[&](int Kind,int Rank,int Path){
            G.Init();G.Pick(Kind);G.SiteClick(2);
            G.Selected=2;
            for(int Level=2;Level<=Rank;++Level)G.Upgrade(Level==2?1:Path);
            G.Launch();G.Next=900.;
        };
        for(int K:{LightningTower,BladeTower})for(int Path:{1,2}){
            Prepare(K,3,Path);
            EXPECT_ARMS(G.Towers[2].Is(K,Path)&&!G.CanUpgrade(2)&&G.Towers[2].Focus==Cluster);
            EXPECT_ARMS(Copy.Decode(G.Encode(G),G)&&Copy.Towers[2].Is(K,Path));
            const double Value=G.LevelFee(K,1)+G.LevelFee(K,2)+G.LevelFee(K,3);
            EXPECT_ARMS(G.Coins==G.Budget-Value);
        }
        auto Add=[&](P Pos,int Kind=0){
            G.Spawn(Kind);
            auto& A=G.Army.Last();A.HP=A.MaxHP=2000.;A.Pos=Pos;
        };

        // The next hop must be alive, distinct and close to the last hit,
        // irrespective of whether the next soldier is on the same road.
        for(int Stage=1;Stage<=4;++Stage){
            const int Rank=FMath::Min(3,Stage),Branch=Stage<=2?0:Stage-2;
            Prepare(LightningTower,Rank,Branch);
            for(int J=0;J<8;++J)Add(P(75.+J*112.,215.));
            G.Army[1].HP=0.;
            const int Limit=ChainTargets(Rank,Branch);
            G.Army[2].Pos.X=G.Army[0].Pos.X+193.;
            G.FireAt(2,0,1.);
            UE_LOG(LogTemp,Display,TEXT("PINE_LINKS stage=%d kind=%d rank=%d path=%d count=%d wanted=%d dry=%d"),
                Stage,G.Towers[2].Kind,G.Towers[2].Rank,G.Towers[2].Path,G.Lightning.Num(),Limit,int(G.Dry));
            EXPECT_ARMS(G.Lightning.Num()==Limit&&G.Bolts.IsEmpty());
            double Total=0.,Force=G.Attack(2);
            for(int J=0;J<Limit;++J){
                const Mob& A=G.Army[J==0?0:J+1];
                EXPECT_ARMS(Near(A.MaxHP-A.HP,Force));
                Total+=Force;Force*=.73;
            }
            EXPECT_ARMS(Near(G.DamageBy[LightningTower],Total)&&Near(G.Towers[2].Dealt,Total)&&G.DamageBy[MeteorSource]==0.);
            EXPECT_ARMS(G.Army.Last().HP==2000.);
            G.Hold=true;G.Update(.21);EXPECT_ARMS(G.Lightning[0].Age==0.);
            G.Hold=false;G.StepEffects(.5);EXPECT_ARMS(G.Lightning.IsEmpty());
        }
        Prepare(LightningTower,3,2);
        Add(G.Sites[2]+P(200,0),3);Add(G.Army[0].Pos+P(261,0));
        G.Army[0].Mark=.5;G.FireAt(2,0,1.);
        EXPECT_ARMS(Near(G.Towers[2].Wave.BossDamage,G.Attack(2)*2.05*MarkBonus)&&G.Army[1].HP==2000.);
        Prepare(LightningTower,3,1);
        if(G.Twin()){
            Add(G.Locate(1286));Add(G.Locate(1120,1));G.Army[1].Entry=1;
            G.FireAt(2,0,1.);EXPECT_ARMS(G.Lightning.Num()==2);
        }
        G.Army.Reset();G.Lightning.Reset();
        // Site 3 overlooks only the south path at Frostford.
        auto TargetInReach=[&](){
            const int Gate=G.Twin()?1:0;
            for(int D=0;D<G.RouteLength(Gate);D+=8){
                const P Spot=G.Locate(D,Gate);
                if((Spot-G.Sites[2]).Size()>=G.Reach(2)-20.)continue;
                G.Spawn(0,Gate);
                auto& Unit=G.Army.Last();
                Unit.Dist=D;Unit.Pos=Spot;Unit.Lane=0.;Unit.Direction=G.PathDirection(D,Gate);
                return true;
            }
            return false;
        };
        EXPECT_ARMS(TargetInReach());
        G.Army[0].HP=1.;G.Towers[2].Reload=0.;
        G.Update(TickStep);
        EXPECT_ARMS(G.Army.IsEmpty()&&G.Fallen.Num()==1&&G.Fallen[0].Body.FinalHit==LightningTower&&!G.Fallen[0].Explosive());

        // Sweep a line in substeps and in a single large step. A unit must
        // receive at most one hit per direction, even when it covers the tip.
        auto CastWheel=[&](){
            if(!TargetInReach())return false;
            G.FireAt(2,0,1.);
            G.Army.Reset();
            return G.Blades.Num()==1&&G.Bolts.IsEmpty();
        };
        for(int Branch:{0,1,2})for(double Interval:{TickStep,.15,1.}){
            Prepare(BladeTower,Branch?3:1,Branch);
            EXPECT_ARMS(CastWheel());
            const auto& B=G.Blades[0];
            const P Side=P(-(B.B-B.A).Y,(B.B-B.A).X).GetSafeNormal();
            const P Middle=(B.A+B.B)*.5;
            Add(Middle);Add(B.B,2);Add(Middle+Side*85.);Add(Middle+Side*133.);
            G.Hold=true;G.Update(.35);G.Hold=false;
            EXPECT_ARMS(B.Time==0.&&Near((B.B-B.A).Size(),G.Reach(2)));
            for(int J=0;J<60&&G.Blades.Num();++J)G.MoveBlades(Interval);
            const double Damage=G.Attack(2)*(Branch==2?2.90:2.);
            EXPECT_ARMS(G.Blades.IsEmpty()&&Near(2000.-G.Army[0].HP,Damage));
            EXPECT_ARMS(Near(2000.-G.Army[1].HP,Damage*(Branch==1?1.:1.-G.Troops[2].Armor*.5)));
            EXPECT_ARMS(Near(2000.-G.Army[2].HP,Branch==1?Damage:0.)&&G.Army[3].HP==2000.);
            EXPECT_ARMS(Near(G.DamageBy[BladeTower],G.Towers[2].Dealt)&&G.DamageBy[MeteorSource]==0.);
        }
        Prepare(BladeTower,1,0);
        EXPECT_ARMS(CastWheel());
        const auto& Wheel=G.Blades[0];
        const P Middle=(Wheel.A+Wheel.B)*.5;
        Add(Middle);Add(Middle);
        const double One=G.Attack(2);
        G.MoveBlades(.16);
        EXPECT_ARMS(Near(G.DamageBy[BladeTower],2.*One));
        G.Army.RemoveAtSwap(0);
        Add(Middle); // A new soldier can still be struck on the outward leg.
        G.MoveBlades(.02);
        EXPECT_ARMS(Near(G.DamageBy[BladeTower],3.*One));
        G.Selected=2;G.Sell(true);G.Pick(0);G.Build(2);
        G.Army[1].HP=1.;
        G.MoveBlades(1.);
        EXPECT_ARMS(G.Towers[2].Kind==0&&!G.Towers[2].Kills&&!G.Towers[2].Dealt);
        EXPECT_ARMS(Near(G.Notes.PreSale[2].Damage,4.*One+1.)&&G.Notes.PreSale[2].Kills==1);
        G.ResetBoard(G.Opening);EXPECT_ARMS(G.Lightning.IsEmpty()&&G.Blades.IsEmpty());

        // Same fixed simulation under ordinary play, accelerated play and dry
        // replay. All tests purchase at the regular price from the map budget.
        for(int Policy=10;Policy<=14;++Policy)for(int Skill=0;Skill<2;++Skill){
            TArray<int32> Reference;
            for(int Speed:{1,2,4}){
                Pass Run;static_cast<Rules&>(Run)=Data;
                Run.Init();Run.Dry=Speed!=1;Run.Fast=Speed==2;
                for(int Frame=0;Frame<60*350&&Run.End==Playing;++Frame){
                    Controls In;In.Simulated=true;
                    if(Decision(Run,Policy,In,Skill!=0)){
                        Run.Actions(In);
                    }
                    Run.Sprint=Speed==4;Run.Update(TickStep);
                    if(Run.Changed==Event::Wave)EXPECT_ARMS(Copy.Decode(Run.Encode(Run),Run));
                    Run.Changed=Event::None;
                    Run.Sounds.Reset();
                }
                EXPECT_ARMS(Run.End!=Playing&&Run.DamageBy[LightningTower]+Run.DamageBy[BladeTower]>0.);
                if(Speed==1){
                    Reference=Run.Encode(Run);
                    UE_LOG(LogTemp,Display,TEXT("PINE_LOADOUT map=%d policy=%d skill=%d %s"),Data.Chapter,Policy,Skill,*Run.Audit());
                }else if(!Skill)EXPECT_ARMS(Reference==Run.Encode(Run));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PINE_ARMS PASS map=%d checks=%d"),Data.Chapter,Checks);
#undef EXPECT_ARMS
        return true;
    }
}
