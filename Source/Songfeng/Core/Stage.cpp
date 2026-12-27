#include "Songfeng.h"
#include "Core/Session.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/ObjectSaveContext.h"
#include "Containers/Ticker.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundWaveProcedural.h"

using namespace Pine;
namespace
{
    constexpr const TCHAR* SongfengRecordName=TEXT("Songfeng_Campaign_02");
    void Lighting(APassTable& Table,const Camera& Cam){
        Table.Sun->SetRelativeRotation(FRotator(-52,41,0));
        Table.Fill->SetRelativeRotation(FRotator(-42,-137,0));
        Table.Sun->SetShadowBias(.32f);
        Table.Sun->SetShadowSlopeBias(.37f);
        Table.Sun->SetCascadeDistributionExponent(1.f);
        Table.Sun->SetCascadeTransitionFraction(.12f);
        Table.Sun->SetDynamicShadowDistanceMovableLight(11450);
        Table.Sun->SetLightSourceAngle(2.2f);
        Table.Sun->SetIntensity(Cam.Light);
        Table.Sun->SetLightColor(C(Cam.Key),false);
        Table.Fill->SetIntensity(Cam.Bounce);
        Table.Fill->SetLightColor(C(Cam.Ambient),false);
    }
    void Push(APassTable& Table,Layer& Out,int First){
        Out.Solid.Send(Table.Parts[First],Table.Finishes[First]);
        Out.Light.Send(Table.Parts[First+1],Table.Finishes[First+1]);
        Out.Glow.Send(Table.Parts[First+2],Table.Finishes[First+2]);
        if(Table.Wash)Out.Veil.Send(Table.Parts[First+1],Table.Wash,false,1);
    }
}

APassMode::APassMode()
{
    DefaultPawnClass=APassPawn::StaticClass();
    HUDClass=APassHUD::StaticClass();
}
void APassMode::StartPlay()
{
    TActorIterator<APassTable> It(GetWorld());
    if(!It)GetWorld()->SpawnActor<APassTable>();
    Super::StartPlay();
}
APassPawn::APassPawn()
{
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    SetRootComponent(Lens);
    Lens->bUsePawnControlRotation=false;
    Lens->bConstrainAspectRatio=false;
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    auto& PP=Lens->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=0;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.45f;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.32f;
    PP.bOverride_AmbientOcclusionIntensity=true;PP.AmbientOcclusionIntensity=1.24f;
    PP.bOverride_AmbientOcclusionRadius=true;PP.AmbientOcclusionRadius=68.f;
    PP.bOverride_AmbientOcclusionRadiusInWS=true;PP.AmbientOcclusionRadiusInWS=true;
    PP.bOverride_AmbientOcclusionQuality=true;PP.AmbientOcclusionQuality=85.f;
    PP.bOverride_AmbientOcclusionPower=true;PP.AmbientOcclusionPower=1.66f;
    PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1.,1.,1.,1.035);
    PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=0;
    PP.bOverride_ColorSaturation=true;PP.ColorSaturation=FVector4(1,1,1,.975);
}
APassTable::APassTable()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Songfeng")));
    auto Add=[this](FName Item,UMaterialInterface* M,bool Shadow){
        auto* Piece=CreateDefaultSubobject<UProceduralMeshComponent>(Item);
        Piece->SetupAttachment(RootComponent);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCastShadow(Shadow);
        Parts.Add(Piece); Finishes.Add(M);
    };
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Solid(TEXT("/Game/Art/M_StoneLeaf"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Air(TEXT("/Game/Art/M_Daylight"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Game/Art/M_Spark"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cloth(TEXT("/Game/Art/M_Fabric"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Haze(TEXT("/Game/Art/M_Wash"));
    Wash=Haze.Object;
    Add(TEXT("Scenery"),Solid.Object,true);
    Add(TEXT("Inlays"),Air.Object,false);
    Add(TEXT("Lanterns"),Glow.Object,false);
    Add(TEXT("Characters"),Cloth.Object,true);
    Add(TEXT("Overlays"),Air.Object,false);
    Add(TEXT("Particles"),Glow.Object,false);
    Add(TEXT("Towers"),Cloth.Object,true);
    Add(TEXT("Crests"),Air.Object,false);
    Add(TEXT("Crystals"),Glow.Object,false);
    Sun=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
    Sun->SetupAttachment(RootComponent);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation(FRotator(-47,38,0));
    Sun->SetDynamicShadowDistanceMovableLight(10500);
    Sun->SetDynamicShadowCascades(3);
    Sun->SetLightSourceAngle(2.6f);
    Sun->SetIntensity(3.7f);
    Fill=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Fill"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRelativeRotation(FRotator(-20,-133,0));
    Fill->SetCastShadows(false);
    Fill->SetIntensity(1.35f);
}
void APassTable::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
#if WITH_EDITOR
    if(!HasAnyFlags(RF_NeedPostLoad))PreviewInEditor();
#endif
}
void APassTable::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
#if WITH_EDITOR
    PreviewInEditor();
#endif
}
#if WITH_EDITOR
void APassTable::PreviewInEditor()
{
    if(!GetWorld() || GetWorld()->WorldType!=EWorldType::Editor || IsRunningCommandlet() ||
       IsTemplate() || Parts.Num()!=9 || !Parts[0] || Parts[0]->GetNumSections()!=0)return;
    FPassSession::EditorView(*this);
}
void APassTable::PreSave(FObjectPreSaveContext Context)
{
    Super::PreSave(Context);
    for(auto& MeshPart:Parts)if(MeshPart)MeshPart->ClearAllMeshSections();
    if(!IsRunningCommandlet() && !IsTemplate() && GetWorld() && GetWorld()->WorldType==EWorldType::Editor){
        TWeakObjectPtr<APassTable> Weak(this);
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak](float){
            if(auto* Item=Weak.Get())Item->PreviewInEditor();
            return false;
        }));
    }
}
#endif
void APassTable::BeginPlay()
{
    Super::BeginPlay();
    Room=MakeShared<FPassSession>();
    Room->Setup(*this);
}
bool APassTable::SaveRecords()
{
    if(!Records || !Room || Room->SkipSave())return false;
    return UGameplayStatics::SaveGameToSlot(Records,Room->RecordTest?TEXT("Songfeng_TestProfile"):SongfengRecordName,0);
}
void APassTable::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Room)Room->CloseAudio(*this);
    Room.Reset();
    Super::EndPlay(Reason);
}
void APassTable::Tick(float Step)
{
    Super::Tick(Step);
    if(!Room)return;
    if(!PC)PC=UGameplayStatics::GetPlayerController(this,0);
    if(!Hero && PC)Hero=Cast<APassPawn>(PC->GetPawn());
    if(PC && Hero)Room->Frame(*this,FMath::Clamp<double>(Step,.0001,.083333));
}
void APassTable::PaintScreen(UCanvas* Screen){if(Room && Hero && PC)Room->Paint(*this,Screen);}
void APassTable::ExitLab(){UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);}
void APassHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas || !Canvas->SizeX || !Canvas->SizeY)return;
    if(!Stage)for(TActorIterator<APassTable> It(GetWorld());It;++It){Stage=*It;break;}
    if(Stage)Stage->PaintScreen(Canvas);
}


void FPassSession::EditorView(APassTable& Table)
{
    using namespace Pine;
    Pass Board;
    if(!Board.Load())return;
    Board.Init(true);Board.Update(.1);
    Camera Cam;
    Lighting(Table,Cam);
    Layer Base,Moving,Buildings;
    Board.Scenery(Base);Board.Structures(Buildings);Board.Animate(Moving);
    Push(Table,Base,0);Push(Table,Moving,3);Push(Table,Buildings,6);
}
void FPassSession::Setup(APassTable& Table)
{
    const TCHAR* Args=FCommandLine::Get();
    FParse::Value(Args,TEXT("SFTest="),Test);
    Shots=FParse::Param(Args,TEXT("SFShots"));
    Film=FParse::Param(Args,TEXT("SFFilm"))&&(Test==1||Test==0||Test==9||Test==13||Test==14||Test==27||Test==29);
    FParse::Value(Args,TEXT("SFStyle="),Policy);
    RecordTest=(Test==6||Test==7||Test==21||Test==22||Test==25||Test==30||Test==31)&&FParse::Param(Args,TEXT("SFSaveTest"));
    Table.Records=NewObject<UPassProfile>(&Table);
    Table.PC=UGameplayStatics::GetPlayerController(&Table,0);
    if(Table.PC){
        Table.PC->bShowMouseCursor=true;
        Table.PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        Table.Hero=Cast<APassPawn>(Table.PC->GetPawn());
    }
    for(int I=0;I<ChapterCount;++I)if(!Atlas[I].Load(I)){
        Page=EViewPage::Error;UE_LOG(LogTemp,Error,TEXT("PINE_DATA invalid chapter=%d"),I+1);return;
    }
    Prepared=true;
    Load(Table);
    int Initial=Table.Records->LastChapter+1;
    FParse::Value(Args,TEXT("SFChapter="),Initial);
    SelectChapter(Table,Initial>=1&&Initial<=ChapterCount?Initial-1:0);
    for(int I=0;I<3;++I)Table.Records->Level(I)=FMath::Clamp(Table.Records->Level(I),0,100);
    if(Test>=0)FParse::Value(Args,TEXT("SFQuality="),Table.Records->Picture);
    ApplyPicture(Table);
    if(Test==1&&Film&&FParse::Param(Args,TEXT("SFIntro"))){
        Phase=-1;
        Home(Table);
    }else if(Test==1||Test==2||Test==4||Test==6||Test==9||Test==14||Test==27||Test==28||Test==29||Test==30||FieldTest()||Test==20||Test==23||(Test<0&&FParse::Param(Args,TEXT("SFFastStart")))){
        Start(Table,Test<0&&HasSave);
    }else{
        Home(Table);
        if((Test<0||Test==25)&&FParse::Param(Args,TEXT("SFSelect")))ShowChapters(Table,Game.Chapter);
    }
    OpenAudio(Table);
    UE_LOG(LogTemp,Display,TEXT("PINE_READY test=%d save=%d style=%d maps=%d chapter=%d waves=%d"),Test,int(HasSave),Policy,ChapterCount,Game.Chapter+1,Game.Waves.Num());
}
void FPassSession::Load(APassTable& Table)
{
    if(SkipSave()||Test==6||Test==30)return;
    const TCHAR* Slot=RecordTest?TEXT("Songfeng_TestProfile"):SongfengRecordName;
    if(UGameplayStatics::DoesSaveGameExist(Slot,0)){
        auto* Profile=Cast<UPassProfile>(UGameplayStatics::LoadGameFromSlot(Slot,0));
        if(Profile&&Profile->Format==1){
            Table.Records=Profile;
            if(Profile->LastChapter<0||Profile->LastChapter>=ChapterCount)Profile->LastChapter=0;
        }
    }
}
void FPassSession::SelectChapter(APassTable& Table,int Index)
{
    check(Index>=0&&Index<ChapterCount);
    static_cast<Rules&>(Game)=Atlas[Index];
    const auto& Encoded=Table.Records->PlanFor(Index);
    Saved=Plan{};
    HasSave=Saved.Decode(Encoded,Game);
    if(!HasSave&&!Encoded.IsEmpty())SaveAlert=Time+5;
    ArtRefresh=true;
}
void FPassSession::ShowChapters(APassTable& Table,int Index)
{
    if(Page!=EViewPage::Title)Home(Table);
    HomeChapter=Game.Chapter;
    if(Table.Landscapes.IsEmpty()){
        static const TCHAR* const Names[]={TEXT("/Game/Art/T_PinePass.T_PinePass"),TEXT("/Game/Art/T_Frostford.T_Frostford")};
        static_assert(UE_ARRAY_COUNT(Names)==ChapterCount);
        for(const TCHAR* Name:Names)Table.Landscapes.Add(LoadObject<UTexture2D>(nullptr,Name));
#if WITH_EDITOR
        // A fresh DDC may still be compiling the preview at this point. Wait
        // only on the two menu textures, never on the global shader queue.
        for(const auto& Texture:Table.Landscapes)if(Texture)Texture->BlockOnAnyAsyncBuild();
#endif
    }
    for(int I=0;I<ChapterCount;++I){
        Plan State;
        Status[I]={};
        if(State.Decode(Table.Records->PlanFor(I),Atlas[I]))
            Status[I]={State.Round,State.Coins,State.Lives};
    }
    PreviewChapter(Table,Index);
    Change(EViewPage::Chapters);
}
void FPassSession::PreviewChapter(APassTable& Table,int Index)
{
    if(Index==Game.Chapter)return;
    SelectChapter(Table,Index);
    Game.Init(true);
    Frozen=false;
}
void FPassSession::ApplyPicture(APassTable& Table)
{
    int32& Preset=Table.Records->Picture;
    if(Preset<0||Preset>2)Preset=2;
    // Never change the editor's global viewport preferences during a PIE session.
    if(!Table.GetWorld()||Table.GetWorld()->WorldType!=EWorldType::Game)return;
    const bool Fine=Preset==2,Lite=Preset==0;
    auto Set=[](const TCHAR* Name,float Value){
        IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name);
        if(!Var)return -1.f;
        Var->Set(Value,ECVF_SetByCode);
        return Var->GetFloat();
    };
    // The army is animated procedurally, so per-vertex velocity from the previous
    // tick is unavailable. For the detailed preset downsample the current frame.
    const float AA=Set(TEXT("r.AntiAliasingMethod"),Fine?1.f:2.f);
    const float Percent=Set(TEXT("r.ScreenPercentage"),Fine?135.f:Lite?80.f:100.f);
    const float Resolution=Set(TEXT("r.Shadow.MaxCSMResolution"),Fine?4096.f:Lite?1024.f:2048.f);
    Set(TEXT("r.Shadow.MaxResolution"),Fine?4096.f:Lite?1024.f:2048.f);
    Set(TEXT("r.AmbientOcclusionLevels"),Fine?2.f:Lite?0.f:1.f);
    Set(TEXT("r.BloomQuality"),Lite?2.f:4.f);
    Set(TEXT("r.TemporalAA.Quality"),Lite?1.f:2.f);
    Set(TEXT("r.Tonemapper.Sharpen"),Lite?.69f:Fine?.40f:.56f);
    Table.Sun->SetDynamicShadowCascades(Lite?2:3);
    UE_LOG(LogTemp,Display,TEXT("PINE_PICTURE quality=%d screen=%.0f shadow=%d aa=%d"),Preset,Percent,int32(Resolution),int32(AA));
}
void FPassSession::Render(APassTable& Table)
{
    // The atlas is opaque. Defer rebuilding scenery until it is needed.
    if(!Prepared||Page==EViewPage::Chapters||(Page==EViewPage::Confirm&&BeforeQuestion==EViewPage::Chapters))return;
    auto& Board=ReviewField?*ReviewField:Game;
    bool Show=Board.Preview;
    Camera Cam;Cam.Width=3490/Zoom;Cam.Pitch=52.-(Zoom-1.)*6.;Cam.Yaw=-84.5;
    Cam.Center=V(-10,-117,25)+At(ViewOffset);Cam.Fov=23.;
    Cam.Bloom=.43;Cam.Light=3.98;Cam.Bounce=2.06;Cam.Key=0xFFE6BF;Cam.Ambient=0xB7D6FF;
    if(Board.Twin()){
        Cam.Bloom=.32;Cam.Light=3.54;Cam.Bounce=2.12;
        Cam.Key=0xFFEECE;Cam.Ambient=0x95C6FF;
    }
    if(ArtRefresh){
        Layer Base; Game.Scenery(Base);Push(Table,Base,0);
        Lighting(Table,Cam);ArtRefresh=false;
    }
    if(Board.Dirty){
        Layer Buildings;Board.Structures(Buildings);Push(Table,Buildings,6);Board.Dirty=false;
    }
    int SX=1600,SY=900;
    Table.PC->GetViewportSize(SX,SY);
    double Aspect=SY>0?double(SX)/SY:16./9.;
    if(Show){
        Cam.Width=2830;Cam.Pitch=36+1.8*cos(Time*.116);Cam.Yaw=-71+4.7*sin(Time*.119);
        Cam.Center=V(311+80*sin(Time*.183),36,113);
        Cam.Fov=27;Cam.Bloom=.40;
        if(Board.Twin()){
            Cam.Center=V(103+94*sin(Time*.149),-91,73);
            Cam.Width=3240;Cam.Pitch+=6;Cam.Yaw-=7;Cam.Bloom=.3;
        }
    }
    // Native 2:1 chapter artwork. The menu uses fixed stills so that browsing
    // does not need a second live world or an extra scene capture every frame.
    if(Test==26){
        Cam.Width=3210;Cam.Pitch=51;Cam.Yaw=-87.;
        Cam.Center=V(-34,-110,14);Cam.Fov=23;
    }
    if(Test==9)FallCamera(Cam);
    if(Test==27)MarchCamera(Cam);
    if(Test==29)ShowcaseCamera(Cam);
    const double W=Cam.Width*FMath::Max(1.,Aspect*9./16.);
    double Radius=W*.5/tan(FMath::DegreesToRadians(Cam.Fov*.5));
    FRotator Facing(-Cam.Pitch,Cam.Yaw,0);
    if(Table.Records->Shake && Game.Shake>0 && Page==EViewPage::Board&&!Game.Hold)
        Cam.Center+=V(cos(Time*124),sin(Time*110),0)*Game.Shake*30;
    Table.Hero->SetActorLocationAndRotation(Cam.Center-Facing.Vector()*Radius,Facing);
    Table.Hero->Lens->SetFieldOfView(Cam.Fov);
    Table.Hero->Lens->PostProcessSettings.BloomIntensity=Cam.Bloom;
    if(Frozen && Page!=EViewPage::Board && Page!=EViewPage::Title)return;
    Frozen=(Page!=EViewPage::Board && Page!=EViewPage::Title);
    Dynamic.Solid.Reset();Dynamic.Light.Reset();Dynamic.Glow.Reset();Dynamic.Veil.Reset();
    const double Before=Test==11?FPlatformTime::Seconds():0.;
    Board.Animate(Dynamic);
    const double Created=Test==11?FPlatformTime::Seconds():0.;
    Push(Table,Dynamic,3);
    if(Test==11&&FrameNumber%240==135){
        double Pushed=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("PINE_BUDGET dynamic=%d faces=%d generate_ms=%.2f send_ms=%.2f"),
            Dynamic.Solid.Vertices.Num(),Dynamic.Solid.I.Num()/3,(Created-Before)*1000.,(Pushed-Created)*1000.);
    }
}
