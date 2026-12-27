#include "Tests/Strategies.h"
#include "Scene/Fall.h"

namespace Pine::Tests
{
    bool CheckCrossing(const Rules& Original,const Rules& Ford)
    {
        int Checks=0;
#define CHECK_FORD(condition) do{ ++Checks; if(!(condition)){UE_LOG(LogTemp,Error,TEXT("FROST_RULES failed line=%d"),__LINE__);return false;} }while(0)
        CHECK_FORD(Original.Routes()==1&&Ford.Routes()==2&&Original.Version!=Ford.Version);
        CHECK_FORD(Ford.Len>Ford.RouteLength(1)&&Ford.MergeAt>Ford.SouthLen);
        CHECK_FORD(Ford.Locate(0,0)!=Ford.Locate(0,1));
        const double Shared=Ford.Len-Ford.MergeAt;
        for(double Offset:{0.,.01,25.,Shared*.5,Shared,Shared+50.}){
            CHECK_FORD(Ford.Locate(Ford.MergeAt+Offset).Equals(Ford.Locate(Ford.SouthLen+Offset,1),.001));
        }
        for(int Entry=0;Entry<2;++Entry){
            const double End=Ford.RouteLength(Entry),Center=Ford.BridgeY(Entry);
            CHECK_FORD(Ford.Locate(End,Entry).Equals(Ford.Road.Last(),.001));
            CHECK_FORD(Ford.PathDirection(End,Entry).Equals(P(1,0),.001));
            CHECK_FORD(Motion::Deck(Ford.Locate(328.,Entry),Center)>21.);
            CHECK_FORD(Motion::Deck(Ford.Locate(328.,1-Entry),Center)==1.);
            CHECK_FORD(FMath::Abs(Ford.LeadDistance(End,Entry)-Ford.Len)<.001);
        }
        // Sample each physical road once. A duplicated common segment inflates the tooltip.
        for(auto Site:Ford.Sites)for(const auto& Type:Ford.Types){
            double Sample=0;
            for(int Entry=0;Entry<Ford.Routes();++Entry){
                for(double D=.5;D<Ford.SectionLength(Entry);D+=1.)
                    if((Ford.Locate(D,Entry)-Site).Size()<=Type.Radius)Sample+=1.;
            }
            const double Meters=Ford.LengthInRange(Site,Type.Radius);
            CHECK_FORD(Meters>0.&&FMath::Abs(Meters*100.-Sample)<4.);
        }
        Pass G;static_cast<Rules&>(G)=Ford;G.Dry=true;G.Init();
        Plan Copy;
        CHECK_FORD(Copy.Decode(G.Encode(G),Ford)&&!Copy.Decode(G.Encode(G),Original));
        G.Build(7);G.Launch();
        // The southern unit has travelled less, but is closer to the gate.
        G.Spawn(0,0);G.Spawn(0,1);
        for(auto& A:G.Army){
            A.Dist=(A.Entry?Ford.SouthLen:Ford.MergeAt)+(A.Entry?120.:45.);
            A.Pos=Ford.Locate(A.Dist,A.Entry);
        }
        CHECK_FORD(G.Army[1].Dist<G.Army[0].Dist);
        G.AimTower(7,TickStep);
        CHECK_FORD(G.Towers[7].Tracking==G.Army[1].Tag&&G.Bolts.Num()==1);
        CHECK_FORD(G.Bolts[0].B.Equals(G.Locate(G.Army[1].Dist+.11*G.Army[1].Pace(G),1)+P(0,22),.001));
        for(int Round=0;Round<WaveCount;++Round){
            G.Init();G.Round=Round;G.Lives=999;G.Launch();
            const March& W=G.Waves[Round];
            int Count[2][4]{},Next=0;
            for(int tick=0;tick<60*150&&G.Fighting;++tick){
                G.Update(TickStep);
                if(G.Spawned==Next)continue;
                const int Order=Next++;
                const Mob* Unit=G.Army.FindByPredicate([&](const Mob& M){return M.Tag==Next;});
                CHECK_FORD(Unit&&Unit->Entry==W.Entry(Order)&&Unit->Kind==W.Units[Order]-'0');
                CHECK_FORD(FMath::Abs(Unit->Pos.Y-Ford.BridgeY(Unit->Entry))<25.);
                ++Count[Unit->Entry][Unit->Kind];
            }
            CHECK_FORD(!G.Fighting&&Next==W.Units.Len()&&G.Leaked==Next);
            for(int E=0;E<2;++E){
                CHECK_FORD(G.Notes.Breaches[E]==W.Arrivals[E]&&G.Notes.Stopped[E]==0);
                for(int K=0;K<4;++K)CHECK_FORD(Count[E][K]==W.ByBridge[E][K]);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("FROST_RULES PASS assertions=%d"),Checks);
#undef CHECK_FORD
        return true;
    }
}
