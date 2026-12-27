#include "Core/Session.h"
#include "InputKeyEventArgs.h"
using namespace Pine;

// Only enqueue input on the player controller belonging to this test process.
void FPassSession::CheckInput(APassTable& Table)
{
    if(TestTime<1.01||TestTime<NextAction)return;
    NextAction=TestTime+.19;
    bool Passed=true,Done=false;
    auto Key=[&](const FKey& K,bool Down=true){
        if(K==EKeys::LeftMouseButton&&Down)TestMouseUp=true;
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Click=[&](int Id){
        for(auto& Spot:Zones)if(Spot.Id==Id){
            TestPointer=Spot.Bounds.Center();Key(EKeys::LeftMouseButton);return;
        }
        Passed=false;
    };
    auto World=[&](P Pt){
        P Pixel;int X=0,Y=0;
        Table.PC->GetViewportSize(X,Y);
        if(!Table.PC->ProjectWorldLocationToScreen(At(Pt),Pixel,true)||X<=0||Y<=0){Passed=false;return;}
        TestPointer=Pixel/FMath::Min(X/1600.,Y/900.);
        Key(EKeys::LeftMouseButton);
    };
    auto& B=Game;
    const auto& Mouse=EKeys::LeftMouseButton;
    switch(Phase){
    case 0: Click(101);break;
    case 1: Passed=Page==EViewPage::Guide;Key(Mouse,false);break;
    case 2: Click(110);break;
    case 3: Passed=Page==EViewPage::Title;Key(Mouse,false);break;
    case 4: Click(112);break;
    case 5: Passed=Page==EViewPage::Board;Key(Mouse,false);break;
    case 6: Click(21);break;
    case 7: Passed=B.Shop==1;Key(Mouse,false);break;
    case 8: World(B.Sites[2]);break;
    case 9: Passed=B.Towers[2].Kind==1;Key(Mouse,false);break;
    case 10: Click(42);break;
    case 11: Passed=B.Selected==2;Key(Mouse,false);break;
    case 12: Click(23);break;
    case 13: Passed=B.Towers[2].Rank==2;Key(Mouse,false);break;
    case 14: Capture(TEXT("tower"));Click(Action::Target+First);break;
    case 15: Passed=B.Towers[2].Focus==First;Key(Mouse,false);Key(EKeys::X);break;
    case 16: Passed=B.Coins==B.Budget;Key(EKeys::X,false);Key(EKeys::Z);break;
    case 17: Passed=B.Towers[2].Rank==2&&B.Selected<0;Key(EKeys::Z,false);Click(25);break;
    case 18: Passed=B.Fighting;Key(Mouse,false);Key(EKeys::G);break;
    case 19: Passed=B.Fast;Key(EKeys::G,false);Key(EKeys::SpaceBar);break;
    case 20: Passed=B.Hold;VerifyNumber=B.Elapsed;Key(EKeys::SpaceBar,false);break;
    case 21: Passed=VerifyNumber==B.Elapsed;Click(26);break;
    case 22: Passed=B.Casting;Key(Mouse,false);break;
    case 23: World(P(244,687));break;
    case 24: Passed=B.Casting&&B.CD==0;Key(Mouse,false);break;
    case 25: if(B.Army.Num())World(B.Army[0].Pos);else Passed=false;break;
    case 26: Passed=!B.Casting&&B.Casts==1&&B.CD>0;Key(Mouse,false);break;
    case 27: Click(102);break;
    case 28: Passed=Page==EViewPage::Break;Key(Mouse,false);break;
    case 29: Capture(TEXT("pause"));Click(105);break;
    case 30: Passed=!Table.Records->Shake;Key(Mouse,false);Key(EKeys::H);break;
    case 31: Passed=Page==EViewPage::Guide;Key(EKeys::H,false);Key(EKeys::Escape);break;
    case 32: Passed=Page==EViewPage::Break;Key(EKeys::Escape,false);Click(110);break;
    case 33: Passed=Page==EViewPage::Board;Key(Mouse,false);Key(EKeys::R);break;
    case 34: Passed=Page==EViewPage::Confirm;Key(EKeys::R,false);break;
    case 35: Capture(TEXT("confirm"));Click(116);break;
    case 36: Passed=Page==EViewPage::Board&&!B.Fighting&&B.Towers[2].Rank==2&&B.Casts==0&&B.CD==0;Key(Mouse,false);break;
    case 37: Click(42);break;
    case 38: Passed=B.Selected==2;Key(Mouse,false);break;
    case 39: Click(24);break;
    case 40: Passed=B.Coins==B.Budget;Key(Mouse,false);Key(EKeys::One);break;
    case 41: Passed=B.Shop==0;Key(EKeys::One,false);Click(47);break;
    case 42: Passed=B.Towers[7].Kind==0;Key(Mouse,false);break;
    case 43: Click(47);break;
    case 44: Passed=B.Selected==7;Key(Mouse,false);Key(EKeys::U);break;
    case 45: Passed=B.Towers[7].Rank==2;Key(EKeys::U,false);Click(30);break;
    case 46: Passed=B.Towers[7].Is(0,2);Key(Mouse,false);Key(EKeys::Escape);break;
    case 47: Passed=B.Selected<0&&Page==EViewPage::Board;Key(EKeys::Escape,false);Key(EKeys::P);break;
    case 48: Passed=Page==EViewPage::Break;Key(EKeys::P,false);Click(111);break;
    case 49: Passed=Page==EViewPage::Title&&HasSave;Key(Mouse,false);break;
    case 50: Click(112);break;
    case 51: Passed=Page==EViewPage::Board&&B.Towers[7].Is(0,2);Key(Mouse,false);break;
    case 52: TestPointer=P(740,427);Key(EKeys::MouseScrollUp);break;
    case 53: Passed=Zoom>1.1;Key(EKeys::MouseScrollUp,false);Key(EKeys::D);break;
    case 54: Passed=ViewOffset.X>15;Key(EKeys::D,false);Capture(TEXT("zoom"));break;
    case 55: Click(106);break;
    case 56: Key(Mouse,false);break;
    case 57: Passed=Zoom<1.005&&ViewOffset.Size()<2.;Click(107);break;
    case 58: Passed=B.Compare;Key(Mouse,false);Capture(TEXT("compare"));break;
    case 59: Key(EKeys::Tab);break;
    case 60: Passed=!B.Compare;Key(EKeys::Tab,false);Key(EKeys::SpaceBar);break;
    case 61: Passed=B.Fighting;Key(EKeys::SpaceBar,false);Key(EKeys::LeftShift);break;
    case 62: Passed=B.Sprint&&B.TimeRate()==4.;Key(EKeys::LeftShift,false);break;
    case 63: Passed=!B.Sprint;Key(EKeys::E);break;
    case 64: Passed=B.Casting&&B.TimeRate()<1.;Key(EKeys::E,false);Key(EKeys::RightMouseButton);break;
    case 65: Passed=!B.Casting&&B.CD==0;Key(EKeys::RightMouseButton,false);Key(EKeys::P);break;
    case 66: Passed=Page==EViewPage::Break&&Table.Records->Picture==2;Key(EKeys::P,false);Click(119);break;
    case 67: Passed=Table.Records->Picture==0;Key(Mouse,false);Capture(TEXT("quality_low"));break;
    case 68: Key(EKeys::V);break;
    case 69: Passed=Table.Records->Picture==1;Key(EKeys::V,false);Capture(TEXT("quality_mid"));break;
    case 70: Click(119);break;
    case 71: Passed=Table.Records->Picture==2;Key(Mouse,false);Capture(TEXT("quality_high"));break;
    case 72: Click(110);break;
    case 73: Passed=B.Fighting&&Page==EViewPage::Board;Key(Mouse,false);Done=true;break;
    default: Passed=false;break;
    }
    if(!Passed||Done){Finish(Passed);return;}
    Phase++;
}
