#include "Core/Session.h"
#include "Tests/Strategies.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
using namespace Pine;
namespace
{
    FString ReelFolder(){return FPaths::ProjectSavedDir()/TEXT("Screenshots/Reel");}
}
void FPassSession::Capture(const FString& Name,bool Once)
{
    if(Once && Captured.Contains(Name))return;
    Captured.Add(Name);
    UE_LOG(LogTemp,Display,TEXT("PINE_FRAME f=%d tag=%s wave=%d elapsed=%.2f lives=%d"),FrameNumber,*Name,Game.CurrentWave()+1,Game.Elapsed,Game.Lives);
    if(!Shots||Film)return;
    const FString Dir=FPaths::ProjectSavedDir()/TEXT("Screenshots/Songfeng");
    IFileManager::Get().MakeDirectory(*Dir,true);
    FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("g%d_%s.png"),Test,*Name),false,false);
}
void FPassSession::Record()
{
    struct Cut {int Start,Count;};
    // Fixed-step editorial cuts apply only to the built-in demonstration.
    static constexpr Cut Edits[]={{24,200},{655,87},{1104,101},{1432,90},{2120,120},{2658,152},{2948,150}};
    Recording=Test==0&&FrameNumber>=18&&FrameNumber<78;
    if(Test==13)Recording=FrameNumber>=21&&FrameNumber<921;
    if(Test==14)Recording=FrameNumber>=21&&FrameNumber<381;
    if(Test==9)Recording=FrameNumber>=21 && FrameNumber<471;
    if(Test==27||Test==29)Recording=FrameNumber>=21&&FrameNumber<921;
    if(Test==1&&Phase<0)Recording=FrameNumber>=21&&FrameNumber<201;
    else if(Test==1)for(auto Cut0:Edits)if(FrameNumber>=Cut0.Start&&FrameNumber<Cut0.Start+Cut0.Count)Recording=true;
    if(!Recording)return;
    if(!FilmFrame){
        IFileManager::Get().MakeDirectory(*ReelFolder(),true);
        Samples.Reserve(48*Sound::Rate*2);
    }
    const FString Path=FString::Printf(TEXT("Frame%05d.png"),FilmFrame++);
    FScreenshotRequest::RequestScreenshot(ReelFolder()/Path,false,false);
}
void FPassSession::StoreFilm()
{
    const int Count=Samples.Num();
    if(Count<=0)return;
    const TArrayView<const uint8> PCM(reinterpret_cast<const uint8*>(Samples.GetData()),Count*2);
    bool Success0=FFileHelper::SaveArrayToFile(PCM,*(ReelFolder()/TEXT("sound.pcm")));
    UE_LOG(LogTemp,Display,TEXT("PINE_FILM frames=%d pcm=%d"),FilmFrame,int(Success0));
}
void FPassSession::Finish(bool OK)
{
    UE_LOG(LogTemp,Display,TEXT("PINE_TEST %d %s phase=%d time=%.2fs %s"),Test,OK?TEXT("PASS"):TEXT("FAIL"),Phase,TestTime,*Game.Audit());
    if(Test==1&&!ProbeTimes.IsEmpty()){
        ProbeTimes.Sort();
        double Sum=0.;
        for(const double Value:ProbeTimes)Sum+=Value;
        const int Count=ProbeTimes.Num();
        UE_LOG(LogTemp,Display,TEXT("PINE_LIVE combat_frames=%d mean_ms=%.3f p50=%.3f p95=%.3f p99=%.3f"),
            Count,Sum/Count,ProbeTimes[Count/2],ProbeTimes[Count*95/100],ProbeTimes[Count*99/100]);
    }
    if(Film)StoreFilm();
    Capture(OK?TEXT("pass"):TEXT("fail"));Waiting=true;WaitTo=TestTime;
}
void FPassSession::Trial(APassTable& Table,double Dt)
{
    ++FrameNumber;TestTime+=Dt;
    if(Waiting){
        if(TestTime>WaitTo+.46)Table.ExitLab();
        return;
    }
    if(Test==1&&!Film&&!Shots){
        const double Now=FPlatformTime::Seconds();
        if(Game.Fighting&&!Game.Hold&&Page==EViewPage::Board&&ProbeStamp>0.)ProbeTimes.Add((Now-ProbeStamp)*1000.);
        ProbeStamp=Now;
    }
    if(TestTime>230){Finish(false);return;}
    // Optional six-second opening for a continuous, in-game stereo mix.
    // The combat cut list starts at frame 1 just as it does without the intro.
    if(Test==1&&Film&&Phase<0){
        Record();
        if(FrameNumber==94)Ctrl.Button=Action::Campaign;
        if(FrameNumber==201){
            if(Page!=EViewPage::Chapters||FilmFrame!=180){Finish(false);return;}
            FrameNumber=1;TestTime=Dt;Phase=0;
            Ctrl.Button=112;
        }
        return;
    }
    if(Test==8){Finish(Tests::Benchmark(Atlas[0]));return;}
    if(Test==26){
        if(FrameNumber==1&&Policy==2)Game.Init(false);
        if(FrameNumber==45)Capture(TEXT("landscape"));
        if(FrameNumber==54)Finish(Page==EViewPage::Title&&Captured.Contains(TEXT("landscape")));
        return;
    }
    if(Test==9){CheckFall();return;}
    if(Test==27){CheckMarch();return;}
    if(Test==28){CheckWorkshop(Table);return;}
    if(Test==29){CheckShowcase(Table);return;}
    if(Test==30||Test==31){CheckLoadout(Table);return;}
    if(Test==10||Test==11){PictureTest(Table);return;}
    if(Test==3){CheckInput(Table);return;}
    if(Test==12){CheckInterface(Table);return;}
    if(Test==13){Walkthrough(Table);return;}
    if(Test==14){CheckLevels(Table);return;}
    if(Test==15){CheckSound(Table);return;}
    if(FieldTest()){CheckField(Table);return;}
    if(CampaignTest()){CheckCampaign(Table);return;}
    if(Test==0){
        if(Film){
            Record();
            if(FrameNumber>=78)Finish(Page==EViewPage::Title&&FilmFrame==60);
            return;
        }
        if(Phase==0&&TestTime>1.1){Capture(TEXT("title"));Phase++;}
        else if(Phase==1&&TestTime>1.6){Ctrl.Press(EKeys::H);Phase++;}
        else if(Phase==2&&TestTime>2.1){Capture(TEXT("guide"));FailedCheck=Page!=EViewPage::Guide;Phase++;}
        else if(Phase==3&&TestTime>2.4){Ctrl.Press(EKeys::Escape);Phase++;}
        else if(Phase==4&&TestTime>2.9)Finish(!FailedCheck&&Page==EViewPage::Title);
        return;
    }
    if(Test==7){
        if(Phase==0&&TestTime>.9){
            int Expected=-1;
            if(FParse::Value(FCommandLine::Get(),TEXT("SFCheckQuality="),Expected)&&Expected!=Table.Records->Picture){Finish(false);return;}
            if(!HasSave||Saved.Round!=1||Saved.Kills<=0||Saved.Towers[2].Kind!=1||!RecordTest){Finish(false);return;}
            Capture(TEXT("resume"));Verification=Saved.Encode(Game);Phase++;
        }else if(Phase==1&&TestTime>1.3){Ctrl.Press(EKeys::Enter);Phase++;}
        else if(Phase==2&&TestTime>1.7)Finish(Page==EViewPage::Board&&!Game.Fighting&&Game.Encode(Game)==Verification);
        return;
    }
    if(Film)Record();
    if(TestTime<.81)return;
    if(Test==1&&Shots&&!Film)for(const auto& Fall:Game.Fallen){
        if(Fall.Age>=Fall.Land&&Fall.Age<Fall.Fade)Capture(TEXT("land")+N(Fall.Body.Kind));
    }
    if(Phase==0){
        Capture(TEXT("start"));Phase++;NextAction=TestTime+.57;
        return;
    }
    if(Game.End!=Playing){
        if(Page!=EViewPage::Report)return;
        if(!Game.Fallen.IsEmpty()){Finish(false);return;}
        if(PageAge>.70)Capture(TEXT("report"));
        if(PageAge<1.73)return;
        // Let the final report finish its scheduled frames even on a fast win.
        if(Test==1&&Film&&Game.End==Victory&&FrameNumber<3098)return;
        if(Test==2&&Game.End==Defeat){
            Verification=Game.Opening.Encode(Game);Ctrl.Press(EKeys::Enter);Phase=9;return;
        }
        const int ExpectedFrames=FParse::Param(FCommandLine::Get(),TEXT("SFIntro"))?1080:900;
        Finish(Game.End==Victory&&Game.Round==WaveCount&&Game.Kills>0&&Table.Records->WinsFor(Game.Chapter)>0&&!HasSave&&Test==1&&(!Film||FilmFrame==ExpectedFrames));
        return;
    }
    if(Test==2&&Phase==9){
        if(Game.T-Game.LastStart>0&&PageAge>.36)Finish(Page==EViewPage::Board&&!Game.Fighting&&Game.Encode(Game)==Verification);
        return;
    }
    if(Test==6&&Game.Round==1){
        if(Game.T>Game.AfterWave+.84)
            Finish(HasSave&&Saved.Round==1&&Saved.Kills==Game.Kills&&SaveAlert<Time&&RecordTest);
        return;
    }
    if(Test==4){
        if(TestTime<1.85){if(!Game.Armed)Ctrl.Press(EKeys::One);Ctrl.World=Game.Sites[2];if(TestTime>1.65)Capture(TEXT("range"));return;}
        if(TestTime<NextAction)return;
        NextAction=TestTime+.6;
        if(Phase==1){if(!Game.Armed){Ctrl.Press(EKeys::One);return;}Ctrl.ClickAt(Game.Sites[2]);}
        if(Phase==2)Ctrl.ClickAt(Game.Sites[2]);
        if(Phase==3&&!Captured.Contains(TEXT("level1"))){Capture(TEXT("level1"));return;}
        if(Phase==3)Ctrl.Press(EKeys::U);
        if(Phase==4)Capture(TEXT("branch"));
        if(Phase==5)Ctrl.Press(EKeys::I);
        if(Phase==6)Capture(TEXT("special"));
        if(Phase==7){Finish(Game.Towers[2].Is(0,2)&&Game.Coins==Game.Budget-224);return;}
        Phase++;return;
    }
    if(Test!=1&&Test!=2&&Test!=6){Finish(false);return;}
    if(Test==1&&Phase==1&&!Game.Fighting&&Game.Round==0&&TestTime<1.3&&TestTime>.96&&!Game.Compare){
        Ctrl.Press(EKeys::Tab);return;
    }
    if(Test==1&&Game.Compare&&TestTime>1.3){
        if(TestTime>1.48)Capture(TEXT("compare"));
        if(TestTime>1.99)Ctrl.Press(EKeys::Tab);
        return;
    }
    if(TestTime<NextAction&&!Game.Fighting)return;
    if(!Game.Fast){Ctrl.Press(EKeys::G);return;}
    if(!Game.Fighting){
        if(Game.T-Game.AfterWave<2.05){
            if(Game.T-Game.AfterWave>.55)Capture(TEXT("prepare")+N(Game.Round+1));
            return;
        }
        int Play=Test==2?-1:Policy;
        if(Tests::Decision(Game,Play,Ctrl)){
            if(Ctrl.ClickMap()&&Subtest==0){
                TestPointer=Ctrl.World;Ctrl=Controls();Ctrl.Simulated=true;Ctrl.World=TestPointer;Subtest=1;
                return;
            }
            if(Ctrl.ClickMap()&&Subtest>0){
                Ctrl.World=TestPointer;
                if(Subtest<11){
                    if(Subtest==9)Capture(TEXT("coverage"));
                    Subtest++;Ctrl.Left=false;return;
                }
                Subtest=0;
            }
            if(Game.Selected>=0&&Game.Towers[Game.Selected].Rank==2&&!Captured.Contains(TEXT("choice"))){
                Capture(TEXT("choice"));NextAction=TestTime+1.6;Ctrl=Controls();Ctrl.Simulated=true;return;
            }
            if(Ctrl.Tap(EKeys::SpaceBar))Capture(TEXT("defense")+N(Game.Round+1));
            NextAction=TestTime+.47;
        }
        return;
    }
    if(Game.Round==0&&Game.Elapsed>5.6)Capture(TEXT("march"));
    if(Game.Round==2&&Game.Elapsed>8.7)Capture(TEXT("armour"));
    if(Game.Round==3&&Game.Elapsed>12.)Capture(TEXT("rush"));
    if(Game.Round==4){
        if(const auto* A=Game.Boss()){
            if(A->Dist>1090)Capture(TEXT("giant"));
            if(A->Angry&&A->HP/A->MaxHP<.40)Capture(TEXT("rage"));
        }
    }
    if(Test==1&&Game.Round==1&&Game.Elapsed>5.6&&Phase!=6){
        if(Phase==1){Ctrl.Press(EKeys::SpaceBar);Phase=5;NextAction=TestTime+.86;return;}
        if(Phase==5){
            Capture(TEXT("tactics"));
            if(TestTime>NextAction){Ctrl.Press(EKeys::SpaceBar);Phase=6;}
            return;
        }
    }
    if(Game.Casts>0&&Game.CD<Game.SkillDelay-.22&&Game.CD>Game.SkillDelay-.48)Capture(TEXT("meteor"));
    if(Game.Combos>0&&Game.Round>=2&&Game.Army.Num()>=6)Capture(TEXT("shatter"));
    if(Test==1){
        if(Game.Round==4&&Game.Boss()){
            const auto* A=Game.Boss();
            if(A->Dist>630.&&Zoom<1.01&&!RecordedChoice){
                Ctrl.World=P(-473,110);Ctrl.Press(EKeys::MouseScrollUp);RecordedChoice=true;return;
            }
            if(RecordedChoice&&A->Dist>760.&&TargetZoom<1.65){
                Ctrl.World=P(-480,100);Ctrl.Press(EKeys::MouseScrollUp);return;
            }
            if(A->Dist>1240.)Capture(TEXT("duel"));
            if(A->Dist>1660.&&A->Dist<1750.)Capture(TEXT("turn"));
        }
        if(Game.Casting&&Game.Casts==0){
            if(LastImpact<0)LastImpact=TestTime;
            if(TestTime-LastImpact<.69&&Game.Army.Num()>=1){
                Ctrl.World=Game.Army[Game.Army.Num()/2].Pos;
                if(TestTime-LastImpact>.3)Capture(TEXT("target"));
                return;
            }
        }
    }
    Tests::Decision(Game,Test==2?-1:Policy,Ctrl);
}
