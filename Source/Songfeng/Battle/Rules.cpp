#include "Battle/Battle.h"

namespace Pine
{
    int March::Advance(int& Sent,double& Countdown,double Step)const
    {
        Countdown-=Step;
        if(Sent>=Units.Len()||Countdown>0)return -1;
        const int Kind=Units[Sent++]-'0';
        // A breath between squads takes priority over a fast unit's shorter gap.
        Countdown+=Gap*((Sent%6==0)?1.85:Kind==1?.76:1.);
        return Kind;
    }
    void March::Schedule()
    {
        int Sent=0,Tick=0;
        double Countdown=FirstSpawnDelay;
        while(Sent<Units.Len()){
            ++Tick;
            const int Kind=Advance(Sent,Countdown,TickStep);
            if(Kind>=0&&!FirstOrder[Kind]){
                FirstOrder[Kind]=Sent;
                FirstTime[Kind]=Tick*TickStep;
            }
        }
    }

    bool Rules::Load()
    {
        auto JsonData=ReadDesign(TEXT("Pass"));
        Version=int(Num(JsonData,TEXT("version"),0,1,9999));
        Budget=int(Num(JsonData,TEXT("coins"),250,60,3000));
        MaxLives=int(Num(JsonData,TEXT("hearts"),12,1,50));
        SkillDelay=Num(JsonData,TEXT("skillCooldown"),17,2,90);
        SkillRadius=Num(JsonData,TEXT("meteorRadius"),280,100,600);
        SkillDamage=Num(JsonData,TEXT("meteorDamage"),320,50,2000);
        Chill=Num(JsonData,TEXT("chillSeconds"),1.55,.25,5);
        Bonus=Num(JsonData,TEXT("shatterBonus"),.43,0,2);
        const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
        auto LoadPoints=[&](const TCHAR* Name,TArray<P>& Into){
            if(!JsonData->TryGetArrayField(Name,A))return false;
            for(const auto& Value:*A){
                if(Value->Type!=EJson::Array)return false;
                const auto& Pair=Value->AsArray();
                double X=0,Y=0;
                if(Pair.Num()!=2 || !Pair[0]->TryGetNumber(X) || !Pair[1]->TryGetNumber(Y))return false;
                if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||FMath::Abs(X)>1800||FMath::Abs(Y)>1000)return false;
                if(!Into.IsEmpty()&&(P(X,Y)-Into.Last()).Size()<20.)return false;
                Into.Add(P(X,Y));
            }
            return true;
        };
        if(!LoadPoints(TEXT("road"),Road)||Road.Num()<2||!LoadPoints(TEXT("pads"),Sites)||Sites.Num()!=SiteCount)return false;
        Distance.Add(0);
        for(int i=1;i<Road.Num();i++){
            Len+=(Road[i]-Road[i-1]).Size();
            Distance.Add(Len);
        }
        if(!JsonData->TryGetArrayField(TEXT("waves"),A)||A->Num()!=WaveCount)return false;
        for(auto& Value:*A){
            if(Value->Type!=EJson::Object)return false;
            const auto& Item=Value->AsObject();
            March Wave;
            Wave.Title=Word(Item,TEXT("title"),TEXT("守关"));
            Wave.Units=Word(Item,TEXT("units"),TEXT(""));
            Wave.Tip=Word(Item,TEXT("tip"),TEXT("保护关门。"));
            Wave.Gap=Num(Item,TEXT("gap"),.8,.25,3);
            Wave.Scale=Num(Item,TEXT("scale"),1,.2,10);
            Wave.Bonus=int(Num(Item,TEXT("bonus"),40,0,500));
            if(!Wave.Units.Len()||Wave.Units.Len()>80)return false;
            for(auto U:Wave.Units){
                if(U<'0'||U>'3')return false;
                Wave.Counts[U-'0']++;
            }
            Wave.Schedule();
            Waves.Add(MoveTemp(Wave));
        }
        if(!JsonData->TryGetArrayField(TEXT("towers"),A)||A->Num()!=3)return false;
        for(int i=0;i<3;i++){
            if((*A)[i]->Type!=EJson::Object)return false;
            const auto& O=(*A)[i]->AsObject();Weapon& W=Types[i];
            W.Name=Word(O,TEXT("name"),TEXT("塔"));
            W.Role=Word(O,TEXT("role"),TEXT(""));
            W.Cost=int(Num(O,TEXT("cost"),75,10,500));
            W.Up=int(Num(O,TEXT("up"),70,10,500));
            W.Master=int(Num(O,TEXT("master"),100,10,500));
            W.Damage=Num(O,TEXT("damage"),23,1,400);
            W.Cycle=Num(O,TEXT("reload"),1,.15,4);
            W.Radius=Num(O,TEXT("range"),420,150,900);
        }
        if(!JsonData->TryGetArrayField(TEXT("enemies"),A)||A->Num()!=4)return false;
        for(int i=0;i<4;i++){
            if((*A)[i]->Type!=EJson::Object)return false;
            const auto& O=(*A)[i]->AsObject();Soldier& S=Troops[i];
            S.Name=Word(O,TEXT("name"),TEXT("兵"));
            S.Health=Num(O,TEXT("health"),100,1,20000);
            S.Speed=Num(O,TEXT("speed"),132,35,580);
            S.Armor=Num(O,TEXT("armor"),0,0,.95);
            S.Reward=int(Num(O,TEXT("gold"),8,0,200));
            S.Loss=int(Num(O,TEXT("loss"),1,1,50));
        }
        return Version>0;
    }

    P Rules::Locate(double S)const
    {
        if(S<=0)return Road[0];
        for(int i=1;i<Distance.Num();i++){
            if(S<Distance[i])return FMath::Lerp(Road[i-1],Road[i],(S-Distance[i-1])/(Distance[i]-Distance[i-1]));
        }
        return Road.Last();
    }
    P Rules::PathDirection(double S)const
    {
        return (Locate(S+34)-Locate(S-34)).GetSafeNormal();
    }
    int Rules::Closest(P Where)const
    {
        double Near=126*126;
        int Best=-1;
        for(int i=0;i<Sites.Num();i++){
            double D=(Sites[i]-Where).SizeSquared();
            if(D<Near){Best=i;Near=D;}
        }
        return Best;
    }
    double Rules::LengthInRange(P Site,double Radius)const
    {
        double Span=0;
        // Exact intersection lengths for each straight part of the path.
        for(int i=1;i<Road.Num();i++){
            double D=Distance[i]-Distance[i-1];
            P U=(Road[i]-Road[i-1])/D,V0=Site-Road[i-1];
            double M=U|V0;
            double H=FMath::Square(Radius)-V0.SizeSquared()+M*M;
            if(H<=0)continue;
            double Off=sqrt(H);
            Span+=FMath::Max(0.,FMath::Min(D,M+Off)-FMath::Max(0.,M-Off));
        }
        return Span/100.;
    }

    void Plan::DamageShares(int (&Out)[4])const
    {
        // Largest remainder rounding. Raw damage and progress bars retain full precision.
        double Total=0;
        for(double Amount:DamageBy)Total+=Amount;
        double Fractions[4]{};
        int Left=Total>0?100:0;
        for(int i=0;i<4;i++){
            const double Exact=Total>0?100.*DamageBy[i]/Total:0.;
            Out[i]=FMath::FloorToInt(Exact);
            Fractions[i]=Exact-Out[i];Left-=Out[i];
        }
        for(int n=0;n<Left;n++){
            int Top=0;
            for(int i=1;i<4;i++)if(Fractions[i]>Fractions[Top])Top=i;
            ++Out[Top];Fractions[Top]=-1.;
        }
    }

    TArray<int32> Plan::Encode(const Rules& R)const
    {
        TArray<int32> Buffer={2,R.Version,Round,Lives,Coins,Kills,Leaked,Casts,Combos,NextSerial,int(FMath::RoundToInt(CD*1000))};
        for(int i=0;i<4;i++)Buffer.Append({Down[i],Through[i],int(FMath::RoundToInt(DamageBy[i]))});
        for(const Tower& Tower0:Towers)Buffer.Append({Tower0.Kind,Tower0.Rank,Tower0.Path,Tower0.Focus,Tower0.Value,Tower0.Serial,Tower0.Kills,int(FMath::RoundToInt(Tower0.Dealt))});
        return Buffer;
    }
    bool Plan::Decode(const TArray<int32>& B,const Rules& R)
    {
        if(B.Num()!=23+8*R.Sites.Num()||B[0]!=2||B[1]!=R.Version)return false;
        for(int i=2;i<23;i++)if(B[i]<0||B[i]>100000000)return false;
        if(B[2]>=R.Waves.Num()||B[3]<1||B[3]>R.MaxLives||B[9]<=0||B[10]>R.SkillDelay*1000+1)return false;
        Plan Loaded;
        Loaded.Round=B[2];Loaded.Lives=B[3];Loaded.Coins=B[4];Loaded.Kills=B[5];Loaded.Leaked=B[6];
        Loaded.Casts=B[7];Loaded.Combos=B[8];Loaded.NextSerial=B[9];Loaded.CD=FMath::RoundToDouble(B[10]/(1000.*TickStep))*TickStep;
        int Pool=R.Budget,Loss=0,Dead=0,Missed=0;
        for(int j=0;j<Loaded.Round;j++)Pool+=R.Waves[j].Bonus;
        for(int i=0;i<4;i++){
            int Have=0;
            for(int j=0;j<Loaded.Round;j++)Have+=R.Waves[j].Counts[i];
            Loaded.Down[i]=B[11+i*3];Loaded.Through[i]=B[12+i*3];Loaded.DamageBy[i]=B[13+i*3];
            if(Loaded.Down[i]+Loaded.Through[i]!=Have)return false;
            Dead+=Loaded.Down[i];Missed+=Loaded.Through[i];
            Loss+=Loaded.Through[i]*R.Troops[i].Loss;
            Pool+=Loaded.Down[i]*R.Troops[i].Reward;
        }
        if(Dead!=Loaded.Kills||Missed!=Loaded.Leaked||R.MaxLives-Loss!=Loaded.Lives)return false;
        for(int i=23;i<B.Num();i+=8){
            Tower A;
            A.Kind=B[i];A.Rank=B[i+1];A.Path=B[i+2];A.Focus=B[i+3];A.Value=B[i+4];A.Serial=B[i+5];A.Kills=B[i+6];A.Dealt=B[i+7];
            if(A.Kind<0){
                if(A.Kind!=-1||A.Rank||A.Path||A.Focus||A.Value||A.Serial||A.Kills||A.Dealt!=0)return false;
            }else{
                if(A.Kind>=3||A.Rank<1||A.Rank>MaxTowerLevel||A.Focus<0||A.Focus>=ModeCount||A.Serial<=0||A.Serial>=Loaded.NextSerial)return false;
                if((A.Rank<MaxTowerLevel&&A.Path!=0)||(A.Rank==MaxTowerLevel&&(A.Path<1||A.Path>2)))return false;
                int Invested=0;
                for(int Level=1;Level<=A.Rank;Level++)Invested+=R.LevelFee(A.Kind,Level);
                if(A.Value!=Invested)return false;
                if(A.Kills<0||A.Kills>Loaded.Kills||A.Dealt<0||A.Dealt>1.e8)return false;
                for(const Tower& Ext:Loaded.Towers)if(Ext.Serial==A.Serial)return false;
            }
            Pool-=A.Value;
            Loaded.Towers.Add(A);
        }
        if(Loaded.Coins>Pool)return false;
        *this=MoveTemp(Loaded);
        return true;
    }
}
