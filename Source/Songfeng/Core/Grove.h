#pragma once
#include "Core/Form.h"
namespace Pine::Grove
{
    inline void PineTree(Mesh& M,V O,double H,Col Hue,bool Snow=false)
    {
        FinishScope Style(M,Coat::Wood);
        const double Seed=.011*O.X+.074*O.Y;
        const V Lean=Dir(Seed)*H*.069;
        const Col Bark=C(0x673935);
        M.Cone(O-Up3*9,O+Lean+Up3*H*.83,H*.047,H*.013,Bark,7);
        M.FinishKind=Coat::Pine;
        const int N=14;
        const Col Top=Mix(Hue,C(0xADCA55),.24f);
        for(int j=0;j<5;j++){
            const double t=j*.25;
            const double Radius=H*(.29-.164*t)*(.95+.06*cos(Seed+j*3.4));
            const double Base=H*(.155+.142*j);
            const V Core=O+Up3*Base+Lean*(Base/H);
            const double Tip=H*(.34-.08*t);
            const Col Body=Mix(Hue,Top,float(.82*t*t));
            const Col Low=Mix(C(0x102E36),Body,float(.40+.17*t));
            V Edge[N],Middle[N];Col Rim[N];
            for(int i=0;i<N;i++){
                const double A=Seed+.31*j+Tau*i/N;
                V F=Dir(A);
                const double Stretch=(i%2?.85:1.01)+.09*sin(Seed*3.+i*7.13+j*.78);
                Edge[i]=Core+F*Radius*Stretch+Up3*H*((i%2?.054:.008)+.021*sin(Seed+i*2.4+j));
                Middle[i]=Core+F*Radius*(.56+.043*sin(A*3.))+Up3*(Tip*(.36+.038*cos(A*4.)));
                Rim[i]=Body*float(.89+.23*cos(Seed+i*5.73)+.088*(i%2));
            }
            for(int i=0;i<N;i++){
                const int k=(i+1)%N;
                M.Gradient(Core+Up3*(Tip*.094),Edge[k],Edge[i],Low,Low,Low);
                if(Snow){
                    // Scalloped overhangs follow the branches, leaving dark needles underneath.
                    auto Overhang=[&](int n){
                        return FMath::Lerp(Edge[n],Middle[n],.39+.21*sin(n*1.43+j+Seed));
                    };
                    const V A=Overhang(i),B=Overhang(k);
                    const V Pad=Up3*H*.018;
                    const Col Blue=C(0x8FB9CB),Light=C(0xDEEFF6),Peak=C(0xF8FDFE);
                    M.FadeQuad(Edge[i],Edge[k],B,A,Rim[i],Rim[k],Body,Body);
                    M.Quad(A,B,B+Pad,A+Pad,Blue);
                    M.FadeQuad(A+Pad,B+Pad,Middle[k]+Pad,Middle[i]+Pad,Blue,Light,Peak,Light);
                    M.Gradient(Middle[i]+Pad,Middle[k]+Pad,Core+Up3*Tip+Lean*.17,Light,Light,Peak);
                }else{
                    M.FadeQuad(Edge[i],Edge[k],Middle[k],Middle[i],Rim[i],Rim[k],Body*1.04f,Body*1.07f);
                    M.Gradient(Middle[i],Middle[k],Core+Up3*Tip+Lean*.17,Body,Body,Top);
                }
                if(i%2==0&&j<4){
                    V D=Dir(Seed+.31*j+Tau*i/N);
                    V K=Edge[i]+D*Radius*.071-Up3*.036*H;
                    const V W=(Up3^D)*Radius*.16;
                    const V B=Edge[i]-D*Radius*.235+Up3*H*.028;
                    M.Gradient(B-W,K,B+W,Rim[i],Rim[i]*1.24f,Rim[i]);
                    M.Gradient(B+W,K,B-W,Low,Low,Low);
                }
            }
        }
    }
    inline void Oak(Mesh& M,V O,double H,Col Hue)
    {
        FinishScope Style(M,Coat::Wood);
        double Seed=O.X*.091+O.Y*.077;
        const Col Bark=C(0x743D33);
        V Top=O+Dir(Seed)*H*.056+Up3*H*.53;
        M.Cone(O-Up3*9,Top,H*.063,H*.032,Bark,7);
        const Col Shade=Mix(Hue,C(0x971D29),.36f);
        const Col Light=Mix(Hue,C(0xFFCF4B),.27f);
        for(int j=0;j<8;j++){
            V F=Dir(j*2.4+Seed);
            V Center=Top+F*H*(j<6?.195:.078)+Up3*H*(j<6?.071+.117*cos(j*2.3):.245+.019*j);
            M.FinishKind=Coat::Wood;
            V Joint=Top-Up3*.144*H+F*H*.112;
            M.Cone(Top-Up3*.23*H,Joint,H*.039,H*.026,Bark,5);
            M.Cone(Joint,Center,H*.026,H*.017,Bark,5);
            M.FinishKind=Coat::Leaf;
            const V Size=V(.245,.208,.21)*H*(.94+.12*cos(j*1.6+Seed));
            const Col Body=Mix(Shade,Light,float(.29+.33*j/7.+.23*sin(Seed+.77*j)));
            const int First=M.Vertices.Num();
            M.Ellipsoid(Center,Size,Body,7,4,Seed+1.14*j);
            for(int i=First;i<M.Vertices.Num();i++){
                const V Radial=M.Vertices[i]-Center;
                const double Y=Radial.Z/Size.Z;
                M.N[i]=(M.N[i]*.43+Radial.GetSafeNormal()*.57).GetSafeNormal();
                const Col Local=Mix(Body*.63f,Light*1.22f,float(.38+.50*Y+.076*cos(Radial.X)));
                M.Colors[i]=Local.ToFColor(false);M.Colors[i].A=uint8(Coat::Leaf);
            }
            // Small broken leaf silhouettes around each lit canopy.
            for(int k=0;k<11;k++){
                const V Axis=Dir(k*2.4+j+Seed);
                const V Q=Center+Axis*(H*(.173+.042*cos(k*2.16)))+Up3*(H*(.052+.089*sin(Seed+k*.753)));
                V A=Axis*H*.053,B=(Up3^Axis)*H*.045;
                V P0=Q-A+Up3*H*.051,P1=Q+A-Up3*H*.022;
                const Col Tint=k%3?Body*1.14f:Light*1.24f;
                M.Gradient(P0,Q-B,P1,Body,Tint,Tint);
                M.Gradient(P0,P1,Q+B,Body,Tint,Body);
            }
        }
    }
    inline void Tuft(Mesh& M,V O,double S,Col Hue)
    {
        FinishScope Style(M,Coat::Leaf);
        const Col Root=Mix(Hue,C(0x163F32),.64f),Tip=Mix(Hue,C(0xF1D95C),.24f);
        for(int j=0;j<7;j++){
            V F=Dir(2.4*j+O.X*.013),L=O+F*4*S,R=(Up3^F)*3.2*S;
            V K=L+(F*(6.+j*1.3)+Up3*(19+8*sin(O.Y+j*1.22)))*S;
            M.Gradient(L-R,L+R,K,Root,Root,Tip);M.Gradient(L+R,L-R,K,Root,Root,Tip);
        }
    }
    inline void Fence(Mesh& M,V A,V B,Col Wood,double Scale=1)
    {
        int Count=FMath::Max(1,FMath::CeilToInt((B-A).Size()/(101*Scale)));
        for(int j=0;j<=Count;j++){
            V Q=FMath::Lerp(A,B,j/double(Count));
            M.Box(Q+Up3*(31*Scale),V(7,7,34)*Scale,Wood);
            M.Box(Q+Up3*(62*Scale),V(8.2,8.2,5)*Scale,Mix(Wood,C(0xFCDEAC),.46f));
        }
        for(int j:{18,46})M.Bar(A+Up3*j*Scale,B+Up3*j*Scale,4*Scale,Wood,6.7*Scale);
    }
    inline void Gable(Mesh& M,V O,double HalfX,double HalfY,double Height,Col Hue){
        V A=O+V(-HalfX,-HalfY,0),B=O+V(HalfX,-HalfY,0);
        V D=O+V(HalfX,HalfY,0),E=O+V(-HalfX,HalfY,0);
        V L=O+V(-HalfX,0,Height),R=O+V(HalfX,0,Height);
        M.Quad(A,B,R,L,Hue);M.Quad(L,R,D,E,Hue*.92f);
        M.Tri(A,L,E,Hue*.83f);M.Tri(B,D,R,Hue*.87f);
        M.Quad(E,D,B,A,Hue*.5f);
        M.Bar(L,R,6.,Mix(Hue,C(0xFFDB81),.29f));
    }
    inline void Pennant(Mesh& M,V O,double S,double Time,Col Hue)
    {
        V Last=O;
        for(int j=1;j<=10;j++){
            double U=j*.1;
            V Top=O+V(93*U,16*sin(Time*4-U*6)*U,7*sin(Time*3-U*5)*U)*S;
            M.Quad(Last,Last-Up3*(47*S*(1-U+.1)),Top-Up3*(47*S*(1-U)),Top,Hue);
            Last=Top;
        }
    }
}
