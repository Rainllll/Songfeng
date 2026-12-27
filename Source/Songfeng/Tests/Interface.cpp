#include "Core/Session.h"
#include "InputKeyEventArgs.h"
using namespace Pine;

// Exercises real press and release events against the preceding HUD's hit regions.
// All input stays on the controller of the test instance.
void FPassSession::CheckInterface(APassTable& Table)
{
    if(TestTime<.95||TestTime<NextAction)return;
    NextAction=TestTime+.245;
    bool OK=true,Done=false;
    auto Key=[&](const FKey& K,bool Down=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Point=[&](int Id){
        for(int Idx=Zones.Num()-1;Idx>=0;--Idx)if(Zones[Idx].Id==Id){
            TestPointer=Zones[Idx].Bounds.Center();return;
        }
        OK=false;
    };
    auto Click=[&](int Id){
        Point(Id);
        if(OK){Key(EKeys::LeftMouseButton);TestMouseUp=true;}
    };
    auto MovePad=[&](int Site){
        int SX=0,SY=0;P Pixel;
        Table.PC->GetViewportSize(SX,SY);
        if(SX<1||SY<1||!Table.PC->ProjectWorldLocationToScreen(At(Game.Sites[Site],24),Pixel,true)){OK=false;return;}
        TestPointer=Pixel/FMath::Min(SX/1600.,SY/900.);
    };
    auto Pad=[&](int Site){MovePad(Site);Key(EKeys::LeftMouseButton);TestMouseUp=true;};
    auto Away=[&](){TestPointer=P(-999,-999);};
    auto& B=Game;auto& Settings=*Table.Records;
    const int Start=B.Budget,AfterGun=Start-B.Types[1].Cost,AfterPair=AfterGun-B.Types[2].Cost;
    const FKey& LMB=EKeys::LeftMouseButton;
    switch(Phase){
    case 0: OK=Page==EViewPage::Title;Click(Action::Settings);break;
    case 1: OK=Page==EViewPage::Settings;Capture(TEXT("settings"));Click(Action::Quality);break;
    case 2: OK=Settings.Picture==0;Click(Action::Quality+2);break;
    case 3: OK=Settings.Picture==2;Click(104);break;
    case 4: OK=!Settings.Floating;Click(104);break;
    case 5: OK=Settings.Floating;Click(110);break;
    case 6: OK=Page==EViewPage::Title;Click(101);break;
    case 7: OK=Page==EViewPage::Guide&&BookIndex==0;Click(Action::GuideTower+2);break;
    case 8: OK=ReaderTower==2;Capture(TEXT("guide_ice"));Click(Action::BookTab+1);break;
    case 9: OK=BookIndex==1;Capture(TEXT("enemy"));Key(EKeys::Right);break;
    case 10: OK=BookIndex==2;Key(EKeys::Right,false);Capture(TEXT("controls"));Click(110);break;
    case 11: OK=Page==EViewPage::Title;Click(112);break;
    case 12: OK=Page==EViewPage::Board&&!B.Armed&&B.Coins==Start;Point(21);Key(LMB);break;
    case 13: OK=!B.Armed&&PressedId==21;MovePad(2);Key(LMB,false);break;
    case 14: OK=B.Coins==Start&&B.SiteMenu<0&&!B.Armed;Pad(2);break;
    case 15: OK=B.SiteMenu==2&&B.Coins==Start;Point(Action::Purchase+1);break;
    case 16: OK=B.Inspect==1;Capture(TEXT("picker"));Click(Action::Purchase+1);break;
    case 17: OK=B.SiteMenu<0&&!B.Armed&&B.Towers[2].Kind==1&&B.Coins==AfterGun;Pad(4);break;
    case 18: OK=B.SiteMenu==4;Key(EKeys::Three);break;
    case 19: Key(EKeys::Three,false);OK=B.Towers[4].Kind==2&&B.SiteMenu<0&&B.Coins==AfterPair;Pad(6);break;
    case 20: OK=B.SiteMenu==6;Point(Action::Purchase);break;
    case 21: Capture(TEXT("short"));Click(Action::Purchase);break;
    case 22: OK=B.SiteMenu==6&&B.Towers[6].Kind<0&&B.Coins==AfterPair&&B.Undo.Num()==2;Key(EKeys::RightMouseButton);break;
    case 23: OK=B.SiteMenu<0;Key(EKeys::RightMouseButton,false);Click(28);break;
    case 24: OK=B.Coins==AfterGun&&B.Towers[4].Kind<0&&B.Redo.Num()==1;Click(Action::Redo);break;
    case 25: OK=B.Coins==AfterPair&&B.Towers[4].Kind==2&&B.Redo.IsEmpty();Pad(2);break;
    case 26: OK=B.Selected==2;Point(23);break;
    case 27: Capture(TEXT("upgrade"));Click(23);break;
    case 28: OK=B.Selected==2&&B.Towers[2].Rank==1&&B.Coins==AfterPair;Click(Action::Target+Heavy);break;
    case 29: OK=B.Towers[2].Focus==Heavy;Click(28);break;
    case 30: OK=B.Towers[2].Focus==Cluster;Click(28);break;
    case 31: OK=B.Towers[4].Kind<0&&B.Coins==AfterGun;Click(20);break;
    case 32: OK=B.Armed&&B.Shop==0;MovePad(4);break;
    case 33: Capture(TEXT("armed"));Pad(4);break;
    case 34: OK=B.Towers[4].Kind==0&&B.Redo.IsEmpty();Key(EKeys::Y);break;
    case 35: OK=B.Towers[4].Kind==0&&B.Coins==AfterGun-B.Types[0].Cost;Key(EKeys::Y,false);Click(25);break;
    case 36: OK=B.Fighting&&!B.Armed;Key(EKeys::SpaceBar);break;
    case 37: OK=B.Hold;Key(EKeys::SpaceBar,false);Pad(2);break;
    case 38: OK=B.Selected==2;Click(24);break;
    case 39: OK=B.ArmSell>B.T&&B.Towers[2].Kind==1;Capture(TEXT("selling"));Key(EKeys::Escape);break;
    case 40: OK=B.Selected<0&&B.ArmSell<B.T&&B.Towers[2].Kind==1;Key(EKeys::Escape,false);Click(26);break;
    case 41: OK=B.Casting&&B.Hold;Point(27);Key(LMB);break;
    case 42: if(!B.Army.IsEmpty()){
            P Pixel;int X=0,Y=0;Table.PC->GetViewportSize(X,Y);
            if(Table.PC->ProjectWorldLocationToScreen(At(B.Army[0].Pos),Pixel,true))TestPointer=Pixel/FMath::Min(X/1600.,Y/900.);
            else OK=false;
        }else OK=false;
        Key(LMB,false);break;
    case 43: OK=B.Casting&&B.Casts==0&&B.CD==0;Capture(TEXT("aim"));Key(EKeys::RightMouseButton);break;
    case 44: OK=!B.Casting;Key(EKeys::RightMouseButton,false);Click(102);break;
    case 45: OK=Page==EViewPage::Break;Click(Action::Settings);break;
    case 46: OK=Page==EViewPage::Settings;Click(110);break;
    case 47: OK=Page==EViewPage::Break;Click(115);break;
    case 48: OK=Page==EViewPage::Confirm&&Prompt==EPrompt::Exit;Capture(TEXT("exit"));Click(110);break;
    case 49: OK=Page==EViewPage::Break;Click(110);break;
    case 50: OK=Page==EViewPage::Board&&B.Hold;Away();Key(EKeys::MouseScrollUp);break;
    case 51: Key(EKeys::MouseScrollUp,false);OK=Zoom>1.1;MovePad(4);Key(EKeys::MiddleMouseButton);break;
    case 52: OK=Panning;TestPointer.X-=119;break;
    case 53: OK=Panning&&ViewOffset.Size()>50;Key(EKeys::MiddleMouseButton,false);Click(106);break;
    case 54: Away();break;
    case 55: OK=!Panning&&Zoom<1.01;Click(102);break;
    case 56: OK=Page==EViewPage::Break;Click(111);break;
    case 57: OK=Page==EViewPage::Confirm;Click(116);break;
    case 58: OK=Page==EViewPage::Title&&HasSave;Away();break;
    case 59: Capture(TEXT("resume"));Click(112);break;
    case 60: OK=Page==EViewPage::Board&&B.Towers[2].Kind==1&&B.Towers[4].Kind==0&&!B.Fighting;
        Pad(7);break;
    case 61: OK=B.SiteMenu==7;Capture(TEXT("edge"));Click(32);break;
    case 62: OK=B.SiteMenu<0&&B.Towers[7].Kind<0;Key(EKeys::Escape);break;
    case 63: OK=Page==EViewPage::Break;Key(EKeys::Escape,false);Key(EKeys::Down);break;
    case 64: OK=NavId==101;Key(EKeys::Down,false);Key(EKeys::Right);break;
    case 65: OK=NavId==Action::Settings;Key(EKeys::Right,false);Key(EKeys::Enter);break;
    case 66: OK=Page==EViewPage::Settings;Key(EKeys::Enter,false);Key(EKeys::Left);break;
    case 67: OK=NavId==Action::Quality+1;Key(EKeys::Left,false);Key(EKeys::Enter);break;
    case 68: OK=Settings.Picture==1&&Page==EViewPage::Settings;Key(EKeys::Enter,false);Key(EKeys::Right);break;
    case 69: OK=NavId==Action::Quality+2;Key(EKeys::Right,false);Key(EKeys::Enter);break;
    case 70: OK=Settings.Picture==2;Key(EKeys::Enter,false);Key(EKeys::Escape);break;
    case 71: OK=Page==EViewPage::Break;Key(EKeys::Escape,false);Key(EKeys::Tab);break;
    case 72: OK=NavId==110;Key(EKeys::Tab,false);Key(EKeys::LeftShift);break;
    case 73: Key(EKeys::Tab);break;
    case 74: OK=NavId==115;Key(EKeys::Tab,false);Key(EKeys::LeftShift,false);Away();break;
    case 75: OK=NavId==-1;Key(EKeys::H);break;
    case 76: OK=Page==EViewPage::Guide;Key(EKeys::H,false);Key(EKeys::Three);break;
    case 77: OK=ReaderTower==2;Key(EKeys::Three,false);Key(EKeys::Up);break;
    case 78: OK=ReaderTower==1;Key(EKeys::Up,false);Key(EKeys::H);break;
    case 79: OK=Page==EViewPage::Break;Key(EKeys::H,false);Click(110);break;
    case 80: OK=Page==EViewPage::Board&&B.Coins==AfterGun-B.Types[0].Cost;Done=true;break;
    default:OK=false;break;
    }
    if(!OK||Done){Finish(OK);return;}
    Phase++;
}
