#include "Audio/Mixer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"

namespace Pine::Sound
{
    namespace
    {
        struct Spec { const TCHAR* File; int Count,GapMs,Priority,Spread; float Gain; };
        constexpr Spec Details[]={
            {TEXT(""),0,0,0,0,0},
#define SF_CUE(Name,Count,Gap,Priority,Spread,Gain) {TEXT(#Name),Count,Gap,Priority,Spread,Gain},
#include "Audio/Cues.inl"
#undef SF_CUE
        };
        static_assert(UE_ARRAY_COUNT(Details)==TotalCues);
        constexpr const TCHAR* BedsOnDisk[]={TEXT("Pines"),TEXT("March"),TEXT("Colossus"),TEXT("Brook"),TEXT("Stream")};
        static_assert(UE_ARRAY_COUNT(BedsOnDisk)==BedCount);
        inline float Move(float Current,float Target,float Delta){
            return Current+FMath::Clamp(Target-Current,-Delta,Delta);
        }
        inline int16 Limit(float Sample){
            // The knee is outside the normal range. Dense volleys cannot clip
            // even at 100% on all three buses.
            const float Over=FMath::Abs(Sample)-.73f;
            if(Over>0.f)Sample=(Sample<0.f?-1.f:1.f)*(.73f+.22f*Over/(Over+.22f));
            return static_cast<int16>(Sample*32767.f);
        }
        inline bool Score(Sfx Id){return Id==Success||Id==Lost;}
    }

    bool Clip::Read(const FString& Name)
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("Soundscape")/(Name+TEXT(".wav"));
        TArray<uint8> Bytes;
        // PrepareSound.py writes canonical little-endian, interleaved PCM16.
        // Reject truncated assets and unsupported formats before playback.
        auto U16=[&](int N){return int(Bytes[N])|(int(Bytes[N+1])<<8);};
        auto U32=[&](int N){return uint32(U16(N))|(uint32(U16(N+2))<<16);};
        if(!FFileHelper::LoadFileToArray(Bytes,*File)||Bytes.Num()<52||Bytes.Num()%4||
           FMemory::Memcmp(Bytes.GetData(),"RIFF",4)||FMemory::Memcmp(Bytes.GetData()+8,"WAVEfmt ",8)||
           U32(16)!=16||U16(20)!=1||U16(22)!=2||U32(24)!=Rate||U16(32)!=4||U16(34)!=16||
           FMemory::Memcmp(Bytes.GetData()+36,"data",4)||U32(40)!=uint32(Bytes.Num()-44)){
            UE_LOG(LogTemp,Warning,TEXT("PINE_SOUND invalid PCM %s"),*Name);
            return false;
        }
        PCM.SetNumUninitialized((Bytes.Num()-44)/2);
        FMemory::Memcpy(PCM.GetData(),Bytes.GetData()+44,Bytes.Num()-44);
        return true;
    }
    bool Library::Load()
    {
        bool OK=true;
        int Total=0;
        for(int I=0;I<BedCount;++I)OK=Beds[I].Read(BedsOnDisk[I])&&OK;
        for(int I=1;I<TotalCues;++I){
            const Spec& Row=Details[I];
            Bank[I].SetNum(Row.Count);
            for(int J=0;J<Row.Count;++J){
                OK=Bank[I][J].Read(FString(Row.File)+FString::FromInt(J+1))&&OK;
                ++Total;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("PINE_SOUND assets=%d beds=%d stereo=%d loaded=%d"),Total,BedCount,Rate,int(OK));
        return OK;
    }
    void Mixer::Set(const Scene& In)
    {
        FScopeLock Lock(&Guard);
        Requested=In;
    }
    void Mixer::Send(Trigger In)
    {
        if(In.Kind<=Quiet||In.Kind>=TotalCues)return;
        FScopeLock Lock(&Guard);
        if(Pending.Num()<48){Pending.Add(In);return;}
        for(auto& Entry:Pending)if(Details[Entry.Kind].Priority<Details[In.Kind].Priority){Entry=In;return;}
    }

    void Mixer::Start(const Trigger& Note)
    {
        const auto Id=Note.Kind;
        const auto& Rule=Details[Id];
        if(ReadyAt[Id]>Frame||Assets.Bank[Id].IsEmpty())return;
        if(Voices.Num()>=24){
            int Lowest=0;
            for(int I=1;I<Voices.Num();++I)
                if(Details[Voices[I].Kind].Priority<Details[Voices[Lowest].Kind].Priority)Lowest=I;
            if(Rule.Priority<=Details[Voices[Lowest].Kind].Priority)return;
            Voices.RemoveAtSwap(Lowest,1,EAllowShrinking::No);
        }
        int Choice=0;
        if(Rule.Count>1){
            Choice=Random.RandRange(0,Rule.Count-1-(Played[Id]>0?1:0));
            if(Played[Id]&&Choice>=LastTake[Id])++Choice;
        }
        const auto& Asset=Assets.Bank[Id][Choice];
        if(Asset.Frames()<2)return;
        ++Played[Id];LastTake[Id]=Choice;
        ReadyAt[Id]=Frame+Rule.GapMs*Rate/1000;
        float Pitch=1.f+Random.FRandRange(-.01f*Rule.Spread,.01f*Rule.Spread);
        if(Id==Fire||Id==Cannon||Id==RayHit)Pitch+=float(Note.Rank-1)*(Id==Cannon?-.049f:.043f);
        // A rapid repeat should read as a volley, without pushing out the
        // melody or alerts. Count only this material's overlapping tails.
        float Density=1.f;
        if(Rule.Priority<=3){
            int Active=0;
            for(const auto& Vc:Voices)if(Vc.Kind==Id)++Active;
            Density=1.f/FMath::Sqrt(1.f+.61f*Active);
        }
        const float Gain=Rule.Gain*Note.Strength*Density*Random.FRandRange(Rule.Spread?.89f:1.f,1.f);
        const float Pan=FMath::Clamp(Note.Pan,-.78f,.78f);
        Voices.Add({&Asset,Id,0.f,Pitch,Gain*FMath::Sqrt(1.f-Pan),Gain*FMath::Sqrt(1.f+Pan)});
        if(Rule.Priority>=5||Id==Specialize||Id==Chime)
            DuckUntil=FMath::Max(DuckUntil,Frame+(Score(Id)?Rate:Rate*43/100));
    }

    void Mixer::Render(int16* Out,int Frames)
    {
        Scene S;
        Events Batch;
        {
            FScopeLock Lock(&Guard);
            S=Requested;Batch=Pending;Pending.Reset();
        }
        if(!S.Muted){
            for(const Trigger& Note:Batch)
                if(Score(Note.Kind)?S.Music>0:S.Effects>0)Start(Note);
        }
        const bool Ending=S.Theme==INDEX_NONE;
        const float ThemeRate=1.f/(Rate*(Ending?.30f:1.24f));
        const float Focus=S.Paused?.49f:1.f;
        const float Wind=S.Theme==Pines?1.f:.52f;
        constexpr float Ramp=1.f/(Rate*.035f);
        for(int N=0;N<Frames;++N,++Frame){
            Volume=Move(Volume,S.Muted?0.f:1.f,1.f/(Rate*.018f));
            Music=Move(Music,S.Music,Ramp);
            FX=Move(FX,S.Effects,Ramp);
            Air=Move(Air,S.Ambience,Ramp);
            Water=Move(Water,S.Water,1.f/(Rate*.23f));
            const bool Lower=Frame<DuckUntil;
            Sidechain=Move(Sidechain,Lower?.52f:1.f,1.f/(Rate*(Lower?.08f:.92f)));
            float L=0,R=0;
            for(int I=0;I<BedCount;++I){
                const Clip& Sound=Assets.Beds[I];
                if(!Sound.Frames())continue;
                const bool IsMusic=I<=Colossus;
                const float Target=IsMusic?(S.Theme==I?Focus:0.f):Focus*Wind;
                float& Gain=Levels[I];
                Gain=Move(Gain,Target,IsMusic?ThemeRate:1.f/(Rate*.85f));
                if(Gain<=0)continue;
                const int Pos=Cursor[I]*2;
                const float Amplitude=IsMusic?Music*Sidechain*(Gain*(1.5f-.5f*Gain)):
                    Air*Gain*(I==Stream?Water*.73f:.68f);
                L+=Sound.PCM[Pos]*Amplitude;
                R+=Sound.PCM[Pos+1]*Amplitude*(I==Stream?.63f:1.f);
                if(++Cursor[I]>=Sound.Frames())Cursor[I]=0;
            }
            for(int J=Voices.Num()-1;J>=0;--J){
                auto& Vc=Voices[J];
                const Clip& Sound=*Vc.Source;
                const int Base=int(Vc.Position);
                const int16* Q=Sound.PCM.GetData()+Base*2;
                const float Alpha=Vc.Position-Base;
                // A rapid retry or return to the title must not play the
                // rest of the result fanfare over the next deployment.
                if(Score(Vc.Kind)&&!Ending)Vc.Tail=Move(Vc.Tail,0.f,1.f/(Rate*.22f));
                const float Bus=Score(Vc.Kind)?Music*Vc.Tail:(Details[Vc.Kind].Priority>=4?FX:FX*Focus);
                L+=(Q[0]+(Q[2]-Q[0])*Alpha)*Vc.L*Bus;
                R+=(Q[1]+(Q[3]-Q[1])*Alpha)*Vc.R*Bus;
                Vc.Position+=Vc.Speed;
                if(Vc.Position>=Sound.Frames()-1||(Volume==0.f&&S.Muted)||Bus==0.f)
                    Voices.RemoveAtSwap(J,1,EAllowShrinking::No);
            }
            Out[2*N]=Limit(L*(Volume/32768.f));
            Out[2*N+1]=Limit(R*(Volume/32768.f));
        }
    }
}
