#include "Core/Session.h"
#include "InputKeyEventArgs.h"
using namespace Pine;

// -SFTest=14. First record a normal, unmodified opening. Then use isolated
// boards to test crowded pads, double clicks, the six branches and sale refunds.
void FPassSession::CheckLevels(APassTable& Table)
{
    auto Key=[&](const FKey& K,bool Down=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));
    };
    auto Find=[&](int Id)->const Box2*{
        for(int J=Zones.Num()-1;J>=0;--J)if(Zones[J].Id==Id)return &Zones[J].Bounds;
        return nullptr;
    };
    auto Hit=[&](P Q){
        for(int J=Zones.Num()-1;J>=0;--J)if(Zones[J].Has(Q))return Zones[J].Id;
        return -1;
    };
    int SX=0,SY=0;Table.PC->GetViewportSize(SX,SY);
    const double Scale=FMath::Max(.01,FMath::Min(SX/1600.,SY/900.));
    auto Clear=[&](int Id){
        const Box2* R=Find(Id);
        if(!R||R->X<0||R->Y<93||R->X+R->W>SX/Scale||R->Y+R->H>SY/Scale-118)return false;
        if(R->W!=R->H||R->W<38||R->W>54||Hit(R->Center())!=Id)return false;
        for(int Direction=0;Direction<12;Direction++)
            if(Hit(R->Center()+Ray(Direction*Tau/12.)*(R->W*.43))!=Id)return false;
        if(Hit(R->Center()+P(R->W*.46,R->H*.46))==Id)return false;
        return true;
    };
    auto Press=[&](){Key(EKeys::LeftMouseButton);TestMouseUp=true;};
    const int F=FrameNumber-21;
    if(F<0){TestPointer=P(SX*.32,SY*.62)/Scale;return;}
    if(F<360){
        if(Film)Record();
        struct Gesture {int From,To,Click,Id;};
        static constexpr Gesture Path[]={
            {4,20,28,Action::Site+2},{39,55,65,Action::Purchase},
            {78,94,110,Action::LevelPin+2},{128,146,176,Action::Raise},
            {207,225,256,Action::SpecialB},{278,294,305,Action::Target+Heavy},
            {320,333,343,Action::Close}
        };
        if(Phase<int(UE_ARRAY_COUNT(Path))){
            const auto& G=Path[Phase];
            if(F==G.From){
                const Box2* Area=Find(G.Id);
                if(!Area){Finish(false);return;}
                DemoFrom=TestPointer;DemoTo=Area->Center();
                if(G.Id==Action::Raise)DemoTo+=P(6,8);
                if(G.Id==Action::SpecialB)DemoTo+=P(6,8);
                if(G.Id==Action::Purchase)DemoTo+=P(33,-26);
                if(G.Id==Action::Target+Heavy)DemoTo+=P(6,6);
            }
            if(F>=G.From&&F<=G.To){
                double U=double(F-G.From)/(G.To-G.From);
                TestPointer=FMath::Lerp(DemoFrom,DemoTo,U*U*(3.-2.*U))-P(0.,18.*sin(U*UE_DOUBLE_PI));
            }
            if(F==G.Click){
                if(Ctrl.Over!=G.Id){Finish(false);return;}
                Press();++Phase;
            }
        }
        if(F>=261&&F<=268){
            if(F==261)DemoFrom=TestPointer;
            if(const auto* Crown=Find(Action::Mastery))
                TestPointer=FMath::Lerp(DemoFrom,Crown->Center()+P(6,7),(F-261)/7.);
        }
        if(F==103)Capture(TEXT("select"));
        if(F==122)Capture(TEXT("wheel"));
        if(F==160)Capture(TEXT("raise"));
        if(F==186)Capture(TEXT("glow"));
        if(F==202)Capture(TEXT("branches"));
        if(F==244)Capture(TEXT("choose"));
        if(F==274)Capture(TEXT("max"));
        if(F==315)Capture(TEXT("orders"));
        return;
    }
    auto& B=Game;
    if(F==360){
        const bool OK=Phase==7&&B.Selected<0&&B.Towers[2].Is(0,2)&&B.Towers[2].Focus==Heavy&&
            B.Coins==B.Budget-B.Towers[2].Value&&B.Towers[2].Rank==MaxTowerLevel;
        if(!OK||Film){Finish(OK&&(!Film||FilmFrame==360));return;}
        Phase=0;
        B.Init();
        for(int I=0;I<SiteCount;I++){
            const int Kind=(I*2+2)%3;
            B.Coins+=B.Types[Kind].Cost;B.Pick(Kind);B.Build(I);
        }
        Plan Full=B;Full.Coins=106;B.ResetBoard(Full);
        TestPointer=P(-999,-999);
        return;
    }
    if((F-360)%5)return;
    bool OK=true;
    auto Click=[&](int Id){
        const Box2* A=Find(Id);
        if(!A||Hit(A->Center())!=Id){OK=false;return;}
        TestPointer=A->Center();Press();
    };
    auto Panel=[&](int Site){
        if(B.Selected!=Site||!Clear(Action::Sell)||!Clear(Action::Close))return false;
        if(!Find(20)||!Find(21)||!Find(22))return false;
        for(int I=0;I<ModeCount;I++)if(!Clear(Action::Target+I))return false;
        if(Zoom==1.)for(int Other=0;Other<SiteCount;Other++){
            if(Other==Site||B.Towers[Other].Kind<0)continue;
            for(int Id:{Action::Site+Other,Action::LevelPin+Other}){
                const auto* Area=Find(Id);
                if(!Area||Hit(Area->Center())!=Id)return false;
            }
        }
        const int Level=B.Towers[Site].Rank;
        if(Level==1)return Clear(Action::Raise)&&!Find(Action::SpecialB);
        if(Level==2)return !Find(Action::Raise)&&Clear(Action::SpecialA)&&Clear(Action::SpecialB);
        return Level==3&&Clear(Action::Mastery)&&!Find(Action::Raise)&&!Find(Action::SpecialA)&&!Find(Action::SpecialB);
    };
    constexpr int CrowdSteps=SiteCount*5;
    constexpr int SwitchSteps=CrowdSteps+5;
    constexpr int FinalSteps=SwitchSteps+6*9;
    if(Phase<CrowdSteps){
        const int I=Phase/5;
        const int Left=106-B.Types[B.Towers[I].Kind].Up;
        switch(Phase%5){
        case 0:
            OK=B.Selected<0&&B.Coins==106&&B.Towers[I].Rank==1&&B.Undo.IsEmpty();
            if(!I)Capture(TEXT("full"));
            Click(Action::LevelPin+I);break;
        case 1:
            OK=Panel(I)&&B.Offer(I).Available();
            if(I==0||I==4||I==7||I==9)Capture(TEXT("pad")+N(I));
            Click(Action::Raise);break;
        case 2:
            OK=Panel(I)&&B.Coins==Left&&B.Towers[I].Rank==2&&!B.Offer(I).Available();
            if(const auto* Area=Find(Action::SpecialB))TestPointer=Area->Center();
            break;
        case 3:
            if(I==9)Capture(TEXT("missing"));
            if(I==7)Capture(TEXT("top"));
            Click(Action::SpecialB);break;
        case 4:
            OK=Panel(I)&&B.Coins==Left&&B.Towers[I].Rank==2&&B.Undo.Num()==1;
            Click(28);break;
        }
    }else if(Phase<SwitchSteps){
        // The two nearest towers must remain selectable without closing a wheel.
        switch(Phase-CrowdSteps){
        case 0: Click(Action::Site+2);break;
        case 1:
            OK=Panel(2)&&B.Coins==106;
            if(const auto* Arrow=Find(Action::Raise))TestPointer=Arrow->Center();
            break;
        case 2:
            OK=Panel(2)&&B.PreviewUpgrade&&B.Undo.IsEmpty()&&B.Coins==106;
            Capture(TEXT("crowd_hover"));Click(Action::LevelPin+4);break;
        case 3:
            OK=Panel(4)&&!B.PreviewUpgrade&&B.Undo.IsEmpty()&&B.Coins==106;
            Capture(TEXT("switched"));Click(Action::Site+2);break;
        case 4:
            OK=Panel(2)&&B.Undo.IsEmpty()&&B.Coins==106;
            Capture(TEXT("crowd"));Click(Action::Close);break;
        }
    }else if(Phase<FinalSteps){
        const int Idx=(Phase-SwitchSteps)/9,Kind=Idx/2,Branch=Idx%2+1;
        const int Tier2=B.Types[Kind].Cost+B.Types[Kind].Up;
        const int Tier3=Tier2+B.Types[Kind].Master;
        switch((Phase-SwitchSteps)%9){
        case 0:
            B.Init();B.Coins=600;B.Pick(Kind);B.Build(2);B.Cancel();
            B.FX.Reset();B.Words.Reset();break;
        case 1: Click(Action::Site+2);break;
        case 2: OK=Panel(2);Click(Action::Raise);break;
        case 3: OK=Panel(2)&&B.Towers[2].Rank==2;Press();break;
        case 4: OK=B.Towers[2].Rank==2&&B.Coins==600-Tier2;break;
        case 5:
            OK=Panel(2)&&B.Coins==600-Tier2&&B.Towers[2].Rank==2;
            if(Branch==1)Capture(TEXT("paths")+N(Kind));
            Click(Branch==1?Action::SpecialA:Action::SpecialB);break;
        case 6:
            OK=Panel(2)&&B.Towers[2].Is(Kind,Branch)&&B.Coins==600-Tier3;
            Key(EKeys::U);break;
        case 7:
            OK=Panel(2)&&B.Coins==600-Tier3&&B.Towers[2].Rank==3;
            Key(EKeys::U,false);Click(Action::Sell);break;
        case 8: OK=B.Coins==600&&B.Towers[2].Kind<0&&B.Selected<0;break;
        }
    }else switch(Phase-FinalSteps){
    case 0:
        B.Init();B.Pick(0);B.Build(9);B.Cancel();B.FX.Reset();B.Words.Reset();
        TestPointer=P(-999,-999);break;
    case 1: Key(EKeys::U);break;
    case 2:
        Key(EKeys::U,false);OK=Panel(9)&&B.Towers[9].Rank==1&&B.Coins==B.Budget-B.Types[0].Cost;
        Zoom=TargetZoom=1.39;break;
    case 3: OK=Panel(9);Click(Action::Raise);break;
    case 4: OK=Panel(9)&&B.Towers[9].Rank==2;Capture(TEXT("edge"));Click(Action::Close);break;
    case 5: OK=B.Selected<0;ResetCamera();break;
    case 6: Click(25);break;
    case 7: OK=B.Fighting;Click(25);break;
    case 8: OK=B.Hold;Click(Action::Site+9);break;
    case 9: OK=Panel(9);Click(Action::Sell);break;
    case 10: OK=B.ArmSell>B.T&&B.Towers[9].Kind==0;Click(Action::Sell);break;
    case 11:
        OK=B.Selected<0&&B.Towers[9].Kind<0&&B.Coins==B.Budget-(B.Types[0].Cost+B.Types[0].Up)+(B.Types[0].Cost+B.Types[0].Up)*72/100;
        B.Init();B.Pick(2);B.Build(0);B.Cancel();B.FX.Reset();B.Words.Reset();break;
    case 12: Click(Action::Site);break;
    case 13: OK=Panel(0);Click(Action::Target+Heavy);break;
    case 14: OK=B.Towers[0].Focus==Heavy;Click(Action::Target+Swift);break;
    case 15: OK=B.Towers[0].Focus==Swift;Click(Action::Target+Cluster);break;
    case 16: OK=B.Towers[0].Focus==Cluster;Click(Action::Target+First);break;
    case 17:
        OK=B.Towers[0].Focus==First&&B.Coins==B.Budget-B.Types[2].Cost;
        Zoom=TargetZoom=2.1;ViewOffset=DesiredOffset=P(650,0);break;
    case 18:
        OK=B.Selected<0&&!Find(Action::Raise)&&!Find(Action::Sell);
        ResetCamera();break;
    case 19: Finish(B.Selected<0&&B.Coins==B.Budget-B.Types[2].Cost);return;
    }
    if(!OK){Finish(false);return;}
    ++Phase;
}
