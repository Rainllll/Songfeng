#pragma once
#include "Core/Form.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "Dom/JsonObject.h"

namespace Pine
{
    enum Outcome { Playing, Victory, Defeat };
    enum Sfx {
        Quiet,
#define SF_CUE(Name,Count,Gap,Priority,Spread,Gain) Name,
#include "Audio/Cues.inl"
#undef SF_CUE
        TotalCues
    };
    struct SoundEvent {
        Sfx Kind;
        P Position{0,0};
        bool Spatial=false;
        int Rank=1;
    };
    struct Camera
    {
        V Center{0,0,0};
        double Width=3490, Pitch=55, Yaw=-90, Fov=30;
        double Light=3.5, Bounce=1.45, Bloom=.36;
        uint32 Key=0xFFE1B3, Ambient=0xACD9FF;
    };
    // Opaque, unlit, glow, and a shared translucent section per layer. Fixed batches are rebuilt only when
    // the board changes. Animated batches are regenerated at render time.
    struct Layer { Mesh Solid,Light,Glow,Veil; };
    struct Box2
    {
        double X,Y,W,H;
        bool Has(P Q)const{return Q.X>=X&&Q.Y>=Y&&Q.X<X+W&&Q.Y<Y+H;}
        P Center()const{return P(X+W*.5,Y+H*.5);}
    };
    // Board commands occupy 20..39. Keep the site, purchase and target actions distinct.
    namespace Action
    {
        constexpr int Site=40, Purchase=50, Target=60, Redo=33;
        // 23 and 24 are already bound to upgrade and sell.
        constexpr int Shop(int Kind){return Kind<3?20+Kind:210+(Kind-3);}
        constexpr int Raise=23, SpecialA=34, SpecialB=30, Sell=24, Close=32, Mastery=35, LevelPin=80;
        constexpr int Intel=160, Review=170, ReviewBack=171, FinalView=172, RetryView=173, ReviewSite=180;
        constexpr int Settings=117, Display=118, Quality=120, BookTab=130, GuideTower=140, Volume=150, Chapter=190, Campaign=200;
    }
    struct Zone {
        Box2 Bounds;
        int Id;
        bool Circle=false;
        bool Has(P Q)const {
            if(Circle)return (Q-Bounds.Center()).SizeSquared()<=FMath::Square(Bounds.W*.5);
            return Bounds.Has(Q);
        }
    };
    struct Controls
    {
        APlayerController* PC=nullptr;
        P Pointer{-999,-999}, World{99999,99999}, Stick{0,0};
        int Button=-1,Over=-1;
        bool Left=false, Right=false, Held=false, Simulated=false;
        TArray<FKey> Pressed;
        bool Tap(const FKey& Key) const {return Simulated ? Pressed.Contains(Key) : PC && PC->WasInputKeyJustPressed(Key);}
        bool Down(const FKey& Key) const {return !Simulated && PC && PC->IsInputKeyDown(Key);}
        bool ClickMap()const{return Button<0 && Left;}
        bool Accept()const{return Tap(EKeys::Enter)||Tap(EKeys::SpaceBar);}
        int Number() const {
            static const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(int i=0;i<9;i++)if(Tap(Keys[i]))return i+1;
            return 0;
        }
        void Press(const FKey& Key){Pressed.Add(Key);}
        void ClickAt(P Where){World=Where;Left=true;Button=-1;}
    };
    struct Pen;
    using Json = TSharedPtr<FJsonObject>;
    Json ReadDesign(const TCHAR* Name);
    double Num(const Json& Obj,const TCHAR* Field,double Default,double Low,double High);
    FString Word(const Json& Obj,const TCHAR* Field,const TCHAR* Default);
    inline FString N(int NumValue){return FString::FromInt(NumValue);}
    inline FString Timestamp(double Sec){
        int T=FMath::Max(0,FMath::CeilToInt(Sec));
        return FString::Printf(TEXT("%02d:%02d"),T/60,T%60);
    }
}
