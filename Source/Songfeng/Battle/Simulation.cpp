#include "Battle/Battle.h"
#include "Battle/Stride.h"

namespace Pine
{
    double Mob::Pace(const Rules& D)const
    {
        if(Stun>0)return 0;
        double Rate=Slow>0?Freeze:1.;
        if(Angry)Rate*=RageSpeed;
        return D.Troops[Kind].Speed*Rate;
    }
    const Mob* Pass::Boss()const
    {
        for(const auto& A:Army)if(A.Kind==3 && A.HP>0)return &A;
        return nullptr;
    }
    void Pass::Spawn(int Kind,int Entry)
    {
        Mob A;
        A.Tag=++Tag;A.Kind=Kind;A.Entry=Entry;
        A.HP=A.MaxHP=Troops[Kind].Health*Waves[CurrentWave()].Scale;
        A.Lane=Kind==3?0:((Tag%3)-1)*22.;
        A.Pos=Locate(0,Entry)+P(0,A.Lane);
        Army.Add(A);
        if(Kind==3&&!Preview){
            Exclaim(TEXT("巨像现身    拦住它，别让它抵达城门"),2.25,0xFFBA6D);
            Pop(A.Pos,Flag,C(0xFF6F3E),202,.65);CueAt(Stomp,A.Pos);Shake=.17;
        }
    }
    void Pass::DamageUnit(Mob& A,double Value,int Kind,int Site,int Maker,bool CanMark,P Impulse)
    {
        if(A.HP<=0)return;
        const bool Same=Towers.IsValidIndex(Site)&&Towers[Site].Serial==Maker;
        double Applied=FMath::Min(A.HP,Value*(CanMark&&A.Mark>0?MarkBonus:1.));
        A.HP-=Applied;A.Hurt=.105;
        if(A.HP<=0 && !Dry){
            A.FinalHit=Kind;
            A.Impulse=Impulse.GetSafeNormal();
        }
        DamageBy[Kind]+=Applied;
        if(Same){
            auto& Source=Towers[Site];
            Source.Dealt+=Applied;
            Source.Wave.Damage+=Applied;
            if(A.Kind==3)Source.Wave.BossDamage+=Applied;
            if(A.HP<=0){Source.Kills++;Source.Wave.Kills++;}
        }else if(Opening.Towers.IsValidIndex(Site)&&Maker>0&&Opening.Towers[Site].Serial==Maker){
            // A shot launched before selling belongs to the original tower
            // shown in the after-action review, including its return pass.
            auto& Sold=Notes.PreSale[Site];
            Sold.Damage+=Applied;
            if(A.Kind==3)Sold.BossDamage+=Applied;
            if(A.HP<=0)++Sold.Kills;
        }
        if(A.Kind==3 && !A.Angry && A.HP>0 && A.HP<=A.MaxHP*RageThreshold){
            A.Angry=true;Shake=.21;
            Pop(A.Pos,Blast,C(0xFF6749),217,.63);
            Exclaim(TEXT("巨像已狂暴    移速提升 32%"),2.2,0xFF936A);
            CueAt(Stomp,A.Pos);
        }
    }
    void Pass::Drop(int Id)
    {
        const Mob& A=Army[Id];int Gold=Troops[A.Kind].Reward;
        Coins+=Gold;Credit+=Gold;Kills++;Down[A.Kind]++;Notes.Stopped[A.Entry]++;
        if(!Dry){
            Fallen.Emplace(A);
            // Reward and targeting change in this very tick, independently of the visual.
            Pop(A.Pos,Reward,C(0xFFE38B),A.Kind==3?174:60,A.Kind==3?.68:.38);
            double H=UnitHeight(A.Kind);
            Label(A.Pos,TEXT("+")+N(Gold),C(0xFFE172),H+18,A.Kind==3?26:17,.79);
        }
        if(A.Kind==3){
            Notes.BossFall=Elapsed;Notes.BossProgress=FMath::Clamp(A.Dist/RouteLength(A.Entry),0.,1.);
            Cue(Chime);Exclaim(TEXT("巨像已倒下"),1.65,0x80FFE3);
        }
        Army.RemoveAtSwap(Id,1,EAllowShrinking::No);
    }
    void Pass::Hit(const Arrow& Bolt)
    {
        P Center=Bolt.B;
        double Radius=Bolt.Kind==1?167.:(Bolt.Path==1?220.:166.);
        int Iced=0,Struck=0;
        const double Earlier=Notes.ShatterDamage;
        bool Metal=false;
        for(auto& A:Army){
            if(A.HP<=0)continue;
            if(Bolt.Kind==0){
                if(A.Tag!=Bolt.Tag)continue;
                Center=A.Pos;Metal=A.Kind>=2;
                A.Reserve=FMath::Max(0.,A.Reserve-Bolt.Force);
            }else if((A.Pos-Center).SizeSquared()>Radius*Radius)continue;
            double Force=Bolt.Force;
            if(Bolt.Kind==1){
                if(A.Slow>0){
                    Force*=1.+Bonus+(Bolt.Path==2?.46:0.);
                    CreditFrost(A,Bolt.Force,Force);
                    Iced++;
                }
                if(Bolt.Path==2)A.Stun=FMath::Max(A.Stun,A.Kind==3?.14:.55);
            }
            if(Bolt.Kind==2){
                double Factor=Bolt.Path==1?.35:.55;
                if(A.Kind==3)Factor=.68+.32*Factor;
                A.Freeze=A.Slow>0?FMath::Min(Factor,A.Freeze):Factor;
                A.Slow=Chill;
                A.FrostSite=Bolt.From;A.FrostSerial=Bolt.Source;
                if(Bolt.Path==2)A.Mark=Chill;
            }
            P Kick=A.Pos-Center;
            if(Bolt.Kind==0||Kick.SizeSquared()<900.)Kick=A.Pos-Bolt.A;
            DamageUnit(A,Force,Bolt.Kind,Bolt.From,Bolt.Source,true,Kick);
            Struck++;
        }
        if(Bolt.Kind==1 && Bolt.Path==1){
            Patches.Add({Center,2.,.15,Bolt.Force*.15,Bolt.From,Bolt.Source});
        }
        if(Iced>0&&!Dry){
            const int Extra=FMath::RoundToInt(Notes.ShatterDamage-Earlier);
            FString Feedback=Iced>1?TEXT("碎冰 ×")+N(Iced):FString(TEXT("碎冰"));
            if(Extra>0)Feedback+=TEXT("  +")+N(Extra);
            Label(Center,Feedback,C(0xA3F9FF),187,20,.82);
            Pop(Center,ShardBreak,C(0xA7F5FF),174,.38);CueAt(Shatter,Center);
        }
        if(Bolt.Kind==0&&Struck)CueAt(Metal?ArmorHit:BoltHit,Center);
        if(Bolt.Kind==1)CueAt(ShellHit,Center);
        if(Bolt.Kind==2&&Struck)CueAt(FrostHit,Center);
        int Style=Bolt.Kind==1?Thud:Bolt.Kind==2?Flurry:Spark;
        if(Bolt.Kind!=0||Struck)Pop(Center,Style,C(Hues[Bolt.Kind]),Bolt.Kind==0?42:Radius,Bolt.Kind==0?.18:.33);
    }
    void Pass::FireAt(int Id,int Target,double Factor)
    {
        Tower& A=Towers[Id];Mob& TargetUnit=Army[Target];
        if(TargetUnit.Kind==3){
            if(!A.Wave.BossShots)A.Wave.FirstBossShot=Elapsed;
            ++A.Wave.BossShots;
        }
        if(A.Kind==LightningTower){Chain(Id,Target);return;}
        if(A.Kind==BladeTower){ThrowBlade(Id,Target);return;}
        const double Flight=A.Kind==0?.11:A.Kind==1?.36:.18;
        const P Goal=Locate(TargetUnit.Dist+Flight*TargetUnit.Pace(*this),TargetUnit.Entry)+
            P(-TargetUnit.Direction.Y,TargetUnit.Direction.X)*TargetUnit.Lane;
        double Force=Attack(Id)*Factor;
        if(A.Kind==0){
            if(A.Path!=2)Force*=1.-Troops[TargetUnit.Kind].Armor;
            TargetUnit.Reserve+=Force;
        }
        const P Source=Sites[Id]+A.Aim*(A.Kind==1?58:A.Kind==0?47:0);
        Bolts.Add({Source,Goal,165.+20.*A.Rank+(A.Kind==2?47:0),0,Flight,Id,A.Serial,A.Kind,A.Path,TargetUnit.Tag,Force});
    }
    int Pass::TargetFor(int Id)const
    {
        if(!Towers.IsValidIndex(Id)||Towers[Id].Kind<0)return -1;
        const auto& A=Towers[Id];
        const double R2=FMath::Square(Reach(Id));
        int Wanted=-1;double Highest=-DBL_MAX;
        for(int k=0;k<Army.Num();k++){
            const auto& Target=Army[k];
            if((Target.Pos-Sites[Id]).SizeSquared()>R2||Target.HP<=0)continue;
            // Homing bolts reserve their damage so a second bow can switch targets.
            if(A.Kind==0&&Target.HP<=Target.Reserve)continue;
            double RankValue=LeadOf(Target);
            if(A.Focus==Heavy)RankValue+=Target.MaxHP*Len/30.;
            if(A.Focus==Swift)RankValue+=Troops[Target.Kind].Speed*Len/25.;
            if(A.Focus==Cluster){
                if(A.Kind==LightningTower){
                    int Route[ChainLimit];
                    RankValue+=Len*ChainPath(Id,k,Route);
                }else if(A.Kind==BladeTower)RankValue+=Len*BladeCount(Id,Target);
                else{
                    const double R=A.Is(2,1)?220.:166.;
                    for(const auto& Other:Army)if(Other.HP>0&&(Other.Pos-Target.Pos).SizeSquared()<=R*R)RankValue+=Len;
                }
            }
            if(RankValue>Highest){Wanted=k;Highest=RankValue;}
        }
        return Wanted;
    }
    void Pass::AimTower(int Id,double Dt)
    {
        auto& A=Towers[Id];if(A.Kind<0)return;
        A.Reload-=Dt;A.Flash-=Dt;A.Tracking=-1;
        const int Wanted=TargetFor(Id);
        if(Wanted<0)return;
        const Mob& Enemy=Army[Wanted];A.Tracking=Enemy.Tag;
        const double Lead=A.Kind==1?.36:.1;
        P Desired=(Locate(Enemy.Dist+Lead*Enemy.Pace(*this),Enemy.Entry)-Sites[Id]).GetSafeNormal();
        P Smoothed=FMath::Lerp(A.Aim,Desired,.36).GetSafeNormal();
        A.Aim=A.Reload<=0||Smoothed.IsNearlyZero()?Desired:Smoothed;
        if(A.Reload>0)return;
        A.Reload=Cycle(Id);A.Flash=.145;
        FireAt(Id,Wanted,1.);
        if(A.Is(0,1)){
            const double R2=FMath::Square(Reach(Id));
            int Spare[2]={-1,-1};
            for(int k=0;k<Army.Num();k++){
                const auto& M=Army[k];
                if(k==Wanted || M.HP<=M.Reserve || (M.Pos-Sites[Id]).SizeSquared()>R2)continue;
                if(Spare[0]<0||LeadOf(M)>LeadOf(Army[Spare[0]])){Spare[1]=Spare[0];Spare[0]=k;}
                else if(Spare[1]<0||LeadOf(M)>LeadOf(Army[Spare[1]]))Spare[1]=k;
            }
            for(int k:Spare)if(k>=0)FireAt(Id,k,.65);
        }
        constexpr Sfx Volley[TowerCount]={Fire,Cannon,RayHit,ArcStrike,BladeCast};
        CueAt(Volley[A.Kind],Sites[Id],A.Rank);
    }
    void Pass::TickBattle(double Dt)
    {
        Elapsed+=Dt;
        CD=FMath::Max(0.,CD-Dt);
        const int Entering=Waves[Round].Advance(Spawned,Next,Dt);
        if(Entering>=0)Spawn(Entering,Waves[Round].Entry(Spawned-1));
        for(int i=Patches.Num()-1;i>=0;i--){
            auto& Spot=Patches[i];Spot.Timer-=Dt;Spot.Left-=Dt;
            if(Spot.Timer<=0){
                Spot.Timer+=.40;
                for(auto& A:Army)if((A.Pos-Spot.Point).SizeSquared()<FMath::Square(155.))
                    DamageUnit(A,Spot.Force,1,Spot.From,Spot.Source,true,A.Pos-Spot.Point);
            }
            if(Spot.Left<=0)Patches.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
        for(int i=Bolts.Num()-1;i>=0;i--){
            auto& B=Bolts[i];B.Time+=Dt;
            if(B.Time>=B.Duration){Hit(B);Bolts.RemoveAtSwap(i,1,EAllowShrinking::No);}
        }
        if(Blades.Num())MoveBlades(Dt);
        for(int j=Army.Num()-1;j>=0;--j){
            Mob& A=Army[j];
            if(A.HP<=0){Drop(j);continue;}
            A.Slow-=Dt;A.Stun-=Dt;A.Hurt-=Dt;A.Mark-=Dt;
            const double Previously=A.Dist;
            A.Dist+=A.Pace(*this)*Dt;
            if(!Dry&&!Preview){
                const Motion::Stride Steps(A);
                if(Steps.Landing(Previously)!=Steps.Landing(A.Dist))CueAt(A.Kind==3?GiantStep:Step,A.Pos);
            }
            A.Direction=PathDirection(A.Dist,A.Entry);
            A.Pos=Locate(A.Dist,A.Entry)+P(-A.Direction.Y,A.Direction.X)*A.Lane;
            if(A.Dist>=RouteLength(A.Entry)){
                Notes.LastEntry=A.Entry;++Notes.Breaches[A.Entry];
                LostKind=A.Kind;int Loss=Troops[A.Kind].Loss;
                Notes.LastHP=A.HP;Notes.LastMax=A.MaxHP;
                Notes.Absorbed=FMath::Min(Lives,Loss);
                Lives=FMath::Max(0,Lives-Loss);Leaked++;Through[A.Kind]++;
                Army.RemoveAtSwap(j,1,EAllowShrinking::No);
                Pop(Road.Last(),Leak,C(0xFF584E),172,.61);
                Label(Road.Last(),TEXT("城防 −")+N(Loss),C(0xFF8973),207,24,1.1);
                CueAt(Damage,Road.Last());GoalTime=T;Shake=.18;
                if(Lives==0){
                    End=Defeat;Hold=Casting=Fighting=false;Changed=Event::Lost;
                    Cue(Lost);return;
                }
            }
        }
        for(int j=0;j<Towers.Num();j++)AimTower(j,Dt);
        // Instant strikes resolve before the wave or this tick can finish.
        for(int j=Army.Num()-1;j>=0;--j)if(Army[j].HP<=0.)Drop(j);
        if(Spawned==Targets()&&Army.IsEmpty())FinishWave();
    }
    void Pass::FinishWave()
    {
        LastWounds=Opening.Lives-Lives;
        LastKills=Kills-Opening.Kills;
        LastBonus=Waves[Round].Bonus;Coins+=LastBonus;
        ++Round;Compare=Sprint=Fighting=Hold=Casting=Armed=false;
        SiteMenu=Inspect=RaisedSite=-1;RaisedAt=-10;Redo.Reset();ArmSell=-5;
        Bolts.Reset();Patches.Reset();Blades.Reset();Undo.Reset();
        for(auto& A:Towers){A.Flash=A.Reload=0;A.Tracking=-1;}
        AfterWave=T;Shake=0;Selected=-1;TipEnd=-1;Store=true;
        if(Round>=Waves.Num()){
            End=Victory;Changed=Event::Won;Cue(Success);
        }else{
            Changed=Event::Wave;Cue(Bell);
            Pop(Road.Last(),Flag,C(0x83F4BE),169,.66);
        }
    }
    void Pass::StepEffects(double Dt)
    {
        Shake=FMath::Max(0.,Shake-Dt);
        if(Fallen.Num())StepFallen(Dt);
        if(!Hold)for(int i=Lightning.Num()-1;i>=0;--i){
            auto& Arc=Lightning[i];Arc.Age+=Dt;
            if(Arc.Age>=.225+Arc.Hop*.016)Lightning.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
        for(int i=FX.Num()-1;i>=0;i--){
            auto& V0=FX[i];V0.Age+=Dt;
            if(V0.Age>=V0.Lifetime)FX.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
        for(int i=Words.Num()-1;i>=0;i--){
            auto& Note=Words[i];Note.Age+=Dt;
            if(Note.Age>=Note.Life)Words.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
    }
    void Pass::Update(double Dt)
    {
        T+=Dt;StepEffects(Dt);
        if(Preview){
            for(int j=0;j<Army.Num();j++){
                Mob& A=Army[j];A.Dist=FMath::Fmod(A.Dist+Dt*68,RouteLength(A.Entry));
                A.Direction=PathDirection(A.Dist,A.Entry);A.Pos=Locate(A.Dist,A.Entry);
            }
            for(int i=0;i<Towers.Num();i++)Towers[i].Aim=(Locate(FMath::Fmod(T*155+i*592,Len))-Sites[i]).GetSafeNormal();
            return;
        }
        if(!Fighting||Hold||End!=Playing)return;
        Accumulator+=Dt*TimeRate();
        while(Accumulator+1.e-9>=TickStep&&Fighting&&End==Playing){
            TickBattle(TickStep);
            Accumulator-=TickStep;
        }
    }
    int Pass::Score()const
    {
        return Kills*18+Round*225+Lives*110+FMath::Min(Combos,160)*4+(End==Victory?850:0);
    }
    FString Pass::Audit()const
    {
        return FString::Printf(TEXT("wave=%d hp=%d kills=%d leaked=%d casts=%d combos=%d coins=%d stars=%d dmg=%.0f,%.0f,%.0f,%.0f chain=%.0f blade=%.0f"),
        Round,Lives,Kills,Leaked,Casts,Combos,Coins,Rating(),DamageBy[0],DamageBy[1],DamageBy[2],DamageBy[MeteorSource],DamageBy[LightningTower],DamageBy[BladeTower]);
    }
}
