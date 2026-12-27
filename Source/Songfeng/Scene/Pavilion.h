#pragma once
#include "Core/Form.h"

namespace Pine::Decor
{
    inline const Col Lacquer=C(0x9D382B),Scarlet=C(0xD85335),Gold=C(0xF5B94D),Tile=C(0x184755);
    inline const Col Jade=C(0x33767A),Ecru=C(0xFFE9AF),Deep=C(0x213243),Ash=C(0x758491);
    inline void Lamp(Layer& L,V O,double S)
    {
        Mesh& M=L.Solid;
        FinishScope Style(M,Coat::Brass);
        M.Lathe(O-Up3*24*S,O+Up3*22*S,5*S,5*S,Gold,9);
        M.Cylinder(O-Up3*10*S,12*S,21*S,Lacquer,10);
        L.Light.Ellipsoid(O,V(15,15,19)*S,C(0xFF461C),12,7);
        L.Glow.Ellipsoid(O,V(15.26,15.26,14)*S,C(0xFF5B0D),12,5);
        for(int j=0;j<8;j++){
            V A=Dir(j*Tau/8.)*S;
            for(int k:{-1,1})M.Bar(O+A*15.38,O+A*9.2+Up3*16.*k*S,1.04*S,Lacquer);
        }
        for(int k:{-1,1})M.Cylinder(O+Up3*k*17*S,10*S,4*S,Gold,9);
        M.Cylinder(O-Up3*25*S,4.8*S,4*S,Gold,9);
        M.Cone(O-Up3*23*S,O-Up3*40*S,2*S,4*S,Scarlet,6);
        L.Veil.Halo(O+V(0,14,14)*S,57*S,C(0xFF791A),.28);
    }
    // Swept ceramic shingles, with distinct shadow gaps and a brass hip ridge.
    inline void Roof(Mesh& M,V O,double X,double Y,double H,Col Hue=Tile,bool Snow=false)
    {
        FinishScope Style(M,Coat::Tile);
        const Col Dark=Mix(Hue,Deep,.54f),Trim=Mix(Hue,Jade,.61f);
        for(int side=0;side<4;side++){
            V F=Dir(side*Tau*.25),R=Up3^F;
            double W=side%2?Y:X,B=side%2?X:Y;
            auto Pt=[&](double u,double a){
                double x=W*(1-.91*u),y=B*(1-.91*u)*a;
                double z=H*(u*u*.71+u*.29+(1-u)*.33*FMath::Pow(FMath::Abs(a),4.));
                return O+F*x+R*y+Up3*z;
            };
            const int N=FMath::Clamp(int(B/8.)*2,10,26);
            const int Rows=X>95?6:4;
            const double T0=FMath::Max(1.72,H*.043);
            for(int i=0;i<N;i++){
                double a=i*2./N-1.,b=(i+1)*2./N-1.;
                V A=Pt(0,a),B0=Pt(0,b);
                M.Quad(A-Up3*3.8*T0,B0-Up3*3.8*T0,B0,A,Lacquer);
                M.Bar(A-Up3*2.7*T0,B0-Up3*2.7*T0,T0*.73,Dark);
                M.Bar(A,B0,T0*.83,Gold,T0*.55);
                M.Cone(A-F*1.5*T0,A+F*T0,T0*.79,T0*.82,Trim,7);
                for(int q=0;q<Rows;q++){
                    double f=double(q)/Rows,g=double(q+1)/Rows;
                    const Col Shingle=Hue*float(.82+.29*f+.11*(i%2));
                    const float Depth=float(FMath::Clamp((f-.08)*2.1+.23*sin(.75*i+side),0.,.96));
                    const Col Base=Snow?Mix(Shingle,C(0xE3F2FA),Depth):Shingle;
                    const V Lower=Up3*(1.-.5*f)*T0*.42;
                    M.FadeQuad(Pt(f,a)+Lower,Pt(f,b)+Lower,Pt(g,b),Pt(g,a),
                                Base*1.12f,Base*1.12f,Base,Base);
                    M.Quad(Pt(f,a),Pt(f,b),Pt(f,b)+Lower,Pt(f,a)+Lower,Dark);
                    M.Bar(Pt(f,a)+Lower,Pt(g,a)+Lower*.8,T0*(i==0?.91:.43)*(1.-.55*f),i==0?Gold:Trim);
                }
            }
            V Corner=Pt(0,-1);
            V Lift=Corner+(F-R+Up3*1.21)*H*.145;
            M.Cone(Corner,Lift,H*.068,H*.041,Gold,7);
            M.Cone(Lift,Lift+Up3*H*.152,H*.043,0,Gold,6);
            M.Box(O+F*W*.58-Up3*H*.045,V(W*.25,B*.76,H*.074),Deep,F.Rotation());
            for(int a:{-1,1}){
                V Q=O+F*W*.64+R*B*(a*.63)-Up3*H*.164;
                M.Bar(Q,Q+F*H*.24,4.3,Lacquer);
                M.Bar(Q,Q+R*H*.24*a,4.3,Lacquer);
                M.Box(Q+Up3*H*.024,V(7,7,5),Gold);
            }
        }
        M.FinishKind=Coat::Brass;
        M.Cylinder(O+Up3*H*.92,H*.168,H*.16,Gold,12);
        M.Cone(O+Up3*H,O+Up3*1.32*H,H*.088,0,Gold,8);
        M.Ellipsoid(O+Up3*H*1.19,V(.069,.069,.078)*H,Gold,8,4);
    }
    inline void Watch(Layer& L,V O,double S,bool Snow=false)
    {
        Mesh& M=L.Solid;
        M.Cone(O,O+Up3*84*S,64*S,51*S,Ash,8);
        M.Cylinder(O+Up3*73*S,65*S,19*S,Ecru,8);
        M.Box(O+Up3*146*S,V(46,46,59)*S,Lacquer);
        for(int i=0;i<4;i++){
            V F=Dir(Tau*i/4.),R=Up3^F;
            M.Box(O+(Up3*151+F*47)*S,V(4,32,22)*S,Deep,F.Rotation());
            for(int k:{-1,0,1})L.Light.Box(O+(Up3*154+F*52+R*16*k)*S,V(1,5,13)*S,C(0xFFB440),F.Rotation());
            for(int k:{-1,1})M.Cylinder(O+(Up3*87+F*47+R*47*k)*S,6*S,110*S,Scarlet,6);
        }
        Roof(M,O+Up3*194*S,89*S,89*S,68*S,Tile,Snow);
        M.Box(O+Up3*248*S,V(29,29,33)*S,Lacquer);
        Roof(M,O+Up3*271*S,65*S,65*S,52*S,Jade,Snow);
    }
}
