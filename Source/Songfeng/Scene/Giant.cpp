#include "Battle/Battle.h"
#include "Core/Grove.h"
#include "Scene/Fall.h"
namespace Pine
{
    void Pass::Giant(Layer& L,const Mob& Unit,const Collapse* Fall)const
    {
        auto& M=L.Solid;
        auto& Glow=L.Glow;
        FinishScope Surface(M,Coat::Stone);
        const Col Obsidian=C(0x28283E),Rim=C(0xA26338),Ivory=C(0xFFE2AD);
        V F=At(Unit.Direction),Side=Up3^F;
        const Motion::Rig Pose(Fall,F,BridgeY(Unit.Entry));
        double Beat=Unit.Dist*.038;
        P Pos=Unit.Pos;
        V O=At(Pos,7+17*FMath::Clamp(1.-FMath::Abs(Pos.X+1192)/175.,0.,1.)*(FMath::Abs(Pos.Y-BridgeY(Unit.Entry))<108.));
        auto Q=[&](double x,double y,double z){return O+F*x+Side*y+Up3*z;};
        const double H=139+FMath::Abs(sin(Beat))*8;
        const float Flash=Fall?float(1.-Motion::Ease(Fall->Age/.16)):0.f;
        const Col Stone=Mix(C(0x42344D),C(0xFFD388),Flash*.68f),Gold=C(0xFDB04B);
        const Col Hot=Mix(C(Unit.Angry?0xFF451D:0xFF9750),C(0x341B33),float(Motion::Ease(Pose.U*1.6)));
        const Col Outer=Mix(Unit.Hurt>0?C(0xCB8676):C(Unit.Angry?0x9A3536:0x584967),C(0xFFE1B9),Flash*.82f);
        if(!Fall)L.Veil.Contact(Pos,Motion::Deck(Pos,Pose.Bridge)+1.61,128,C(0x2C1D33),.69);
        {
            const Motion::Parts Piece(L);
            const V Grip=Q(12-sin(Beat)*38,99,H-57);
            const V HammerHead=Grip+F*76+Up3*71, Tail=Grip-F*38-Up3*38;
            M.FinishKind=Coat::Wood;
            M.Lathe(Tail,HammerHead,9,9,C(0x844131),9);
            M.FinishKind=Coat::Brass;
            const V Handle=(HammerHead-Tail).GetSafeNormal();
            for(int d:{0,23,68,103})M.Cone(Tail+Handle*d,Tail+Handle*(d+8),12,12,Gold,9);
            M.FinishKind=Coat::Iron;
            M.Rounded(HammerHead,V(41,36,34),10,Stone,F.Rotation());
            M.Rounded(HammerHead+Up3*31,V(45,40,9),5,Rim,F.Rotation());
            M.Rounded(HammerHead-Up3*30,V(45,40,10),5,Outer,F.Rotation());
            M.FinishKind=Coat::Brass;
            for(int k:{-1,1})M.Rounded(HammerHead+F*24*k,V(5,38,38),3,Gold,F.Rotation());
            M.Cone(HammerHead+Up3*39,HammerHead+Up3*45,29,24,Gold,8);
            M.Cylinder(HammerHead+Up3*44,21,5,Obsidian,8);
            Glow.Jewel(HammerHead+Up3*47,19,25,0,Hot,Mix(Gold,Stone,float(Pose.U)));
            Pose.LetGo(L,Piece,Motion::Gear::Hammer,HammerHead,HammerHead-Tail);
        }
        const Motion::Parts BodyParts(L);
        for(int k:{-1,1}){
            const Motion::Parts Leg(L);
            double Swing=sin(Beat)*k*(1.-Motion::Ease((Pose.U-.51)/.45));
            V Boot=Q(23*Swing,36*k,25+13*FMath::Max(0.,cos(Beat)*k));
            M.FinishKind=Coat::Stone;
            M.Rounded(Boot,V(42,28,23),10,Stone,F.Rotation());
            M.Rounded(Boot-Up3*16,V(44,30,8),6,Obsidian,F.Rotation());
            for(int n:{-1,0,1})M.Rounded(Boot+F*35+Side*16*n,V(11,7.8,13),4.5,Outer,F.Rotation());
            M.Cone(Q(23*Swing,36*k,41),Q(-4,27*k,104),29,25,Outer,7);
            M.Cylinder(Q(20*Swing,36*k,44),28,8,Gold,7);
            Pose.Limb(L,Leg,Q(-4,27*k,104),k,false);
            const Motion::Parts ArmParts(L);
            M.Bar(Q(0,54*k,H+23),Q(-Swing*24,94*k,H-38),29,Stone);
            V Fist=Q(12-Swing*38,99*k,H-57);
            M.FinishKind=Coat::Iron;
            M.Rounded(Fist,V(33,27,33),11,Outer,F.Rotation());
            M.Cone(Fist+Up3*19,Fist+Up3*32,38,36,Obsidian,8);
            for(int n:{-1,0,1})M.Rounded(Fist+F*19+Side*15*n-Up3*19,V(18,7,16),4,Stone,F.Rotation());
            M.FinishKind=Coat::Brass;
            M.Cylinder(Fist+Up3*24,39,5,Gold,8);
            M.Cone(Fist+F*31,Fist+F*35,16,15,Gold,4);
            Glow.Cone(Fist+F*35,Fist+F*37,11,10,Hot,4);
            for(int j=0;j<2;j++){
                V Arm=Q(-6,(68+j*11)*k,H+8+26*j);
                M.FinishKind=Coat::Iron;
                M.Cone(Arm,Arm+Up3*33,40,50,Outer,8);
                M.FinishKind=Coat::Brass;
                M.Cone(Arm+Up3*21,Arm+Up3*28,49,52,Gold,8);
                M.Cone(Arm+Up3*28,Arm+Up3*38,52,42,Rim,8);
                if(j==1){
                    M.Cylinder(Arm+Up3*37,39,5,Obsidian,8);
                    M.Cone(Arm+Up3*42,Arm+Up3*48,36,29,Outer,8);
                    for(int n=0;n<6;n++)M.Cylinder(Arm+Up3*45+Dir(n*Tau/6.)*24,4.2,7,Gold,6);
                    M.Cylinder(Arm+Up3*46,19,7,Gold,8);
                    M.FinishKind=Coat::Stone;
                    M.Cone(Arm+Up3*52,Arm+Side*k*35-F*20+Up3*88,16,1,Ivory,7);
                }
            }
            Pose.Limb(L,ArmParts,Q(0,54*k,H+23),k,true);
        }
        M.FinishKind=Coat::Iron;
        M.Cone(Q(0,0,77),Q(-4,0,H+53),51,73,Stone,9);
        M.Cylinder(Q(0,0,93),62,14,Gold,9);
        M.Cone(Q(0,0,H-17),Q(0,0,H+32),69,75,Outer,9);
        M.FinishKind=Coat::Brass;
        M.Cone(Q(59,0,H+6),Q(78,0,H+6),39,32,Gold,4);
        M.Cone(Q(77,0,H+6),Q(81,0,H+6),28,25,Obsidian,4);
        for(int k:{-1,1})M.Bar(Q(73,k*24,H+18),Q(23,k*68,H+35),6,Gold);
        Glow.Jewel(Q(81,0,H+6),18,23,Beat,Hot,Mix(Gold,Stone,float(Pose.U)));
        if(!Fall)L.Veil.Halo(Q(106,0,H+16),69,Hot,.32);
        const Motion::Parts HeadParts(L);
        M.FinishKind=Coat::Stone;
        M.Rounded(Q(17,0,H+77),V(46,49,38),11,Stone,F.Rotation());
        M.Rounded(Q(60,0,H+72),V(7,43,15),5,Obsidian,F.Rotation());
        M.Rounded(Q(56,0,H+46),V(16,32,10),6,Outer,F.Rotation());
        M.FinishKind=Coat::Iron;
        M.Cone(Q(10,0,H+83),Q(7,0,H+125),68,35,Outer,9);
        M.FinishKind=Coat::Brass;
        M.Cylinder(Q(10,0,H+84),69,8,Gold,9);
        M.Cylinder(Q(7,0,H+124),36,5,Rim,9);
        M.Cylinder(Q(7,0,H+128),27,5,Gold,9);
        M.Cylinder(Q(7,0,H+132),23,5,Obsidian,9);
        M.Cone(Q(60,0,H+55),Q(77,0,H+83),7,12,Gold,5);
        for(int j=0;j<5;j++){
            V Rad=Dir(Tau*j/5.);
            M.Bar(Q(7,0,H+126)+Rad*31,Q(10,0,H+92)+Rad*65,3.3,Rim);
        }
        for(int k:{-1,1}){
            M.Bar(Q(72,k*5,H+79),Q(67,k*44,H+91),6,Gold);
            M.Bar(Q(63,k*45,H+85),Q(55,k*37,H+46),6,Rim);
            M.Cone(Q(6,k*39,H+105),Q(2,k*56,H+119),22,18,Gold,8);
            M.Cone(Q(2,k*56,H+119),Q(-6,k*72,H+138),16,10,Ivory,8);
            M.Cone(Q(-6,k*72,H+138),Q(-19,k*77,H+161),10,0,Ivory,8);
            if(Pose.U<.36)Glow.Bar(Q(68,k*10,H+68),Q(68,k*36,H+75),4.5,Hot);
        }
        Glow.Jewel(Q(9,0,H+127),19,25,T*.67,Hot,Mix(Gold,Stone,float(Pose.U)));
        Pose.Head(L,HeadParts,Q(0,0,H+50));
        Pose.Body(L,BodyParts,Q(0,0,103));
        if(Unit.Angry&&!Fall){
            for(int i=0;i<9;i++){
                double U=FMath::Frac(i*.347+T*1.87);
                Glow.Jewel(Q(-57+i*6,sin(i*4.2)*47,H+54+U*115),13*(1.-U),32*(1.-U),U,Hot,Gold);
            }
        }
        if(!Fall&&Unit.Slow>0)Glow.FlatRing(Pos,12,113,5,C(0x59E9FF),21);
    }
}
