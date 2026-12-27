#pragma once
#include "Core/Canvas.h"
#include "Battle/Battle.h"
namespace Pine::UI
{
    inline const Col Ivory=C(0xFFF4D6),Gold=C(0xFFCF78),Paint=C(0x173937),Dark=C(0x061B1D),Blue=C(0x84E8FF);
    inline const Col Wash=Alpha(C(0x0B2325),.976f),Glass=Alpha(C(0x173C3E),.96f);
    inline const Col Brass=C(0xBD9255),Gilt=C(0xFFE8A7),Lacquer=C(0xAC422B),Jade=C(0x57BDA8);
    inline void Rule(Pen& D,double X,double Y,double Length){
        D.Box(X,Y,Length,1.25,Alpha(C(0xC6AE77),.33f));
    }
    inline void Knot(Pen& D,P O,double R=6,Col Hue=Gold){
        D.Dot(O,R,Hue,4);D.Dot(O,R*.48,Dark,4);
    }
    inline void Card(Pen& D,Box2 Rect,bool Block=true){
        const double K=FMath::Min(14.,Rect.H*.18);
        D.Cut({Rect.X+1,Rect.Y+4,Rect.W,Rect.H},K,Alpha(Dark,.29f),Alpha(C(0x011417),.6f));
        D.Face(Rect,Alpha(C(0x143633),.985f),Alpha(C(0x081F22),.987f),C(0x937B50),K,1.6);
        if(Rect.W>90.){
            D.Box(Rect.X+K,Rect.Y+1,Rect.W-2*K,1.,Alpha(Gilt,.41f));
            for(double X:{Rect.X+K+4,Rect.X+Rect.W-K-4}){
                D.Box(X-4,Rect.Y+1,8,2,Brass);
            }
        }
        if(Block)D.ZoneAt(Rect,0);
    }
    inline void Ornament(Pen& D,Box2 Rect){
        for(double I:{-1.,1.})for(double J:{-1.,1.}){
            P Q=Rect.Center()+P(I*(Rect.W*.5-10),J*(Rect.H*.5-10));
            D.Stroke(Q-P(4*I,0),Q-P(35*I,0),1.45,Brass);
            D.Stroke(Q-P(0,4*J),Q-P(0,35*J),1.45,Brass);
            D.Stroke(Q-P(15*I,0),Q-P(0,15*J),1.35,Brass);
            D.Dot(Q-P(4*I,4*J),3.5,Gilt,4);
        }
    }
    inline void Dialog(Pen& D,Box2 A){
        Card(D,A);Ornament(D,A);
        const double W=A.W*.35;
        D.Wash({A.X+18,A.Y+19,W,3},Alpha(Brass,.5f),Alpha(Brass,0));
        D.Wash({A.X+A.W-18-W,A.Y+A.H-22,W,3},Alpha(Brass,0),Alpha(Brass,.5f));
    }
    inline void Coin(Pen& D,P O,double R){
        D.Dot(O+P(0,2),R,C(0x99572E),10);
        D.Dot(O,R,C(0xFFDF88),10);
        D.Dot(O,R*.77,C(0xF6AF3D),10);
        D.Dot(O+P(0,.6f),R*.51,C(0xFFEDAB),4);
        D.Dot(O,R*.36,C(0x8E4D26),4);
    }
    inline void Star(Pen& D,P O,double R,Col Tint){
        TArray<P> Outline;
        Outline.Reserve(10);
        for(int k=0;k<10;k++)Outline.Add(O+Ray(k*Tau/10.-Tau/4)*(k%2?.49:1.)*R);
        D.Polygon(Outline,Tint,&O);
    }
    inline void Shield(Pen& D,P O,double R,Col T){
        auto At0=[&](double X,double Y){return O+P(X,Y)*R;};
        D.Polygon({At0(0,-1),At0(.86,-.7),At0(.69,.38f),At0(0,1),At0(-.69,.38f),At0(-.86,-.7)},T);
        D.Polygon({At0(0,-.78),At0(.64,-.55),At0(.49,.25f),At0(0,.73f),At0(-.49,.25f),At0(-.64,-.55)},C(0xB73835));
        D.Shard(O,R*.52,Ivory,T);
    }
    inline void Emblem(Pen& D,P O,int Kind,double R){
        // The same silhouettes are used in the build bar, guide and battle report.
        auto Q=[&](double X,double Y){return O+P(X,Y)*R;};
        Col Base=Kind<TowerCount?C(Hues[Kind]):C(0xFF8557);
        if(Kind==0){
            D.Stroke(Q(-.67,.03f),Q(-.12,.67f),R*.11,Ivory);
            D.Stroke(Q(-.67,.03f),Q(.22,-.5),R*.23,Base);
            D.Stroke(Q(.22,-.5),Q(.51,-.24),R*.22,Base);
            D.Stroke(Q(.51,-.24),Q(-.12,.67f),R*.23,Base);
            D.Stroke(Q(-.48,.49f),Q(.62,-.61),R*.17,C(0xF99552));
            D.Polygon({Q(.85,-.85),Q(.72,-.28),Q(.26,-.72)},Ivory);
        }else if(Kind==1){
            D.Stroke(Q(-.31,.22f),Q(.54,-.54),R*.82,Base);
            D.Stroke(Q(-.36,.23f),Q(.54,-.54),R*.51,C(0x8C4537));
            D.Stroke(Q(.13,-.91),Q(.91,-.14),R*.28,Base);
            D.Dot(Q(-.38,.4f),R*.52,Base,12);D.Dot(Q(-.38,.4f),R*.30,Ink,12);
            D.Dot(Q(-.38,.4f),R*.12,Ivory);
        }else if(Kind==2){
            for(int i=0;i<6;i++){
                P A=Ray(Tau*i/6.-Tau/4),B=P(-A.Y,A.X);
                D.Stroke(O,O+A*R*.99,R*.117,Base);
                for(int s:{-1,1})D.Stroke(O+A*R*.58,O+(A*.79+B*(s*.22))*R,R*.096,Base);
            }
            D.Shard(O,R*.51,Ivory,C(0x2694D1));
        }else if(Kind==LightningTower){
            D.Polygon({Q(-.04,-.88),Q(.69,-.88),Q(-.05,.26),Q(-.71,.26)},Base);
            D.Polygon({Q(-.09,-.15),Q(.71,-.15),Q(-.39,1.02)},Ivory);
            D.Stroke(Q(-.11,-.44),Q(-.41,.10),R*.092,Ivory);
        }else if(Kind==BladeTower){
            D.Dot(O,.61*R,Base,12);D.Dot(O,.40*R,Ink,10);
            for(int k=0;k<4;++k){
                const P X=Ray(Tau*k/4.),Y=P(-X.Y,X.X);
                D.Polygon({O+X*(R*.32),O+(X*.86-Y*.19)*R,O+(X*.72+Y*.68)*R},Base);
                D.Stroke(O+(X*.86-Y*.19)*R,O+(X*.72+Y*.68)*R,R*.09,Ivory);
            }
            D.Shard(O,R*.28,Ivory,Gold);
        }else{
            D.Polygon({Q(-.59,-.04),Q(.22,-.89),Q(.19,-.44),Q(.91,-.73),Q(.4,.43f)},C(0xF05E39));
            D.Dot(Q(-.11,.28f),R*.63,Base,12);
            D.Dot(Q(-.17,.37f),R*.38,C(0xFFDE70),12);
            D.Dot(Q(-.22,.43f),R*.22,Ivory,12);
        }
    }
    inline void Key(Pen& D,P O,const FString& Label,double Width=26,Col Dye=Ivory){
        D.Face({O.X-Width*.5,O.Y-12,Width,24},C(0x132D30),C(0x0A2124),Mix(Dark,Dye,.25f),4,1.15);
        D.Text(Label,O.X,O.Y-.3,15,Dye);
    }
    inline void Rows(Pen& D,Box2 A,int Id,const FString& Top,const FString& Bottom,Col Dye,bool Primary=false,bool Enabled=true){
        const double Z=D.Control(A,Id,Primary,Enabled,Dye);
        D.Text(Top,A.Center().X,A.Center().Y-13+Z,21,!Enabled?Dim:Primary?Dark:Dye);
        D.Text(Bottom,A.Center().X,A.Center().Y+15+Z,17,!Enabled?Dim:Primary?Ink:Sub,false);
    }
    inline void Heading(Pen& D,double X,double Y,const FString& Title,Col Tint=Gold){
        D.Polygon({P(X,Y),P(X+6,Y-8),P(X+12,Y),P(X+6,Y+8)},Tint);
        D.Left(Title,X+24,Y,23,Ivory);
    }
    inline void DimWorld(Pen& D){
        D.Box(0,0,D.W,D.H,Alpha(C(0x031619),.71f));
        D.ZoneAt({0,0,D.W,D.H},0);
    }
    inline FString OrderName(int Index){
        return TEXT("第 ")+N(Index+1)+TEXT(" 波");
    }
}
