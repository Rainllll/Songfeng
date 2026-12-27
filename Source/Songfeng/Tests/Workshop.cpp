#include "Core/Session.h"
#include "InputKeyEventArgs.h"

using namespace Pine;
void FPassSession::CheckWorkshop(APassTable& Table)
{
    if(TestTime<.8||TestTime<NextAction)return;
    auto& B=Game;
    bool OK=true,Done=false;
    auto Key=[&](const FKey& K,bool Down=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Move=[&](int Id,bool Click=false){
        for(int I=Zones.Num()-1;I>=0;--I)if(Zones[I].Id==Id){
            TestPointer=Zones[I].Bounds.Center();
            if(Click){Key(EKeys::LeftMouseButton);TestMouseUp=true;}
            return;
        }
        OK=false;
    };
    auto Away=[&](){TestPointer=P(-999,-999);};
    const int Bolt=B.Twin()?7:2,Wheel=B.Twin()?6:4;
    const int PathA=B.Twin()?2:1,PathB=B.Twin()?1:2;
    const int FirstChoice=B.Twin()?Action::SpecialB:Action::SpecialA;
    const int SecondChoice=B.Twin()?Action::SpecialA:Action::SpecialB;
    switch(Phase){
    case 0:
        for(int I=0;I<TowerCount;++I)Move(Action::Shop(I));
        Away();Key(EKeys::Four);break;
    case 1: OK=B.Armed&&B.Shop==LightningTower;Key(EKeys::Four,false);Move(Action::Shop(LightningTower),true);break;
    case 2: OK=!B.Armed;Move(Action::Site+Bolt,true);break;
    case 3:
        OK=B.SiteMenu==Bolt;
        for(int I=0;I<TowerCount;++I)Move(Action::Purchase+I);
        Move(Action::Purchase+LightningTower);break;
    case 4:
        OK=B.Inspect==LightningTower&&B.Towers[Bolt].Kind<0&&B.Coins==B.Budget;
        Capture(TEXT("picker"));Move(Action::Purchase+LightningTower,true);break;
    case 5: OK=B.Towers[Bolt].Kind==LightningTower;Away();Key(EKeys::Five);break;
    case 6: OK=B.Armed&&B.Shop==BladeTower;Key(EKeys::Five,false);Move(Action::Site+Wheel,true);break;
    case 7:
        OK=B.Towers[Wheel].Kind==BladeTower&&B.Coins==B.Budget-B.Types[LightningTower].Cost-B.Types[BladeTower].Cost;
        Verification=B.Encode(B);Away();Capture(TEXT("pair"));break;
    case 8:
        // Upgrade fixture only. The opening pair above is purchased at the normal budget.
        B.Coins+=500;B.Budget+=500;Move(Action::LevelPin+Bolt,true);break;
    case 9: OK=B.Selected==Bolt;Move(Action::Raise,true);break;
    case 10: OK=B.Towers[Bolt].Rank==2;Move(FirstChoice);break;
    case 11: Capture(TEXT("chainPath"));Move(FirstChoice,true);break;
    case 12: OK=B.Towers[Bolt].Is(LightningTower,PathA);Move(Action::Target+Heavy,true);break;
    case 13: OK=B.Towers[Bolt].Focus==Heavy;Move(Action::Close,true);break;
    case 14: OK=B.Selected<0;Move(Action::LevelPin+Wheel,true);break;
    case 15: OK=B.Selected==Wheel;Move(Action::Raise,true);break;
    case 16: OK=B.Towers[Wheel].Rank==2;Move(SecondChoice);break;
    case 17: Capture(TEXT("bladePath"));Move(SecondChoice,true);break;
    case 18: OK=B.Towers[Wheel].Is(BladeTower,PathB);Away();Key(EKeys::H);break;
    case 19:
        OK=Page==EViewPage::Guide&&ReaderTower==BladeTower;Capture(TEXT("bladeGuide"));
        Key(EKeys::H,false);Key(EKeys::Four);break;
    case 20:
        OK=ReaderTower==LightningTower;Capture(TEXT("chainGuide"));
        Key(EKeys::Four,false);Move(Action::GuideTower+BladeTower,true);break;
    case 21: OK=ReaderTower==BladeTower;Key(EKeys::Down);break;
    case 22: OK=ReaderTower==0;Key(EKeys::Down,false);Key(EKeys::Up);break;
    case 23: OK=ReaderTower==BladeTower;Key(EKeys::Up,false);Key(EKeys::Escape);break;
    case 24: OK=Page==EViewPage::Board;Key(EKeys::Escape,false);Move(Action::Close,true);break;
    case 25: OK=B.Selected<0;Move(Action::Shop(BladeTower));break;
    case 26: Capture(TEXT("bladeHover"));Move(Action::Shop(BladeTower),true);break;
    case 27:{
        // Restore the real opening after checking the mastery controls. A
        // fully upgraded front tower can clear wave one single-handedly.
        B.Budget-=500;
        Plan OpeningPair;
        OK=B.Armed&&B.Shop==BladeTower&&OpeningPair.Decode(Verification,B);
        if(OK)B.ResetBoard(OpeningPair);
        Away();Key(EKeys::SpaceBar);break;
    }
    case 28: OK=B.Fighting;Key(EKeys::SpaceBar,false);B.Fast=true;break;
    case 29:
        if(B.Fighting){
            if(B.Lightning.Num())Capture(TEXT("chain"));
            if(B.Blades.Num()&&B.Blades[0].Returning())Capture(TEXT("blade"));
            if(Subtest){
                const bool Electric=Subtest==1;
                const int Id=Electric?Bolt:Wheel;
                const TCHAR* Name=Electric?TEXT("chainAim"):TEXT("bladeAim");
                if(!B.Hold||B.Elapsed!=VerifyNumber||B.Selected!=Id||B.TargetFor(Id)<0){Finish(false);return;}
                if(!Captured.Contains(Name)){
                    Capture(Name);NextAction=TestTime+.15;return;
                }
                Away();B.SiteClick(Id);B.Hold=false;Subtest=0;return;
            }
            if(!B.Lightning.Num()&&!Captured.Contains(TEXT("chainAim"))){
                int Ids[ChainLimit];
                const int Aim=B.TargetFor(Bolt);
                if(Aim>=0&&B.ChainPath(Bolt,Aim,Ids)>1)Subtest=1;
            }
            if(!Subtest&&B.TargetFor(Wheel)>=0&&!Captured.Contains(TEXT("bladeAim")))Subtest=2;
            if(Subtest){
                B.Hold=true;VerifyNumber=B.Elapsed;Move(Action::LevelPin+(Subtest==1?Bolt:Wheel),true);
                NextAction=TestTime+.38;
            }
            return;
        }
        OK=B.Round==1&&B.DamageBy[LightningTower]>0&&B.DamageBy[BladeTower]>0&&B.DamageBy[MeteorSource]==0.&&
            Captured.Contains(TEXT("chainAim"))&&Captured.Contains(TEXT("bladeAim"));
        Key(EKeys::Tab);break;
    case 30:
        OK=B.Compare;Capture(TEXT("compare"));Key(EKeys::Tab,false);break;
    case 31: Done=true;break;
    default:OK=false;
    }
    if(!OK||Done){
        UE_LOG(LogTemp,Display,TEXT("PINE_WORKSHOP phase=%d ok=%d view=%d chosen=%d shop=%d over=%d"),Phase,int(OK),int(Page),B.Selected,B.Shop,Ctrl.Over);
        Finish(OK);return;
    }
    ++Phase;NextAction=TestTime+.41;
}

void FPassSession::CheckLoadout(APassTable& Table)
{
    if(TestTime<.75||TestTime<NextAction)return;
    if(!RecordTest){Finish(false);return;}
    auto Fits=[&](int Chapter,const Plan& State){
        const int A=Chapter?7:2,B=Chapter?6:4;
        return State.Round==1&&State.Towers.Num()==SiteCount&&State.Towers[A].Kind==LightningTower&&State.Towers[B].Kind==BladeTower&&
            State.DamageBy[LightningTower]>0&&State.DamageBy[BladeTower]>0&&State.DamageBy[MeteorSource]==0.;
    };
    auto Both=[&](){
        for(int I=0;I<ChapterCount;++I){
            Plan Check;
            const auto& Bytes=Table.Records->PlanFor(I);
            if(!Check.Decode(Bytes,Atlas[I])||!Fits(I,Check)||Check.Encode(Atlas[I])!=Bytes)return false;
        }
        return true;
    };
    if(Phase==4){Finish(Both());return;}
    if(Test==30){
        if(Phase==0||Phase==2){
            const int Chapter=Phase/2;
            if(Game.Chapter!=Chapter){SelectChapter(Table,Chapter);Start(Table,false);}
            Game.Pick(LightningTower);Game.SiteClick(Chapter?7:2);
            Game.Pick(BladeTower);Game.SiteClick(Chapter?6:4);
            Game.Fast=true;Game.Launch();++Phase;return;
        }
        if(Game.Fighting)return;
        if(!Fits(Game.Chapter,Game)||!HasSave){Finish(false);return;}
        Capture(Game.Twin()?TEXT("writeFord"):TEXT("writePass"));
        if(Phase==3&&!Both()){Finish(false);return;}
    }else{
        if(!Both()){Finish(false);return;}
        if(Phase==0){
            if(!HasSave||!Game.Twin()){Finish(false);return;}
            Ctrl.Press(EKeys::Enter);
        }else if(Phase==1){
            if(Page!=EViewPage::Board||!Fits(1,Game)){Finish(false);return;}
            Capture(TEXT("readFord"));
        }else if(Phase==2){
            SelectChapter(Table,0);Start(Table,true);
        }else{
            if(Page!=EViewPage::Board||!Fits(0,Game)||!Both()){Finish(false);return;}
            Capture(TEXT("readPass"));
        }
    }
    ++Phase;NextAction=TestTime+.55;
}
