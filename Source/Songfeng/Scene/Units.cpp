#include "Battle/Battle.h"
#include "Core/Grove.h"
#include "Scene/Fall.h"
namespace Pine
{
    void Pass::Marcher(Layer& L,const Mob& Unit,const Collapse* Fall)const
    {
        if(Unit.Kind==3){Giant(L,Unit,Fall);return;}
        int K=Unit.Kind;
        double Scale=K==2?1.31:K==1?.97:1.07;
        auto& M=L.Solid;
        P GroundPos=Unit.Pos;
        V F=At(Unit.Direction), S=Up3^F;
        V O=At(GroundPos,7+17*FMath::Clamp(1.-FMath::Abs(GroundPos.X+1192)/172.,0.,1.)*(FMath::Abs(GroundPos.Y-BridgeY(Unit.Entry))<108.));
        const Motion::Rig Pose(Fall,F,BridgeY(Unit.Entry));
        double Cycle=Unit.Dist*.087;
        auto Q=[&](double X,double Y,double Z){return O+(F*X+S*Y+Up3*Z)*Scale;};
        Col Iron=C(0x382C40),Bronze=C(0xEC9B3E),Shield=C(0xB42C2D),Cloth=K==1?C(0x862882):C(0xD8412D);
        if(Unit.Hurt>0)Iron=C(0xFCBF7F);
        if(Unit.Slow>0)Cloth=C(0x5BCFF2);
        if(K>1)Cloth=Unit.Slow>0?Cloth:C(0x423457);
        if(Unit.Hurt>0)Cloth=Mix(Cloth,C(0xFFDEC7),.63f);
        if(Fall){
            const float Flash=float(1.-Motion::Ease(Fall->Age/.11));
            const Col Hit=C(Fall->Frost()?0xC3F9FF:0xFFDBA2);
            Iron=Mix(Iron,Hit,Flash*.73f);
            Cloth=Mix(Cloth,Hit,Flash*.82f);
        }else L.Veil.Contact(GroundPos,Motion::Deck(GroundPos,Pose.Bridge)+1.61,45*Scale,C(0x2F1C23),.62);
        FinishScope Surface(M,Coat::Iron);
        const Col Dark=C(0x241F30),Red=Unit.Slow>0?C(0x9CE9FF):C(0xEF3D28);
        const Col Edge=Mix(Cloth,C(0xFFC576),.16f);
        const Col Bone=C(0xFFE9BF);
        const FRotator Facing=F.Rotation();
        auto Band=[&](V Center,double R,double Z,Col Hue,int N=10){
            M.Cylinder(Center,R*Scale,Z*Scale,Hue,N);
        };
        {
            const Motion::Parts Piece(L);
            const V ShaftBase=Q(-13,31,21),EndPt=Q(23,31,K==1?79:94);
            const V TipAxis=(EndPt-ShaftBase).GetSafeNormal();
            M.FinishKind=Coat::Wood;
            M.Lathe(ShaftBase,EndPt,2.8*Scale,2.4*Scale,C(0x6A3426),7);
            M.FinishKind=Coat::Brass;
            M.Cone(EndPt-TipAxis*10,EndPt,4.1*Scale,3.4*Scale,Bronze,7);
            M.FinishKind=Coat::Silk;
            M.Cone(EndPt-TipAxis*6,EndPt-TipAxis*17-F*5,4*Scale,6*Scale,Red,6);
            M.FinishKind=Coat::Iron;
            M.Cone(EndPt,EndPt+TipAxis*5*Scale,3*Scale,7*Scale,Iron,5);
            M.Cone(EndPt+TipAxis*5*Scale,EndPt+TipAxis*24*Scale,7*Scale,0,Bone,5);
            Pose.LetGo(L,Piece,Motion::Gear::Spear,(ShaftBase+EndPt)*.5,EndPt-ShaftBase);
        }
        if(K>=2){
            const Motion::Parts Piece(L);
            M.FinishKind=Coat::Brass;
            M.Lathe(Q(14,-28,42),Q(26,-28,42),26*Scale,25*Scale,Bronze,14);
            M.FinishKind=Coat::Wood;
            M.Lathe(Q(26,-28,42),Q(29,-28,42),22*Scale,21*Scale,Shield,14);
            M.FinishKind=Coat::Brass;
            M.Cone(Q(29,-28,42),Q(32,-28,42),17*Scale,15*Scale,Bronze,4);
            M.Cone(Q(32,-28,42),Q(37,-28,42),10*Scale,6*Scale,Iron,8);
            for(int j=0;j<6;j++){
                V Q0=Q(28,-28+18*sin(j*Tau/6.),42+18*cos(j*Tau/6.));
                M.Cone(Q0,Q0+F*3.4,2.5*Scale,1.8*Scale,Bronze,5);
            }
            Pose.LetGo(L,Piece,Motion::Gear::Shield,Q(22,-28,42),F);
        }
        const Motion::Parts BodyParts(L);
        for(int k:{-1,1}){
            const Motion::Parts Leg(L);
            double Stride=k*sin(Cycle)*11*(1.-Motion::Ease((Pose.U-.49)/.46));
            V Boot=Q(Stride,k*13,5+FMath::Max(0.,Stride*.61));
            M.FinishKind=Coat::Iron;
            M.Cone(Boot,Q(0,k*10,32),6*Scale,8*Scale,Iron,7);
            M.Rounded(Boot+F*3,V(11,7.5,6)*Scale,3.6,Dark,Facing);
            Band(Boot+Up3*5,8,4,Edge,7);
            Pose.Limb(L,Leg,Q(0,k*10,32),k,false);
            const Motion::Parts ArmParts(L);
            V Shoulder=Q(0,k*20,51);
            V Hand=Q(k>0?1:-Stride,k*28,35);
            M.FinishKind=Coat::Silk;
            M.Cone(Hand,Shoulder,7*Scale,9*Scale,Cloth,7);
            M.FinishKind=Coat::Iron;
            M.Cone(Shoulder-Up3*8,Shoulder+Up3*4,12*Scale,7*Scale,K==2?C(0x617191):Edge,7);
            M.Rounded(Hand,V(7,7.6,7)*Scale,3,Iron,Facing);
            M.FinishKind=Coat::Brass;
            Band(Shoulder-Up3*8,12.2,3,Bronze,7);
            Pose.Limb(L,ArmParts,Q(0,k*19,57),k,true);
        }
        M.FinishKind=Coat::Silk;
        M.Cone(Q(0,0,19),Q(0,0,53),23*Scale,20*Scale,Cloth,9);
        M.FinishKind=Coat::Iron;
        Band(Q(0,0,32),23,6,Iron,10);
        for(int j=0;j<3;j++){
            V Lower=Q(0,0,17+j*5);
            M.Cone(Lower,Lower+Up3*5.3*Scale,(25-j)*Scale,(23-j)*Scale,j%2?Edge:Cloth,10);
        }
        M.FinishKind=Coat::Brass;
        M.Rounded(Q(23,0,35),V(3,7,5)*Scale,2,Bronze,Facing);
        Band(Q(0,0,17),25,2.5,Bronze);
        M.FinishKind=Coat::Silk;
        Band(Q(0,0,49),22,6,Red);
        const Motion::Parts HeadParts(L);
        M.FinishKind=Coat::Iron;
        M.Ellipsoid(Q(1,0,66),V(22,22,20)*Scale,Iron,10,5);
        M.Rounded(Q(19,0,62),V(5,15,6)*Scale,3.4,Dark,Facing);
        M.Lathe(Q(0,0,68),Q(0,0,80),25*Scale,20*Scale,Cloth,13);
        M.Lathe(Q(0,0,80),Q(0,0,88),20*Scale,9*Scale,Edge,13);
        for(int k:{-1,1}){
            M.Rounded(Q(5,20*k,60),V(12,4,10)*Scale,3.1,Cloth,Facing);
            M.Bar(Q(15,20*k,54),Q(15,20*k,69),1.9*Scale,Bronze);
        }
        M.FinishKind=Coat::Brass;
        M.Lathe(Q(0,0,67),Q(0,0,71),(K==1?30.:28.)*Scale,26*Scale,Bronze,14);
        Band(Q(0,0,86),11,5,Bronze,10);
        M.Cone(Q(24,0,68),Q(29,0,69),6*Scale,4*Scale,Bronze,4);
        if(K==2){
            for(int k:{-1,1}){
                M.Cone(Q(0,k*19,73),Q(-3,k*33,86),10*Scale,6*Scale,Bone,6);
                M.Cone(Q(-3,k*33,86),Q(-10,k*39,103),6*Scale,0,Bone,6);
            }
            M.Cone(Q(0,0,91),Q(0,0,101),8*Scale,1.,Bronze,8);
        }else{
            M.FinishKind=Coat::Silk;
            Col Tuft=K==1?C(0xFF8DC5):Red;
            V Bend=Q(-10,0,103),Tail=Q(K==1?-43:-27,3*sin(Cycle),K==1?90:91);
            M.Cone(Q(2,0,90),Bend,6*Scale,9*Scale,Tuft,7);
            M.Cone(Bend,Tail,9*Scale,1,Tuft,7);
        }
        if(Pose.U<.36)for(int k:{-1,1}){
            L.Light.Bar(Q(24,4*k,61),Q(24,13*k,63),2.2*Scale,C(0xFFE389));
        }
        Pose.Head(L,HeadParts,Q(0,0,55));
        M.FinishKind=Coat::Silk;
        // Scarf and coat tails deform in the stride, then travel with the torso.
        const double Length=K==1?59.:35.;
        V Cape=Q(-Length+Pose.U*18,Pose.Hand*Pose.U*14,(K==1?38:22)+sin(Cycle)*5+sin(Pose.U*Tau)*11);
        V Fold=Q(-26,0,45);
        Col Robe=K==1?C(0xD43992):K==2?C(0x6A486D):Shield;
        for(int k:{-1,1}){
            M.FadeQuad(Q(-12,16*k,54),Q(-19,0,57),Fold,Q(-23,k*18,39),Edge,Robe,Robe,Cloth);
            M.FadeQuad(Q(-23,k*18,39),Fold,Cape-Up3*4,Cape+S*k*15,Cloth,Robe,Robe,Edge);
            M.Bar(Q(-23,k*18,39),Cape+S*k*15,1.4,Bronze);
        }
        Pose.Body(L,BodyParts,Q(0,0,31));
        if(!Fall&&Unit.Slow>0)L.Glow.FlatRing(GroundPos,9,42*Scale,3,C(0x4DE9FF),13);
    }
}
