#include "Battle/Battle.h"
#include "Scene/Pavilion.h"
#include "Core/Grove.h"
namespace Pine
{
    namespace
    {
        using namespace Decor;
        double Height(const Tower& A){return 100+A.Rank*18;}
        V Crown(P Site,const Tower& A){return At(Site,22+Height(A));}
        Col Metal(const Tower& A){return A.Path==1?C(0xFFDA74):A.Path==2?C(0x8EFFDC):Gold;}
        const Col Wood=C(0x914633),Bone=C(0xFFF0C0),Hull=C(0x2B354D);
    }
    void Pass::TowerBase(Layer& L,int Id)const
    {
        using namespace Decor;
        const Tower& A=Towers[Id];const P S=Sites[Id];
        Mesh& M=L.Solid;
        V O=At(S,22);
        FinishScope Surface(M,Coat::Wood);
        if(A.Kind<0){
            M.Cylinder(O-Up3*2,78,4,C(0x86502D),32);
            for(int j=-3;j<=3;j++){
                double R=FMath::Sqrt(76.*76.-FMath::Square(20.*j));
                M.Rounded(O+V(0,j*20,1.),V(R,9.6,1.8),1.1,Mix(C(0x895139),C(0xAE7049),float(.5+.32*sin(j*7.))));
            }
            L.Light.FlatRing(S,25.1,68,2.3,C(0xFFE5A0),48);
            L.Light.FlatRing(S,25.1,60,1.25,C(0xD49F60),44);
            M.FinishKind=Coat::Brass;
            for(int k=0;k<4;k++){
                V Q=At(S,25)+Dir(Tau*k/4+.78)*62;
                M.Cone(Q,Q+Up3*6,5,3,Gold,8);
            }
            return;
        }
        const double H=Height(A);
        const V Top=Crown(S,A);
        const Col Trim=Metal(A);
        const Col Base=A.Kind==LightningTower?C(0x473577):A.Kind==BladeTower?C(0x165443):A.Kind==2?C(0x206E87):A.Kind==0?C(0x974125):C(0x394354);
        const Col Post=A.Kind==LightningTower?C(0xAE77CB):A.Kind==BladeTower?C(0x4CBA81):A.Kind==0?C(0xCB5932):A.Kind==1?C(0x637188):C(0x5BA6AE);
        const Col Glass=A.Kind>=LightningTower?C(Hues[A.Kind]):A.Kind==0?C(0xFFC367):A.Kind==1?C(0xFF742A):C(0x71E9FA);
        const Col RoofTint=A.Kind==LightningTower?C(0x532A75):A.Kind==BladeTower?C(0x12553D):A.Kind==0?C(0x923628):A.Kind==1?C(0x263344):C(0x19677A);
        M.FinishKind=Coat::Stone;
        M.Cone(O,O+Up3*12,84,81,Deep,16);
        M.FinishKind=Coat::Brass;
        M.Lathe(O+Up3*12,O+Up3*18,82,78,Trim,24);
        M.FinishKind=A.Kind==0?Coat::Wood:Coat::Iron;
        M.Cone(O+Up3*16,Top-Up3*26,70,50,Base,8,.392699);
        for(int i=0;i<8;i++){
            const V F=Dir(Tau*i/8.),R=Up3^F,B=Dir(Tau*(i+.5)/8.);
            V Foot=O+B*69+Up3*17,Head=Top+B*49-Up3*25;
            M.FinishKind=A.Kind==0?Coat::Wood:Coat::Iron;
            M.Cone(Foot,Head,9.3,6.5,Post,7);
            M.Bar(Head-Up3*21,Head+B*23+Up3*2,6,Post);
            M.Rounded(Head+B*9,V(24,9,5),2,Post,B.Rotation());
            V Q=F*(.92388*(70.-20.*(H*.53-16)/(H-42.)))+O+Up3*(H*.53);
            auto Window=[&](double X,double Y,double Z){return Q+F*(X-Z*18.48/(H-42.))+R*Y+Up3*Z;};
            M.Quad(Window(1,-14,-17),Window(1,14,-17),Window(1,14,17),Window(1,-14,17),Deep);
            for(int k:{-1,1}){
                M.Bar(Window(2,14*k,-18),Window(2,14*k,17),2,Post);
                L.Light.Quad(Window(1.8,8*k-3.,-10),Window(1.8,8*k+3.,-10),Window(1.8,8*k+3.,12),Window(1.8,8*k-3.,12),Glass);
            }
            M.FinishKind=Coat::Brass;
            M.Cylinder(Foot,10,8,Trim,8);
            M.Rounded(Head+B*32,V(4,9.5,6),2,Trim,B.Rotation());
            M.Bar(Window(1,-14,16),Window(1,14,16),2.1,Trim);
        }
        if(A.Rank>=2){
            const V Eave=O+Up3*35.;
            M.FinishKind=Coat::Tile;
            M.Cone(Eave,Eave+Up3*18,96,63,RoofTint,16,Tau/16.);
            M.FinishKind=Coat::Brass;
            M.Lathe(Eave-Up3*4,Eave+Up3,95,97,Trim,24);
            for(int I=0;I<16;I++){
                const V F=Dir(I*Tau/16.);
                M.Bar(Eave+F*94,Eave+F*63+Up3*18,I%2?1.5:2.6,I%2?Post:Trim);
            }
        }
        M.FinishKind=Coat::Iron;
        M.Cylinder(Top-Up3*34,60,16,Hull,12);
        // A flared eave under each mount. Separate ridges make the material readable from overhead.
        M.FinishKind=Coat::Tile;
        M.Cone(Top-Up3*21,Top-Up3*3,88,61,RoofTint,16,Tau/16.);
        for(int i=0;i<24;i++){
            V F=Dir(Tau*i/24.);
            V Lip=Top+F*86-Up3*19;
            M.Bar(Lip,Top+F*59-Up3*1.5,i%3?1.54:2.34,i%3?Post:Trim);
        }
        M.FinishKind=Coat::Brass;
        M.Lathe(Top-Up3*23,Top-Up3*18,88,89,Trim,24);
        M.FinishKind=Coat::Iron;
        M.Lathe(Top-Up3*5,Top+Up3*6,66,65,Deep,20);
        M.Lathe(Top+Up3*6,Top+Up3*11,58,55,A.Kind==0?Wood:Base,20);
        M.FinishKind=Coat::Brass;
        M.Arc(Top+Up3*8,Up3,58,2.65,Trim,28);
        for(int i=0;i<A.Rank;i++){
            M.Cone(O+Up3*(23+i*9),O+Up3*(27+i*9),73-i*2,72-i*2,Trim,8,.392699);
        }
        for(int j=0;j<4;j++){
            V F=Dir(.7854+j*Tau*.25),Q=Top+F*67;
            if(A.Kind>=LightningTower){
                const V Fin=Q+F*(A.Kind==BladeTower?26.:9.)+Up3*(A.Kind==BladeTower?5.:20.);
                M.Bar(Q-Up3*9,Fin,5,Trim);
                M.Cone(Fin,Fin+F*7+Up3*14,7,0,Post,5);
                L.Light.Jewel(Fin,5.4,8,0,Glass,Trim);
            }else if(A.Kind==2){
                M.Cone(Q-Up3*12,Q+F*9+Up3*31,9,3,Trim,7);
                M.Cylinder(Q+F*6+Up3*14,7,6,Deep,8);
                L.Glow.Jewel(Q+F*9+Up3*32,6,12,0,C(Hues[2]),Jade);
            }else if(A.Kind==1){
                M.FinishKind=Coat::Iron;
                M.Rounded(Q-Up3*4,V(10,14,15),3,Ash,F.Rotation());
                M.FinishKind=Coat::Brass;
                M.Rounded(Q+Up3*11,V(11,15,4),2,Trim,F.Rotation());
                M.Cone(Q+F*10,Q+F*12,5,4,Trim,8);
            }else{
                M.Bar(Q-Up3*12,Q+F*19+Up3*6,5,Trim);
                M.Cone(Q+F*15,Q+F*21+Up3*19,6.5,1,Scarlet);
            }
        }
        if(A.Rank>=2){
            L.Light.FlatRing(S,40,81,4,Trim,20);
            for(int k:{-1,1}){
                V Q=O+V(k*63,37,44);
                M.Cylinder(Q,6,H*.51,Trim,6);
                if(A.Rank==3)L.Glow.Jewel(Q+Up3*H*.48,10,17,0,Trim,Scarlet);
                else M.Cylinder(Q+Up3*H*.41,8,12,Lacquer,6);
            }
        }
        if(A.Rank==3){
            V Q=O+V(66,-56,7);M.Cylinder(Q,4,H+59,Lacquer,6);
            M.Cone(Q+Up3*(H+48),Q+Up3*(H+74),6,0,Gold,4);
        }
    }
    void Pass::Structures(Layer& L)const
    {
        for(int i=0;i<Towers.Num();i++)TowerBase(L,i);
    }
    void Pass::Model(Layer& L,int Id)const
    {
        using namespace Decor;
        const Tower& A=Towers[Id];P S=Sites[Id];
        auto& M=L.Solid;auto& Lit=L.Light;auto& Glow=L.Glow;
        if(A.Kind<0){
            bool Hot=(SiteMenu>=0?Id==SiteMenu:Id==Hover)&&!Casting;
            Col Tint=Hot?((!Armed&&SiteMenu<0)||Coins>=Types[VisibleKind()].Cost?C(0x83FFE9):C(0xFF9F69)):C(0xFFF5BB);
            if(Hot){
                Lit.Disc(S,25.4,68,C(0x17645B),20);
                Glow.FlatRing(S,29,93.+4*sin(T*7),4,Tint,32);
            }
            for(double Angle:{0.,Tau*.25})Lit.Box(At(S,29),V(Hot?39.:32.,7,2.5),Tint,Dir(Angle).Rotation());
            return;
        }
        FinishScope Finish(M,Coat::Iron);
        V Top=Crown(S,A);Col Trim=Metal(A);
        Col Dye=C(Hues[A.Kind]);
        V F=At(A.Aim),Side=Up3^F,Q=Top+Up3*40;
        double Recoil=FMath::Clamp(A.Flash/.145,0.,1.);
        if(A.Kind==0){
            M.Lathe(Top+Up3*10,Q,31,19,Hull);
            V Pivot=Q-F*Recoil*10;
            M.FinishKind=Coat::Wood;
            M.Rounded(Pivot,V(61,13,11),4,Wood,F.Rotation());
            M.Rounded(Pivot-F*54,V(10,17,14),3,Lacquer,F.Rotation());
            M.FinishKind=Coat::Brass;
            for(double x:{-51.,-26.,29.,48.}){
                M.Rounded(Pivot+F*x,V(3,14,12),1.6,Trim,F.Rotation());
            }
            M.FinishKind=Coat::Iron;
            M.Bar(Pivot-F*48+Up3*11,Pivot+F*62+Up3*11,5,Hull,3);
            M.Lathe(Pivot-F*47+Up3*15,Pivot+F*70+Up3*15,2.7,2.3,Bone,8);
            for(int k:{-1,1}){
                const double Span=A.Path==1?86:74;
                auto Limb=[&](double X){return Pivot+F*(38.-X*X*(55.+Recoil*9))+Side*k*Span*X+Up3*5;};
                M.FinishKind=Coat::Iron;
                for(int j=0;j<6;j++){
                    V A0=Limb(j/6.),B=Limb((j+1)/6.);
                    M.Bar(A0,B,8.-j*.63,Hull,6.5-j*.35);
                    M.Bar(A0+Up3*(6.7-j*.35),B+Up3*(6.35-j*.35),2.3,Trim,1.4);
                }
                V Tip0=Limb(1.);
                M.Bar(Pivot+F*(-43+Recoil*47)+Up3*15,Tip0+Up3*6,1.4,Bone);
                M.FinishKind=Coat::Brass;
                M.Lathe(Tip0-Up3*8,Tip0+Up3*11,8,6,Trim,9);
                M.Cylinder(Tip0+Up3*10,4,3,Lacquer,8);
                M.Tri(Pivot-F*44+Up3*16,Pivot-F*22+Up3*16,Pivot-F*48+Up3*16+Side*(10*k),Scarlet);
                if(A.Path==1)M.Cone(Pivot+Side*k*28,Pivot+Side*k*28+F*58,9,3,Trim,8);
                if(A.Path==2)M.Bar(Pivot+Side*k*18+Up3*5-F*35,Pivot+Side*k*22+F*47+Up3*4,6,Trim);
            }
            M.Cone(Pivot+F*57+Up3*15,Pivot+F*91+Up3*15,A.Path==2?15:11,0,Trim,5);
            if(Recoil>.5)Glow.Jewel(Pivot+F*84+Up3*14,11,16,0,Dye,Dye);
        }else if(A.Kind==1){
            M.Lathe(Top+Up3*10,Top+Up3*29,44,37,Deep);
            V To=(F+Up3*.41).GetSafeNormal();
            V Base=Q-To*(Recoil*22.),Mouth=Base+To*86.;
            const Col Steel=C(0x394962);
            auto Band=[&](double X,double Y,double R,double R1,Col Hue){
                M.Lathe(Base+To*X,Base+To*Y,R,R1,Hue,24,false);
            };
            Band(-53,-40,26,40,Steel);
            Band(-40,-21,40,42,Steel);
            Band(-21,6,42,35,Steel);
            Band(6,64,35,28,Steel);
            Band(64,82,28,33,Steel);
            M.Lathe(Base-To*57,Base-To*53,23,26,Hull,20);
            M.FinishKind=Coat::Brass;
            Band(-44,-36,39,44,Trim);
            Band(-36,-31,44,41,Trim);
            Band(-22,-17,43,42,Trim);
            Band(10,17,36,35,Trim);
            Band(56,61,31,31,Trim);
            Band(68,74,32,36,Trim);
            Band(74,84,36,36,Trim);
            Band(84,87,36,33,Trim);
            M.Arc(Mouth,To,28,5.5,Trim,22,0,Tau,7);
            M.FinishKind=Coat::Iron;
            // Recessed bore instead of a painted disc.
            M.Lathe(Mouth+To*4,Mouth-To*23,24,21,C(0x1B1B29),22,false);
            M.Lathe(Mouth-To*25,Mouth-To*22,22,22,C(0x100D1A),22);
            if(A.Rank==3)Glow.Cone(Mouth-To*20,Mouth-To*18,14,14,A.Path==1?C(0xFF5532):C(0x50EFB0),14);
            for(int k:{-1,1}){
                M.FinishKind=Coat::Wood;
                M.Rounded(Q+Side*(36*k)-Up3*10,V(26,8,20),6,Scarlet,F.Rotation());
                M.Lathe(Q+Side*31*k,Q+Side*46*k,23,21,Lacquer,14);
                M.FinishKind=Coat::Brass;
                M.Arc(Q+Side*47*k,Side,18,3,Trim,15);
                M.Cone(Q+Side*46*k,Q+Side*52*k,10,8,Trim,8);
                M.Cone(Q+Side*52*k,Q+Side*53*k,4,4,Deep,6);
            }
            if(Recoil>.12){
                Glow.Jewel(Mouth+To*21,31*Recoil,44*Recoil,T,Dye,C(0xFFF2B0));
                L.Veil.Halo(Mouth+To*26,102,Dye,.32*Recoil);
            }
        }else if(A.Kind==2){
            M.Lathe(Top+Up3*10,Top+Up3*22,39,33,C(0x296579));
            Glow.FlatRing(S,Top.Z+23,31,3,Dye,24);
            V Ice=Q+Up3*(46+sin(T*3+Id)*8+Recoil*12);
            M.FinishKind=Coat::Jade;
            M.Jewel(Ice,32,61,T*1.6,C(0xD6FFFB),C(0x1176A6));
            M.FinishKind=Coat::Brass;
            V Tilt=V(sin(T),cos(T),.82).GetSafeNormal();
            M.Arc(Ice,Tilt,51,3.4,Trim,32);
            Lit.Arc(Ice,Tilt,45,1.5,C(0xB2FBFF),27,0,Tau,4);
            L.Veil.Halo(Ice+V(0,13,17),82,Dye,.24+Recoil*.17);
            if(A.Rank>=2){
                for(int i=0;i<(A.Rank==2?2:4);i++){
                    double Angle=-T*1.5+Tau*i/(A.Rank==2?2:4);
                    Glow.Jewel(Ice+Dir(Angle)*57+Up3*12*sin(Angle),9,21,Angle,A.Path==2?Trim:Dye,Dye);
                }
            }
        }else Arsenal(L,Id,Top,Trim);
        M.FinishKind=Coat::Silk;
        if(A.Rank==3)Grove::Pennant(M,Top+V(66,-56,60),.68,T+.36*Id,A.Path==1?Scarlet:Jade);
        if((Id==Selected || (Selected<0&&Id==Hover))&&!Casting)
            Glow.FlatRing(S,27,111,5,Dye,34);
    }
}
