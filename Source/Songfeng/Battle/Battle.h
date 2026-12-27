#pragma once
#include "Core/Types.h"

namespace Pine
{
    constexpr double TickStep=1./60.;
    constexpr int SiteCount=10;
    constexpr int MaxTowerLevel=3;
    struct UpgradeStep {
        int Level=0,Path=0,Cost=0,Missing=0;
        double Power=0,Interval=0,Range=0;
        bool Available()const{return Level>0&&Missing==0;}
    };
    constexpr int WaveCount=5;
    constexpr int ChapterCount=2;
    inline const TCHAR* const Chapters[ChapterCount]={TEXT("松风关"),TEXT("寒川渡")};
    inline const TCHAR* const Bridges[2]={TEXT("北桥"),TEXT("南桥")};
    inline constexpr uint32 RouteColors[2]={0xFFD17E,0x77E5FA};
    constexpr uint32 Hues[3]={0xFFD478,0xFF915A,0x71EAFF};
    constexpr uint32 Uniforms[4]={0xF68965,0xF9A5F2,0xB5B7FB,0xFFB455};
    inline double UnitHeight(int Kind){return Kind==3?312:Kind==2?161:Kind==1?121:143;}
    enum AimMode { First, Heavy, Swift, Cluster, ModeCount };
    inline const TCHAR* const Priorities[]={TEXT("最前"),TEXT("强敌"),TEXT("快兵"),TEXT("密集")};
    inline const TCHAR* const Titles[3][2]={
        {TEXT("连珠"),TEXT("破甲")},{TEXT("灼地"),TEXT("震山")},{TEXT("朔风"),TEXT("霜印")}
    };
    inline const TCHAR* const Details[3][2]={
        {TEXT("额外两箭，各 65%"),TEXT("无视护甲，伤害 +30%")},
        {TEXT("留下 2 秒燃烧区"),TEXT("震晕一片，强力碎冰")},
        {TEXT("扩大冰域，减速更强"),TEXT("敌人多受 30% 伤害")}
    };
    struct Weapon { FString Name,Role; int Cost,Up,Master; double Damage,Cycle,Radius; };
    struct Soldier { FString Name; double Health,Speed,Armor; int Reward,Loss; };
    constexpr double FirstSpawnDelay=.10;
    constexpr double RageThreshold=.43;
    constexpr double RageSpeed=1.32;
    constexpr double MarkBonus=1.30;
    struct March {
        FString Title,Units,Tip,Entries;
        int ByBridge[2][4]{},Arrivals[2]{};
        int Entry(int Order)const{return Entries.IsValidIndex(Order)&&Entries[Order]=='S'?1:0;}
        double Gap=1,Scale=1;
        int Bonus=0,Counts[4]{};
        int FirstOrder[4]{};
        double FirstTime[4]{};
        int Advance(int& Sent,double& Countdown,double Step)const;
        void Schedule();
    };
    struct Rules
    {
        TArray<P> Road,Sites,SouthRoad;
        TArray<double> Distance,SouthDistance;
        // The south polyline stops at the junction. Both paths use the same final stretch.
        double SouthLen=0,MergeAt=0;
        int Chapter=0;
        bool Twin()const{return SouthLen>0;}
        int Routes()const{return Twin()?2:1;}
        double BridgeY(int Entry)const{return Entry&&Twin()?SouthRoad[0].Y:Road[0].Y;}
        double SectionLength(int Entry)const{return Entry?SouthLen:Len;}
        double RouteLength(int Entry)const{return Entry&&Twin()?SouthLen+(Len-MergeAt):Len;}
        double LeadDistance(double S,int Entry)const{return Entry&&Twin()?S+(MergeAt-SouthLen):S;}
        const TCHAR* ChapterName()const{return Chapters[Chapter];}
        TArray<March> Waves;
        Weapon Types[3];
        Soldier Troops[4];
        int Budget=0,MaxLives=12,Version=0;
        double Len=0,SkillDelay=17,SkillRadius=280,SkillDamage=320,Chill=1.55,Bonus=.43;
        int LevelFee(int Kind,int Level)const{
            const auto& W=Types[Kind];
            return Level==1?W.Cost:Level==2?W.Up:Level==MaxTowerLevel?W.Master:0;
        }
        bool Load(int Index=0);
        P Locate(double S,int Entry=0)const;
        P PathDirection(double S,int Entry=0)const;
        int Closest(P Where)const;
        double LengthInRange(P Site,double Reach)const;
    };
    // Only this wave. Lifetime stats and the save file retain their original meaning.
    struct Contribution
    {
        int Kills=0,Assists=0,BossShots=0;
        double Damage=0,Boost=0,FirstBossShot=-1,BossDamage=0;
    };
    struct MeteorPreview
    {
        int Hits=0,Iced=0,Kills=0;
        double Damage=0,Boost=0;
        bool Giant=false;
    };
    struct WaveNotes
    {
        double LastHP=0,LastMax=0,ShatterDamage=0,LastCast=-10,BossFall=-1,BossProgress=0;
        int Absorbed=0,LastEntry=0,Stopped[2]{},Breaches[2]{};
        MeteorPreview Impact;
        // When the initial tower is sold, the opening view still shows how
        // much it contributed before selling, never the replacement's kills.
        Contribution PreSale[SiteCount]{};
    };
    struct Tower
    {
        int Kind=-1,Rank=0,Path=0,Focus=First,Value=0,Serial=0;
        int Kills=0,Tracking=-1;
        double Dealt=0,Reload=0,Flash=0;
        P Aim{0,-1};
        Contribution Wave;
        bool Is(int Type,int Branch)const {return Kind==Type && Path==Branch;}
    };
    // A snapshot represents a planning phase, never a partially resolved tick.
    struct Plan
    {
        TArray<Tower> Towers;
        int Round=0,Lives=0,Coins=0,Kills=0,Leaked=0,Casts=0,Combos=0,NextSerial=1;
        int Down[4]{},Through[4]{};
        double DamageBy[4]{},CD=0;
        void DamageShares(int (&Out)[4])const;
        TArray<int32> Encode(const Rules& Data)const;
        bool Decode(const TArray<int32>& Buffer,const Rules& Data);
    };
    struct Mob
    {
        int Kind=0,Tag=0,Entry=0;
        double Dist=0,HP=0,MaxHP=0,Slow=0,Hurt=0,Freeze=.58,Stun=0,Mark=0,Lane=0,Reserve=0;
        P Pos{0,0},Direction{1,0};
        bool Angry=false;
        int FinalHit=-1,FrostSite=-1,FrostSerial=-1;
        P Impulse{0,0};
        double Pace(const Rules& D)const;
    };
    // This short-lived, non-interactive copy lives outside the combat and save arrays.
    struct Collapse
    {
        Mob Body;
        P Heading,Slide;
        double Age=0,Land=0,Fade=0,Life=0,Hand=1;
        explicit Collapse(const Mob& Unit);
        bool Frost()const{return Body.FinalHit==2||Body.Slow>0;}
        bool Explosive()const{return Body.FinalHit==1||Body.FinalHit==3;}
    };
    struct Arrow {
        P A,B; double Height,Time,Duration;
        int From,Source,Kind,Path,Tag;
        double Force;
    };
    struct Blaze {P Point; double Left,Timer,Force;int From,Source;};
    enum Visual { Dust,Flurry,Spark,Thud,Meteor,ShardBreak,Leak,Flag,Reward,Blast,Ascend };
    struct RingFX {P Point; int Type; Col Tint; double Lifetime,Radius,Age=0;};
    struct Callout {P Point; FString Label;Col Tint; double Life,Height;int Size;double Age=0;};
    enum class Event { None, Wave,Won,Lost };
    struct Pass final : Rules, Plan
    {
        TArray<Mob> Army;
        TArray<Collapse> Fallen;
        double LastThump=-1;
        TArray<Arrow> Bolts;
        TArray<Blaze> Patches;
        TArray<Plan> Undo,Redo;
        TArray<RingFX> FX;
        TArray<Callout> Words;
        Plan Opening;
        WaveNotes Notes;
        int PinnedTroop=-1,SuppressedTroop=-1;
        Event Changed=Event::None;
        Outcome End=Playing;
        bool Compare=false,Sprint=false,Armed=false;
        int SiteMenu=-1,Inspect=-1;
        P RaisedPointer{-999,-999};
        int RaisedSite=-1;
        bool PreviewUpgrade=false;
        double RaisedAt=-10;
        int VisibleKind()const{return SiteMenu>=0&&Inspect>=0?Inspect:Shop;}
        int RangeSite()const{return SiteMenu>=0?SiteMenu:Selected>=0?Selected:Hover;}
        void SiteClick(int Id);
        void Choose(int Kind);
        bool Preview=false,Fighting=false,Hold=false,Fast=false,Casting=false,Dirty=true,Store=false;
        bool Dry=false; // Fast automated runs may suppress effects but use identical rules.
        int Selected=-1,Hover=-1,Shop=0,Spawned=0,Tag=0,Best=0;
        TArray<SoundEvent,TInlineAllocator<20>> Sounds;
        int LastBonus=0,LastWounds=0,Credit=0,LastKills=0,LostKind=-1;
        double T=0,Elapsed=0,Accumulator=0,Next=0,Shake=0,TipEnd=-1,AfterWave=-10;
        double ArmSell=-5,ConfirmStart=-5,SpeedAt=-5,GoalTime=-10,LastStart=-5;
        P Ground{99990,99990};
        FString Tip;
        Col TipColor=C(0xFFE1AA);
        void Init(bool Showcase=false);
        void ResetBoard(const Plan& State);
        void Remember();
        void Restore(bool Forward=false);
        void Pick(int Id);
        void Build(int Id);
        UpgradeStep Offer(int Id,int Choice=1)const;
        void BrowseUpgrades(int Preferred=-1);
        void Upgrade(int Path);
        void Sell(bool Authorized=false);
        void SetFocus(int Mode=-1);
        bool Cancel(int Over=-1);
        void Launch();
        int StrikeCount(P Where)const;
        bool InBlast(const Mob& A,P Where)const;
        MeteorPreview Forecast(P Where)const;
        void CreditFrost(const Mob& A,double Base,double Actual);
        void ScoutInput(const Controls& In);
        int ForecastKind(const Pen& D)const;
        void EnemyRoster(Pen& D)const;
        void IntelPanel(Pen& D,int Kind)const;
        void AimReadout(Pen& D)const;
        void ImpactReadout(Pen& D)const;
        void Cast(P Where);
        void Actions(const Controls& Ctrl);
        void Update(double Dt);
        void TickBattle(double Dt);
        void StepEffects(double Dt);
        void Spawn(int Kind,int Entry=0);
        double LeadOf(const Mob& A)const{return LeadDistance(A.Dist,A.Entry);}
        void DamageUnit(Mob& Unit,double Value,int Kind,int Site,int Maker,bool CanMark=true,P Impulse=P(0,0));
        void Hit(const Arrow& Bolt);
        void Drop(int Id);
        void FireAt(int Id,int Target,double Factor);
        void AimTower(int Id,double Dt);
        void FinishWave();
        void Exclaim(const FString& Text,double Seconds=1.65,uint32 Tint=0xFFE1AA);
        void Cue(Sfx Value);
        void CueAt(Sfx Value,P Where,int Rank=1);
        void Pop(P Where,int Type,Col Tint,double Radius,double Lifetime=.4);
        void Label(P Where,const FString& Text,Col Tint,double Height=130,int Size=18,double Life=.74);
        int Targets()const{return Waves[CurrentWave()].Units.Len();}
        int CurrentWave()const{return FMath::Clamp(Round,0,Waves.Num()-1);}
        double TimeRate()const{return Hold||!Fighting?0.:Casting?.32:Sprint?4.:Fast?2.:1.;}
        int Rating()const{return End!=Victory?0:Lives==MaxLives?3: Lives*4>=MaxLives*3 ?2:1;}
        int Score()const;
        int Price(int Id)const;
        int Refund(int Id)const;
        double Reach(int Id)const;
        bool CanUpgrade(int Id)const{return Towers.IsValidIndex(Id)&&Towers[Id].Kind>=0&&Towers[Id].Rank>=1&&Towers[Id].Rank<MaxTowerLevel;}
        double RangeFor(int Kind,int Rank)const{return Types[Kind].Radius+(Rank-1)*33.;}
        double PowerFor(int Kind,int Rank,int Path)const{return Types[Kind].Damage*(1.+(Rank-1)*.56)*(Kind==0&&Path==2?1.3:1.);}
        double CycleFor(int Kind,int Rank)const{return Types[Kind].Cycle*(1.-(Rank-1)*.09);}
        double Attack(int Id)const;
        double Cycle(int Id)const;
        FString Audit()const;
        const Mob* Boss()const;
        void Scenery(Layer& Out)const;
        void Fortress(Layer& Out)const;
        void Structures(Layer& Out)const;
        void Animate(Layer& Out)const;
        void WinterAir(Layer& Out)const;
        void TowerBase(Layer& L,int Id)const;
        void Model(Layer& L,int Id)const;
        void Marcher(Layer& L,const Mob& Unit,const Collapse* Fall=nullptr)const;
        void Giant(Layer& L,const Mob& Unit,const Collapse* Fall=nullptr)const;
        void DrawFallen(Layer& L)const;
        void StepFallen(double Dt);
        void Particles(Layer& L)const;
        void Hud(Pen& D,bool Numbers)const;
        void MapUI(Pen& D,bool Numbers)const;
        void Toolbar(Pen& D)const;
        void Picker(Pen& D)const;
        void TowerWheel(Pen& D)const;
        void LevelBadge(Pen& D,int Id,P Foot)const;
        void Tooltip(Pen& D)const;
    };
}
