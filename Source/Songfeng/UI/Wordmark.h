#pragma once
#include "UI/Symbols.h"

namespace Pine::UI
{
    // Original brush lettering in a 3 x 100 unit grid. The profile of every
    // stroke is independent of the local font or Windows scaling settings.
    inline void Wordmark(Pen& D,P Origin,double S,Col Color)
    {
        struct Mark {double X,Y,Width;};
        const auto Stamp=[&](std::initializer_list<Mark> Points){
            auto It=Points.begin();
            for(auto NextIt=It+1;NextIt!=Points.end();++It,++NextIt){
                P A=Origin+P(It->X,It->Y)*S,B=Origin+P(NextIt->X,NextIt->Y)*S;
                P Dir0=(B-A).GetSafeNormal(),Normal(-Dir0.Y,Dir0.X);
                const P A0=A-Normal*It->Width*S*.5,B0=B-Normal*NextIt->Width*S*.5;
                D.Polygon({A0-Dir0*.55,A+Normal*It->Width*S*.5-Dir0*.55,
                    B+Normal*NextIt->Width*S*.5+Dir0*.55,B0+Dir0*.55},Color);
                if(NextIt+1!=Points.end())D.Dot(B,S*NextIt->Width*.49,Color,8);
            }
        };
        // 松
        Stamp({{2,36,2},{12,38,7},{31,33,8},{42,32,5},{46,34,.7}});
        Stamp({{24,3,1},{30,10,10},{27,42,9},{23,83,10},{20,98,1}});
        Stamp({{24,38,7},{18,51,9},{9,63,5},{-2,76,.6}});
        Stamp({{27,44,2},{37,50,8},{42,59,1}});
        Stamp({{55,16,1},{57,22,10},{49,37,8},{39,47,.4}});
        Stamp({{69,9,1},{76,22,8},{86,32,10},{100,39,9},{105,41,.5}});
        Stamp({{66,37,1},{66,44,11},{52,65,9},{42,76,9},{53,76,6},{84,69,3}});
        Stamp({{75,56,.5},{86,66,8},{94,79,10},{94,85,1}});
        // 风
        Stamp({{127,15,1},{131,22,11},{128,48,10},{121,72,7},{111,86,4},{102,91,.6}});
        Stamp({{130,19,4},{149,17,7},{179,12,8},{187,15,11},{184,44,10},{186,64,10},
            {193,80,12},{203,86,11},{205,78,6},{208,60,.6}});
        Stamp({{139,33,1},{152,44,6},{167,61,10},{173,72,2}});
        Stamp({{170,24,1},{170,33,10},{158,51,8},{145,68,6},{129,79,.5}});
        // 关
        Stamp({{237,7,.4},{248,13,10},{251,23,3}});
        Stamp({{281,0,1},{280,8,12},{271,19,7},{261,28,.4}});
        Stamp({{223,33,.4},{235,34,7},{269,29,7},{289,28,8},{295,30,1}});
        Stamp({{214,56,1},{224,57,8},{258,52,8},{293,48,8},{306,51,.5}});
        Stamp({{259,31,5},{258,45,11},{254,60,10},{244,75,8},{232,85,6},{210,94,.5}});
        Stamp({{258,55,2},{273,68,8},{294,83,13},{312,85,.6}});
    }
    inline void Summit(Pen& D,P O,double Scale,double Clock)
    {
        auto Q=[&](double X,double Y){return O+P(X,Y)*Scale;};
        D.Dot(Q(12,-4),39*Scale,Alpha(Gold,.09f),56);
        D.Dot(Q(12,-4),33*Scale,C(0xFFB75A),56);
        D.Dot(Q(12,-7),30*Scale,C(0xFFCD75),56);
        for(int I=0;I<4;I++){
            double Y=-2+I*6.;
            D.Stroke(Q(-24,Y),Q(48,Y),Scale*(1.3+I*.6),C(0x925737));
        }
        auto Peak=[&](double X,double Y,double W,Col Back,Col Front){
            D.Polygon({Q(X-W,28),Q(X,Y),Q(X+W,28)},Back);
            D.Polygon({Q(X, Y),Q(X+W,28),Q(X+W*.24,28)},Front);
            D.Stroke(Q(X-W,28),Q(X,Y),1.65*Scale,Gold);
            D.Stroke(Q(X,Y),Q(X+W,28),1.1*Scale,Brass);
        };
        Peak(18,-16,49,C(0x2A5451),C(0x173C39));
        Peak(-24,-8,54,C(0x12372F),C(0x081F22));
        Peak(59,6,37,C(0x153A34),Dark);
        Peak(0,10,29,C(0x1A3E39),Dark);
        for(int I=0;I<3;I++){
            double Sway=sin(Clock*.69+I*1.6)*3.6;
            double W=106-I*24.;
            D.Stroke(Q(-W+Sway,28+I*6),Q(W+Sway,28+I*6),Scale*1.46,Gold);
        }
        for(int I=0;I<3;I++){
            double X=-46-I*17.+sin(Clock*.3+I)*4;
            double Y=-21.+sin(I*3.8)*14.+3*sin(Clock*.6+I*3.6);
            double H=3.8+1.4*cos(Clock*1.33+I);
            D.Stroke(Q(X-7,Y-H),Q(X,Y),1.7*Scale,Gold);D.Stroke(Q(X,Y),Q(X+6,Y-H*.57),1.5*Scale,Gold);
        }
    }
    inline void PineSprig(Pen& D,P Root,double S,double Lean,Col Needle){
        auto Q=[&](double X,double Y){return Root+P(X+Lean*Y,Y)*S;};
        D.Stroke(Q(0,0),Q(0,-80),S*3.8,Needle);
        for(int I=0;I<5;I++){
            double Y=-82+I*13,W=9+I*4.;
            D.Polygon({Q(-W,Y+24),Q(0,Y),Q(W*.91,Y+21),Q(-W*.06,Y+19)},Needle);
        }
    }
    inline void Skyline(Pen& D,double X,double Y,double S,double Clock)
    {
        // Tree line is built in the same coordinate space as the title.
        const Col Night=C(0x051D20);
        const double L=FMath::Max(0.,X-428.);
        if(L>0)D.Box(0,0,L+2,D.H,Night);
        D.Wash({L,0,X+10-L,D.H},Night,Alpha(Night,.97f));
        D.Wash({X+10,0,222,D.H},Alpha(Night,.97f),Alpha(Night,.81f));
        D.Wash({X+232,0,313,D.H},Alpha(Night,.81f),Alpha(Night,0));
        for(double Sign:{-1.,1.}){
            double V0=Sign>0?D.H-158.:0.;
            Col ShadeA=Alpha(C(0x0B443C),.58f),ShadeB=Alpha(C(0x0B443C),0.f);
            D.Gradient({0,V0,X+365,158},Sign>0?ShadeB:ShadeA,ShadeB,ShadeB,Sign>0?ShadeA:ShadeB);
        }
        // A pair of steep, overlapping ridges dissolves into the playable valley.
        for(int K=0;K<2;K++){
            Col Tint=K?C(0x081F21):C(0x13403D);
            P A(X-502+K*123.,Y+690+K*78.);
            for(int I=1;I<=20;I++){
                P B(X-502+K*123.+I*35.,Y+682+K*77.+I*8.+28.*sin(I*.71+K*2)+7.*cos(I*1.16));
                if(A.Y<D.H-1&&B.Y<D.H-1){
                    float Fade=FMath::Clamp((X+262.-B.X)/200.,.0,1.);
                    D.Polygon({A,B,P(B.X,D.H),P(A.X,D.H)},Alpha(Tint,Fade*.74f));
                    if(I%2==1&&A.X<X-155)PineSprig(D,A+P(0,8),.39+.13*cos(I),.07*sin(I),Alpha(Tint,.8f));
                }
                A=B;
            }
        }
        PineSprig(D,{X-279,D.H},2.12,-.12,C(0x031719));
        PineSprig(D,{X-234,D.H},1.43,.07,C(0x082222));
        PineSprig(D,{X-165,D.H+4},.93,-.19,C(0x061C1B));
        for(int I=0;I<24;I++){
            double V0=FMath::Fmod(Clock*(13.+I%6)+I*64.,D.H+22)-10.;
            double U0=X-335+FMath::Fmod(I*187.,708.)+28.*sin(Clock*.54+I*5.44);
            if(FMath::Abs(U0-X)<220.&&V0>Y+86&&V0<Y+797)continue;
            P A(U0,V0),B=Ray(I+Clock*.83)*S*(3.+(I%4)),Wing(-B.Y*.41,B.X*.41);
            D.Polygon({A-B,A+Wing,A+B,A-Wing},Alpha(I%3==0?Coral:Gold,.27f+.08f*(I%4)));
        }
    }
}
