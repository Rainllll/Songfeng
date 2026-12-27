#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Songfeng.generated.h"

struct FPassSession;
class UCameraComponent;
class UAudioComponent;
class UTexture2D;
class UMaterialInterface;
class UProceduralMeshComponent;
class UDirectionalLightComponent;

USTRUCT()
struct FPassProgress
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) int32 Best=0;
    UPROPERTY(SaveGame) int32 Stars=0;
    UPROPERTY(SaveGame) int32 Wins=0;
    UPROPERTY(SaveGame) TArray<int32> Checkpoint;
};

UCLASS()
class SONGFENG_API UPassProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Format=1;
    UPROPERTY(SaveGame) int32 Best=0;
    UPROPERTY(SaveGame) int32 Stars=0;
    UPROPERTY(SaveGame) int32 Wins=0;
    UPROPERTY(SaveGame) bool Muted=false;
    UPROPERTY(SaveGame) int32 MusicVolume=60;
    UPROPERTY(SaveGame) int32 EffectsVolume=80;
    UPROPERTY(SaveGame) int32 NatureVolume=45;
    int32& Level(int Index){return Index==0?MusicVolume:Index==1?EffectsVolume:NatureVolume;}
    int32 Level(int Index)const{return Index==0?MusicVolume:Index==1?EffectsVolume:NatureVolume;}
    UPROPERTY(SaveGame) bool Floating=true;
    UPROPERTY(SaveGame) bool Shake=true;
    UPROPERTY(SaveGame) int32 Picture=2;
    UPROPERTY(SaveGame) bool HelpSeen=false;
    UPROPERTY(SaveGame) TArray<int32> Checkpoint;
    // The original four fields above stay at their v0.3.6 paths for old saves.
    UPROPERTY(SaveGame) FPassProgress Frostford;
    UPROPERTY(SaveGame) int32 LastChapter=0;
    TArray<int32>& PlanFor(int Id){return Id?Frostford.Checkpoint:Checkpoint;}
    int32 BestFor(int Id)const{return Id?Frostford.Best:Best;}
    int32 StarsFor(int Id)const{return Id?Frostford.Stars:Stars;}
    int32 WinsFor(int Id)const{return Id?Frostford.Wins:Wins;}
    void Won(int Id,int Score,int Rating){
        PlanFor(Id).Reset();
        ++(Id?Frostford.Wins:Wins);
        (Id?Frostford.Stars:Stars)=FMath::Max(StarsFor(Id),Rating);
        (Id?Frostford.Best:Best)=FMath::Max(BestFor(Id),Score);
    }
};

UCLASS()
class SONGFENG_API APassPawn : public APawn
{
    GENERATED_BODY()
public:
    APassPawn();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Lens;
};

UCLASS()
class SONGFENG_API APassMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APassMode();
    virtual void StartPlay() override;
};

UCLASS()
class SONGFENG_API APassTable : public AActor
{
    GENERATED_BODY()
public:
    APassTable();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float Step) override;
    virtual void PostRegisterAllComponents() override;
    virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
    virtual void PreSave(FObjectPreSaveContext SaveContext) override;
    void PreviewInEditor();
#endif
    void PaintScreen(UCanvas* Screen);
    void PlayCue(int Kind);
    bool SaveRecords();
    void ExitLab();
    UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UDirectionalLightComponent> Fill;
    UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UProceduralMeshComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Finishes;
    UPROPERTY() TObjectPtr<UMaterialInterface> Wash;
    UPROPERTY() TObjectPtr<APassPawn> Hero;
    UPROPERTY() TObjectPtr<APlayerController> PC;
    UPROPERTY() TObjectPtr<UPassProfile> Records;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> SoundPlayer;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Landscapes;
    TSharedPtr<FPassSession> Room;
};

UCLASS()
class SONGFENG_API APassHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    UPROPERTY() TObjectPtr<APassTable> Stage;
};
