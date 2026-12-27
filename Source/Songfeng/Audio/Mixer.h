#pragma once
#include "Core/Types.h"
#include "HAL/CriticalSection.h"

namespace Pine::Sound
{
    constexpr int Rate=32000;
    enum Bed { Pines, March, Colossus, Brook, Stream, BedCount };
    struct Scene
    {
        int Theme=Pines; // INDEX_NONE for the result stinger
        float Music=.60f,Effects=.80f,Ambience=.45f;
        float Water=.64f;
        bool Muted=false,Paused=false;
    };
    struct Trigger { Sfx Kind; float Pan=0,Strength=1; int Rank=1; };
    struct Clip {
        TArray<int16> PCM;
        int Frames()const{return PCM.Num()/2;}
        bool Read(const FString& Name);
    };
    struct Library {
        Clip Beds[BedCount];
        TArray<Clip> Bank[TotalCues];
        bool Load();
    };

    // Gameplay publishes only a small snapshot and a bounded list of cues.
    // Playback cursors and the voice pool belong exclusively to one consumer,
    // either the Unreal audio renderer or an offline capture.
    class Mixer
    {
    public:
        explicit Mixer(const Library& In):Assets(In){}
        void Set(const Scene& In);
        void Send(Trigger In);
        void Render(int16* Out,int Frames);
        int VoiceCount()const{return Voices.Num();}
        int Position(int Index)const{return Cursor[Index];}
        int Starts(Sfx Kind)const{return Played[Kind];}
        int TakeIndex(Sfx Kind)const{return LastTake[Kind];}
    private:
        struct Voice {
            const Clip* Source;
            Sfx Kind;
            float Position,Speed,L,R,Tail=1.f;
        };
        const Library& Assets;
        using Events=TArray<Trigger,TInlineAllocator<48>>;
        FCriticalSection Guard;
        Scene Requested;
        Events Pending;
        TArray<Voice,TInlineAllocator<24>> Voices;
        FRandomStream Random{371107};
        int Cursor[BedCount]{},Played[TotalCues]{},LastTake[TotalCues]{};
        int64 Frame=0,ReadyAt[TotalCues]{},DuckUntil=0;
        float Levels[BedCount]{},Volume=0,FX=0,Music=0,Air=0,Sidechain=1,Water=0;
        void Start(const Trigger& Note);
    };

    // Assets outlive the mixer, including audio callbacks finishing after a
    // level closes. No audio thread ever dereferences the world or profile.
    struct Engine {
        Library Assets;
        Mixer Mix{Assets};
        bool SilentProbe=false;
        TAtomic<uint64> Rendered{0},Audible{0};
    };
    using EnginePtr=TSharedPtr<Engine, ESPMode::ThreadSafe>;
}
