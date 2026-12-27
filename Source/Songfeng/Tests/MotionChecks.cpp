#include "Tests/Strategies.h"
#include "Battle/Stride.h"
#include "Scene/Gait.h"

namespace Pine::Tests
{
    bool CheckMotion(const Rules& Data)
    {
        Pass G;
        static_cast<Rules&>(G)=Data;
        int Landings=0,Positions=0;
        double Slip=0.,Spin=0.;
#define EXPECT_WALK(expr) do { if(!(expr)){UE_LOG(LogTemp,Error,TEXT("PINE_WALK_ASSERT line=%d"),__LINE__);return false;} } while(0)
        for(int Entry=0;Entry<G.Routes();++Entry)for(int Kind=0;Kind<4;++Kind){
            G.Init();G.Fighting=true;G.Next=1000.;
            G.Spawn(Kind,Entry);
            Mob& A=G.Army.Last();
            A.Tag=Kind+11+Entry;
            A.Lane=Kind==3?0.:(Kind%2?22.:-22.);
            const Motion::Stride Step(A);
            Motion::Gait Last(G,A);
            double Height[2]{};
            bool Airborne=false,Bridge=false;
            // Step the visual rig through the entire route, including the join
            // and the very first and last anchor outside the playable path.
            for(double D=1.;D<G.RouteLength(Entry);D+=1.){
                A.Dist=D;A.Direction=G.PathDirection(D,Entry);
                A.Pos=G.Locate(D,Entry)+P(-A.Direction.Y,A.Direction.X)*A.Lane;
                const Motion::Gait Current(G,A);
                Spin=FMath::Max(Spin,(Current.F-Last.F).Size());
                EXPECT_WALK(!Current.Origin.ContainsNaN()&&Current.Chest.IsNormalized()&&Current.Look.IsNormalized());
                EXPECT_WALK((Current.Origin-Last.Origin).Size()<4.);
                EXPECT_WALK((Flat(Current.Origin)-A.Pos).Size()<37.);
                if(!Current.Feet[0].Planted&&!Current.Feet[1].Planted)Airborne=true;
                int Touches=0;
                for(int I=0;I<2;++I){
                    const auto& Shoe=Current.Feet[I];
                    const auto& Old=Last.Feet[I];
                    EXPECT_WALK(!Shoe.Sole.ContainsNaN()&&FMath::IsNearlyEqual(Shoe.Forward.Size(),1.,.00001));
                    Height[I]=FMath::Max(Height[I],Shoe.Lift);
                    if(!Shoe.Planted)continue;
                    const double Z=Motion::Deck(Flat(Shoe.Sole),G.BridgeY(Entry));
                    EXPECT_WALK(Shoe.Lift==0.&&Shoe.Pitch==0.&&Shoe.Sole.Z>=Z);
                    Bridge|=Z>18.;
                    if(Old.Planted)Slip=FMath::Max(Slip,(Shoe.Sole-Old.Sole).Size());
                    else ++Touches;
                }
                EXPECT_WALK(Touches==Step.Landing(D)-Step.Landing(D-1.));
                Last=Current;
                ++Positions;Landings+=Touches;
            }
            EXPECT_WALK(Bridge&&Airborne==(Kind==1)&&Height[0]>9.&&Height[1]>9.);
            A.Dist=313.;A.Stun=.42;A.Slow=2.;
            const Motion::Gait Caught(G,A);
            G.Update(.18);
            G.Hold=true;G.Update(.51);G.Hold=false;
            const Motion::Gait Still(G,A);
            EXPECT_WALK(Still.Origin.Equals(Caught.Origin)&&Still.Feet[0].Sole.Equals(Caught.Feet[0].Sole));
            A.Stun=0.;G.Sprint=true;G.Update(TickStep);
            EXPECT_WALK(FMath::IsNearlyEqual(A.Dist,313.+4.*TickStep*A.Pace(G),.00001));
        }
        EXPECT_WALK(Slip<.0001&&Spin<.025&&Landings>160);
        UE_LOG(LogTemp,Display,TEXT("PINE_WALK PASS chapter=%d positions=%d contacts=%d slip=%.8f spin=%.5f"),
            Data.Chapter,Positions,Landings,Slip,Spin);
#undef EXPECT_WALK
        return true;
    }
}
