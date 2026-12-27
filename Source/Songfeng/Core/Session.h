#pragma once
#include "Battle/Debrief.h"
#include "Async/Future.h"
#include "Audio/Mixer.h"
#include "Songfeng.h"

enum class EViewPage {Title,Chapters,Board,Break,Guide,Settings,Report,Review,Confirm,Error};
enum class EPrompt {NewGame,Retreat,Retry,Exit,Chapters};
struct FPassSession
{
    Pine::Pass Game;
    Pine::Rules Atlas[Pine::ChapterCount];
    void SelectChapter(APassTable& Table,int Index);
    // The selector is read-only until the player enters a map. Esc restores
    // the previous home scene even after switching between both campaigns.
    int HomeChapter=0;
    struct FChapterStatus {
        int Round=-1,Coins=0,Lives=0;
    } Status[Pine::ChapterCount];
    void ShowChapters(APassTable& Table,int Index);
    void PreviewChapter(APassTable& Table,int Index);
    void DrawChapters(Pine::Pen& D,const APassTable& Table)const;
    EViewPage Page=EViewPage::Title,ReturnTo=EViewPage::Title,BeforeQuestion=EViewPage::Title;
    EPrompt Prompt=EPrompt::NewGame;
    Pine::Plan Saved;
    Pine::Advice Lesson;
    TFuture<Pine::Advice> Analysis;
    TUniquePtr<Pine::Pass> ReviewField;
    int ReviewSite=-1;
    bool ReviewingStart=false;
    void BeginReview();
    void SeeField(bool AtStart);
    void FieldControls(APassTable& Table);
    void DrawFieldReview(Pine::Pen& D)const;
    void DrawRetryHint(Pine::Pen& D)const;
    int RetrySite=-1,RetryButton=-1;
    double RetryUntil=-1;
    TArray<Pine::Zone> Zones;
    Pine::Controls Ctrl;
    Pine::P PressPoint{0,0},PanPoint{0,0};
    int PressedId=-99,HoverId=-1,BookIndex=0,ReaderTower=0;
    double HoverSince=0;
    bool Panning=false,TestMouseUp=false;
    int ViewportMode=-1,NavId=-1;
    Pine::P NavMouse{-999,-999};
    void MenuNavigation(APassTable& Table);
    void ResetPointer();
    Pine::Layer Dynamic;
    int Test=-1,Phase=0,FrameNumber=0,Policy=1,Subtest=0;
    int FilmFrame=0,CheckpointWave=0;
    double Time=0,PageAge=0,TestTime=0,NextAction=0,FinishAt=-5;
    double WaitTo=0,SaveAlert=-5,LastImpact=-5,VerifyNumber=0,OpenedAt=0;
    int LastState=-1,LastTaken=-1;
    bool Running=false,Frozen=false,NewBest=false,HasSave=false,Settled=false;
    bool Shots=false,Film=false,Recording=false,Waiting=false,Prepared=false;
    bool FailedCheck=false,ArtRefresh=true,TitleDirty=true,RecordedChoice=false;
    bool RecordTest=false,WasActive=true,AutoPause=false;
    Pine::P TestPointer{558,495},DemoFrom{0,0},DemoTo{0,0};
    bool CampaignTest()const{return Test>=19&&Test<=25;}
    void CheckCampaign(APassTable& Table);
    bool FieldTest()const{return Test>=16&&Test<=18;}
    bool TestInput()const{return Test==3||Test==12||Test==13||Test==14||Test==15||FieldTest()||Test==19||Test==24||Test==28;}
    void Walkthrough(APassTable& Table);
    void CursorDemo(Pine::Pen& D)const;
    double Zoom=1,TargetZoom=1;
    Pine::P ViewOffset{0,0},DesiredOffset{0,0};
    void View(double Dt);
    void ResetCamera();
    Pine::Sound::EnginePtr Audio;
    bool CaptureAudio=false,VolumeDirty=false,AssetsReady=false;
    int Slide=-1;
    double AudioFraction=0;
    TArray<int16> Samples;
    TArray<int16> SoundPrint;
    void OpenAudio(APassTable& Table);
    void CloseAudio(APassTable& Table);
    void MixFrame(APassTable& Table,double Delta);
    void CheckSound(APassTable& Table);
    void CheckField(APassTable& Table);
    bool VolumeInput(APassTable& Table);
    Pine::Sound::Scene SoundScene(const UPassProfile& User)const;
    TArray<int32> Verification;
    TSet<FString> Captured;
    static void EditorView(APassTable& Table);
    void Setup(APassTable& Table);
    bool SkipSave()const{return Test>=0&&!RecordTest;}
    void Load(APassTable& Table);
    void Save(APassTable& Table);
    void ApplyPicture(APassTable& Table);
    static const TCHAR* PictureLabel(int32 Index){
        return Index==2?TEXT("精细"):Index==1?TEXT("均衡"):TEXT("流畅");
    }
    void Commit(APassTable& Table);
    void Change(EViewPage Target);
    void Ask(EPrompt What);
    void Start(APassTable& Table,bool Resume);
    void Home(APassTable& Table);
    void Retry(APassTable& Table,int Inspect=-1);
    void Command(APassTable& Table);
    void ReadControls(APassTable& Table);
    void Frame(APassTable& Table,double Dt);
    void Render(APassTable& Table);
    void Paint(APassTable& Table,UCanvas* Canvas);
    void Title(Pine::Pen& D,const UPassProfile& Profile);
    void Pause(Pine::Pen& D,const UPassProfile& Profile);
    void Manual(Pine::Pen& D);
    void Preferences(Pine::Pen& D,const UPassProfile& Profile);
    void Report(Pine::Pen& D,const UPassProfile& Profile);
    void Confirm(Pine::Pen& D);
    void Capture(const FString& Name,bool Once=true);
    void Trial(APassTable& Table,double Dt);
    void CheckInput(APassTable& Table);
    void CheckInterface(APassTable& Table);
    void CheckLevels(APassTable& Table);
    void CheckFall();
    void PictureTest(APassTable& Table);
    double ProbeStamp=0;
    TArray<double> ProbeTimes;
    void MarchCamera(Pine::Camera& Cam)const;
    void CheckMarch();
    void CheckWorkshop(APassTable& Table);
    void CheckLoadout(APassTable& Table);
    void CheckShowcase(APassTable& Table);
    void ShowcaseCamera(Pine::Camera& Cam)const;
    void FallCamera(Pine::Camera& Cam)const;
    void FallCaption(Pine::Pen& D)const;
    void Finish(bool OK);
    void Record();
    void StoreFilm();
};
