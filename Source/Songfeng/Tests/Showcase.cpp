#include "Core/Session.h"

using namespace Pine;
void FPassSession::ShowcaseCamera(Camera& Cam)const
{
    const double U=FMath::Clamp(Game.Elapsed/5.,0.,1.);
    Cam.Fov=25.;Cam.Bloom=.35;
    if(Phase==0){
        Cam.Width=1090.+U*85.;Cam.Pitch=47.;Cam.Yaw=-78.-U*5.;
        Cam.Center=V(-460.+U*52.,-49.,63.);
    }else if(Phase==1){
        Cam.Width=1140.-U*38.;Cam.Pitch=48.;Cam.Yaw=-71.+U*4.;
        Cam.Center=V(112.,-259.-U*16.,56.);
    }else{
        Cam.Width=1300.+U*85.;Cam.Pitch=42.;Cam.Yaw=-82.+U*7.;
        Cam.Center=V(180.+U*80.,-293.,82.);
    }
}

void FPassSession::CheckShowcase(APassTable& Table)
{
    if(Film)Record();
    const int Frame=FrameNumber-21;
    if(Frame<0)return;
    if(Frame>=900){Finish(!FailedCheck&&(!Film||FilmFrame==900));return;}
    Phase=Frame/300;
    const int Local=Frame%300;
    auto& B=Game;
    auto Soldier=[&](int Kind,double D,int Route=0){
        B.Spawn(Kind,Route);auto& A=B.Army.Last();A.Dist=D;A.Lane*=.61;
        A.Direction=B.PathDirection(D,Route);
        A.Pos=B.Locate(D,Route)+P(-A.Direction.Y,A.Direction.X)*A.Lane;
    };
    if(Local==0){
        // Real combat rules with a staged formation. The fixture never writes
        // the player's slots or changes attack, range, health or movement.
        SelectChapter(Table,Phase==0?1:0);
        B.Init();B.Round=4;B.Fighting=true;B.Next=1000.;
        auto Arm=[&](int Id,int Kind,int Path,double Reload){
            Tower& A=B.Towers[Id];A.Kind=Kind;A.Rank=3;A.Path=Path;A.Focus=Cluster;
            A.Serial=B.NextSerial++;A.Reload=Reload;
        };
        if(Phase==0){
            Arm(3,LightningTower,1,.20);
            for(int I=0;I<3;++I){
                Soldier(I==1?0:2,1360.-90.*I,0);
                Soldier(I==2?0:2,1115.-90.*I,1);
            }
        }else if(Phase==1){
            Arm(4,BladeTower,1,.20);
            for(int I=0;I<12;++I)Soldier(I%3==2?0:2,3275.-103.*I);
        }else{
            Arm(4,BladeTower,2,.16);Arm(6,LightningTower,2,.39);
            Soldier(2,3230.);Soldier(0,3110.);Soldier(3,2890.);
            for(int I=0;I<9;++I)Soldier(I%3==1?0:2,2670.-99.*I);
        }
        B.Shake=0;B.FX.Reset();B.Words.Reset();B.Sounds.Reset();B.TipEnd=-1;
    }
    if(Phase==0&&Local==58){
        for(int I=0;I<6;++I)Soldier(I%2?0:2,880.-I*105.);
        for(int I=0;I<4;++I)Soldier(I%3?0:2,630.-I*101.,1);
    }
    if(Local==5||Local==19||Local==32||Local==52||Local==124||Local==176||Local==238||Local==279)
        Capture(TEXT("take")+N(Phase)+TEXT("_")+N(Local));
    if(Local==19&&Phase==0){
        bool Crossed=false;
        for(const auto& Link:B.Lightning)if(Link.Hop&&FMath::Abs(Link.A.Y-Link.B.Y)>240.)Crossed=true;
        FailedCheck|=!Crossed||B.Lightning.Num()!=ChainLimit;
        UE_LOG(LogTemp,Display,TEXT("PINE_CHAIN links=%d across=%d"),B.Lightning.Num(),int(Crossed));
    }
    if(Local==299){
        FailedCheck|=B.Leaked>0||B.DamageBy[MeteorSource]!=0.||(Phase!=1&&!B.DamageBy[LightningTower])||
            (Phase!=0&&!B.DamageBy[BladeTower]);
        UE_LOG(LogTemp,Display,TEXT("PINE_SHOWCASE phase=%d failed=%d %s"),Phase,int(FailedCheck),*B.Audit());
    }
}
