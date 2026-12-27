#pragma once
#include "Battle/Debrief.h"

namespace Pine::UI
{
    inline FString TowerName(const Rules& R,const Tower& A){
        if(A.Kind<0)return TEXT("空位");
        const FString Name=R.Types[A.Kind].Name;
        if(A.Path>0)return Name+TEXT(" · ")+Titles[A.Kind][A.Path-1];
        return Name+TEXT(" · ")+N(A.Rank)+TEXT(" 级");
    }
    inline FString PlanAction(const Pass& G,const Advice& Tip){
        if(!G.Opening.Towers.IsValidIndex(Tip.Site))return TEXT("");
        const auto& A=G.Opening.Towers[Tip.Site];
        const FString Site=N(Tip.Site+1)+TEXT(" 号位   ");
        if(Tip.Action==Adjustment::Build)
            return Site+TEXT("建造")+G.Types[Tip.Choice].Name;
        if(Tip.Action==Adjustment::Raise){
            if(A.Rank==1)return Site+G.Types[A.Kind].Name+TEXT("升至 2 级");
            return Site+G.Types[A.Kind].Name+TEXT("选「")+Titles[A.Kind][Tip.Choice-1]+TEXT("」");
        }
        if(Tip.Action==Adjustment::Target)
            return Site+G.Types[A.Kind].Name+TEXT("改为「")+Priorities[Tip.Choice]+TEXT("」优先");
        return TEXT("");
    }
    inline FString Predicted(const Advice& Tip){
        if(Tip.Lives>0)return TEXT("不放陨火推演   ·   城防剩 ")+N(Tip.Lives);
        if(Tip.FurtherKills>0)return TEXT("不放陨火推演   ·   多击败 ")+N(Tip.FurtherKills)+TEXT(" 名，仍需支援");
        return TEXT("推演中巨像余血更低，仍需支援");
    }
    inline FString GateDetail(const Pass& G){
        const double Pct=100.*G.Notes.LastHP/FMath::Max(1.,G.Notes.LastMax);
        const FString Remain=Pct>0&&Pct<.1?FString(TEXT("不足 0.1%")):FString::Printf(TEXT("%.1f%%"),Pct);
        const FString Name=G.Troops[FMath::Clamp(G.LostKind,0,3)].Name;
        return (G.Twin()?FString(Bridges[G.Notes.LastEntry])+TEXT(" · "):FString())+Name+TEXT("剩 ")+Remain+TEXT(" 生命入城    ·    城防 −")+N(G.Notes.Absorbed);
    }
    inline FString AttackRecord(const Contribution& W){
        return W.BossShots?FString::Printf(TEXT("第 %.1f 秒首次瞄准巨像   ·   共 %d 次"),W.FirstBossShot,W.BossShots):
            FString(TEXT("本波没有直接瞄准巨像开火"));
    }
}
