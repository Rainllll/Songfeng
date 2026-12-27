#include "Core/Session.h"
#include "Tests/Strategies.h"
#include "InputKeyEventArgs.h"

using namespace Pine;

// Use the same controller events and hit regions as normal mouse and keyboard play.
// 16: pure artillery defeat, reopening a selected tower, then a successful retry.
// 17: use a real frost window, check the preview against the paused impact.
// 18: empty defence and a real in-battle sale followed by a replacement.
void FPassSession::CheckField(APassTable& Table)
{
    if(TestTime<.95||TestTime<NextAction)return;
    auto& B=Game;
    bool OK=true,Done=false;
    auto Key=[&](const FKey& K,bool Down=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Point=[&](int Id){
        for(int I=Zones.Num()-1;I>=0;--I)if(Zones[I].Id==Id){
            TestPointer=Zones[I].Bounds.Center();
            return;
        }
        OK=false;
    };
    auto Press=[&](){Key(EKeys::LeftMouseButton);TestMouseUp=true;};
    auto Click=[&](int Id){Point(Id);if(OK)Press();};
    auto Away=[&](){TestPointer=P(-990,-990);};
    auto WaitReport=[&](){
        return Page!=EViewPage::Report||PageAge<.65||Analysis.IsValid();
    };
    const auto& Records=*Table.Records;
    constexpr int Colossus=Action::Intel+3;
    constexpr int Primary=Action::ReviewSite+2;
    if(Test==16){
        switch(Phase){
        case 0:
            OK=Tests::FinalPosition(B,8);Away();
            B.CD=10.;B.Fast=true;
            break;
        case 1: Point(Colossus);break;
        case 2:
            OK=HoverId==Colossus&&B.PinnedTroop<0;
            Capture(TEXT("intel"));Click(Colossus);break;
        case 3: OK=B.PinnedTroop==3&&B.CD==10.;break;
        case 4: Capture(TEXT("pinned"));Key(EKeys::RightMouseButton);break;
        case 5:
            Key(EKeys::RightMouseButton,false);
            OK=B.PinnedTroop<0&&B.SuppressedTroop==3&&HoverId==Colossus;
            Key(EKeys::Q);break;
        case 6: Key(EKeys::Q,false);OK=B.PinnedTroop==0&&B.SuppressedTroop==3;Capture(TEXT("soldier"));Key(EKeys::Escape);break;
        case 7:
            Key(EKeys::Escape,false);OK=B.PinnedTroop<0&&Page==EViewPage::Board;
            B.CD=0.;Verification=B.Encode(B);
            Click(25);break;
        case 8: Away();OK=B.Fighting&&B.PinnedTroop<0;break;
        case 9:
            if(WaitReport())return;
            OK=B.End==Defeat&&B.LostKind==3&&B.Towers[2].Wave.BossShots==6&&
                FMath::IsNearlyEqual(B.Notes.LastHP,211.264,.01)&&Lesson.Site==2&&
                Lesson.Action==Adjustment::Target&&Lesson.Choice==Heavy&&Lesson.Lives==12&&
                Records.Wins==0&&Saved.Encode(B)==Verification;
            Capture(TEXT("lost"));Click(Action::Review);break;
        case 10:
            OK=Page==EViewPage::Review&&ReviewingStart&&ReviewField&&ReviewSite==2&&ReviewField->Encode(B)==Verification;
            Away();break;
        case 11: Capture(TEXT("opening"));Click(Action::FinalView);break;
        case 12:
            OK=Page==EViewPage::Review&&!ReviewingStart&&ReviewField&&ReviewField->Lives==0;
            Capture(TEXT("after"));Click(Action::ReviewSite+6);break;
        case 13: OK=ReviewSite==6&&Records.Wins==0;Key(EKeys::Escape);break;
        case 14: OK=Page==EViewPage::Report&&!ReviewField;Key(EKeys::Escape,false);break;
        case 15: Key(EKeys::F);break;
        case 16: Key(EKeys::F,false);OK=ReviewField&&ReviewSite==2;Click(Primary);break;
        case 17: OK=ReviewSite==2&&B.Opening.Encode(B)==Verification;Click(112);break;
        case 18:
            OK=Page==EViewPage::Board&&B.End==Playing&&!B.Fighting&&B.Selected==2&&B.Encode(B)==Verification&&
                B.Coins==90&&B.Towers[2].Focus==Cluster&&B.Undo.IsEmpty()&&!B.Notes.Impact.Hits&&
                RetrySite==2&&RetryButton==Action::Target+Heavy;
            Point(Action::Target+Heavy);break;
        case 19: Capture(TEXT("locate"));Click(Action::Target+Heavy);break;
        case 20: OK=B.Coins==90&&B.Towers[2].Focus==Heavy&&RetrySite==-1;Capture(TEXT("focus"));Click(25);break;
        case 21: Away();OK=B.Fighting;break;
        case 22:
            if(WaitReport())return;
            OK=B.End==Victory&&B.Towers[2].Wave.BossShots==14&&B.Lives==12&&B.Kills==96&&
                B.Casts==0&&!HasSave&&Records.Wins==1&&B.Notes.BossFall>0.;
            Capture(TEXT("won"));Verification=B.Encode(B);Click(Action::Review);break;
        case 23:
            OK=Page==EViewPage::Review&&ReviewField&&!ReviewingStart&&ReviewSite==2;
            Away();break;
        case 24: Capture(TEXT("victorymap"));Click(Action::ReviewBack);break;
        case 25: OK=Page==EViewPage::Report&&Records.Wins==1&&!HasSave&&B.Encode(B)==Verification;Done=true;break;
        default:OK=false;
        }
    }else if(Test==17){
        switch(Phase){
        case 0:
            OK=Tests::FinalPosition(B,1)&&B.Towers[4].Kind==2;
            Away();B.Fast=true;B.Launch();break;
        case 1:{
            if(!B.Fighting){OK=false;break;}
            const Mob* Target=nullptr;int Quality=0;
            for(const auto& Unit:B.Army){
                const auto Preview=B.Forecast(Unit.Pos);
                if(!Preview.Iced||!Preview.Hits)continue;
                const int Score=Preview.Hits+Preview.Iced*3;
                if(Score>Quality){Quality=Score;Target=&Unit;}
            }
            if(!Target)return;
            int SX=0,SY=0;P Pixel;
            Table.PC->GetViewportSize(SX,SY);
            if(!Table.PC->ProjectWorldLocationToScreen(At(Target->Pos,0.),Pixel,true)){OK=false;break;}
            TestPointer=Pixel/FMath::Min(SX/1600.,SY/900.);
            B.Hold=true;Key(EKeys::E);break;
        }
        case 2:{
            Key(EKeys::E,false);
            const auto Preview=B.Forecast(B.Ground);
            OK=B.Casting&&Preview.Iced>0&&B.Hold;
            LastState=Preview.Iced;LastTaken=Preview.Kills;VerifyNumber=Preview.Damage;
            Verification={Preview.Hits,int32(FMath::RoundToInt((B.DamageBy[MeteorSource]+Preview.Damage)*100.))};
            UE_LOG(LogTemp,Display,TEXT("PINE_FIELD aiming hits=%d shatters=%d kills=%d damage=%.4f"),Preview.Hits,LastState,LastTaken,VerifyNumber);
            Capture(TEXT("preview"));Press();break;
        }
        case 3:
            OK=!B.Casting&&B.Hold&&B.Notes.Impact.Iced==LastState&&B.Notes.Impact.Kills==LastTaken&&
                FMath::IsNearlyEqual(B.Notes.Impact.Damage,VerifyNumber,.01)&&B.Notes.Impact.Hits==Verification[0]&&
                FMath::RoundToInt(B.DamageBy[MeteorSource]*100.)==Verification[1]&&B.Casts==1&&
                B.Towers[4].Wave.Assists==B.Combos-B.Opening.Combos;
            Capture(TEXT("impact"));Away();Key(EKeys::Tab);break;
        case 4: Key(EKeys::Tab,false);OK=B.Compare;Capture(TEXT("assist"));break;
        case 5: Key(EKeys::Tab);break;
        case 6: Key(EKeys::Tab,false);OK=!B.Compare;Click(Action::LevelPin+4);break;
        case 7: OK=B.Selected==4;Point(Action::Mastery);break;
        case 8: Capture(TEXT("frost"));Click(Action::Close);break;
        case 9: B.Hold=false;Away();break;
        case 10:
            if(WaitReport())return;
            OK=B.End==Victory&&B.Notes.ShatterDamage>0&&B.Towers[4].Wave.Assists>0;
            Capture(TEXT("mixed"));Click(Action::Review);break;
        case 11: OK=Page==EViewPage::Review;Click(Action::ReviewSite+4);break;
        case 12: OK=ReviewSite==4;Away();break;
        case 13: Capture(TEXT("benefit"));Key(EKeys::Escape);break;
        case 14: OK=Page==EViewPage::Report&&Records.Wins==1;Key(EKeys::Escape,false);Done=true;break;
        default:OK=false;
        }
    }else{
        switch(Phase){
        case 0: Away();B.Fast=true;Click(25);break;
        case 1: OK=!B.Fighting;Click(25);break;
        case 2: OK=B.Fighting;Away();break;
        case 3:
            if(B.Fighting)return;
            OK=B.End==Playing&&B.Round==1&&B.Lives==1&&B.Coins==285;
            Verification=B.Encode(B);Click(25);break;
        case 4: OK=!B.Fighting;Click(25);break;
        case 5: OK=B.Fighting;Away();break;
        case 6:
            if(WaitReport())return;
            OK=B.End==Defeat&&Lesson.Action==Adjustment::Build&&Lesson.Site==2&&
                Lesson.Choice==1&&Lesson.Price==112&&Lesson.Lives==0&&Lesson.FurtherKills>0;
            Capture(TEXT("empty"));Click(Action::Review);break;
        case 7: OK=ReviewingStart&&ReviewSite==2;Click(112);break;
        case 8: OK=B.SiteMenu==2&&RetrySite==2&&RetryButton==Action::Purchase+1&&B.VisibleKind()==1&&
            !B.Armed&&B.Encode(B)==Verification;
            Away();break;
        case 9: Capture(TEXT("build"));Click(Action::Purchase+1);break;
        case 10: OK=B.Towers[2].Kind==1&&B.Coins==173&&RetrySite<0;Key(EKeys::Z);break;
        case 11:
            Key(EKeys::Z,false);
            OK=B.Coins==285&&B.Towers[2].Kind<0&&Tests::FinalPosition(B,8);
            Verification=B.Encode(B);Away();B.Fast=true;B.Launch();break;
        case 12:
            if(B.Fighting&&(B.Elapsed<13.||B.Towers[2].Wave.Damage<=0))return;
            OK=B.Fighting;Click(25);break;
        case 13: OK=B.Hold;VerifyNumber=B.Towers[2].Wave.Damage;Click(Action::LevelPin+2);break;
        case 14: OK=B.Selected==2;Click(Action::Sell);break;
        case 15: OK=B.Towers[2].Is(1,1);Click(Action::Sell);break;
        case 16: OK=B.Towers[2].Kind<0&&B.Notes.PreSale[2].Damage==VerifyNumber;Click(Action::Site+2);break;
        case 17: OK=B.SiteMenu==2;Click(Action::Purchase+2);break;
        case 18:
            OK=B.Hold&&B.Towers[2].Kind==2&&B.Towers[2].Wave.Damage==0.&&
                B.Towers[2].Serial!=B.Opening.Towers[2].Serial&&B.Opening.Encode(B)==Verification;
            Click(25);break;
        case 19: OK=!B.Hold;Away();break;
        case 20:{
            if(WaitReport())return;
            // Phase 16 checked the exact value at the instant of sale.
            // The original cannon still owns its shell and burning ground.
            // Reconcile both damage pools and every kill against the wave.
            const auto& Sold=B.Notes.PreSale[2];
            double Artillery=Sold.Damage;
            int Defeated=Sold.Kills;
            for(const auto& A:B.Towers){
                if(A.Kind==1)Artillery+=A.Wave.Damage;
                if(A.Kind>=0)Defeated+=A.Wave.Kills;
            }
            const double Shells=B.DamageBy[1]-B.Opening.DamageBy[1];
            const double Ice=B.DamageBy[2]-B.Opening.DamageBy[2];
            UE_LOG(LogTemp,Display,TEXT("PINE_SALE original=%.3f final=%.3f artillery=%.3f/%.3f replacement=%.3f/%.3f kills=%d/%d"),
                VerifyNumber,Sold.Damage,Artillery,Shells,B.Towers[2].Wave.Damage,Ice,Defeated,B.Kills-B.Opening.Kills);
            OK=B.End==Defeat&&B.Towers[2].Kind==2&&B.Opening.Towers[2].Is(1,1)&&
                Lesson.Site==2&&Lesson.Action==Adjustment::Target&&Sold.Damage>VerifyNumber&&
                FMath::IsNearlyEqual(Artillery,Shells,.001)&&FMath::IsNearlyEqual(B.Towers[2].Wave.Damage,Ice,.001)&&
                Defeated==B.Kills-B.Opening.Kills&&Saved.Encode(B)==Verification&&Records.Wins==0;
            LastTaken=B.Coins;Capture(TEXT("changed"));Click(Action::Review);break;
        }
        case 21: OK=ReviewingStart&&ReviewSite==2;Away();break;
        case 22:
            OK=ReviewField&&ReviewField->Encode(B)==Verification&&B.Coins==LastTaken;
            Capture(TEXT("original"));Click(Action::FinalView);break;
        case 23: OK=!ReviewingStart&&ReviewField&&ReviewField->Towers[2].Kind==2&&
                     ReviewField->Lives==0&&ReviewField->Coins==LastTaken;Away();break;
        case 24:
            Capture(TEXT("replacement"));OK=Saved.Encode(B)==Verification;Key(EKeys::R);break;
        case 25:
            Key(EKeys::R,false);Away();
            OK=Page==EViewPage::Board&&!ReviewField&&!B.Fighting&&B.Coins==90&&
                B.Encode(B)==Verification&&Saved.Encode(B)==Verification&&B.Selected==2&&B.Towers[2].Is(1,1)&&
                B.Notes.PreSale[2].Damage==0.&&B.Towers[2].Wave.Damage==0.&&Records.Wins==0;
            break;
        case 26: Capture(TEXT("restore"));Key(EKeys::Escape);break;
        case 27:
            Key(EKeys::Escape,false);
            OK=Page==EViewPage::Board&&B.Selected<0&&RetrySite<0&&B.Encode(B)==Verification;
            Done=true;break;
        default:OK=false;
        }
    }
    if(!OK||Done){
        UE_LOG(LogTemp,Display,TEXT("PINE_FIELD check=%d phase=%d ok=%d view=%d site=%d target=%d result=%d review=%d"),
            Test,Phase,int(OK),int(Page),Lesson.Site,Lesson.Choice,Lesson.Lives,ReviewSite);
        Finish(OK);return;
    }
    ++Phase;
    NextAction=TestTime+.31;
}
