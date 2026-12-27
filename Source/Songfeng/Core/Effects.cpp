#include "Songfeng.h"
#include "Core/Session.h"
#include "Audio/PassStream.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

using namespace Pine;

int32 UPassStream::GeneratePCMData(uint8* Buffer,const int32 NumSamples)
{
    // Unreal calls this on its own render worker. A slow game frame does
    // not interrupt a sustained note, speed up music, or starve a loop.
    int16* PCM=reinterpret_cast<int16*>(Buffer);
    const int32 Count=NumSamples/2;
    if(!Source||Count<=0)return 0;
    Source->Mix.Render(PCM,Count);
    if(Source->SilentProbe){
        uint32 NonZero=0;
        for(int I=0;I<Count*2;++I)NonZero+=(PCM[I]!=0);
        Source->Audible+=NonZero;
        FMemory::Memzero(PCM,Count*4);
    }
    Source->Rendered+=Count;
    return Count*4;
}

Sound::Scene FPassSession::SoundScene(const UPassProfile& User)const
{
    Sound::Scene S;
    S.Muted=User.Muted;
    S.Music=User.MusicVolume*.01f;
    S.Effects=User.EffectsVolume*.01f;
    S.Ambience=User.NatureVolume*.01f;
    if(!Game.Preview){
        if(Game.End!=Playing&&(!Settled||Time-FinishAt<7.7))S.Theme=INDEX_NONE;
        else if(Game.Fighting)S.Theme=Game.Boss()?Sound::Colossus:Sound::March;
        S.Paused=(Game.Hold&&Page==EViewPage::Board)||Page==EViewPage::Break||
            Page==EViewPage::Guide||Page==EViewPage::Confirm||Page==EViewPage::Report||Page==EViewPage::Review;
        // The stream runs down the left side of the map. Moving the camera
        // to the east moves the water back into the distance.
        S.Water=float(FMath::Clamp(.64-ViewOffset.X/1930.+(Zoom-1.)*.055,.16,1.12));
    }
    return S;
}

void FPassSession::OpenAudio(APassTable& Table)
{
    const bool Probe=Test>=0&&FParse::Param(FCommandLine::Get(),TEXT("SFSoundDevice"));
    CaptureAudio=Test>=0&&!Film&&!Probe&&FParse::Param(FCommandLine::Get(),TEXT("SFAudioPrint"));
    const bool Offline=Film||CaptureAudio||(Test==15&&!Probe);
    if(!Offline&&(!Table.GetWorld()->GetAudioDeviceRaw()||(Test>=0&&!Probe)))return;
    Audio=MakeShared<Sound::Engine,ESPMode::ThreadSafe>();
    AssetsReady=Audio->Assets.Load();
    Audio->Mix.Set(SoundScene(*Table.Records));
    if(Offline)return;
    Audio->SilentProbe=Probe;
    auto* Stream=NewObject<UPassStream>(&Table);
    Stream->SetSampleRate(Sound::Rate);
    Stream->NumChannels=2;
    Stream->Duration=INDEFINITELY_LOOPING_DURATION;
    Stream->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Stream->Source=Audio;
    Table.SoundPlayer=UGameplayStatics::CreateSound2D(&Table,Stream,1.f,1.f,0.f,nullptr,false,false);
    if(Table.SoundPlayer)Table.SoundPlayer->Play();
    else UE_LOG(LogTemp,Warning,TEXT("PINE_SOUND unable to create audio component"));
}

void FPassSession::CloseAudio(APassTable& Table)
{
    if(IsValid(Table.SoundPlayer)){
        Table.SoundPlayer->Stop();
        Table.SoundPlayer->DestroyComponent();
        Table.SoundPlayer=nullptr;
    }
    if(CaptureAudio&&SoundPrint.Num()){
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("SoundQA");
        IFileManager::Get().MakeDirectory(*Dir,true);
        const TArrayView<const uint8> PCM(reinterpret_cast<const uint8*>(SoundPrint.GetData()),SoundPrint.Num()*2);
        FFileHelper::SaveArrayToFile(PCM,*(Dir/TEXT("Session.pcm")));
        FString Report;
#define SF_CUE(Name,Count,Gap,Priority,Spread,Gain) Report+=FString::Printf(TEXT("%s,%d\n"),TEXT(#Name),Audio->Mix.Starts(Name));
#include "Audio/Cues.inl"
#undef SF_CUE
        FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("Events.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    Audio.Reset();
}

void APassTable::PlayCue(int Kind)
{
    if(!Room||!Room->Audio||Kind<=Quiet||Kind>=TotalCues||(Room->Film&&!Room->Recording))return;
    Room->Audio->Mix.Send({Sfx(Kind)});
}

void FPassSession::MixFrame(APassTable& Table,double Delta)
{
    if(!Audio||(Film&&!Recording)){
        Game.Sounds.Reset();return;
    }
    auto& Mix=Audio->Mix;
    Mix.Set(SoundScene(*Table.Records));
    for(const SoundEvent& Note:Game.Sounds){
        float Pan=0,Amplitude=1;
        if(Note.Spatial){
            const P Offset=Note.Position-ViewOffset;
            const double Side=(Offset.X*.9954+Offset.Y*.0958)*Zoom/1745.;
            Pan=float(FMath::Clamp(Side*.66,-.76,.76));
            Amplitude=float(FMath::Clamp(1.08-.16*FMath::Abs(Side),.54,1.04));
        }
        Mix.Send({Note.Kind,Pan,Amplitude,Note.Rank});
    }
    Game.Sounds.Reset();
    if(Film){
        const int Count=FilmFrame*Sound::Rate/(Test==27||Test==29?60:30)-Samples.Num()/2;
        if(Count>0){
            const int Index=Samples.AddUninitialized(Count*2);
            Mix.Render(Samples.GetData()+Index,Count);
        }
    }else if(CaptureAudio){
        AudioFraction+=Delta*Sound::Rate;
        const int Count=int(AudioFraction);
        AudioFraction-=Count;
        const int Index=SoundPrint.AddUninitialized(Count*2);
        Mix.Render(SoundPrint.GetData()+Index,Count);
    }
}
