#include "Core/Session.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
using namespace Pine;
namespace
{
    bool ProbeMixer(const Sound::Library& Assets)
    {
        using namespace Pine::Sound;
        int Checks=0;
#define AUDIT_AUDIO(Condition) do {++Checks;if(!(Condition)){ UE_LOG(LogTemp,Error,TEXT("PINE_SOUND check=%d line=%d"),Checks,__LINE__);return false;}}while(0)
        TArray<int16> PCM;
        auto Run=[&](Mixer& M,int Count){
            PCM.SetNumUninitialized(Count*2);
            M.Render(PCM.GetData(),Count);
            int Peak=0;
            for(int16 Sample:PCM)Peak=FMath::Max(Peak,FMath::Abs(int(Sample)));
            return Peak;
        };
        Scene S;
        S.Ambience=S.Music=0;S.Effects=1;
        Mixer M(Assets);
        M.Set(S);
        AUDIT_AUDIO(Run(M,Rate/4)==0);
        for(int I=0;I<12;++I){
            M.Send({Fire,-.74f});M.Send({RayHit});M.Send({Cannon,.75f});M.Send({Step});
        }
        AUDIT_AUDIO(Run(M,Rate/20)>800);
        AUDIT_AUDIO(M.Starts(Fire)==1&&M.Starts(RayHit)==1&&M.Starts(Cannon)==1&&M.Starts(Step)==1);
        const int First=M.TakeIndex(Fire);
        M.Send({Fire});Run(M,Rate/10);AUDIT_AUDIO(M.Starts(Fire)==1);
        M.Send({Fire});Run(M,Rate/10);AUDIT_AUDIO(M.Starts(Fire)==2&&M.TakeIndex(Fire)!=First);
        for(int Id=1;Id<TotalCues;++Id)M.Send({Sfx(Id)});
        AUDIT_AUDIO(Run(M,Rate/12)<31200&&M.VoiceCount()<=24);
        S.Muted=true;M.Set(S);Run(M,Rate/10);M.Send({Burst});
        AUDIT_AUDIO(Run(M,Rate/5)==0&&M.VoiceCount()==0);
        S.Muted=false;S.Effects=0;M.Set(S);M.Send({Damage});M.Send({Touch});
        AUDIT_AUDIO(Run(M,Rate/5)==0);
        S.Ambience=1;M.Set(S);AUDIT_AUDIO(Run(M,Rate)>20);
        S.Ambience=0;S.Music=1;M.Set(S);AUDIT_AUDIO(Run(M,Rate)>200);
        const int Was=M.Position(Pines);
        S.Theme=Sound::March;M.Set(S);Run(M,Rate*2);
        AUDIT_AUDIO(M.Position(Pines)!=Was&&M.Position(Sound::March)==Rate*2);
        const int Holding=M.Position(Pines);
        Run(M,Rate/5);AUDIT_AUDIO(M.Position(Pines)==Holding);
        S.Theme=Colossus;M.Set(S);Run(M,Rate);
        AUDIT_AUDIO(M.Position(Colossus)==Rate);
        S.Theme=Pines;M.Set(S);Run(M,Rate/2);AUDIT_AUDIO(M.Position(Pines)==Holding+Rate/2);
        // Every loop must return to the same PCM after its exact period.
        // The first two seconds are allowed for the initial volume ramp.
        for(int I=0;I<=Colossus;++I){
            Mixer Loop(Assets);
            S.Theme=I;Loop.Set(S);Run(Loop,Rate*2);
            Run(Loop,512);const auto Reference=PCM;
            Run(Loop,Assets.Beds[I].Frames()-512);Run(Loop,512);
            AUDIT_AUDIO(Reference==PCM);
        }
        for(int I=1;I<TotalCues;++I){
            Mixer Solo(Assets);
            S.Theme=INDEX_NONE;S.Music=S.Effects=1;Solo.Set(S);
            Run(Solo,Rate/10);Solo.Send({Sfx(I)});
            AUDIT_AUDIO(Run(Solo,Rate/2)>120);
        }
        Mixer Restart(Assets);
        S.Theme=INDEX_NONE;Restart.Set(S);Restart.Send({Success});Run(Restart,Rate/2);
        AUDIT_AUDIO(Restart.VoiceCount()==1);
        S.Theme=Pines;Restart.Set(S);Run(Restart,Rate/3);
        AUDIT_AUDIO(Restart.VoiceCount()==0&&Restart.Position(Pines)>0);
        S.Theme=INDEX_NONE;
        auto Bias=[&](float Pan){
            Mixer Direction(Assets);
            Direction.Set(S);Run(Direction,Rate/10);
            Direction.Send({Fire,Pan});Run(Direction,Rate/3);
            double Left=0,Right=0;
            for(int I=0;I<PCM.Num();I+=2){Left+=FMath::Square(double(PCM[I]));Right+=FMath::Square(double(PCM[I+1]));}
            return Left/FMath::Max(1.,Right);
        };
        AUDIT_AUDIO(Bias(-.72f)>2.&&Bias(.72f)<.5);
        UE_LOG(LogTemp,Display,TEXT("PINE_SOUND checks=%d loop=3 mute=1 stereo=1"),Checks);
#undef AUDIT_AUDIO
        return true;
    }
}

void FPassSession::CheckSound(APassTable& Table)
{
    if(TestTime<.86||TestTime<NextAction)return;
    NextAction=TestTime+.16;
    bool OK=true;
    auto Key=[&](FKey K,bool Press=true){
        Table.PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Press?IE_Pressed:IE_Released,Press?1.f:0.f));
    };
    auto Point=[&](int Id,double Fraction=.5){
        for(const Zone& Spot:Zones)if(Spot.Id==Id){
            const auto& A=Spot.Bounds;
            TestPointer={A.X+16+(A.W-32)*Fraction,A.Center().Y};
            return;
        }
        OK=false;
    };
    auto Click=[&](int Id,double Fraction=.5){
        Point(Id,Fraction);Key(EKeys::LeftMouseButton);TestMouseUp=true;
    };
    auto& P0=*Table.Records;
    const int Slider=Action::Volume;
    switch(Phase){
    case 0:
        OK=Audio&&AssetsReady&&Page==EViewPage::Title&&P0.Level(0)==60&&P0.Level(1)==80&&P0.Level(2)==45;
        if(OK&&!Audio->SilentProbe)OK=ProbeMixer(Audio->Assets);
        Click(Action::Settings);break;
    case 1: OK=Page==EViewPage::Settings;Capture(TEXT("sound"));Click(Slider,0.);break;
    case 2: OK=P0.MusicVolume==0&&P0.EffectsVolume==80;Click(Slider,1.);break;
    case 3: OK=P0.MusicVolume==100;Point(Slider+1,.25);Key(EKeys::LeftMouseButton);break;
    case 4: OK=P0.EffectsVolume==25&&Slide==1;Point(Slider+1,.75);break;
    case 5: OK=P0.EffectsVolume==75&&Slide==1;Key(EKeys::LeftMouseButton,false);break;
    case 6: OK=Slide==-1;Click(Slider+2,0.);break;
    case 7: OK=P0.NatureVolume==0;Key(EKeys::M);break;
    case 8: OK=P0.Muted;Key(EKeys::M,false);Capture(TEXT("muted"));Click(103);break;
    case 9: OK=!P0.Muted&&P0.EffectsVolume==75&&P0.NatureVolume==0;Click(Slider,.60);break;
    case 10: OK=P0.MusicVolume==60;Key(EKeys::Tab);break;
    case 11: OK=NavId==110;Key(EKeys::Tab,false);break;
    case 12:case 14:case 16:case 18:case 20: Key(EKeys::Tab);break;
    case 13:case 15:case 17:case 19: Key(EKeys::Tab,false);break;
    case 21: OK=NavId==Slider;Key(EKeys::Tab,false);Key(EKeys::Left);break;
    case 22: OK=NavId==Slider&&P0.MusicVolume==55;Key(EKeys::Left,false);Key(EKeys::Right);break;
    case 23: OK=NavId==Slider&&P0.MusicVolume==60;Key(EKeys::Right,false);Key(EKeys::End);break;
    case 24: OK=P0.MusicVolume==100;Key(EKeys::End,false);Key(EKeys::Home);break;
    case 25: OK=P0.MusicVolume==0;Key(EKeys::Home,false);Click(Slider+2,.35);break;
    case 26:{
        TArray<uint8> Bytes;
        OK=P0.NatureVolume==35&&UGameplayStatics::SaveGameToMemory(&P0,Bytes);
        auto* SavedProfile=OK?Cast<UPassProfile>(UGameplayStatics::LoadGameFromMemory(Bytes)):nullptr;
        OK=SavedProfile&&SavedProfile->MusicVolume==0&&SavedProfile->EffectsVolume==75&&
            SavedProfile->NatureVolume==35&&!SavedProfile->Muted;
        Click(110);break;
    }
    case 27:
        OK=Page==EViewPage::Title;
        if(Audio&&Audio->SilentProbe){
            UE_LOG(LogTemp,Display,TEXT("PINE_SOUND device frames=%llu nonzero=%llu"),Audio->Rendered.Load(),Audio->Audible.Load());
            OK=OK&&Audio->Rendered.Load()>Sound::Rate/2&&Audio->Audible.Load()>512;
        }
        Finish(OK);return;
    default:OK=false;break;
    }
    if(!OK){Finish(false);return;}
    ++Phase;
}
