#include "Core/Session.h"
#include "UI/Panels.h"

using namespace Pine;
namespace
{
    // Five controlled takes on PinePass, each with a short approach.
    // Only -SFTest=9 can select this fixture. Regular play never uses these cameras.
    struct Take {int Kind,Ammo;double Distance,Width,Yaw,Pitch;const TCHAR* Title;};
    constexpr Take ShotsList[]={
        {0,0,1970,623,-111,31,TEXT("步兵")},
        {1,2,1260,727,-29,34,TEXT("疾行兵")},
        {2,1,3498,762,-106,37,TEXT("甲兵")},
        {0,3,1943,940,-87,48,TEXT("陨火")},
        {3,0,2049,1135,-104,33,TEXT("巨像")}
    };
}
void FPassSession::FallCamera(Camera& Cam)const
{
    const auto& Take0=ShotsList[Phase];
    const double U=FMath::Clamp(((FrameNumber-21)%90)/89.,0.,1.);
    Cam.Width=Take0.Width*(1.06-.13*U);
    Cam.Pitch=Take0.Pitch+4.*U;
    Cam.Yaw=Take0.Yaw+5.*U;
    Cam.Center=At(Game.Locate(Take0.Distance),Take0.Kind==3?102.:43.);
    const double Shift=Phase==1?65.:Phase==4?-78.:-21.;
    Cam.Center+=At(Game.PathDirection(Take0.Distance))*(Shift-75.*FMath::Square(FMath::Max(0.,1.-U*2.65)));
    Cam.Fov=26.;Cam.Bloom=.32;
}
void FPassSession::FallCaption(Pen& D)const
{
    using namespace Pine::UI;
    D.Panel({44,41,279,59},Alpha(Dark,.86f),10);
    D.Box(61,58,3,25,Gold);
    D.Left(TEXT("松风关"),80,70,23,Gold);
    D.Box(172,59,1,24,Alpha(Ivory,.47f));
    D.Left(ShotsList[Phase].Title,193,70,24,Ivory);
    D.Panel({D.W-157,41,113,59},Alpha(Dark,.83f),10);
    D.Text(FString::Printf(TEXT("%02d / 05"),Phase+1),D.W-101,70,20,Ivory);
}
void FPassSession::CheckFall()
{
    if(Film)Record();
    const int Index=FrameNumber-21;
    if(Index<0)return;
    if(Index>=450){Finish(!FailedCheck&&(!Film||FilmFrame==450));return;}
    Phase=Index/90;
    const int F=Index%90;
    const Take& Shot=ShotsList[Phase];
    const int Kind=Shot.Kind,Count=Shot.Ammo==3?3:1;
    const P Center=Game.Locate(Shot.Distance);
    const FString Suffix=N(Phase);
    if(F==0){
        Game.Init();
        Game.Fighting=true;
        Game.Next=1000.;
        for(int j=0;j<Count;j++){
            Game.Spawn(Kind);
            auto& M=Game.Army.Last();
            M.Lane=0;
            M.Dist=Shot.Distance+(Count==1?0.:(j-1)*154.)-Game.Troops[Kind].Speed*.9;
            M.Direction=Game.PathDirection(M.Dist);
            M.Pos=Game.Locate(M.Dist);
            M.HP=FMath::Min(8.,M.MaxHP);
        }
        Game.FX.Reset();Game.Shake=0;
    }
    if(F==14)Capture(TEXT("approach")+Suffix);
    const int Fly=Shot.Ammo==1?11:Shot.Ammo==2?8:6;
    if(Shot.Ammo==3){
        if(F==27)Game.Cast(Center);
    }else if(F==27-Fly&&!Game.Army.IsEmpty()){
        const P From=Center+(Phase==1?P(173,346):P(401,-172));
        Game.Bolts.Add({From,Center,174.,0.,Fly/30.-.001,-1,-1,Shot.Ammo,0,Game.Army[0].Tag,50.});
        Game.Cue(Shot.Ammo==0?Fire:Shot.Ammo==1?Cannon:RayHit);
    }
    if(F==29){
        const bool OK=Game.Kills==Count&&Game.Army.IsEmpty()&&Game.Fallen.Num()==Count&&
            Game.Coins==Game.Budget+Count*Game.Troops[Kind].Reward&&Game.StrikeCount(Center)==0;
        FailedCheck|=!OK;
        UE_LOG(LogTemp,Display,TEXT("PINE_FALL take=%d kills=%d bodies=%d ok=%d"),Phase,Game.Kills,Game.Fallen.Num(),int(OK));
    }
    if(!Game.Fallen.IsEmpty()){
        const auto& Fall=Game.Fallen[0];
        if(Fall.Age>.132)Capture(TEXT("hit")+Suffix);
        if(Fall.Age>Fall.Land*.78)Capture(TEXT("fall")+Suffix);
        if(Fall.Age>Fall.Land+.087)Capture(TEXT("impact")+Suffix);
        if(Fall.Age>Fall.Fade-.078)Capture(TEXT("down")+Suffix);
        if(Fall.Age>Fall.Fade+.154)Capture(TEXT("fade")+Suffix);
    }
    if(F==89)FailedCheck|=!Game.Fallen.IsEmpty()||Game.Kills!=Count||!Captured.Contains(TEXT("down")+Suffix);
}
