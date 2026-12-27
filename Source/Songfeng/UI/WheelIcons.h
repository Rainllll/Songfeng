#pragma once
#include "UI/Symbols.h"
#include "UI/WheelLayout.h"

namespace Pine::UI
{
    // Each symbol has a distinct silhouette at 720p. Two amber chevrons
    // repeat the single one used by affordable level badges.
    inline void ChevronUp(Pen& D,P O,Col Hue,double R){
        for(double S:{-1.,1.})D.Polygon({O+P(0,-.64*R),O+P(S*R,0),O+P(S*R,.43*R),O+P(0,-.21*R)},Hue);
    }
    inline void CrownIcon(Pen& D,P O,Col Hue){
        D.Polygon({O+P(-11,-6),O+P(-5,-1),O+P(0,-10),O+P(5,-1),
                   O+P(11,-6),O+P(8,5),O+P(-8,5)},Hue,&O);
        D.Box(O.X-8,O.Y+7,16,2.5,Hue,1.);
        D.Dot(O+P(0,1),2.7,Dark,4);
    }
    inline void AimIcon(Pen& D,P O,int Mode,Col Hue,Col Fill){
        switch(Mode){
        case First:
            D.Dot(O,9.5,Hue,28);D.Dot(O,6.9,Fill,28);
            D.Dot(O,2.8,Hue,12);
            for(int I=0;I<4;++I){
                const P A=Ray(I*Tau/4.);
                D.Stroke(O+A*5.8,O+A*13,2.3,Hue);
            }
            break;
        case Heavy:
            D.Polygon({O+P(-10,-8),O+P(0,-11),O+P(10,-8),O+P(9,4),O+P(0,12),O+P(-9,4)},Hue);
            D.Polygon({O+P(-7,-6),O+P(0,-8),O+P(7,-6),O+P(6,3),O+P(0,8),O+P(-6,3)},Fill);
            D.Polygon({O+P(0,-6),O+P(5,-4),O+P(4,2),O+P(0,5)},Hue);
            break;
        case Swift:
            D.Polygon({O+P(-1,-11),O+P(8,-11),O+P(1,-2),O+P(10,-2),
                       O+P(-5,12),O+P(-1,2),O+P(-9,2)},Hue,&O);
            break;
        default:
            for(P A:{P(-6.7,5.),P(6.7,5.),P(0,-6.5)}){
                D.Dot(O+A,5.4,Hue,7);D.Dot(O+A,2.4,Fill,7);
            }
            break;
        }
    }

    inline void PathIcon(Pen& D,P O,int Kind,bool Second,Col Tint,Col Fill){
        if(Kind==0&&!Second){
            for(int I=-1;I<=1;I++){
                P A=Ray(-Tau*.25+I*.49),B(-A.Y,A.X);
                const P Root=O+P(I*2.6,10);
                D.Stroke(Root,Root+A*16.,2.6,Tint);
                D.Polygon({Root+A*22.,Root+A*13.5+B*4.2,Root+A*13.5-B*4.2},Tint);
            }
        }else if(Kind==0){
            AimIcon(D,O,Heavy,Tint,Fill);
            D.Stroke(O+P(-10,10),O+P(10,-10),5.5,Fill);
            D.Stroke(O+P(-10,10),O+P(6,-6),2.75,Tint);
            D.Polygon({O+P(11,-11),O+P(8,-2),O+P(2,-8)},Tint);
        }else if(Kind==1&&!Second){
            const P Heart=O+P(0,4);
            D.Polygon({O+P(-10,2),O+P(-5,-4),O+P(-5,0),O+P(0,-12),O+P(5,-5),
                       O+P(6,-1),O+P(8,-4),O+P(10,4),O+P(6,10),O+P(-5,10)},Tint,&Heart);
            D.Shard(Heart+P(0,1),6,C(0xFFA348),Fill);
        }else if(Kind==1){
            for(int I=0;I<8;I++){
                const P F=Ray(I*Tau/8.);
                D.Stroke(O+F*7,O+F*(I%2?12:13),2.6,Tint);
            }
            D.Dot(O,6,Tint,8);D.Dot(O,3,Fill,8);
        }else if(Kind==LightningTower){
            if(Second){
                D.Shard(O,6.3,Tint,Tint);
                for(int I=0;I<4;++I){
                    const P Axis=Ray(Tau*(I+.5)*.25);
                    D.Stroke(O+Axis*13.,O+Axis*9.,2.4,Tint);
                    const P Side(-Axis.Y,Axis.X);
                    D.Polygon({O+Axis*4.,O+Axis*10.+Side*3.6,O+Axis*10.-Side*3.6},Tint);
                }
            }else{
                const P Points[]={O+P(-10,7),O+P(-5,-9),O+P(5,8),O+P(11,-6)};
                for(int I=0;I<4;++I){
                    if(I)D.Stroke(Points[I-1],Points[I],2.3,Tint);
                    D.Dot(Points[I],3.9,Tint,6);
                }
            }
        }else if(Kind==BladeTower){
            if(Second){
                D.Stroke(O+P(-9,-8),O+P(5,-8),2.8,Tint);
                D.Stroke(O+P(5,-8),O+P(11,0),2.8,Tint);
                D.Stroke(O+P(11,0),O+P(5,8),2.8,Tint);
                D.Stroke(O+P(5,8),O+P(-4,8),2.8,Tint);
                D.Polygon({O+P(-13,8),O+P(-3,2),O+P(-3,14)},Tint);
            }else for(int I=0;I<4;++I){
                const P X=Ray(Tau*I*.25),Y=P(-X.Y,X.X);
                D.Polygon({O+X*2.,O+X*12.-Y*3.,O+X*8.+Y*8.},Tint);
            }
        }else if(!Second){
            for(int I=0;I<6;I++){
                const P F=Ray(I*Tau/6.-Tau/4.),B(-F.Y,F.X);
                D.Stroke(O,O+F*12.,2.35,Tint);
                for(double Sign:{-1.,1.})D.Stroke(O+F*6.,O+F*9.+B*3.4*Sign,2.,Tint);
            }
        }else{
            D.Shard(O,12,Tint,Tint);D.Shard(O,7,Fill,Fill);
            for(int S:{-1,1})D.Dot(O+P(S*10,0),3.4,Tint,4);
        }
    }

    inline void WheelButton(Pen& D,const Pass& B,const WheelSlot& Slot)
    {
        const int Id=Slot.Id;
        const auto& A=B.Towers[B.Selected];
        const bool Hot=D.Over(Id),Down=D.Down(Id),Sell=Id==Action::Sell;
        const bool Charge=Id==Action::Raise||Id==Action::SpecialA||Id==Action::SpecialB;
        const bool Active=Id==Action::Target+A.Focus;
        const bool Confirm=Sell&&B.T<B.ArmSell;
        const bool Ready=Charge&&B.Coins>=B.Price(B.Selected);
        const bool Maxed=Id==Action::Mastery;
        const bool Alt=Id==Action::SpecialB||(Maxed&&A.Path==2);
        const Col Accent=Sell?Coral:Charge||Maxed?(Alt?Mint:Gold):Id==Action::Close?Sub:Mint;
        const Col Rim=Hot?Ivory:Confirm?Coral:Active?Mint:Ready?Gilt:Charge?C(0x9D8262):Sell?C(0xDD936A):Brass;
        const Col Enamel=Sell?C(0x592C26):Id==Action::Close?C(0x1A3130):C(0x103739);
        Col Fill=Ready?Accent:Confirm?Coral:Active?C(0x107463):Enamel;
        Fill=Mix(Fill,Down?Dark:Ivory,Down?.15f:Hot?.12f:0.f);
        Col Tint=Ready||Confirm?Dark:Charge?C(0xCBB993):Hot||Active?Ivory:Sell?Coral:Maxed?Accent:Sub;
        const double R=Slot.Hit-2.+D.HoverFade(Id)*2.-(Down?1.6:0.);
        const P O=Slot.Center+P(0,Down?1.:0.);
        D.RoundZone(Slot.Center,Slot.Hit,Id);
        D.Dot(O+P(0,2),R+2.0,Alpha(Dark,.76f),32);
        if(Hot||Ready||Active)D.Dot(O,R+4.,Alpha(Accent,Hot?.28f:.13f),32);
        D.Dot(O,R+1.,Dark,32);
        D.Dot(O,R,Rim,32);
        D.Dot(O,R-(Hot||Active?2.2:1.6),Mix(Fill,Dark,.44f),32);
        D.Dot(O-P(0,.6),R-3.2,Fill,32);
        if(Id==Action::Raise){
            ChevronUp(D,O-P(0,3.9),Tint,10.);
            ChevronUp(D,O+P(0,5.9),Tint,10.);
        }else if(Id==Action::SpecialA||Id==Action::SpecialB){
            PathIcon(D,O,A.Kind,Alt,Tint,Fill);
        }else if(Maxed){
            CrownIcon(D,O,Tint);
        }else if(Id==Action::Close){
            Icon(D,Glyph::Close,O,11.5,Tint);
        }else if(Sell){
            if(Confirm){
                Icon(D,Glyph::Mark,O,12.,Dark);
                const double Fraction=FMath::Clamp((B.ArmSell-B.T)/2.3,0.,1.);
                for(int K=0;K<48*Fraction;++K)
                    D.Stroke(O+Ray((K-12)*Tau/48.)*(R+3.),O+Ray((K-11)*Tau/48.)*(R+3.),3.,Coral);
            }else{
                Coin(D,O+P(2.5,1),8.6);
                D.Stroke(O+P(-10,7),O+P(-10,-4),2.6,Coral);
                D.Stroke(O+P(-10,-4),O+P(-5,-10),2.5,Coral);
                D.Polygon({O+P(-1,-13),O+P(-9,-12),O+P(-3,-6)},Coral);
            }
        }else{
            AimIcon(D,O,Id-Action::Target,Tint,Fill);
            if(Active){
                const P Tick=O+P(13,13);
                D.Dot(Tick,7.8,Dark,12);D.Dot(Tick,6.6,Mint,12);
                Icon(D,Glyph::Mark,Tick,4.8,Dark);
            }
        }
    }
}
