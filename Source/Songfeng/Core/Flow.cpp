#include "Core/Session.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
using namespace Pine;

void FPassSession::Save(APassTable& Table)
{
    if(SkipSave())return;
    if(!Table.SaveRecords())SaveAlert=Time+4.;
}
void FPassSession::Commit(APassTable& Table)
{
    if(!Game.Store||Game.Preview)return;
    Game.Store=false;
    auto& User=*Table.Records;
    User.LastChapter=Game.Chapter;
    if(Game.End==Victory){
        HasSave=false;
        NewBest=Game.Score()>User.BestFor(Game.Chapter);
        User.Won(Game.Chapter,Game.Score(),Game.Rating());
    }else{
        Saved=Game.Fighting||Game.End==Defeat?Game.Opening:static_cast<const Plan&>(Game);
        User.PlanFor(Game.Chapter)=Saved.Encode(Game);
        HasSave=true;
    }
    Save(Table);
}
void FPassSession::ResetPointer()
{
    PressedId=-99;HoverId=NavId=-1;HoverSince=Time;Panning=false;
}
void FPassSession::Change(EViewPage Target)
{
    ResetPointer();
    if(Page==EViewPage::Review&&Target!=EViewPage::Review){
        ReviewField.Reset();Game.Dirty=true;
    }
    Page=Target;PageAge=0;Zones.Reset();Frozen=false;AutoPause=false;
    Game.ArmSell=Game.ConfirmStart=-5;
    if(Target!=EViewPage::Board){Game.Hover=-1;Game.TipEnd=-1;}
}
void FPassSession::Ask(EPrompt What)
{
    Prompt=What;BeforeQuestion=Page;Change(EViewPage::Confirm);
}
void FPassSession::Start(APassTable& Table,bool Resume)
{
    Analysis.Reset();Lesson={};RetrySite=-1;
    ResetCamera();Game.Init();
    if(Resume&&HasSave)Game.ResetBoard(Saved);
    Game.Store=true;NewBest=false;Settled=false;FinishAt=-1;
    Game.Best=Table.Records->BestFor(Game.Chapter);OpenedAt=Time;
    Game.Cue(Place);Change(EViewPage::Board);Commit(Table);
}
void FPassSession::Home(APassTable& Table)
{
    Commit(Table);
    Analysis.Reset();Lesson={};RetrySite=-1;
    ResetCamera();Game.Init(true);
    Change(EViewPage::Title);
}
void FPassSession::Retry(APassTable& Table,int Inspect)
{
    RetrySite=Game.End==Defeat?Lesson.Site:-1;RetryUntil=Time+7.;RetryButton=-1;
    if(Game.Sites.IsValidIndex(RetrySite)&&Lesson.Useful()){
        switch(Lesson.Action){
        case Adjustment::Target:RetryButton=Action::Target+Lesson.Choice;break;
        case Adjustment::Build:RetryButton=Action::Purchase+Lesson.Choice;break;
        case Adjustment::Raise:
            RetryButton=Game.Opening.Towers[RetrySite].Rank==1?Action::Raise:Lesson.Choice==1?Action::SpecialA:Action::SpecialB;
            break;
        default:break;
        }
    }
    Analysis.Reset();Lesson={};
    ResetCamera();Game.ResetBoard(Game.Opening);
    Settled=false;FinishAt=-1;NewBest=false;
    Change(EViewPage::Board);Commit(Table);
    Game.Exclaim(TEXT("已回到第 ")+N(Game.Round+1)+TEXT(" 波布防    可以全额拆塔"),2.1);
    if(Game.Sites.IsValidIndex(Inspect)){
        Game.SiteClick(Inspect);
        if(Inspect!=RetrySite)RetrySite=-1;
    }
    Game.Cue(Bell);
}
void FPassSession::ReadControls(APassTable& Table)
{
    Ctrl=Controls();
    Ctrl.PC=Table.PC;
    if(Test>=0&&!TestInput()){Ctrl.Simulated=true;return;}
    float X=0,Y=0;
    int SX=0,SY=0;Table.PC->GetViewportSize(SX,SY);
    bool MouseHere=Table.PC->GetMousePosition(X,Y);
    if(TestInput()){
        const double Unit=FMath::Min(SX/1600.,SY/900.);
        X=TestPointer.X*Unit;Y=TestPointer.Y*Unit;MouseHere=true;
    }
    if(MouseHere && SX>0 && SY>0){
        Ctrl.Pointer=P(X,Y)/FMath::Min(SX/1600.,SY/900.);
        V Origin,Direction;
        if(Table.PC->DeprojectScreenPositionToWorld(X,Y,Origin,Direction) && Direction.Z<-.01)
            Ctrl.World=Flat(Origin+Direction*(-Origin.Z/Direction.Z));
    }
    const bool Pressed=Ctrl.Tap(EKeys::LeftMouseButton);
    Ctrl.Right=Ctrl.Tap(EKeys::RightMouseButton);
    Ctrl.Held=Ctrl.Down(EKeys::LeftMouseButton);
    Ctrl.Stick=P(Ctrl.Down(EKeys::D)+Ctrl.Down(EKeys::Right)-Ctrl.Down(EKeys::A)-Ctrl.Down(EKeys::Left),
        Ctrl.Down(EKeys::S)+Ctrl.Down(EKeys::Down)-Ctrl.Down(EKeys::W)-Ctrl.Down(EKeys::Up)).GetSafeNormal();
    for(int i=Zones.Num()-1;i>=0;--i){
        if(Zones[i].Has(Ctrl.Pointer)){Ctrl.Over=Zones[i].Id;break;}
    }
    if(HoverId!=Ctrl.Over){HoverId=Ctrl.Over;HoverSince=Time;}
    // A press belongs to its original control. A drag off it never buys a tower
    // or casts a spell on the map behind the toolbar.
    // A button can be pressed in the same frame as the pan button comes up.
    if(Panning&&!Ctrl.Down(EKeys::MiddleMouseButton))Panning=false;
    if(Pressed&&MouseHere&&!Panning){PressPoint=Ctrl.Pointer;PressedId=Ctrl.Over;}
    if(!MouseHere||Ctrl.Right||Panning)PressedId=-99;
    if(Table.PC->WasInputKeyJustReleased(EKeys::LeftMouseButton)){
        const bool TravelOK=Ctrl.Over>0||(Ctrl.Pointer-PressPoint).SizeSquared()<16.*16.;
        if(PressedId==Ctrl.Over&&TravelOK){
            Ctrl.Left=true;Ctrl.Button=Ctrl.Over;
        }
        PressedId=-99;
    }
    if(!Ctrl.Held&&!Pressed)PressedId=-99;
    const bool Targeting=Page==EViewPage::Board&&Game.Casting&&Ctrl.Over<0;
    Table.PC->CurrentMouseCursor=Panning?EMouseCursor::GrabHandClosed:
        Ctrl.Over>0&&Ctrl.Over!=Action::Mastery?EMouseCursor::Hand:Targeting?EMouseCursor::Crosshairs:EMouseCursor::Default;
}

bool FPassSession::VolumeInput(APassTable& Table)
{
    auto& User=*Table.Records;
    auto IsLevel=[](int Id){return Id>=Action::Volume&&Id<Action::Volume+3;};
    auto Apply=[&](int I,int Value){
        int32& Level=User.Level(I);
        Value=FMath::Clamp(Value,0,100);
        if(Level!=Value){Level=Value;VolumeDirty=true;}
    };
    auto Flush=[&](){
        if(VolumeDirty){
            Save(Table);VolumeDirty=false;
            if(!User.Muted)Table.PlayCue(Touch);
        }
    };
    const bool Cancel=Ctrl.Right||Ctrl.Tap(EKeys::Escape);
    if(!Cancel&&Slide<0&&(IsLevel(PressedId)||IsLevel(Ctrl.Button))){
        Slide=(IsLevel(PressedId)?PressedId:Ctrl.Button)-Action::Volume;
        NavId=-1;
    }
    if(Slide>=0){
        if(!Cancel&&Ctrl.Pointer.X>=0){
            for(const auto& Zone:Zones)if(Zone.Id==Action::Volume+Slide){
                const double T=(Ctrl.Pointer.X-Zone.Bounds.X-16.)/(Zone.Bounds.W-32.);
                Apply(Slide,FMath::RoundToInt(T*20.)*5);break;
            }
        }
        if(Cancel||!Ctrl.Held){Slide=-1;Flush();}
        return true;
    }
    if(IsLevel(NavId)&&!Ctrl.Left&&!Ctrl.Held&&!Cancel){
        const int I=NavId-Action::Volume;
        const int Steps=int(Ctrl.Tap(EKeys::Right))-int(Ctrl.Tap(EKeys::Left));
        if(Steps)Apply(I,User.Level(I)+Steps*5);
        else if(Ctrl.Tap(EKeys::Home))Apply(I,0);
        else if(Ctrl.Tap(EKeys::End))Apply(I,100);
        else return false;
        Flush();return true;
    }
    return false;
}
void FPassSession::Command(APassTable& Table)
{
    if(Page==EViewPage::Settings&&VolumeInput(Table))return;
    MenuNavigation(Table);
    const int Id=Ctrl.Button;
    const bool DefaultAction=Id<0&&Ctrl.Accept();
    const bool Esc=Ctrl.Tap(EKeys::Escape);
    const bool PKey=Ctrl.Tap(EKeys::P);
    const bool Help=Ctrl.Tap(EKeys::H)||Ctrl.Tap(EKeys::F1)||Id==101;
    auto& User=*Table.Records;
    if(Id==Action::Settings&&(Page==EViewPage::Break||Page==EViewPage::Title)){
        ReturnTo=Page;Change(EViewPage::Settings);Table.PlayCue(Touch);return;
    }
    if(Page==EViewPage::Settings){
        if(Esc||Ctrl.Right||Id==110||DefaultAction){Change(ReturnTo);Table.PlayCue(Touch);return;}
        if(Id==Action::Display){
            if(auto* Client=Table.GetWorld()->GetGameViewport())Client->HandleToggleFullscreenCommand();
            ResetPointer();Zones.Reset();Table.PlayCue(Touch);return;
        }
        if(Id>=Action::Quality&&Id<Action::Quality+3){
            User.Picture=Id-Action::Quality;ApplyPicture(Table);Save(Table);Table.PlayCue(Touch);return;
        }
    }
    if(Ctrl.Tap(EKeys::M)||Id==103){
        User.Muted=!User.Muted;Save(Table);Table.PlayCue(Touch);
        if(Page==EViewPage::Board)Game.Exclaim(User.Muted?TEXT("已静音    M 恢复声音"):TEXT("已恢复声音"),1.1);
        return;
    }
    if(Ctrl.Tap(EKeys::N)||Id==104){
        User.Floating=!User.Floating;Save(Table);Table.PlayCue(Touch);return;
    }
    if((Id==119||Ctrl.Tap(EKeys::V))&&(Page==EViewPage::Break||Page==EViewPage::Title||Page==EViewPage::Board||Page==EViewPage::Settings)){
        User.Picture=(User.Picture+1)%3;
        ApplyPicture(Table);Save(Table);Table.PlayCue(Touch);
        if(Page==EViewPage::Board)Game.Exclaim(FString(TEXT("画质已切换为"))+PictureLabel(User.Picture),1.6);
        return;
    }
    if(Id==105){
        User.Shake=!User.Shake;Save(Table);Table.PlayCue(Touch);return;
    }
    if(Page==EViewPage::Review){FieldControls(Table);return;}
    if(Help&&Page!=EViewPage::Guide&&Page!=EViewPage::Confirm&&Page!=EViewPage::Settings){
        BookIndex=0;ReaderTower=Game.Selected>=0?Game.Towers[Game.Selected].Kind:Game.VisibleKind();
        ReturnTo=Page;Change(EViewPage::Guide);Table.PlayCue(Touch);
        if(!User.HelpSeen){User.HelpSeen=true;Save(Table);}
        return;
    }
    switch(Page){
    case EViewPage::Guide:
        if((Id>=Action::BookTab&&Id<Action::BookTab+3)||Ctrl.Tap(EKeys::Left)||Ctrl.Tap(EKeys::Right)){
            BookIndex=Id>=Action::BookTab?Id-Action::BookTab:(BookIndex+(Ctrl.Tap(EKeys::Left)?2:1))%3;
            Zones.Reset();ResetPointer();
            if(Id<0){NavId=Action::BookTab+BookIndex;NavMouse=Ctrl.Pointer;}
            Table.PlayCue(Touch);return;
        }
        if(BookIndex==0&&(Ctrl.Tap(EKeys::Up)||Ctrl.Tap(EKeys::Down)||(Ctrl.Number()>0&&Ctrl.Number()<=TowerCount))){
            ReaderTower=Ctrl.Number()>0?Ctrl.Number()-1:(ReaderTower+(Ctrl.Tap(EKeys::Up)?TowerCount-1:1))%TowerCount;
            NavId=Action::GuideTower+ReaderTower;NavMouse=Ctrl.Pointer;
            Table.PlayCue(Touch);return;
        }
        if(Id>=Action::GuideTower&&Id<Action::GuideTower+TowerCount){ReaderTower=Id-Action::GuideTower;Table.PlayCue(Touch);return;}
        if(Help||Esc||Ctrl.Right||Ctrl.Accept()||Id==110){Change(ReturnTo);Table.PlayCue(Touch);}
        return;
    case EViewPage::Title:{
        const int Pick=Ctrl.Number()-1;
        if(Esc||Id==115||Ctrl.Tap(EKeys::Q)){Ask(EPrompt::Exit);return;}
        if((Pick>=0&&Pick<ChapterCount)||Id==Action::Campaign||(DefaultAction&&!HasSave)){
            ShowChapters(Table,Pick>=0&&Pick<ChapterCount?Pick:Game.Chapter);
            Table.PlayCue(Touch);return;
        }
        if(Id==112||DefaultAction){Start(Table,HasSave);return;}
        if(Ctrl.Tap(EKeys::R)&&HasSave)Ask(EPrompt::NewGame);
        return;
    }
    case EViewPage::Chapters:{
        if(Esc||Ctrl.Right||Id==110){
            PreviewChapter(Table,HomeChapter);
            Change(EViewPage::Title);Table.PlayCue(Touch);return;
        }
        const int Step=int(Ctrl.Tap(EKeys::Right))-int(Ctrl.Tap(EKeys::Left));
        const bool Card=Id>=Action::Chapter&&Id<Action::Chapter+ChapterCount;
        int Pick=Card?Id-Action::Chapter:Ctrl.Number()-1;
        if(Step&&!Ctrl.Left&&!Ctrl.Held)
            Pick=(Game.Chapter+Step+ChapterCount)%ChapterCount;
        if(Pick>=0&&Pick<ChapterCount){
            // A mouse click selects, never starts. Keyboard focus is cleared
            // so the next Enter runs the selected map's primary action.
            NavId=-1;
            PreviewChapter(Table,Pick);Table.PlayCue(Touch);return;
        }
        if(DefaultAction||Id==112){Start(Table,HasSave);return;}
        if((Id==113||Ctrl.Tap(EKeys::R))&&HasSave){Ask(EPrompt::NewGame);return;}
        return;
    }
    case EViewPage::Board:
        if(Game.End!=Playing)return;
        if(Esc&&Game.Cancel(Ctrl.Over)){RetrySite=-1;Table.PlayCue(Touch);return;}
        if(Id==102||Esc||PKey){Change(EViewPage::Break);Table.PlayCue(Touch);return;}
        if(Id==106||Ctrl.Tap(EKeys::F)){
            TargetZoom=1;DesiredOffset=P(0,0);Table.PlayCue(Touch);return;
        }
        if(Ctrl.Tap(EKeys::R)&&Game.Fighting){Ask(EPrompt::Retry);return;}
        {
            const bool FindTower=Ctrl.Tap(EKeys::U)&&Game.Selected<0;
            const bool Open=Game.Selected>=0||Game.SiteMenu>=0;
            Game.Actions(Ctrl);
            if(RetrySite>=0&&(Time>RetryUntil||Game.Fighting||Game.Armed||Game.Compare||Game.PinnedTroop>=0||
                (Game.Selected>=0&&Game.Selected!=RetrySite)||(Game.SiteMenu>=0&&Game.SiteMenu!=RetrySite)||
                (Open&&(Ctrl.Left||Ctrl.Right||Ctrl.Tap(EKeys::U)||Ctrl.Tap(EKeys::I)||Ctrl.Tap(EKeys::T)||Ctrl.Tap(EKeys::X)))||
                Ctrl.Tap(EKeys::Z)||Ctrl.Tap(EKeys::Y)||Ctrl.Number()))RetrySite=-1;
            if(FindTower&&Game.Selected>=0&&Game.Selected!=Game.Hover)ResetCamera();
        }
        return;
    case EViewPage::Break:
        if(Esc||PKey||Ctrl.Right||Id==110||DefaultAction){Change(EViewPage::Board);Table.PlayCue(Touch);return;}
        if(Id==114||Ctrl.Tap(EKeys::R)){if(Game.Fighting)Ask(EPrompt::Retry);else Ask(EPrompt::NewGame);return;}
        if(Id==Action::Campaign){
            if(Game.Fighting)Ask(EPrompt::Chapters);
            else{ShowChapters(Table,Game.Chapter);Table.PlayCue(Touch);}
            return;
        }
        if(Id==111){if(Game.Fighting)Ask(EPrompt::Retreat);else Home(Table);return;}
        if(Id==115||Ctrl.Tap(EKeys::Q)){Ask(EPrompt::Exit);return;}
        return;
    case EViewPage::Confirm:
        if(Esc||Ctrl.Right||Id==110){Change(BeforeQuestion);return;}
        if((Id==116||Ctrl.Tap(EKeys::Enter))&&PageAge>.14){
            if(Prompt==EPrompt::Exit){Commit(Table);Table.ExitLab();}
            else if(Prompt==EPrompt::NewGame)Start(Table,false);
            else if(Prompt==EPrompt::Retry)Retry(Table);
            else if(Prompt==EPrompt::Chapters){ShowChapters(Table,Game.Chapter);Table.PlayCue(Touch);}
            else Home(Table);
        }
        return;
    case EViewPage::Report:
        if(PageAge<.28)return;
        if(Id==Action::Campaign){ShowChapters(Table,Game.Chapter);Table.PlayCue(Touch);return;}
        if(Esc||Id==111){Home(Table);return;}
        if(Id==Action::Review||Ctrl.Tap(EKeys::F)){
            ReviewSite=Game.End==Defeat&&Lesson.Useful()?Lesson.Site:Standout(Game);
            SeeField(Game.End==Defeat&&Lesson.Useful());Table.PlayCue(Touch);return;
        }
        if(Id==113&&Game.End==Victory){Start(Table,false);return;}
        if(DefaultAction||Ctrl.Tap(EKeys::R)||Id==112){
            if(Game.End==Defeat)Retry(Table);
            else if(Game.Chapter+1<ChapterCount&&!Ctrl.Tap(EKeys::R)){
                SelectChapter(Table,Game.Chapter+1);Start(Table,HasSave);
            }else Start(Table,false);
        }
        return;
    default:break;
    }
}

void FPassSession::Frame(APassTable& Table,double Dt)
{
    using namespace Pine;
    if(Test==9||Test==13||Test==14||FieldTest()||CampaignTest()||Test==28||Test==30||Test==31)Dt=1./30.;
    if(Test==10||Test==11||Test==27||Test==29)Dt=1./60.;
    Time+=Dt;PageAge+=Dt;
    ReadControls(Table);
    if(!Prepared){
        if(Ctrl.Accept()||Ctrl.Tap(EKeys::Escape)||Test>=0)Table.ExitLab();
        return;
    }
    if(TestInput()&&TestMouseUp){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton,IE_Released,0.f));
        TestMouseUp=false;
    }
    if(Test>=0)Trial(Table,Dt);
    if(Waiting)return;
    if(Test<0&&FSlateApplication::IsInitialized()){
        bool ActiveNow=FSlateApplication::Get().IsActive();
        if(!ActiveNow){ResetPointer();Ctrl=Controls();}
        if(!ActiveNow&&WasActive&&Game.Fighting&&Page==EViewPage::Board){
            Game.Cancel();Change(EViewPage::Break);AutoPause=true;Ctrl=Controls();
        }
        WasActive=ActiveNow;
    }
    Command(Table);
    if(Page==EViewPage::Board){
        // The preview should show the recommended tower's range until a
        // different card is hovered. Never arm a purchase by doing this.
        if(RetrySite>=0&&Game.SiteMenu==RetrySite&&Game.Inspect<0&&
           RetryButton>=Action::Purchase&&RetryButton<Action::Purchase+TowerCount)
            Game.Inspect=RetryButton-Action::Purchase;
        View(Dt);
    }
    if(Page==EViewPage::Board||Page==EViewPage::Title){
        const bool Fixture=(Test==10||Test==11)&&Phase>=2;
        if(Fixture)Game.Preview=true;
        Game.Update(Dt);
        if(Fixture)Game.Preview=false;
    }
    if(Game.Changed!=Event::None){
        UE_LOG(LogTemp,Display,TEXT("PINE_WAVE %s"),*Game.Audit());
        if(Game.Changed==Event::Won||Game.Changed==Event::Lost){
            Settled=true;FinishAt=Time;BeginReview();
        }
        Game.Changed=Event::None;
    }
    if(Analysis.IsValid()&&Analysis.IsReady())Lesson=Analysis.Consume();
    if(Settled&&Page==EViewPage::Board&&Time-FinishAt>.87&&Game.Fallen.IsEmpty())Change(EViewPage::Report);
    Commit(Table);
    MixFrame(Table,Dt);
    Render(Table);
}

void FPassSession::ResetCamera()
{
    ViewOffset=DesiredOffset=P(0,0);Zoom=TargetZoom=1.;
}
void FPassSession::View(double Dt)
{
    bool Map=Ctrl.Over<0||(Ctrl.Over>=Action::Site&&Ctrl.Over<Action::Site+Game.Sites.Num())||
        (Ctrl.Over>=Action::LevelPin&&Ctrl.Over<Action::LevelPin+Game.Sites.Num());
    if(!Ctrl.Down(EKeys::MiddleMouseButton)||TargetZoom<=1||Ctrl.World.SizeSquared()>2.e7)Panning=false;
    else if(!Panning&&Map&&Ctrl.Tap(EKeys::MiddleMouseButton)){Panning=true;PanPoint=Ctrl.World;}
    if(Panning)DesiredOffset=ViewOffset+(PanPoint-Ctrl.World);
    const int Steps=int(Ctrl.Tap(EKeys::MouseScrollUp))-int(Ctrl.Tap(EKeys::MouseScrollDown));
    constexpr double Angle=5.5*UE_DOUBLE_PI/180.;
    const P X=Ray(Angle),Y(-X.Y,X.X);
    if(Steps&&Map&&!Panning){
        double Before=TargetZoom;
        TargetZoom=FMath::Clamp(TargetZoom+Steps*.22,1.,2.1);
        if(Ctrl.World.SizeSquared()<2.e7){
            P Pointer0=Ctrl.World-P(-10,-117)-ViewOffset;
            DesiredOffset+=Pointer0*(1.-Before/TargetZoom);
        }
    }
    if(TargetZoom>1.){
        DesiredOffset+=(X*Ctrl.Stick.X+Y*Ctrl.Stick.Y)*(Dt*1690./TargetZoom);
        double Available=1.-1./TargetZoom;
        double R=1790.*Available,H=1090.*Available;
        DesiredOffset=X*FMath::Clamp(DesiredOffset|X,-R,R)+Y*FMath::Clamp(DesiredOffset|Y,-H,H);
    }else DesiredOffset=P(0,0);
    double Ease=1.-exp(-15.*Dt);
    Zoom=FMath::Lerp(Zoom,TargetZoom,Ease);
    ViewOffset=FMath::Lerp(ViewOffset,DesiredOffset,Ease);
    if(FMath::Abs(Zoom-TargetZoom)<.0001)Zoom=TargetZoom;
    if((ViewOffset-DesiredOffset).Size()<.05)ViewOffset=DesiredOffset;
    // A wheel is only meaningful while the selected model is visible. Do not
    // leave a detached menu at the edge of a panned view or spend off screen.
    if(Zoom>1.005&&Game.Sites.IsValidIndex(Game.Selected)&&Ctrl.PC){
        int W=0,H=0;P Pixel;
        Ctrl.PC->GetViewportSize(W,H);
        const double Scale=FMath::Min(W/1600.,H/900.);
        if(Scale>0.&&Ctrl.PC->ProjectWorldLocationToScreen(At(Game.Sites[Game.Selected],105),Pixel,true)){
            if(Pixel.X<0||Pixel.X>W||Pixel.Y<72.*Scale||Pixel.Y>H-99.*Scale)Game.Cancel();
        }
    }
}
