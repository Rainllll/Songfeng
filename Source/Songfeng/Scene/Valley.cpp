#include "Battle/Battle.h"
#include "Core/Grove.h"
#include "Scene/Pavilion.h"
#include "Scene/Landscape.h"
namespace Pine
{
    namespace
    {
        const Col Timber=C(0x824532),Rust=C(0xC56238),Silver=C(0xB9B2A5),Pale=C(0xFDE2B4);
        const Col Wall=C(0x918B89),Slate=C(0x354558);
    }
    void Pass::Fortress(Layer& L)const
    {
        using namespace Decor;
        auto& M=L.Solid;
        FinishScope Surface(M,Coat::Stone);
        V O=At(Road.Last());
        L.Veil.Contact(Flat(O)+P(119,0),5,310,C(0x1D1931),.74);
        for(int k:{-1,1}){
            V Edge=O+AxisS*173*k;
            M.Rounded(Edge+V(112,0,63),V(97,104,69),4,Slate);
            // Staggered masonry on both exposed faces.
            for(int q=0;q<5;q++){
                const double Z=11.+25*q;
                for(int b=0;b<5+(q%2);b++){
                    double A=FMath::Max(-1.,-1.+(b-.5*(q%2))*.4);
                    double B=FMath::Min(1.,A+((b==0&&q%2)?.2:.4));
                    Col Block=Mix(Ash,Silver,float(.16+.115*((b*17+13*q)%5)));
                    M.Rounded(Edge+V(14,52*(A+B),Z),V(6,52*(B-A)-.62,12),2.2,Block);
                    M.Rounded(Edge+V(112+48*(A+B),104*k,Z),V(48*(B-A)-.62,6,12),2.2,Block);
                }
            }
            M.Box(Edge+V(112,0,131),V(111,117,10),Ecru);
            M.Box(Edge+V(112,0,141),V(109,112,5),Deep);
            for(int j=0;j<5;j++){
                V Stone=Edge+V(18,44*j-88,150);
                M.Rounded(Stone,V(19,15,15),3,Silver);
                M.Rounded(Stone+Up3*14,V(21,17,4),2,Twin()?C(0xE6F6FF):Pale);
            }
            V FlagBase=Edge+V(-1,45*k,63);
            M.Box(FlagBase,V(2,21,41),Lacquer);
            M.Box(FlagBase-AxisE*2,V(1,11,11),Gold,FRotator(0,0,45));
            for(int h:{-1,1})M.Box(FlagBase+AxisS*h*18,V(3,1.7,40),Gold);
            M.Bar(FlagBase+V(0,26,42),FlagBase+V(0,-26,42),3.5,Gold);
            Watch(L,Edge+V(164,27*k,105),.87,Twin());
            Lamp(L,O+V(-18,83*k,141),1.28);
        }
        M.FinishKind=Coat::Wood;
        M.Box(O+V(107,0,81),V(80,79,83),Deep);
        for(int i=-4;i<=4;i++){
            M.Box(O+V(26,16*i,68),V(5,7,73),Timber);
            for(int j:{25,75,112})M.Cone(O+V(17,16*i,j),O+V(13,16*i,j),3.4,2.4,Gold,7);
        }
        for(int j:{25,75,112})M.Box(O+V(19,0,j),V(2.5,70,6),Slate);
        for(int k:{-1,1}){
            M.Box(O+V(12,71*k,72),V(9,8,75),Lacquer);
            M.Arc(O+V(9,14*k,65),AxisE,8,2.5,Gold,12);
        }
        M.FinishKind=Coat::Stone;
        M.Rounded(O+V(102,0,162),V(107,162,22),7,Silver);
        M.Rounded(O+V(98,0,169),V(114,166,6),3,Deep);
        M.FinishKind=Coat::Wood;
        M.Box(O+V(109,0,188),V(119,169,9),Lacquer);
        for(int i:{-1,1})for(int j:{-1,1}){
            V Q=O+V(104+i*80,124*j,185);
            M.Cylinder(Q,11,115,Scarlet,8);
            M.Cylinder(Q+Up3*89,15,12,Gold,8);
            Lamp(L,Q+V(-21,17*j,58),1.17);
        }
        M.Box(O+V(105,0,238),V(66,110,53),Lacquer);
        for(int j=-3;j<=3;j++){
            M.Box(O+V(103+j*18,112,244),V(7,2,29),Deep);
            L.Light.Box(O+V(103+j*18,115,244),V(5,1,22),C(0xF7AF50));
        }
        for(int j=-4;j<=4;j++){
            M.Box(O+V(37,21*j,244),V(3,9,29),Deep);
            L.Light.Box(O+V(33,21*j,244),V(1,6,21),C(0xF8AE43));
        }
        for(int j:{225,246,264}){
            M.Box(O+V(30,0,j),V(2,112,2.3),Timber);
            M.Box(O+V(105,118,j),V(72,2,2.3),Timber);
        }
        for(int k:{-1,1}){
            M.Bar(O+V(22,k*126,206),O+V(22,k*146,266),6,Lacquer);
            M.Bar(O+V(22,k*126,241),O+V(2,k*126,268),5,Gold);
        }
        Roof(M,O+V(101,0,280),129,174,103,Twin()?C(0x7598AD):Decor::Tile,Twin());
        M.Cylinder(O+V(101,0,371),4,113,Timber);
        M.Jewel(O+V(101,0,492),8,15,0,Gold,Lacquer);
        for(int j:{-1,1}){
            M.Box(O+V(238,318*j,48),V(70,75,48),Wall);
            Roof(M,O+V(238,318*j,94),93,96,58,Twin()?C(0x7598AD):Decor::Tile,Twin());
        }
    }
    void Garden::Landscape::Footings()
    {
        using namespace Decor;
        FinishScope Surface(M,Coat::Stone);
        for(P Pt:Board.Sites){
            V O=At(Pt,-6);
            Shadow(Pt,162,.64);
            Art.Veil.Contact(Pt,2.2,147,C(0x2E2726),.78);
            M.FinishKind=Coat::Stone;
            M.Cone(O,O+Up3*10,117,114,Slate,16);
            M.Cone(O+Up3*10,O+Up3*19,114,107,C(0x5E666E),16);
            M.Cylinder(O+Up3*18,107,6,Slate,16);
            M.Cylinder(O+Up3*23,82,4,C(0x654839),32);
            for(int i=0;i<16;i++){
                const double A=Tau*(i+.02)/16,B=Tau*(i+.98)/16;
                V X=Dir(A),Y=Dir(B);
                const double H=28.+(i%3)*.48;
                V A1=O+X*83+Up3*H,B1=O+Y*83+Up3*H;
                V A2=O+X*105+Up3*H,B2=O+Y*105+Up3*H;
                V A3=O+X*110+Up3*22,B3=O+Y*110+Up3*22;
                const Col Block=Mix(Silver,Pale,.17f+.108f*((i*3)%5));
                M.FadeQuad(A1,A2,B2,B1,Block*.7f,Block,Block,Block*.7f);
                M.Quad(A2,A3,B3,B2,Block*1.14f);
                M.Quad(A3,A3-Up3*8,B3-Up3*8,B3,Block*.72f);
                M.Quad(A1,A1-Up3*6,A3,A2,Slate);
                M.Quad(B1,B2,B3,B1-Up3*6,Slate);
            }
            M.FinishKind=Coat::Brass;
            M.Arc(O+Up3*27,Up3,81.5,2.9,Gold,36);
            for(int i=0;i<4;i++){
                V F=Dir(Tau*(i+.125)/4.);
                V Q=O+F*93+Up3*27;
                M.Box(Q,V(7,7,2),Slate,Dir(Tau*(i+.625)/4.).Rotation());
                M.Cone(Q+Up3*2,Q+Up3*6,5,3,Gold,7);
            }
        }
    }
    void Garden::Landscape::Build()
    {
        if(Board.Twin())WinterWoods();else Vegetation();
        Stream();
        for(int Entry=0;Entry<Board.Routes();++Entry){
            MountainPath(Entry);
            Crossing(Entry);
        }
        if(Board.Twin())Junction();
        Footings();
        Meadow();
    }
    void Pass::Scenery(Layer& Out)const
    {
        auto& M=Out.Solid;
        Garden::Landscape Hills(*this,Out);
        Hills.Build();
        Fortress(Out);
        FinishScope Surface(M,Coat::Wood);
        for(int Entry=0;Entry<Routes();++Entry){
            const V Start=At(Locate(0.,Entry));
            for(int i:{-1,1}){
                V O=Start+AxisS*124*i;
                M.Cone(O,O+Up3*27,29,25,Slate,8);
                M.Lathe(O+Up3*22,O+Up3*165,18,14,Decor::Lacquer);
                for(int j:{26,108,138})M.Cylinder(O+Up3*j,20,7,Decor::Gold,12);
                M.Bar(O+Up3*117,O+Up3*160+AxisS*i*45,7,Rust);
                M.Bar(O+Up3*117,O+Up3*160-AxisS*i*45,7,Rust);
                Decor::Lamp(Out,O-AxisS*i*25+Up3*106,1.12);
            }
            M.Bar(Start-AxisS*152+Up3*142,Start+AxisS*152+Up3*142,10,Decor::Lacquer);
            M.Bar(Start-AxisS*162+Up3*165,Start+AxisS*162+Up3*165,12,Decor::Tile);
            Decor::Roof(M,Start+Up3*172,47,182,58,Twin()?C(0x7394A8):Decor::Tile,Twin());
            M.Rounded(Start+V(17,0,148),V(6,43,17),3,Decor::Gold);
            M.Rounded(Start+V(22,0,148),V(2,39,14),1,Decor::Deep);
            for(int i:{-1,0,1})M.Box(Start+V(25,i*21,148),V(2,6,6),Decor::Gold,FRotator(0,0,45));
        }
        if(Twin())return;
        M.FinishKind=Coat::Stone;
        for(int i=0;i<7;i++){
            V Q(1323+i*37,-799+i*28,-6);
            if((Flat(Q)-Sites[8]).Size()>231){
                M.Cone(Q,Q+Up3*(102+i*16),58,33,Mix(Slate,Wall,i*.116f),7);
            }
        }
        M.FinishKind=Coat::Wood;
        Grove::Fence(M,V(-533,-275,0),V(-261,-275,0),Timber,.88);
        Grove::Fence(M,V(263,684,0),V(617,684,0),Timber);
        Grove::Fence(M,V(1038,-575,0),V(1336,-575,0),Timber,.97);
    }
}
