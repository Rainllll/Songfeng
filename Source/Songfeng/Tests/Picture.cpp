#include "Core/Session.h"
#include "HAL/PlatformTime.h"
using namespace Pine;

// Repeatable cameras with the normal board, HUD, actors and lights.
// Test 10 saves six fixed views. Test 11 times real frames without screenshots.
void FPassSession::PictureTest(APassTable& Table)
{
    const bool Timing=Test==11;
    constexpr int Warm=180,Span=720;
    const int Frame=FrameNumber-1;
    if((!Timing&&Frame>=360)||(Timing&&Frame>=2*(Warm+Span))){
        Finish(!FailedCheck);return;
    }
    const int Scene=Timing?2+Frame/(Warm+Span):Frame/60;
    const int Local=Timing?Frame%(Warm+Span):Frame%60;
    if(Local==0){
        Phase=Scene;
        ResetCamera();
        if(Scene==1)Start(Table,false);
        if(Scene>=2){
            Change(EViewPage::Board);
            Game.Init(true);
            Game.Preview=false;Game.Fighting=true;
            Game.Round=4;Game.Spawned=Game.Army.Num();Game.Next=500;
            if(Scene==3){
                Zoom=TargetZoom=2.08;
                ViewOffset=DesiredOffset=P(-833,-65);
            }else if(Scene==4){
                Zoom=TargetZoom=2.02;
                ViewOffset=DesiredOffset=P(836,213);
            }else if(Scene==5){
                Zoom=TargetZoom=2.08;
                ViewOffset=DesiredOffset=P(-160,255);
            }
        }
        ProbeTimes.Reset();
    }
    if(!Timing){
        static const TCHAR* Names[]={TEXT("title"),TEXT("start"),TEXT("field"),TEXT("brook"),TEXT("gate"),TEXT("towers")};
        if(Local==48)Capture(Names[Scene]);
        return;
    }
    const double Now=FPlatformTime::Seconds();
    if(Local>=Warm)ProbeTimes.Add((Now-ProbeStamp)*1000.);
    ProbeStamp=Now;
    if(Local==Warm+Span-1){
        int SX=0,SY=0;Table.PC->GetViewportSize(SX,SY);
        ProbeTimes.Sort();
        double Sum=0;
        for(const double Ms:ProbeTimes)Sum+=Ms;
        const double Mean=Sum/Span;
        UE_LOG(LogTemp,Display,TEXT("PINE_VISUAL scene=%d size=%dx%d samples=%d mean_ms=%.3f p50=%.3f p95=%.3f p99=%.3f fps=%.1f"),
            Scene,SX,SY,ProbeTimes.Num(),Mean,ProbeTimes[Span/2],ProbeTimes[Span*95/100],ProbeTimes[Span*99/100],1000./Mean);
        FailedCheck|=ProbeTimes.Num()!=Span||Game.Army.Num()!=18||!FMath::IsFinite(Mean)||Mean<=0||SX<=0||SY<=0;
    }
}
