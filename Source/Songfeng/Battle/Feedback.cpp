#include "Battle/Battle.h"

namespace Pine
{
    void Pass::ScoutInput(const Controls& In)
    {
        const March& Wave=Waves[CurrentWave()];
        // A parked cursor must not override Q, or reopen a just dismissed card.
        const int Over=In.Over-Action::Intel;
        SuppressedTroop=Over>=0&&Over<4?Over:-1;
        const int Tapped=In.Button-Action::Intel;
        if(Tapped>=0&&Tapped<4){
            if(!Wave.Counts[Tapped])return;
            PinnedTroop=PinnedTroop==Tapped?-1:Tapped;
        }else{
            int K=PinnedTroop+1;
            while(K<4&&!Wave.Counts[K])++K;
            PinnedTroop=K<4?K:-1;
        }
        Cue(Touch);
    }

    bool Pass::InBlast(const Mob& A,P Where)const
    {
        return A.HP>0&&(A.Pos-Where).SizeSquared()<=FMath::Square(SkillRadius);
    }
    MeteorPreview Pass::Forecast(P Where)const
    {
        MeteorPreview Result;
        for(const auto& A:Army)if(InBlast(A,Where)){
            ++Result.Hits;
            const double Mult=A.Mark>0?MarkBonus:1.;
            const double Power=SkillDamage*(A.Slow>0?1.+Bonus:1.);
            const double Applied=FMath::Min(A.HP,Power*Mult);
            Result.Damage+=Applied;
            if(A.Slow>0){
                Result.Iced++;
                Result.Boost+=Applied-FMath::Min(A.HP,SkillDamage*Mult);
            }
            if(Applied>=A.HP)++Result.Kills;
            if(A.Kind==3)Result.Giant=true;
        }
        return Result;
    }
    void Pass::CreditFrost(const Mob& A,double Base,double Actual)
    {
        // Count each trigger once, including when several frost fields overlap.
        // Credit the most recent refresh. A rebuilt tower never inherits credit.
        const double Mult=A.Mark>0?MarkBonus:1.;
        const double BonusHP=FMath::Min(A.HP,Actual*Mult)-FMath::Min(A.HP,Base*Mult);
        ++Combos;
        Notes.ShatterDamage+=BonusHP;
        if(!Towers.IsValidIndex(A.FrostSite))return;
        auto& Source=Towers[A.FrostSite];
        if(Source.Kind!=2||Source.Serial!=A.FrostSerial)return;
        ++Source.Wave.Assists;
        Source.Wave.Boost+=BonusHP;
    }
}
