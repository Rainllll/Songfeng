#include "Core/Session.h"
#include "InputKeyEventArgs.h"
#include "UI/Symbols.h"
using namespace Pine;

// Local, deterministic input trace for -SFTest=13. The trace only moves the
// pointer and presses keys. Building, combat and resource changes run unmodified.
void FPassSession::Walkthrough(APassTable& Table)
{
    const int F=FrameNumber-21;
    if(F<0){
        int X=0,Y=0;Table.PC->GetViewportSize(X,Y);
        TestPointer=P(X*.42,Y*.69)/FMath::Max(.01,FMath::Min(X/1600.,Y/900.));
        return;
    }
    if(F==900){
        Finish(!FailedCheck&&(!Film||FilmFrame==900)&&Page==EViewPage::Board&&
            Game.Casts==1&&Game.Kills>=3&&Game.Towers[2].Kind==1&&Game.Towers[4].Kind==2&&
            Game.Fast&&!Game.Hold&&Zoom>1.25);
        return;
    }
    if(Film)Record();
    auto Key=[&](const FKey& K,bool Down){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    struct Gesture{int Begin,Arrive,Click,Id;};
    // The range and upgrade hovers are deliberately held for reading.
    constexpr int AimPoint=-2,LookAt=-3;
    static constexpr Gesture Path[]={
        {10,34,45,112}, {60,87,99,Action::Site+2},
        {110,125,-1,Action::Purchase}, {139,151,179,Action::Purchase+1},
        {191,205,215,Action::Site+4}, {226,245,271,Action::Purchase+2},
        {283,303,312,28}, {322,333,342,Action::Redo},
        {352,369,379,Action::Site+2}, {389,404,-1,23},
        {441,456,473,Action::Target+Heavy},
        {486,504,512,25}, {521,533,544,27},
        {556,570,586,25}, {600,617,633,26},
        {644,667,697,AimPoint}, {707,731,746,25},
        {760,786,-1,LookAt}
    };
    if(Phase<int(UE_ARRAY_COUNT(Path))){
        const auto& Step=Path[Phase];
        if(F>=Step.Begin&&F<=Step.Arrive){
            if(F==Step.Begin){
                DemoFrom=TestPointer;
                bool Found=false;
                if(Step.Id==AimPoint||Step.Id==LookAt){
                    P Where=Game.Sites[2]+P(-182,-113);
                    if(Step.Id==AimPoint){
                        int Most=0;
                        for(const Mob& Unit:Game.Army){
                            const int Count=Game.StrikeCount(Unit.Pos);
                            if(Count>Most){Most=Count;Where=Unit.Pos;}
                        }
                        if(Most<2){Finish(false);return;}
                    }
                    P Pixel;int X=0,Y=0;Table.PC->GetViewportSize(X,Y);
                    if(X>0&&Y>0&&Table.PC->ProjectWorldLocationToScreen(At(Where),Pixel,true)){
                        DemoTo=Pixel/FMath::Min(X/1600.,Y/900.);Found=true;
                    }
                }else for(const Zone& Area:Zones)if(Area.Id==Step.Id){
                    DemoTo=Area.Bounds.Center();
                    if(Step.Id==112)DemoTo+=P(88,10);
                    if(Step.Id>=Action::Purchase&&Step.Id<Action::Purchase+TowerCount)DemoTo+=P(36,-37);
                    if(Step.Id>=Action::Target&&Step.Id<Action::Target+ModeCount)DemoTo+=P(6,5);
                    if(Step.Id==25)DemoTo+=P(-46,6);
                    if(Step.Id==26)DemoTo+=P(-55,5);
                    Found=true;break;
                }
                if(!Found){Finish(false);return;}
            }
            const double U=double(F-Step.Begin)/(Step.Arrive-Step.Begin);
            const double Ease=U*U*(3.-2.*U);
            double Arc=FMath::Min(31.,(DemoTo-DemoFrom).Size()*.08);
            TestPointer=DemoFrom+(DemoTo-DemoFrom)*Ease-P(0,Arc*sin(U*UE_DOUBLE_PI));
            if(Step.Click<0&&F==Step.Arrive)++Phase;
        }else if(F==Step.Click){
            if((Step.Id>0&&Ctrl.Over!=Step.Id)||(Step.Id==AimPoint&&(!Game.Casting||!Game.Hold||Game.StrikeCount(Ctrl.World)<2))){
                Finish(false);return;
            }
            Key(EKeys::LeftMouseButton,true);
        }else if(Step.Click>=0&&F==Step.Click+4){
            Key(EKeys::LeftMouseButton,false);++Phase;
        }
    }
    if(F==791||F==801)Key(EKeys::MouseScrollUp,true);
    if(F==793||F==803)Key(EKeys::MouseScrollUp,false);
    if((F==191&&Game.Towers[2].Kind!=1)||(F==283&&Game.Towers[4].Kind!=2)||
       (F==322&&(Game.Towers[4].Kind>=0||Game.Redo.IsEmpty()))||(F==352&&Game.Towers[4].Kind!=2)||
       (F==486&&Game.Towers[2].Focus!=Heavy)||(F==600&&!Game.Hold)||(F==707&&Game.Casts!=1)){
        Finish(false);return;
    }
    if(!Film&&(F==32||F==172||F==259||F==321||F==429||F==470||F==591||F==688||F==712||F==820||F==894))
        Capture(TEXT("step")+N(F));
}
void FPassSession::CursorDemo(Pen& D)const
{
    // Offscreen UE capture omits the OS cursor. This pointer is visible only
    // in this recording mode, at the exact coordinates seen by ReadControls.
    if(FrameNumber<21)return;
    const P O=D.Mouse;
    if(Ctrl.Held){
        D.Ring(O,18.,2.2,Alpha(Paper,.9f));D.Dot(O,17.,Alpha(Warm,.26f),18);
    }
    if(Game.Casting&&!Ctrl.Held){
        Pine::UI::Icon(D,Pine::UI::Glyph::Aim,O,14,Paper);return;
    }
    auto DrawArrow=[&](P Origin,double Size,Col Dye){
        auto Q=[&](double X,double Y){return Origin+P(X,Y)*Size;};
        const P Pivot=Q(7,15);
        D.Polygon({Origin,Q(0,27),Q(6.8,20),Q(12,30),Q(17,27.5),Q(12,17.9),Q(21.5,17.9)},Dye,&Pivot);
    };
    DrawArrow(O-P(1,2),1.14,Ink);DrawArrow(O+P(.8,1.7),.88,Ctrl.Held?Warm:Paper);
}
