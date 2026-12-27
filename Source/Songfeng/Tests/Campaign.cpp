#include "Core/Session.h"
#include "Tests/Strategies.h"
#include "InputKeyEventArgs.h"
#include "Engine/Texture2D.h"
using namespace Pine;

void FPassSession::CheckCampaign(APassTable& Table)
{
    if(TestTime<.94||TestTime<NextAction)return;
    auto& B=Game;
    const auto& User=*Table.Records;
    bool OK=true,Done=false;
    auto Key=[&](const FKey& K,bool Down=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Click=[&](int Id){
        for(int C=Zones.Num()-1;C>=0;--C)if(Zones[C].Id==Id){
            TestPointer=Zones[C].Bounds.Center();
            Key(EKeys::LeftMouseButton);TestMouseUp=true;return;
        }
        OK=false;
    };
    auto Away=[&](){TestPointer=P(-999,-999);};
    auto AtReport=[&](){return Page==EViewPage::Report&&PageAge>.78&&!Analysis.IsValid();};
    auto Snapshot=[&](const TCHAR* Name){
        if(Captured.Contains(Name))return false;
        Capture(Name);NextAction=TestTime+.12;return true;
    };
    auto HasOldPlan=[&](){
        Plan First;
        return First.Decode(User.Checkpoint,Atlas[0])&&First.Round==1&&First.Kills>0&&First.Towers[2].Kind==1;
    };

    if(Test==19){
        // Physical button hit tests, keyboard selection, bridge information and independent restarts.
        switch(Phase){
        case 0:
            if(Page==EViewPage::Title){
                if(TestTime>3.){Finish(false);return;}
                Click(Action::Campaign);NextAction=TestTime+.5;return;
            }
            OK=Page==EViewPage::Chapters&&!B.Twin();Capture(TEXT("select"));Click(Action::Chapter+1);break;
        case 1: OK=Page==EViewPage::Chapters&&B.Twin()&&B.Preview&&!HasSave;Away();break;
        case 2: Capture(TEXT("winter"));Key(EKeys::One);break;
        case 3: OK=!B.Twin()&&B.Preview;Key(EKeys::One,false);Key(EKeys::Two);break;
        case 4: OK=B.Twin()&&B.Preview;Key(EKeys::Two,false);Click(112);break;
        case 5: OK=Page==EViewPage::Board&&B.Twin()&&B.Coins==B.Budget;Away();break;
        case 6: Capture(TEXT("board"));Click(Action::Intel+1);break;
        case 7: OK=B.PinnedTroop==1;Away();break;
        case 8: Capture(TEXT("routes"));Key(EKeys::RightMouseButton);break;
        case 9: OK=B.PinnedTroop<0;Key(EKeys::RightMouseButton,false);Click(101);break;
        case 10: OK=Page==EViewPage::Guide;Click(Action::BookTab+1);break;
        case 11: OK=BookIndex==1;Capture(TEXT("roster"));Click(110);break;
        case 12: OK=Page==EViewPage::Board;Click(Action::Site+7);break;
        case 13: OK=B.SiteMenu==7;Click(Action::Purchase+1);break;
        case 14: OK=B.Towers[7].Kind==1;Verification=B.Encode(B);Click(Action::Site+7);break;
        case 15: OK=B.Selected==7;Away();break;
        case 16: Capture(TEXT("crossfire"));Key(EKeys::Escape);break;
        case 17: Key(EKeys::Escape,false);Click(102);break;
        case 18: OK=Page==EViewPage::Break;Click(Action::Campaign);break;
        case 19: OK=Page==EViewPage::Chapters&&HasSave;Click(Action::Chapter);break;
        case 20: OK=!B.Twin()&&!HasSave;Click(112);break;
        case 21: OK=!B.Twin()&&B.Coins==Atlas[0].Budget;Click(Action::Site+2);break;
        case 22: OK=B.SiteMenu==2;Click(Action::Purchase);break;
        case 23: OK=B.Towers[2].Kind==0;Click(102);break;
        case 24: OK=Page==EViewPage::Break;Click(Action::Campaign);break;
        case 25: OK=HasSave&&Saved.Towers[2].Kind==0;Click(Action::Chapter+1);break;
        case 26: OK=B.Twin()&&HasSave&&Saved.Encode(B)==Verification;Away();break;
        case 27: Capture(TEXT("resume"));Click(113);break;
        case 28: OK=Page==EViewPage::Confirm;Click(116);break;
        case 29: OK=B.Twin()&&B.Coins==B.Budget&&B.Towers[7].Kind<0;Click(102);break;
        case 30: Click(Action::Campaign);break;
        case 31: OK=Page==EViewPage::Chapters;Click(Action::Chapter);break;
        case 32: OK=HasSave&&!B.Twin()&&Saved.Towers[2].Kind==0;Click(112);break;
        case 33: OK=B.Towers[2].Kind==0&&B.Coins==B.Budget-B.Types[0].Cost;Done=true;break;
        default:OK=false;
        }
    }else if(Test==20){
        // Complete all five waves using the normal build, targeting and action code.
        if(Phase<5&&!B.Twin()){Finish(false);return;}
        if(Phase==0){Ctrl.Press(EKeys::G);}
        else if(Phase==1){
            if(B.End==Playing){
                if(B.Fighting){
                    if(B.Round==0&&B.Elapsed>8.4)Capture(TEXT("fork"));
                    if(B.Round==2&&B.Elapsed>12.8)Capture(TEXT("flank"));
                    if(B.Round==3&&B.Elapsed>11.9)Capture(TEXT("rush"));
                    if(B.Round==4&&B.Boss()&&B.Boss()->Dist>1300.)Capture(TEXT("giant"));
                }else if(B.Round==4&&!Captured.Contains(TEXT("bossintel"))){
                    if(B.T-B.AfterWave<3.2)return;
                    if(B.PinnedTroop!=3){Ctrl.Button=Action::Intel+3;NextAction=TestTime+.35;return;}
                    Capture(TEXT("bossintel"));NextAction=TestTime+.2;return;
                }else if(B.PinnedTroop==3){
                    Ctrl.Right=true;return;
                }
                Tests::Decision(B,1,Ctrl,false);
                return;
            }
            if(!AtReport())return;
            const auto& Notes=B.Notes;
            const auto& Final=B.Waves.Last();
            OK=B.End==Victory&&B.Round==WaveCount&&B.Lives==B.MaxLives&&B.Notes.BossFall>0&&
                User.Wins==0&&User.Frostford.Wins==1&&User.Frostford.Best==B.Score()&&User.Frostford.Stars==3&&
                User.Frostford.Checkpoint.IsEmpty()&&!HasSave&&
                Notes.Stopped[0]==Final.Arrivals[0]&&Notes.Stopped[1]==Final.Arrivals[1];
            if(OK&&Snapshot(TEXT("won")))return;
            Ctrl.Press(EKeys::F);
        }else if(Phase==2){
            OK=Page==EViewPage::Review&&ReviewField&&ReviewField->Twin();
            if(OK&&Snapshot(TEXT("field")))return;
            Ctrl.Press(EKeys::Escape);
        }else if(Phase==3){
            OK=Page==EViewPage::Report;Ctrl.Button=Action::Campaign;
        }else if(Phase==4){
            OK=Page==EViewPage::Chapters&&B.Twin()&&!HasSave&&Status[1].Round<0;
            if(OK&&Snapshot(TEXT("record")))return;
            Ctrl.Press(EKeys::Escape);
        }else if(Phase==5){
            OK=Page==EViewPage::Title&&B.Twin()&&!HasSave;if(OK&&Snapshot(TEXT("best")))return;
            Ctrl.Press(EKeys::One);
        }else if(Phase==6){
            OK=Page==EViewPage::Chapters&&!B.Twin()&&User.Best==0&&User.Stars==0&&User.Wins==0&&User.Frostford.Wins==1;Done=true;
        }
    }else if(Test==21){
        // Start with a real case-6 checkpoint. It can originate from a pre-campaign build.
        switch(Phase){
        case 0:
            OK=RecordTest&&HasSave&&!B.Twin()&&HasOldPlan()&&User.Frostford.Checkpoint.IsEmpty();
            Verification=User.Checkpoint;if(OK&&Snapshot(TEXT("legacy")))return;
            Ctrl.Press(EKeys::Two);break;
        case 1: OK=B.Twin()&&!HasSave;Ctrl.Press(EKeys::Enter);break;
        case 2: OK=Page==EViewPage::Board&&B.Twin()&&Tests::FinalPosition(B,1);break;
        case 3:
            OK=B.Round==4&&User.Checkpoint==Verification&&User.Frostford.Checkpoint==B.Encode(B)&&
                User.LastChapter==1&&SaveAlert<Time;
            if(OK&&Snapshot(TEXT("both")))return;
            Done=true;break;
        default:OK=false;
        }
    }else if(Test==22){
        // Reload in a fresh process, win the original pass, then advance into the saved fifth wave.
        switch(Phase){
        case 0:
            OK=RecordTest&&B.Twin()&&HasOldPlan()&&HasSave&&Saved.Round==4;
            Verification=User.Frostford.Checkpoint;if(OK&&Snapshot(TEXT("restored")))return;
            Ctrl.Press(EKeys::One);break;
        case 1:
            OK=Page==EViewPage::Chapters&&HasSave&&!B.Twin()&&Saved.Round==1&&
               Status[0].Round==1&&Status[1].Round==4&&User.LastChapter==1;
            if(OK&&Snapshot(TEXT("dual")))return;
            Ctrl.Press(EKeys::Enter);break;
        case 2: OK=Page==EViewPage::Board&&B.Towers[2].Kind==1&&Tests::FinalPosition(B,1);B.Fast=true;break;
        case 3: OK=B.Round==4;Ctrl.Press(EKeys::SpaceBar);break;
        case 4:
            if(!AtReport())return;
            OK=B.End==Victory&&User.Wins==1&&User.Best==B.Score()&&User.Stars==3&&User.Checkpoint.IsEmpty();
            if(OK&&Snapshot(TEXT("advance")))return;
            Ctrl.Press(EKeys::Enter);break;
        case 5:
            OK=Page==EViewPage::Board&&B.Twin()&&B.Round==4&&B.Encode(B)==Verification&&
                User.Wins==1&&User.Frostford.Wins==0&&User.LastChapter==1&&SaveAlert<Time;
            if(OK&&Snapshot(TEXT("continued")))return;
            B.Fast=true;Ctrl.Press(EKeys::SpaceBar);break;
        case 6:
            if(!AtReport())return;
            OK=B.End==Victory&&User.Wins==1&&User.Frostford.Wins==1&&User.Stars==3&&User.Frostford.Stars==3&&
                User.Frostford.Best==B.Score()&&User.Frostford.Checkpoint.IsEmpty()&&User.Checkpoint.IsEmpty()&&SaveAlert<Time;
            Done=true;break;
        default:OK=false;
        }
    }else if(Test==23){
        switch(Phase){
        case 0: OK=B.Twin();B.Fast=true;Verification=B.Encode(B);Ctrl.Button=25;break;
        case 1: OK=!B.Fighting;Ctrl.Button=25;break;
        case 2: OK=B.Fighting;break;
        case 3:
            if(!AtReport())return;
            OK=B.End==Defeat&&B.Notes.Breaches[0]>0&&B.Notes.Breaches[1]>0&&HasSave&&Saved.Encode(B)==Verification;
            if(OK&&Snapshot(TEXT("lost")))return;
            Ctrl.Press(EKeys::F);break;
        case 4:
            OK=Page==EViewPage::Review&&ReviewField&&ReviewField->Twin();if(OK&&Snapshot(TEXT("retrymap")))return;

            Ctrl.Press(EKeys::Escape);break;
        case 5: OK=Page==EViewPage::Report;Ctrl.Press(EKeys::R);break;
        case 6:
            OK=B.End==Playing&&Page==EViewPage::Board&&!B.Fighting&&B.Twin()&&B.Encode(B)==Verification&&
                !B.Notes.Breaches[0]&&!B.Notes.Breaches[1]&&!User.Wins&&!User.Frostford.Wins;
            if(OK&&Snapshot(TEXT("retry")))return;
            Done=true;break;
        default:OK=false;
        }
    }else if(Test==24){
        // Drive actual input events through the whole menu, including cancel,
        // mid-wave retreat, keeping the other slot intact, and resuming.
        auto Ready=[&](){
            if(Table.Landscapes.Num()!=ChapterCount)return false;
            for(const auto& Scene:Table.Landscapes){
                if(!Scene||!Scene->GetResource()||Scene->GetSizeX()!=2048||Scene->GetSizeY()!=1024)return false;
#if WITH_EDITOR
                if(Scene->IsDefaultTexture())return false;
#endif
            }
            return true;
        };
        switch(Phase){
        case 0: OK=Page==EViewPage::Title&&!HasSave;Away();Key(EKeys::Enter);break;
        case 1:
            OK=Page==EViewPage::Chapters&&Ready()&&!B.Twin()&&!HasSave&&Status[0].Round<0&&Status[1].Round<0;
            Key(EKeys::Enter,false);break;
        case 2: Capture(TEXT("chapters"));Key(EKeys::Right);break;
        case 3:
            OK=Page==EViewPage::Chapters&&B.Twin()&&!HasSave&&User.LastChapter==0;
            Key(EKeys::Right,false);Key(EKeys::H);break;
        case 4: OK=Page==EViewPage::Guide&&B.Twin();Key(EKeys::H,false);Click(110);break;
        case 5: OK=Page==EViewPage::Chapters&&B.Twin();Away();Key(EKeys::Left);break;
        case 6: OK=!B.Twin()&&Page==EViewPage::Chapters;Key(EKeys::Left,false);Click(Action::Chapter+1);break;
        case 7: OK=B.Twin()&&Page==EViewPage::Chapters;Away();break;
        case 8: Capture(TEXT("bridges"));Key(EKeys::RightMouseButton);break;
        case 9:
            OK=Page==EViewPage::Title&&!B.Twin()&&User.LastChapter==0&&User.Checkpoint.IsEmpty()&&User.Frostford.Checkpoint.IsEmpty();
            Key(EKeys::RightMouseButton,false);Click(Action::Campaign);break;
        case 10: OK=Page==EViewPage::Chapters&&!B.Twin();Key(EKeys::Two);break;
        case 11: OK=B.Twin();Key(EKeys::Two,false);Key(EKeys::Enter);break;
        case 12: OK=Page==EViewPage::Board&&B.Twin()&&User.LastChapter==1;Key(EKeys::Enter,false);Click(Action::Site+7);break;
        case 13: OK=B.SiteMenu==7;Click(Action::Purchase);break;
        case 14: OK=B.Towers[7].Kind==0;Verification=B.Encode(B);Click(25);break;
        case 15: OK=B.Fighting;Click(102);break;
        case 16: OK=Page==EViewPage::Break;Capture(TEXT("pause"));Click(Action::Campaign);break;
        case 17:
            OK=Page==EViewPage::Confirm&&Prompt==EPrompt::Chapters;
            Capture(TEXT("leave"));Key(EKeys::Escape);break;
        case 18: OK=Page==EViewPage::Break&&B.Fighting;Key(EKeys::Escape,false);Click(Action::Campaign);break;
        case 19: OK=Page==EViewPage::Confirm;Click(116);break;
        case 20:
            OK=Page==EViewPage::Chapters&&B.Twin()&&HasSave&&User.Frostford.Checkpoint==Verification&&
                Status[0].Round<0&&Status[1].Coins==Saved.Coins;
            Away();break;
        case 21: Capture(TEXT("checkpoint"));Key(EKeys::R);break;
        case 22: OK=Page==EViewPage::Confirm&&Prompt==EPrompt::NewGame;Key(EKeys::R,false);Capture(TEXT("restart"));Click(110);break;
        case 23: OK=Page==EViewPage::Chapters&&User.Frostford.Checkpoint==Verification;Click(Action::Chapter);break;
        case 24: OK=!B.Twin()&&!HasSave;Click(110);break;
        case 25: OK=Page==EViewPage::Title&&B.Twin()&&HasSave&&Saved.Encode(B)==Verification;Away();break;
        case 26: Capture(TEXT("continue"));Key(EKeys::Enter);break;
        case 27: OK=Page==EViewPage::Board&&!B.Fighting&&B.Twin()&&B.Encode(B)==Verification&&User.Checkpoint.IsEmpty();
            Key(EKeys::Enter,false);Done=true;break;
        default:OK=false;
        }
    }else if(Test==25){
        // A completed two-map profile can come from v0.4.0 or test 22.
        auto Intact=[&](){
            return RecordTest&&User.Wins==1&&User.Frostford.Wins==1&&User.Stars==3&&User.Frostford.Stars==3&&
                User.Best>0&&User.Frostford.Best>0&&User.Checkpoint.IsEmpty()&&User.Frostford.Checkpoint.IsEmpty()&&
                User.LastChapter==1;
        };
        switch(Phase){
        case 0:
            OK=Page==EViewPage::Chapters&&Intact()&&B.Twin()&&!HasSave;
            if(OK&&Snapshot(TEXT("complete")))return;
            Ctrl.Press(EKeys::Left);break;
        case 1: OK=Intact()&&!B.Twin()&&!HasSave;Ctrl.Press(EKeys::Escape);break;
        case 2: OK=Intact()&&Page==EViewPage::Title&&B.Twin();Ctrl.Press(EKeys::One);break;
        case 3:
            OK=Intact()&&Page==EViewPage::Chapters&&!B.Twin()&&Status[0].Round<0&&Status[1].Round<0;
            if(OK&&Snapshot(TEXT("stars")))return;
            Done=true;break;
        default:OK=false;
        }
    }
    if(!OK||Done){
        UE_LOG(LogTemp,Display,TEXT("FROST_CASE id=%d phase=%d ok=%d view=%d chapter=%d saved=%d"),
               Test,Phase,int(OK),int(Page),B.Chapter+1,int(HasSave));
        Finish(OK);return;
    }
    ++Phase;NextAction=TestTime+.34;
}
