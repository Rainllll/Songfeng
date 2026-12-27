#include "Tests/Strategies.h"
#include "Scene/Fall.h"

namespace Pine::Tests
{
    namespace
    {
        bool CheckMesh(const Mesh& M)
        {
            if(M.Vertices.Num()!=M.N.Num()||M.Vertices.Num()!=M.Colors.Num()||M.I.Num()%3)return false;
            for(int k:M.I)if(!M.Vertices.IsValidIndex(k))return false;
            for(int i=0;i<M.Vertices.Num();++i)
                if(M.Vertices[i].ContainsNaN()||M.N[i].ContainsNaN())return false;
            return true;
        }
        double Height(const Mesh& M){
            double Hi=0;
            for(const auto& Pt:M.Vertices)Hi=FMath::Max(Hi,Pt.Z);
            return Hi;
        }
    }
    bool CheckCollapses(const Rules& Data)
    {
        Pass G;
        static_cast<Rules&>(G)=Data;
        int Samples=0;
#define EXPECT_FALL(expr) do { if(!(expr)){UE_LOG(LogTemp,Error,TEXT("PINE_FALL_ASSERT line=%d"),__LINE__);return false;} } while(0)
        for(int Kind=0;Kind<4;Kind++)for(int Route=0;Route<3;Route++){
            const double Distance=Route==0?1930.:Route==1?328.:1210.;
            G.Init();G.Fighting=true;G.Next=20.;
            G.Spawn(Kind);
            Mob& M=G.Army.Last();
            M.Lane=0;M.Dist=Distance;M.Pos=G.Locate(Distance);M.Direction=G.PathDirection(Distance);
            Motion::Section Part(Mesh{});
            Layer L;
            G.Marcher(L,M);
            double Upright=Height(L.Solid);
            Layer Packed;
            Packed.Solid.Compact=true;
            G.Marcher(Packed,M);
            EXPECT_FALL(CheckMesh(Packed.Solid)&&Packed.Solid.I.Num()==L.Solid.I.Num());
            EXPECT_FALL(Packed.Solid.Vertices.Num()<L.Solid.Vertices.Num());
            EXPECT_FALL(FMath::Abs(Height(Packed.Solid)-Upright)<.01);
            const P Origin=M.Pos;
            G.DamageUnit(M,M.HP+1.,Route,-1,-1,true,P(.3,-1.));
            G.TickBattle(TickStep);
            EXPECT_FALL(G.Kills==1&&G.Army.IsEmpty()&&G.Fallen.Num()==1&&G.StrikeCount(Origin)==0&&G.Boss()==nullptr);
            EXPECT_FALL(G.Coins==G.Budget+G.Troops[Kind].Reward&&G.Down[Kind]==1);
            const auto Result=G.Encode(G);
            const auto& Fall=G.Fallen[0];
            EXPECT_FALL(Fall.Age==0.&&Fall.Land>0.&&Fall.Land<Fall.Fade&&Fall.Fade<Fall.Life&&Fall.Life<2.);
            EXPECT_FALL(Fall.Body.Kind==Kind&&Fall.Body.FinalHit==Route&&Fall.Frost()==(Route==2));
            EXPECT_FALL(FMath::IsNearlyEqual(Fall.Heading.Size(),1.,.001));
            const double Land=Fall.Land;
            double Down=0.;
            // Check each pose on a straight, a raised bridge, and a perpendicular road.
            G.Fast=Route==1;G.Sprint=Route==2;
            for(int i=0;i<=120&&!G.Fallen.IsEmpty();i++){
                L.Solid.Reset();L.Light.Reset();L.Glow.Reset();
                G.Marcher(L,Fall.Body,&Fall);
                if(i==6){
                    Layer Combined;
                    G.Animate(Combined);
                    EXPECT_FALL(CheckMesh(Combined.Solid)&&CheckMesh(Combined.Light)&&CheckMesh(Combined.Glow)&&CheckMesh(Combined.Veil));
                    EXPECT_FALL(!Combined.Solid.Compact&&!Combined.Light.Compact&&!Combined.Glow.Compact);
                }
                EXPECT_FALL(!L.Solid.Vertices.IsEmpty()&&CheckMesh(L.Solid)&&CheckMesh(L.Glow)&&CheckMesh(L.Light));
                if(Fall.Age>=Land+.19&&Fall.Age<Fall.Fade){
                    EXPECT_FALL(Part.Clearance(L.Solid)>=.9&&Part.Clearance(L.Solid)<3.5);
                    Down=Height(L.Solid);
                }
                ++Samples;
                G.Update(TickStep);
            }
            UE_LOG(LogTemp,Display,TEXT("PINE_POSE kind=%d path=%d up=%.1f down=%.1f contact=%.2f"),Kind,Route,Upright,Down,Land);
            EXPECT_FALL(Down>0&&Down<Upright*.84);
            EXPECT_FALL(G.Fallen.IsEmpty()&&G.Encode(G)==Result&&G.Kills==1);
        }
        // A last kill ends the wave once. Presentation still runs after victory.
        G.Init();G.Round=WaveCount-1;G.Fighting=true;G.Next=999.;G.Spawned=G.Targets();
        G.Spawn(3);G.DamageUnit(G.Army[0],1.e6,0,-1,-1);G.Update(TickStep);
        EXPECT_FALL(G.End==Victory&&G.Kills==1&&G.Fallen.Num()==1&&G.Changed==Event::Won);
        const auto Score=G.Score();G.Sounds.Reset();G.Update(.91);
        EXPECT_FALL(G.Fallen.Num()==1&&G.Sounds.Num()==1&&G.Sounds[0].Kind==StoneFall);
        G.Update(1.1);EXPECT_FALL(G.Fallen.IsEmpty()&&G.Score()==Score&&G.Kills==1);
        G.Init();G.Next=20.;G.Fighting=true;G.Spawn(0);G.Army[0].Dist=G.Len-.01;
        G.Update(TickStep);
        EXPECT_FALL(G.Leaked==1&&G.Kills==0&&G.Fallen.IsEmpty());
        G.Init();G.Next=20.;G.Fighting=true;G.Spawn(1);G.Spawn(0);G.Spawn(1);
        G.Cast(G.Locate(0));
        EXPECT_FALL(G.Kills==3&&G.Fallen.Num()==3&&G.Army.IsEmpty()&&G.StrikeCount(G.Locate(0))==0);
        for(const auto& It:G.Fallen)EXPECT_FALL(It.Body.FinalHit==MeteorSource&&It.Explosive());
        G.ResetBoard(G.Opening);
        EXPECT_FALL(G.Fallen.IsEmpty()&&G.Army.IsEmpty()&&G.Words.IsEmpty()&&G.Kills==0);
        G.Init();G.Next=20.;G.Fighting=true;G.Spawn(0);
        G.Patches.Add({G.Locate(0),1.,0.,1.e6,-1,-1});G.Update(TickStep);
        EXPECT_FALL(G.Fallen.Num()==1&&G.Fallen[0].Body.FinalHit==1&&G.Kills==1);
        G.Update(2.);EXPECT_FALL(G.Fallen.IsEmpty()&&G.Kills==1);
        G.Init();G.Next=20.;G.Fighting=true;G.Spawn(0);G.Spawn(1);
        G.Towers[0].Kind=0;G.Towers[0].Rank=1;G.Towers[0].Reload=1.;
        for(Mob& Unit:G.Army){Unit.Dist=477.+Unit.Tag*10.;Unit.Pos=G.Locate(Unit.Dist);}
        G.AimTower(0,TickStep);
        EXPECT_FALL(G.Towers[0].Tracking==G.Army[1].Tag);
        G.DamageUnit(G.Army[1],1.e6,0,0,G.Towers[0].Serial);G.Update(TickStep);
        EXPECT_FALL(G.Fallen.Num()==1&&G.Army.Num()==1&&G.Towers[0].Tracking==G.Army[0].Tag&&G.Towers[0].Kills==1);
        UE_LOG(LogTemp,Display,TEXT("PINE_COLLAPSE PASS frames=%d kinds=4 paths=3"),Samples);
        return true;
#undef EXPECT_FALL
    }
}
