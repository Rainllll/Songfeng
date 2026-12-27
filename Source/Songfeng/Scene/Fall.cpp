#include "Scene/Fall.h"

namespace Pine::Motion
{
    void Section::Pose(Mesh& M,V Pivot,FQuat Turn,V Travel)const
    {
        const V Target=Pivot+Travel;
        for(int j=Vertex;j<M.Vertices.Num();++j){
            M.Vertices[j]=Target+Turn.RotateVector(M.Vertices[j]-Pivot);
            M.N[j]=Turn.RotateVector(M.N[j]);
        }
    }
    double Section::Clearance(const Mesh& M,double Center)const
    {
        double Z=1.e8;
        for(int j=Vertex;j<M.Vertices.Num();++j){
            const V& Point=M.Vertices[j];
            Z=FMath::Min(Z,Point.Z-Deck(Flat(Point),Center));
        }
        return Z;
    }
    void Section::Raise(Mesh& M,double Z)const
    {
        for(int j=Vertex;j<M.Vertices.Num();++j)M.Vertices[j].Z+=Z;
    }
    void Section::Retire(Mesh& M,double Progress,bool Frost,V Drift)const
    {
        if(Progress<=0.)return;
        // Mesh::Tri and Mesh::Quad each own their vertices. Break up the
        // facets in place only after the model has come to rest.
        const Col Edge=Frost?C(0x8FEAFF):C(0xFFC462);
        for(int j=Index;j<M.I.Num();){
            const int A=M.I[j];
            const bool Quad=j+3<M.I.Num() && M.I[j+3]==A;
            const int Nums=Quad?4:3;
            V Center=V::ZeroVector;
            for(int k=0;k<Nums;k++)Center+=M.Vertices[A+k];
            Center/=Nums;
            const double Spin=Center.X*.186+Center.Y*.063+Center.Z*.11;
            const double Phase=Ease((Progress-.19*(1.+sin(Spin)))/.62);
            // At contact the silhouette is intact. The last chips turn to ash.
            const V End=Center+(Drift+V(6*cos(Spin),9*sin(Spin),19+12*cos(Spin)))*Phase;
            for(int k=0;k<Nums;k++){
                const int Id=A+k;
                M.Vertices[Id]=End+(M.Vertices[Id]-Center)*(1.-Phase);
                const uint8 Finish=M.Colors[Id].A;
                M.Colors[Id]=Mix(M.Colors[Id].ReinterpretAsLinear(),Edge,float(Phase*.88)).ToFColor(false);
                M.Colors[Id].A=Finish;
            }
            j+=Quad?6:3;
        }
    }
    void Parts::Pose(Layer& L,V Pivot,FQuat Turn,V Travel)const
    {
        Core.Pose(L.Solid,Pivot,Turn,Travel);
        Light.Pose(L.Light,Pivot,Turn,Travel);
        Sparks.Pose(L.Glow,Pivot,Turn,Travel);
    }
    void Parts::Rest(Layer& L,double Lift,double Weight,double Center)const
    {
        const double Margin=FMath::Min3(Core.Clearance(L.Solid,Center),Light.Clearance(L.Light,Center),Sparks.Clearance(L.Glow,Center));
        if(Margin>1.e7)return;
        const double Height=Lift+(1.3-Margin)*(Margin<1.3?1.:Weight);
        Core.Raise(L.Solid,Height);Light.Raise(L.Light,Height);Sparks.Raise(L.Glow,Height);
    }
    void Parts::Retire(Layer& L,const Collapse& Fall)const
    {
        if(Fall.Age<=Fall.Fade)return;
        const double U=Unit((Fall.Age-Fall.Fade)/(Fall.Life-Fall.Fade));
        V Drift(11,3,8);
        Core.Retire(L.Solid,U,Fall.Frost(),Drift);
        Light.Retire(L.Light,U,Fall.Frost(),Drift);
        Sparks.Retire(L.Glow,U,Fall.Frost(),Drift);
    }
    Rig::Rig(const Collapse* Data,V Forward,double Center)
        :Fall(Data),Front(Forward),Side(Up3^Forward),Heading(Front),Bridge(Center)
    {
        if(!Fall)return;
        Heading=At(Fall->Heading);
        U=Unit(Fall->Age/Fall->Land);
        Hand=Fall->Hand;
        Shock=sin(UE_DOUBLE_PI*Unit(U/.39));
        const int Kind=Fall->Body.Kind;
        if(Kind>=2){
            Kneel=Ease((U-.11)/.43)*(1.-Ease((U-.60)/.37));
            // A delayed toppling motion gives the armoured units weight.
            Lean=.16*Shock+.28*Kneel+1.476*pow(Unit((U-.34)/.66),1.78);
        }else{
            Lean=.13*Shock+1.465*pow(U,Kind==1?1.44:1.81);
        }
        double Since=Fall->Age-Fall->Land;
        if(Since>0.)Lean+=.13*exp(-Since*14.)*sin(Since*31.);
    }
    void Rig::Limb(Layer& L,const Parts& Part,V Hinge,int Sign,bool Arm)const
    {
        if(!Fall)return;
        const double Flare=sin(U*UE_DOUBLE_PI);
        double Curl=Arm?Sign*(.51*Shock+.49*Flare+.38*U):Sign*(.26*U+.13*Flare);
        const bool Giant=Fall->Body.Kind==3,Forward=Fall->Body.Kind==1;
        // Kneel first, then release both hands and boots toward the ground.
        // An armoured shoulder is wider than a shin, so the reach is separate.
        const double Plant=Ease((U-.58)/.42);
        const double Offset=Arm?.34*Hand*Sign*U-.53*Kneel:1.03*Kneel+.24*Hand*Sign*U;
        const double Angle=Arm?(Giant?.56:.89):(Giant?.245:.53);
        const double Reach=FMath::Lerp(Offset, (Forward?-1.:1.)*(Angle+.055*Hand*Sign), Plant);
        if(Giant&&Arm)Curl*=.61;
        Part.Pose(L,Hinge,FQuat(Front,Curl)*FQuat(Side,Reach));
    }
    void Rig::Head(Layer& L,const Parts& Part,V Neck)const
    {
        if(!Fall)return;
        const double Nod=-.37*Shock+.48*Kneel+(Fall->Body.Kind==1?-.2:.12)*U;
        Part.Pose(L,Neck,FQuat(Up3,Hand*.19*U)*FQuat(Side,Nod));
    }
    void Rig::Body(Layer& L,const Parts& Part,V Hip)const
    {
        if(!Fall)return;
        const int Kind=Fall->Body.Kind;
        const double Drift=Unit(Fall->Age/(Fall->Land+.12));
        const double S=1.-FMath::Square(1.-Drift);
        // Align the torso with the actual fall vector. A fixed world-space
        // twist would leave the body balancing on one shoulder or a horn.
        const V Face=Kind==1?Heading:-Heading;
        const double Spin=(atan2(Face|Side,Face|Front)+Hand*(Kind==3?.035:.084))*Ease(U);
        const FQuat Roll(Up3^Heading,Lean);
        const FQuat Twist(Up3,Spin);
        Part.Pose(L,Hip,Roll*Twist,At(Fall->Slide)*S);
        const double FallTime=Fall->Age-Fall->Land;
        const double Hop=Kind==3?0.:Kind==2?4.:Fall->Explosive()?25.:9.;
        double Lift=Hop*4.*U*(1.-U);
        if(FallTime>0.){
            const double Bounce=Unit(FallTime/(Kind>=2?.16:.122));
            Lift=(Kind==3?9.:Kind==2?3.:5.)*4.*Bounce*(1.-Bounce);
        }
        Part.Rest(L,Lift,Ease(U/.42),Bridge);
        Part.Retire(L,*Fall);
    }
    void Rig::LetGo(Layer& L,const Parts& Part,Gear Item,V Pivot,V Axis)const
    {
        if(!Fall)return;
        const bool Shield=Item==Gear::Shield,Hammer=Item==Gear::Hammer;
        const double Flight=Hammer?.66:Shield?.54:.46;
        const double Time=Fall->Age-(Hammer?.056:.012);
        if(Time<=0.)return;
        const double U0=Unit(Time/Flight),After=Unit((Time-Flight)/.18);
        const V Drift=Hammer?Front*28+Side*41:Shield?Front*22-Side*41:Front*25+Side*34;
        const V FlatAxis=Shield?Up3:(Front*Hand+Side*.36).GetSafeNormal();
        FQuat Tip=FQuat::FindBetweenNormals(Axis.GetSafeNormal(),FlatAxis);
        FQuat Turn=FQuat::Slerp(FQuat::Identity,Tip,Ease(U0));
        const double Wobble=sin(UE_DOUBLE_PI*After);
        const double Scatter=.71*sin(Fall->Body.Tag*3.6+Fall->Body.Pos.X*.023);
        const double Twist=(Shield?Tau:Hammer?.71:1.09+Scatter)*Hand*(1.-FMath::Square(1.-U0));
        Turn=FQuat(Side,Wobble*.16)*FQuat(Up3,Twist)*Turn;
        const double Launch=Hammer?16.:Shield?48.:39.;
        const double Z=Launch*4.*U0*(1.-U0)-(Pivot.Z-Deck(Flat(Pivot),Bridge))*U0*U0;
        Part.Pose(L,Pivot,Turn,Drift*(U0+.14*After)+Up3*Z);
        Part.Rest(L,Wobble*(Shield?8.:4.),Ease((U0-.78)/.22),Bridge);
        Part.Retire(L,*Fall);
    }
}
