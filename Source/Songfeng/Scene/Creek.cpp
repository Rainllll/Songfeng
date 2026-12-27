#include "Scene/Landscape.h"
#include "Scene/Pavilion.h"
#include "Core/Grove.h"

namespace Pine::Garden
{
    namespace
    {
        const Col Cedar=C(0x783724),Tea=C(0xC76630);
        void Lotus(Layer& L,V O,double Width,double A,bool Flower)
        {
            auto& M=L.Solid;
            const Col Tip=C(0x72B34D),Root=C(0x216D52);
            L.Veil.Contact(Flat(O),-2.5,Width*1.46,C(0x124350),.57);
            for(int j=0;j<10;j++){
                V R=Dir(A+Tau*j/11),S=Dir(A+Tau*(j+1)/11);
                V Edge=O+R*Width+Up3*1.3;
                M.Gradient(O,Edge,O+S*Width+Up3*1.3,Root,Tip,Tip);
                if(j%2==0)M.Bar(O+Up3*.54,Edge+Up3*.45,.47,C(0xB3D065));
            }
            if(!Flower)return;
            O+=Up3*2.;
            for(int j=0;j<9;j++){
                V F=Dir(A+Tau*j/9),Side=Up3^F;
                V P0=O+Up3*4+F*5;
                const V Q=O+F*9+Up3*(j%2?9.:11.);
                M.Gradient(O,P0-Side*3.6,Q,C(0xDF507C),C(0xFCAEAE),C(0xFFECDA));
                M.Gradient(O,Q,P0+Side*3.6,C(0xDF507C),C(0xFFECDA),C(0xFCAEAE));
            }
            M.Cylinder(O,3.3,7,C(0xFFD465),7);
        }
    }
    void Landscape::Stream()
    {
        FinishScope Style(M,Coat::Water);
        const Col Moss[]={C(0x609674),C(0x46A79A),C(0x268F9F),C(0x157B94),C(0x258DA4),C(0x49ACA7),C(0x659978)};
        const Col Ice[]={C(0xA0D0E6),C(0x5EAFC7),C(0x2E86AA),C(0x185579),C(0x217899),C(0x69BDD7),C(0xBAEBFC)};
        const Col* Color=Board.Twin()?Ice:Moss;
        const double Lanes[]={-1.,-.82,-.51,0.,.51,.82,1.};
        auto Position=[&](double Y,double Side,double Z){
            const double Extra=7.*sin(.013*Y+2.*Side)+6.*cos(.043*Y);
            return V(River(Y)+Side*(98.+Extra),Y,Z);
        };
        for(int j=-98;j<98;j++){
            const double Y=j*18.;
            M.FinishKind=Coat::Water;
            for(int i=0;i<6;i++){
                const double U=Lanes[i],W=Lanes[i+1];
                M.FadeQuad(Position(Y,U,-3),Position(Y,W,-3),Position(Y+18,W,-3),Position(Y+18,U,-3),
                           Color[i],Color[i+1],Color[i+1],Color[i]);
            }
            M.FinishKind=Coat::Stone;
            for(int s:{-1,1}){
                double A=s==1?Y:Y+18,B=s==1?Y+18:Y;
                const Col Shore=Board.Twin()?C(0xD0F6FF):C(0x9A9865),Bank=Board.Twin()?C(0x8FADC3):C(0x557E46);
                const V Inner=Position(A,.91*s,-3.97),Outer=Position(A,1.08*s,2.);
                const V Far=Position(B,1.08*s,2.),End=Position(B,.91*s,-3.97);
                M.FadeQuad(Inner,Outer,Far,End,Shore,Shore,Shore,Shore);
                M.FadeQuad(Outer,Position(A,1.28*s,-6.),Position(B,1.28*s,-6.),Far,Shore,Bank,Bank,Shore);
            }
        }
        for(int s:{-1,1})for(double Y=-1490.;Y<1550.;Y+=R(25,63)){
            if(FMath::Abs(Y-Board.BridgeY(0))<123.)continue;
            if(Board.Twin()?FMath::Abs(Y-Board.BridgeY(1))<123.:FMath::Abs(Y-55)<95.)continue;
            V Edge=Position(Y,s*R(.87,1.08),-6);
            double Size=R(11.,39.);
            if(R(0,1)>.31){
                const Col Boulder=Mix(C(0x526473),C(0x88816E),float(R(.12,.88)));
                Stone(Edge,Size,Size*R(.48,1.16),R(0,Tau),Boulder);
                Stone(Edge+AxisS*Size*.86,Size*.56,Size*.42,R(0,Tau),Boulder);
                Art.Veil.Contact(Flat(Edge),-2.75,Size*1.81,C(0x193448),.49);
                Art.Veil.Contact(Flat(Edge)-P(s*Size*.79,0),-2.71,Size*.8,C(0xBBFAE6),.27);
            }
            if(Board.Twin()){
                V Shelf=Position(Y,s*R(.61,.88),-4.);
                const double Width=R(11.,34.);
                M.Cone(Shelf,Shelf+Up3*6,Width*1.05,Width,C(0xB5DEEA),6);
                M.Cone(Shelf+Up3*6,Shelf+Up3*8,Width,Width*.86,C(0xEAF9FF),6);
                if(R(0.,1.)>.59)M.Cylinder(Position(Y+18,s*.32,-3),Width*.49,3.,C(0x94DDFA),5);
                continue;
            }
            if(R(0,1)>.31){
                Grove::Tuft(M,Edge+AxisE*s*20,1.75,C(0x7BBF48));
                Grove::Tuft(M,Edge+AxisE*s*14-AxisS*6,1.24,C(0xA9B443));
            }
            if(R(0.,1.)>.79){
                M.FinishKind=Coat::Leaf;
                V Pond=Position(Y,s*R(.35,.64),-1.2);
                Lotus(Art,Pond,17,R(0,Tau),true);
                Lotus(Art,Pond+AxisS*21+AxisE*9,11,R(0,Tau),false);
            }
        }
    }
    void Landscape::Crossing(int Entry)
    {
        using namespace Decor;
        FinishScope Surface(M,Coat::Wood);
        const double CenterY=Board.BridgeY(Entry);
        const Col Paint=Entry?C(0x176886):Scarlet,Trim=Entry?C(0x69DEEA):Gold;
        auto Plank=[CenterY](int i){return V(-1192+i*25,CenterY,5+12*cos(i*.24));};
        for(int i=-6;i<=6;i++){
            const V Q=Plank(i);
            const Col Wood=Mix(Cedar,C(0xDD935B),float(R(.42,.91)));
            M.Rounded(Q,V(12.21,107,5),1.45,Wood);
            for(int j:{-1,1}){
                const V O=Q+AxisS*95*j;
                for(int n:{-1,1})M.Cylinder(Q+AxisS*(81*j)+AxisE*6*n+Up3*4.62,1.93,1.56,C(0x623E30),6);
                if(i%3==0){
                    M.Lathe(O-Up3*9,O+Up3*54,7.5,7.5,Lacquer,12);
                    M.Cylinder(O+Up3*8,10,5,Deep,8);
                    M.Cylinder(O+Up3*44,9,5,Gold,8);
                    M.Cylinder(O+Up3*51,10,4,Deep,8);
                    M.Ellipsoid(O+Up3*58,V(6.5,6.5,8.),Gold,8,4);
                    if(i==6||i==-6){
                        M.Lathe(O+Up3*53,O+Up3*102,4,4,Cedar,9);
                        Lamp(Art,O+Up3*100,1.09);
                    }
                }
                if(i<6){
                    V Next=Plank(i+1)+AxisS*95*j;
                    M.Bar(O+Up3*35,Next+Up3*35,5.3,Paint);
                    M.Bar(O+Up3*40,Next+Up3*40,4.5,Trim,1.25);
                    if(Board.Twin()){
                        M.Bar(O+Up3*44,Next+Up3*44,4.9,C(0xE5F2FF),2.5);
                        if(i%2==0)M.Cone(O-Up3*4,O-Up3*(9+R(8,19)),4,.4,C(0xB0E4FF),5);
                    }
                    M.Bar(O+Up3*13,Next+Up3*13,3.4,Lacquer);
                    M.Bar(O-Up3*4,Next-Up3*4,9,Cedar);
                    M.Bar(O+Up3*16,Next+Up3*31,2.1,Lacquer);
                }
            }
        }
        if(Board.Twin())return;
        const V Center(-1317,55,85),Axle=V(1,.29,0).GetSafeNormal(),Flow=Up3^Axle;
        for(int s:{-1,1}){
            V Hub=Center+Axle*(s*80);
            M.Lathe(Hub-Up3*88,Hub+Up3*12,13,11,Cedar,10);
            for(int k:{-1,1}){
                M.Bar(Hub,Hub+Flow*k*51.-Up3*85,8,Cedar);
                M.Cylinder(Hub+Flow*k*51.-Up3*91,17,24,Ash,8);
            }
            M.Bar(Hub-Flow*56-Up3*73,Hub+Flow*56-Up3*73,9,Tea);
            M.Cylinder(Hub+Up3*12,16,6,Gold,10);
            M.Cone(Hub+Up3*18,Hub+Up3*32,15,2,Tile,8);
        }
        for(int n=0;n<8;n++){
            V Q=Center+Flow*(109.+7*n)+AxisE*R(-40.,40.);
            Art.Veil.Contact(Flat(Q),-2.37,R(12.,31.),C(0x99EDDF),.26);
        }
    }
}
