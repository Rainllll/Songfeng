#include "UI/Symbols.h"

namespace Pine
{
    void Pass::AimReadout(Pen& D)const
    {
        using namespace UI;
        const auto PreviewHit=Forecast(Ground);
        const P Q=D.Project(At(Ground,10));
        const bool HasBoss=Boss()!=nullptr;
        const double Half=PreviewHit.Hits?143.:104.;
        const double Radius=(D.Project(At(Ground+P(SkillRadius,0),10))-Q).Size();
        const double Gap=Radius*.8+52.;
        const double Direction=Q.X<D.CX?1.:-1.;
        const double Offset=Radius+Half+18.;
        // Keep the readout near the cursor and clear of the giant's silhouette,
        // the spell circle, the fixed health bar and the lower action strip.
        const P Anchors[]={Q-P(0,Gap),Q+P(0,Gap),Q+P(Direction*Offset,-16),Q-P(Direction*Offset,16)};
        P BestPoint(0,0);double MinScore=1.e12;
        for(const auto& Anchor:Anchors){
            const double X0=FMath::Clamp(Anchor.X,Half+16.,D.W-Half-16.);
            const bool OverBar=(HasBoss&&X0>D.CX-392.-Half&&X0<D.CX+129.+Half)||(D.Zoomed&&X0>D.CX+572.-Half);
            const P O(X0,FMath::Clamp(Anchor.Y,OverBar?198.:139.,D.H-209.));
            double Score=(Anchor-O).SizeSquared();
            for(const auto& A:Army)if(InBlast(A,Ground)){
                const double Margin=(A.Kind==3?52.:24.)*(D.Zoomed?1.6:1.);
                if(FMath::Abs(D.Project(At(A.Pos,10)).X-X0)>Half+Margin)continue;
                if(O.Y+40.>D.Project(At(A.Pos,UnitHeight(A.Kind)+28)).Y&&O.Y-40.<D.Project(At(A.Pos,0)).Y+Margin)
                    Score+=A.Kind==3?500000.:30000.;
            }
            if(Score<MinScore){MinScore=Score;BestPoint=O;}
            if(Score<.1)break;
        }
        const double X=BestPoint.X,Y=BestPoint.Y;
        if(!PreviewHit.Hits){
            D.Panel({X-Half,Y-21,2*Half,42},Wash,10);
            D.Text(TEXT("范围内没有敌人"),X,Y,18,Sub);
            return;
        }
        for(const auto& A:Army)if(A.Slow>0&&InBlast(A,Ground)){
            const P Point=D.Project(At(A.Pos,12.));
            const double R=(D.Project(At(A.Pos+P(A.Kind==3?105.:55.,0.),12.))-Point).Size();
            for(int Side=0;Side<4;++Side){
                const double Rad=Side*Tau*.25;
                const auto MarkAt=[&](double Shift){return Point+Ray(Rad+Shift)*P(R,R*.72);};
                D.Stroke(MarkAt(-.37),MarkAt(0),3.6,Blue);
                D.Stroke(MarkAt(0),MarkAt(.37),3.6,Blue);
            }
        }
        const Col Ice=PreviewHit.Iced?Blue:Dim;
        D.Face({X-Half,Y-36,2*Half,72},Paint,Ink,PreviewHit.Iced?Blue:Brass,10,1.6);
        Emblem(D,{X-116,Y-13},MeteorSource,13);
        D.Left(TEXT("命中 ")+N(PreviewHit.Hits),X-94,Y-13,20,Gold);
        D.Box(X-15,Y-25,1,23,Line);
        Emblem(D,{X+9,Y-13},2,12);
        D.Left(TEXT("可碎冰 ")+N(PreviewHit.Iced),X+29,Y-13,19,Ice);
        const FString Target=PreviewHit.Giant?TEXT("含巨像   ·   "):TEXT("");
        D.Text(Target+TEXT("预计击败 ")+N(PreviewHit.Kills)+TEXT("    伤害 ")+N(FMath::RoundToInt(PreviewHit.Damage)),X,Y+16,16,Ivory,false);
    }

    void Pass::ImpactReadout(Pen& D)const
    {
        using namespace UI;
        const double Age=T-Notes.LastCast;
        const auto& HitInfo=Notes.Impact;
        if(Age<0||Age>=1.65||!HitInfo.Hits||Casting||SiteMenu>=0||Selected>=0)return;
        const double X=D.CX+(Boss()?349.:-45.);
        const double Y=126.-FMath::Max(0.,Age-1.37)*30.;
        const float Opacity=float(FMath::Clamp((1.65-Age)/.27,0.,1.));
        const Col Dye=HitInfo.Iced?Blue:Gold;
        D.Box(X-205,Y-21,410,42,Alpha(Dark,.94f*Opacity),10);
        D.Box(X-184,Y+19,368,1.6,Alpha(Dye,.8f*Opacity));
        D.Text(TEXT("陨火命中 ")+N(HitInfo.Hits),X-141,Y,18,Alpha(Gold,Opacity));
        D.Text(TEXT("击败 ")+N(HitInfo.Kills),X-42,Y,18,Alpha(Ivory,Opacity));
        D.Text(TEXT("碎冰 × ")+N(HitInfo.Iced),X+44,Y,18,Alpha(HitInfo.Iced?Blue:Dim,Opacity));
        D.Text(TEXT("伤害 ")+N(FMath::RoundToInt(HitInfo.Damage)),X+148,Y,18,Alpha(Ivory,Opacity));
    }
}
