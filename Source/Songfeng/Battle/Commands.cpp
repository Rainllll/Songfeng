#include "Battle/Battle.h"
namespace Pine
{
    void Pass::Init(bool Showcase)
    {
        Plan Initial;
        Initial.Coins=Budget;Initial.Lives=MaxLives;Initial.Towers.SetNum(Sites.Num());
        Preview=Showcase;
        T=0;Fast=false;NextSerial=1;Shop=0;
        ResetBoard(Initial);
        if(Preview){
            constexpr int Kinds[]={0,1,LightningTower,2,0,BladeTower,2,1,LightningTower,BladeTower};
            for(int i=0;i<Towers.Num();i++){
                Tower& A=Towers[i];A.Kind=Kinds[i%SiteCount];A.Rank=i%3+1;
                A.Path=A.Rank==3?1+(i%2):0;
            }
            for(int i=0;i<18;i++){
                const int Entry=Twin()?i%2:0;
                Spawn(i==15?3:i%3,Entry);
                Army.Last().Dist=(i+1)*RouteLength(Entry)/19.;
            }
        }
        Store=false;Sounds.Reset();
    }
    void Pass::ResetBoard(const Plan& State)
    {
        static_cast<Plan&>(*this)=State;
        for(auto& A:Towers){A.Flash=0;A.Reload=0;A.Aim=P(0,-1);}
        Opening=static_cast<Plan&>(*this);
        Sounds.Reset();Army.Reset();Fallen.Reset();LastThump=-1;Bolts.Reset();Patches.Reset();Blades.Reset();Lightning.Reset();FX.Reset();Words.Reset();Undo.Reset();
        Compare=Sprint=Fighting=Hold=Casting=Armed=false;Selected=Hover=Inspect=SiteMenu=-1;Redo.Reset();Shop=0;End=Playing;Dirty=true;Store=true;
        LastBonus=LastKills=LastWounds=Credit=0;PreviewUpgrade=false;RaisedSite=-1;RaisedAt=-10;
        ArmSell=ConfirmStart=SpeedAt=GoalTime=LastStart=AfterWave=-10;
        Tag=Spawned=0;TipEnd=-1;Shake=Next=Accumulator=Elapsed=0;
        Changed=Event::None;LostKind=-1;Notes={};PinnedTroop=SuppressedTroop=-1;
    }
    void Pass::Remember()
    {
        if(Fighting)return;
        Redo.Reset();
        if(Undo.Num()>=64)Undo.RemoveAt(0,1,EAllowShrinking::No);
        Undo.Add(static_cast<const Plan&>(*this));
        Store=true;ConfirmStart=-5;
    }
    void Pass::Restore(bool Forward)
    {
        TArray<Plan>& From=Forward?Redo:Undo;
        TArray<Plan>& To=Forward?Undo:Redo;
        if(Fighting){Exclaim(TEXT("开战后无法调整布阵记录"));return;}
        if(From.IsEmpty()){Exclaim(Forward?TEXT("没有可重做的操作"):TEXT("没有可撤销的操作"),.9);return;}
        To.Add(static_cast<const Plan&>(*this));
        static_cast<Plan&>(*this)=From.Pop(EAllowShrinking::No);
        Dirty=Store=true;Selected=SiteMenu=Inspect=Hover=-1;Casting=Armed=false;
        RaisedSite=-1;RaisedAt=-10;
        ArmSell=ConfirmStart=-5;Words.Reset();FX.Reset();Cue(Touch);
        Exclaim(Forward?TEXT("已重做上一步"):TEXT("已撤销上一步"),.85);
    }
    void Pass::Exclaim(const FString& Text,double Seconds,uint32 Tint)
    {
        if(Dry)return;
        Tip=Text;TipEnd=T+Seconds;TipColor=C(Tint);
    }
    void Pass::Cue(Sfx Value)
    {
        if(Dry||Preview)return;
        Sounds.Add({Value});
    }
    void Pass::CueAt(Sfx Value,P Where,int Rank)
    {
        if(Dry||Preview)return;
        // A volley may contain several bolts. Coalesce the same material
        // within a frame without suppressing a different weapon or a UI cue.
        for(const auto& Note:Sounds)if(Note.Kind==Value&&Note.Spatial)return;
        Sounds.Add({Value,Where,true,Rank});
    }
    void Pass::Label(P Where,const FString& Text,Col Tint,double Height,int Size,double Life)
    {
        if(Dry||Preview||Words.Num()>=32)return;
        Words.Add({Where,Text,Tint,Life,Height,Size});
    }
    void Pass::Pop(P Where,int Type,Col Tint,double Radius,double Lifetime)
    {
        if(Dry||FX.Num()>72)return;
        FX.Add({Where,Type,Tint,Lifetime,Radius});
    }
    void Pass::Pick(int Id)
    {
        if(Id<0||Id>=TowerCount)return;
        Shop=Id;Selected=SiteMenu=Inspect=-1;Armed=true;Casting=false;ArmSell=ConfirmStart=-5;TipEnd=-1;Cue(Touch);
    }
    void Pass::SiteClick(int Id)
    {
        if(!Towers.IsValidIndex(Id))return;
        ConfirmStart=ArmSell=-5;Inspect=-1;
        if(Towers[Id].Kind>=0){
            SiteMenu=-1;Armed=Compare=false;Build(Id);return;
        }
        if(Armed){
            Build(Id);
            if(Towers[Id].Kind>=0&&Coins<Types[Shop].Cost)Armed=false;
            return;
        }
        // An unarmed click pins the pad. Only a specific purchase spends coins.
        SiteMenu=(Id==SiteMenu)?-1:Id;
        Selected=-1;Compare=false;TipEnd=-1;Cue(Touch);
    }
    void Pass::Choose(int Kind)
    {
        if(Kind<0||Kind>=TowerCount)return;
        if(SiteMenu<0){
            if(Armed&&Kind==Shop){Cancel();Cue(Touch);}
            else Pick(Kind);
            return;
        }
        if(!Towers.IsValidIndex(SiteMenu)||Towers[SiteMenu].Kind>=0)return;
        Shop=Kind;Inspect=Kind;
        Build(SiteMenu);
        if(Towers[SiteMenu].Kind>=0){
            SiteMenu=Inspect=Hover=-1;Armed=false;
        }
    }
    void Pass::Build(int Id)
    {
        if(!Towers.IsValidIndex(Id))return;
        Tower& A=Towers[Id];
        ArmSell=-5;
        if(A.Kind>=0){
            Selected=Selected==Id?-1:Id;Armed=false;Cue(Selected<0?Touch:PickTower);TipEnd=-1;return;
        }
        if(Selected>=0){Selected=-1;Cue(Touch);return;}
        const auto& Type=Types[Shop];
        if(Coins<Type.Cost){Cue(Refuse);Exclaim(TEXT("还差 ")+N(Type.Cost-Coins)+TEXT(" 金币"),1.1,0xFFAE89);return;}
        Remember();
        A.Kind=Shop;A.Rank=1;A.Value=Type.Cost;A.Serial=NextSerial++;
        A.Focus=Shop==1||Shop>=LightningTower?Cluster:First;
        A.Reload=.09;A.Aim=P(-.707,-.707);
        Coins-=Type.Cost;Dirty=true;TipEnd=-1;
        Pop(Sites[Id],Dust,C(Hues[Shop]),128,.43);
        Label(Sites[Id],TEXT("−")+N(Type.Cost),C(0xFFF1A6),195,20,.79);CueAt(Place,Sites[Id]);
    }
    int Pass::Price(int Id)const
    {
        const auto& A=Towers[Id];
        if(A.Kind<0)return Types[Shop].Cost;
        return CanUpgrade(Id)?LevelFee(A.Kind,A.Rank+1):0;
    }
    int Pass::Refund(int Id)const
    {
        return Fighting?Towers[Id].Value*72/100:Towers[Id].Value;
    }
    double Pass::Reach(int Id)const
    {
        const Tower& A=Towers[Id];
        return A.Kind<0?Types[VisibleKind()].Radius:RangeFor(A.Kind,A.Rank);
    }
    double Pass::Attack(int Id)const
    {
        const Tower& A=Towers[Id];
        return PowerFor(A.Kind,A.Rank,A.Path);
    }
    double Pass::Cycle(int Id)const
    {
        const Tower& A=Towers[Id];
        return CycleFor(A.Kind,A.Rank);
    }
    UpgradeStep Pass::Offer(int Id,int Choice)const
    {
        if(!CanUpgrade(Id)||Choice<1||Choice>2)return {};
        const Tower& A=Towers[Id];
        UpgradeStep Quote;
        Quote.Level=A.Rank+1;
        Quote.Path=Quote.Level==MaxTowerLevel?Choice:0;
        Quote.Cost=LevelFee(A.Kind,Quote.Level);
        Quote.Missing=FMath::Max(0,Quote.Cost-Coins);
        Quote.Power=PowerFor(A.Kind,Quote.Level,Quote.Path);
        Quote.Interval=CycleFor(A.Kind,Quote.Level);
        Quote.Range=RangeFor(A.Kind,Quote.Level);
        return Quote;
    }
    void Pass::BrowseUpgrades(int Preferred)
    {
        // With no selection, U only reveals a tower. Prefer one the player can afford.
        int Picked=CanUpgrade(Preferred)?Preferred:-1;
        if(Picked<0){
            for(int Step=1;Step<=Towers.Num();++Step){
                const int Id=(Selected+Step)%Towers.Num();
                if(!CanUpgrade(Id))continue;
                if(Picked<0)Picked=Id;
                if(Offer(Id).Available()){Picked=Id;break;}
            }
        }
        if(Picked<0){
            bool Built=Towers.ContainsByPredicate([](const Tower& A){return A.Kind>=0;});
            Exclaim(Built?TEXT("所有防御塔已满级"):TEXT("在路边的 ＋ 建塔后，点塔即可升级"),1.25);
            return;
        }
        Selected=Picked;SiteMenu=Inspect=-1;Compare=Armed=Casting=false;
        ArmSell=ConfirmStart=TipEnd=-5;Cue(PickTower);
    }
    void Pass::Upgrade(int Path)
    {
        if(!Towers.IsValidIndex(Selected)||Towers[Selected].Kind<0)return;
        if(!CanUpgrade(Selected)){Cue(Touch);return;}
        const UpgradeStep Quote=Offer(Selected,Path);
        if(!Quote.Level)return;
        if(!Quote.Available()){
            if(!PreviewUpgrade)Exclaim(TEXT("升级还差 ")+N(Quote.Missing)+TEXT(" 金"),.95,0xFFAE89);
            Cue(Refuse);return;
        }
        Remember();
        Tower& A=Towers[Selected];
        Coins-=Quote.Cost;A.Value+=Quote.Cost;
        A.Rank=Quote.Level;A.Path=Quote.Path;
        Dirty=true;ArmSell=TipEnd=-5;RaisedSite=Selected;RaisedAt=T;RaisedPointer=P(-999,-999);
        const Col Flash=A.Path==2?C(0x86EDD0):C(0xFFD57E);
        Pop(Sites[Selected],Ascend,Flash,137,.74);
        CueAt(A.Rank==3?Specialize:Chime,Sites[Selected]);
    }
    void Pass::Sell(bool Authorized)
    {
        if(!Towers.IsValidIndex(Selected)||Towers[Selected].Kind<0)return;
        if(Fighting&&!Authorized&&T>=ArmSell){
            ArmSell=T+2.3;TipEnd=-1;Cue(Touch);return;
        }
        if(Fighting&&Selected<SiteCount&&Opening.Towers.IsValidIndex(Selected)&&
           Opening.Towers[Selected].Serial==Towers[Selected].Serial)
            Notes.PreSale[Selected]=Towers[Selected].Wave;
        Remember();int Back=Refund(Selected);Coins+=Back;
        Label(Sites[Selected],TEXT("+")+N(Back),C(0xFFDE8A),104,21);
        Pop(Sites[Selected],Dust,C(0xF7B964),124);Towers[Selected]=Tower();
        RaisedSite=-1;Selected=-1;TipEnd=-1;ArmSell=-5;Dirty=true;Cue(Collect);
    }
    void Pass::SetFocus(int Mode)
    {
        if(!Towers.IsValidIndex(Selected)||Towers[Selected].Kind<0)return;
        auto& A=Towers[Selected];
        int NewAim=Mode<0?(A.Focus+1)%ModeCount:Mode;
        if(NewAim>=ModeCount||A.Focus==NewAim)return;
        Remember();A.Focus=NewAim;
        ArmSell=-5;TipEnd=-1;Cue(Orders);
    }
    bool Pass::Cancel(int Over)
    {
        const int Kind=Over-Action::Intel;
        const bool OverIntel=!Fighting&&Kind>=0&&Kind<4;
        if(PinnedTroop>=0||(OverIntel&&Kind!=SuppressedTroop)){
            SuppressedTroop=OverIntel?Kind:-1;PinnedTroop=-1;return true;
        }
        if(Selected>=0||Casting||Armed||SiteMenu>=0||T<ConfirmStart){
            Selected=SiteMenu=Inspect=-1;Armed=Casting=false;ArmSell=ConfirmStart=-5;TipEnd=-1;return true;
        }
        if(Compare){Compare=false;return true;}
        return false;
    }
    void Pass::Launch()
    {
        if(Fighting||End!=Playing||Round>=Waves.Num())return;
        if(!Dry && !Towers.ContainsByPredicate([](const Tower& A){return A.Kind>=0;}) && T>ConfirmStart){
            ConfirmStart=T+2.5;Exclaim(TEXT("尚未建塔    再按一次强行开战"),2.5,0xFFB287);return;
        }
        for(auto& A:Towers)A.Wave={};
        Notes={};PinnedTroop=SuppressedTroop=-1;
        Opening=static_cast<Plan&>(*this);Store=true;Undo.Reset();Redo.Reset();
        Armed=false;SiteMenu=Inspect=-1;ArmSell=ConfirmStart=-5;
        Spawned=0;Next=FirstSpawnDelay;Compare=Sprint=false;Fighting=true;Hold=false;Selected=-1;Casting=false;
        LastBonus=0;LastStart=T;Tag=0;TipEnd=-1;Accumulator=Elapsed=0;
        for(auto& A:Towers){A.Reload=0;A.Flash=0;}
        Cue(Drum);
    }
    int Pass::StrikeCount(P Where)const
    {
        int NumHit=0;
        for(const auto& A:Army)if(InBlast(A,Where))NumHit++;
        return NumHit;
    }
    void Pass::Cast(P Where)
    {
        if(!Fighting||CD>0)return;
        const MeteorPreview HitList=Forecast(Where);
        if(!HitList.Hits){Cue(Refuse);Exclaim(TEXT("范围内没有敌人    陨火仍可使用"),1.15,0xFFD979);return;}
        CD=SkillDelay;Casting=false;Shake=.22;
        Notes.Impact=HitList;Notes.LastCast=T;TipEnd=-1;
        Pop(Where,Meteor,C(0xFF8B3D),SkillRadius,.63);
        for(auto& A:Army)if(InBlast(A,Where)){
            double Factor=A.Slow>0?1.+Bonus:1.;
            if(A.Slow>0)CreditFrost(A,SkillDamage,SkillDamage*Factor);
            DamageUnit(A,SkillDamage*Factor,MeteorSource,-1,0,true,A.Pos-Where);
            A.Hurt=.23;
        }
        for(int i=Army.Num()-1;i>=0;i--)if(Army[i].HP<=0)Drop(i);
        if(HitList.Iced){
            Pop(Where,ShardBreak,C(0xA3F8FF),SkillRadius*.87,.6);
            CueAt(Shatter,Where);
        }
        ++Casts;CueAt(Burst,Where);
        if(Army.IsEmpty()&&Spawned==Targets())FinishWave();
    }
    void Pass::Actions(const Controls& In)
    {
        if(End!=Playing)return;
        Ground=In.World;
        if(In.Over!=Action::Intel+SuppressedTroop)SuppressedTroop=-1;
        PreviewUpgrade=Selected>=0&&(In.Over==Action::Raise||In.Over==Action::SpecialA||In.Over==Action::SpecialB);
        Sprint=In.Down(EKeys::LeftShift)||In.Down(EKeys::RightShift);
        auto BuyId=[](int Id){
            return Id>=Action::Purchase&&Id<Action::Purchase+TowerCount?Id-Action::Purchase:ShopKind(Id);
        };
        if(SiteMenu>=0&&BuyId(In.Over)>=0)Inspect=BuyId(In.Over);
        if(In.Tap(EKeys::Tab)||In.Button==107){
            PinnedTroop=-1;Compare=!Compare;Casting=false;SiteMenu=Inspect=Selected=-1;ArmSell=ConfirmStart=-5;TipEnd=-1;Cue(Touch);return;
        }
        Hover=In.Over>=Action::Site&&In.Over<Action::Site+Sites.Num()?In.Over-Action::Site:
              In.Over>=Action::LevelPin&&In.Over<Action::LevelPin+Sites.Num()?In.Over-Action::LevelPin:
              In.Over<0?Closest(Ground):-1;
        if(In.Over>=0 && (In.Over<40||In.Over>=40+Sites.Num()))Ground=P(99990,99990);
        if(!Fighting){
            const bool Tapped=In.Button>=Action::Intel&&In.Button<Action::Intel+4;
            if(Tapped||In.Tap(EKeys::Q)){
                ScoutInput(In);
                return;
            }
            if(!In.Right&&(In.Left||In.Number()||In.Tap(EKeys::U)||In.Tap(EKeys::Tab)))PinnedTroop=-1;
        }
        // The two specialisations appear to either side of the original arrow.
        // A second release in the old spot must not click through to the map.
        if(In.Left&&Selected>=0&&RaisedSite==Selected&&T-RaisedAt<.36&&
           (In.Pointer-RaisedPointer).SizeSquared()<16.*16.)return;
        int Number=In.Number();
        if(BuyId(In.Button)>=0)Number=BuyId(In.Button)+1;
        if(Number>=1&&Number<=TowerCount){Choose(Number-1);return;}
        if(In.Right){Cancel(In.Over);return;}
        if(In.Tap(EKeys::G)||In.Button==27){Fast=!Fast;SpeedAt=T;Cue(Touch);return;}
        if(In.Tap(EKeys::Y)||In.Button==Action::Redo){Restore(true);return;}
        if(In.Tap(EKeys::Z)||In.Button==28){Restore();return;}
        if(In.Tap(EKeys::E)||In.Button==26){
            if(!Fighting)Exclaim(TEXT("开战后可以召唤陨火"));
            else if(CD>0)Exclaim(TEXT("陨火冷却还需 ")+N(FMath::CeilToInt(CD))+TEXT(" 秒"));
            else {Casting=!Casting;Compare=Armed=false;Selected=SiteMenu=Inspect=-1;ArmSell=-5;TipEnd=-1;Cue(Touch);}
            return;
        }
        if(In.Button>=Action::Target&&In.Button<Action::Target+ModeCount){SetFocus(In.Button-Action::Target);return;}
        if(In.Tap(EKeys::T)||In.Button==29){SetFocus();return;}
        if(In.Button==Action::Close){Cancel();return;}
        if(!Casting&&In.Button>=Action::LevelPin&&In.Button<Action::LevelPin+Sites.Num()){
            int Id=In.Button-Action::LevelPin;
            if(Towers[Id].Kind>=0)SiteClick(Id);
            return;
        }
        const bool U=In.Tap(EKeys::U),I=In.Tap(EKeys::I);
        if(U&&Selected<0&&!Casting&&SiteMenu<0){BrowseUpgrades(Hover);return;}
        if(U||I||In.Button==Action::Raise||In.Button==Action::SpecialA||In.Button==Action::SpecialB){
            if(!Towers.IsValidIndex(Selected))return;
            int Level=Towers[Selected].Rank;
            const bool Second=I||In.Button==Action::SpecialB;
            // Both legacy keys upgrade a first-level tower. A branch button
            // belongs exclusively to a second-level tower.
            if((In.Button==Action::SpecialA||In.Button==Action::SpecialB)&&Level!=2)return;
            if(In.Button==Action::Raise&&Level!=1)return;
            Upgrade(Second?2:1);
            if(In.Left&&Level!=Towers[Selected].Rank)RaisedPointer=In.Pointer;
            return;
        }
        if(In.Tap(EKeys::X)||In.Button==Action::Sell){Sell();return;}
        if(In.Accept()||In.Button==25){
            if(Fighting){
                Hold=!Hold;Cue(Touch);TipEnd=-1;
            }else Launch();
            return;
        }
        if(!Casting && In.Button>=Action::Site && In.Button<Action::Site+Sites.Num()){SiteClick(In.Button-Action::Site);return;}
        if(In.ClickMap()){
            if(Casting)Cast(Ground);
            else if(Hover>=0)SiteClick(Hover);
            else Cancel();
        }
    }
}
