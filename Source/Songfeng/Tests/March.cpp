#include "Core/Session.h"

using namespace Pine;
namespace
{
    // Five native camera passes over the same paths at ordinary speed.
    struct WalkTake {int Kind;double Start,Width,Yaw,Pitch,Height;};
    constexpr WalkTake Walks[]={
        {0,1655,307,110,16,62},
        {1,909,306,-162,19,55},
        {2,290,396,108,34,77},
        {3,1740,742,115,19,150},
        {0,2080,924,-116,49,47}
    };
}
void FPassSession::MarchCamera(Camera& Cam)const
{
    if(Game.Army.IsEmpty())return;
    const auto& Take=Walks[Phase];
    const auto& Lead=Game.Army[0];
    Cam.Width=Take.Width;Cam.Pitch=Take.Pitch;Cam.Yaw=Take.Yaw;Cam.Fov=26.;
    Cam.Center=At(Lead.Pos,Take.Height);
    if(Phase==2)Cam.Center.Z+=18.*FMath::Clamp((546.-Lead.Dist)/80.,0.,1.);
    if(Phase==4)Cam.Center=At(Game.Locate(Lead.Dist-155),57);
    Cam.Bloom=.32;
}
void FPassSession::CheckMarch()
{
    if(Film)Record();
    const int AtFrame=FrameNumber-21;
    if(AtFrame<0)return;
    if(AtFrame>=900){Finish(!FailedCheck&&(!Film||FilmFrame==900));return;}
    Phase=AtFrame/180;
    const int Local=AtFrame%180;
    const auto& Take=Walks[Phase];
    const int Count=Phase==4?5:1;
    if(Local==0){
        Game.Init();Game.Fighting=true;Game.Next=1000.;
        for(int I=0;I<Count;++I){
            Game.Spawn(Take.Kind);
            auto& Soldier=Game.Army.Last();
            Soldier.Dist=Take.Start-I*90.;
            Soldier.Direction=Game.PathDirection(Soldier.Dist);
            Soldier.Lane=Count>1?(I%2?15.:-15.):0.;
            Soldier.Pos=Game.Locate(Soldier.Dist)+P(-Soldier.Direction.Y,Soldier.Direction.X)*Soldier.Lane;
        }
        Game.Shake=0;Game.FX.Reset();Game.Sounds.Reset();
    }
    if(Game.Army.Num()!=Count){Finish(false);return;}
    if(Local==9||Local==92||Local==171)Capture(TEXT("walk")+N(Phase)+TEXT("_")+N(Local));
    if(Local==179){
        double Expected=Take.Start+Game.Troops[Take.Kind].Speed*Local/60.;
        FailedCheck|=FMath::Abs(Expected-Game.Army[0].Dist)>.001||Game.Kills||Game.Leaked;
    }
}
