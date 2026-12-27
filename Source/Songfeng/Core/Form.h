#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

// Compact vertex-coloured mesh builder. Coordinates are in centimetres. All stationary 
// objects are batched by material instead of issuing a draw call per flower or stone.
namespace Pine
{
    using V=FVector;
    using Col=FLinearColor;
    inline const V AxisE(1,0,0),AxisS(0,1,0),Up3(0,0,1);
    constexpr double Tau=6.283185307179586;
    inline V Dir(double A){return V(cos(A),sin(A),0);}
    inline Col C(uint32 Code) { return Col::FromSRGBColor(FColor((Code>>16)&255,(Code>>8)&255,Code&255)); }
    inline Col Mix(Col A,Col B,float W){return A+(B-A)*FMath::Clamp(W,0.f,1.f);}
    inline void Plane(const V& N,V& U,V& W)
    {
        U=((FMath::Abs(N.Z)>.9 ? AxisS : Up3)^N).GetSafeNormal();
        W=N^U;
    }
    using P=FVector2D;
    inline V At(P Point,double Height=0){return V(Point.X,Point.Y,Height);}
    inline P Flat(V Point){return P(Point.X,Point.Y);}
    inline P Ray(double A){return {cos(A),sin(A)};}
    inline Col Alpha(Col Tint,float Opacity){ Tint.A=Opacity;return Tint; }
    inline FRotator YawOf(P Direction){return FRotator(0,FMath::RadiansToDegrees(atan2(Direction.Y,Direction.X)),0);}
    // The alpha byte selects a surface in the opaque materials. It is constant
    // across each triangle, leaving RGB free for pigment and baked contact shade.
    enum class Coat : uint8 {
        Meadow=10, Road=20, Clay=21, Water=30, Wood=40, Leaf=50, Pine=60,
        Stone=70, Tile=80, Brass=90, Iron=100, Silk=110, Jade=120, Plain=255
    };
    struct Mesh
    {
        Coat FinishKind=Coat::Plain;
        // A moving model shares coincident ring vertices. Falling pieces retain
        // independent faces so that the final fragments can separate.
        bool Compact=false;
        TArray<V> Vertices,N;
        TArray<FColor> Colors;
        TArray<int32> I;
        void Vert(const V& Point,const V& Normal,Col Tint)
        {
            Vertices.Add(Point); N.Add(Normal); Tint.A=1; FColor Paint=Tint.ToFColor(false);Paint.A=static_cast<uint8>(FinishKind);Colors.Add(Paint);
        }
        void Gradient(const V& A,const V& B,const V& D,Col CA,Col CB,Col CD)
        {
            V Norm=((B-A)^(D-A)).GetSafeNormal();
            int k=Vertices.Num();
            Vert(A,Norm,CA);Vert(B,Norm,CB);Vert(D,Norm,CD);
            I.Add(k);I.Add(k+2);I.Add(k+1);
        }
        void Tri(const V& A,const V& B,const V& D,Col Tint)
        {
            Gradient(A,B,D,Tint,Tint,Tint);
        }
        void Quad(const V& A,const V& B,const V& D,const V& E,Col Tint)
        {
            V Norm=((B-A)^(D-A)).GetSafeNormal();
            int k=Vertices.Num();
            Vert(A,Norm,Tint);Vert(B,Norm,Tint);Vert(D,Norm,Tint);Vert(E,Norm,Tint);
            I.Add(k);I.Add(k+2);I.Add(k+1);I.Add(k);I.Add(k+3);I.Add(k+2);
        }
        void FadeQuad(V A,V B,V D,V E,Col C0,Col C1,Col C2,Col C3)
        {
            const V Norm=((B-A)^(E-A)).GetSafeNormal();
            const int k=Vertices.Num();
            Vert(A,Norm,C0);Vert(B,Norm,C1);Vert(D,Norm,C2);Vert(E,Norm,C3);
            I.Add(k);I.Add(k+2);I.Add(k+1);I.Add(k);I.Add(k+3);I.Add(k+2);
        }
        void Box(V O,V H,Col Tint,FRotator Rotation=FRotator::ZeroRotator)
        {
            auto Q=Rotation.Quaternion();
            V A=Q.RotateVector(AxisE)*H.X,B=Q.RotateVector(AxisS)*H.Y,D=Q.RotateVector(Up3)*H.Z;
            auto Face=[&](V R,V U,V W){Quad(O+R-U-W,O+R+U-W,O+R+U+W,O+R-U+W,Tint);};
            Face(A,B,D);Face(-A,-B,D);Face(B,-A,D);Face(-B,A,D);Face(D,A,B);Face(-D,-A,B);
        }
        void Cap(V O,V U,V W,V D,double Radius,int Count,double Offset,bool Top,Col Tint)
        {
            const int Start=Vertices.Num();
            const V Norm=Top?D:-D;
            Vert(O,Norm,Tint);
            for(int j=0;j<Count;j++){
                double T0=Offset+j*Tau/Count;
                Vert(O+(U*cos(T0)+W*sin(T0))*Radius,Norm,Tint);
                int Now=Start+j+1,Next=Start+(j+1)%Count+1;
                I.Add(Start);I.Add(Top?Next:Now);I.Add(Top?Now:Next);
            }
        }
        void Cone(V A,V B,double R,double S,Col Tint,int M=7,double Offset=0,bool bCap=true)
        {
            V D=(B-A).GetSafeNormal();
            if(D.IsNearlyZero())return;
            V U,W; Plane(D,U,W);
            auto Rad=[&](int i){double t=Offset+i*Tau/M;return U*cos(t)+W*sin(t);};
            if(Compact&&bCap){
                if(S>.01)Cap(B,U,W,D,S,M,Offset,true,Tint);
                if(R>.01)Cap(A,U,W,D,R,M,Offset,false,Tint);
                bCap=false;
            }
            V L=Rad(0);
            for(int i=1;i<=M;i++)
            {
                V K=Rad(i);
                if(S<.01) Tri(A+L*R,A+K*R,B,Tint);
                else if(R<.01) Tri(A,B+K*S,B+L*S,Tint);
                else Quad(A+L*R,A+K*R,B+K*S,B+L*S,Tint);
                if(bCap && S>.01)Tri(B,B+L*S,B+K*S,Tint);
                if(bCap && R>.01)Tri(A,A+K*R,A+L*R,Tint);
                L=K;
            }
        }
        // Smooth radial normals on the body while leaving the two rims crisp.
        void Lathe(V A,V B,double R,double S,Col Tint,int Count=16,bool Caps=true)
        {
            V Axis=B-A;
            const double H=Axis.Size();
            if(H<.001)return;
            Axis/=H;
            V U,W;Plane(Axis,U,W);
            auto Rad=[&](int j){double T0=j*Tau/Count;return U*cos(T0)+W*sin(T0);};
            if(Compact&&S>.001&&R>.001){
                const int Start=Vertices.Num();
                for(int j=0;j<Count;j++){
                    const V L=Rad(j);
                    const V Norm=(L*H+Axis*(R-S)).GetSafeNormal();
                    Vert(A+L*R,Norm,Tint);Vert(B+L*S,Norm,Tint);
                    int Now=Start+2*j,Next=Start+2*((j+1)%Count);
                    I.Add(Now);I.Add(Next+1);I.Add(Next);
                    I.Add(Now);I.Add(Now+1);I.Add(Next+1);
                }
                if(Caps){
                    Cap(B,U,W,Axis,S,Count,0,true,Tint*1.06f);
                    Cap(A,U,W,Axis,R,Count,0,false,Tint*.84f);
                }
                return;
            }
            V Prev=U;
            V Lower=(Prev*H+Axis*(R-S)).GetSafeNormal();
            for(int j=1;j<=Count;j++){
                const V Next=Rad(j);
                const V Upper=(Next*H+Axis*(R-S)).GetSafeNormal();
                const int k=Vertices.Num();
                Quad(A+Prev*R,A+Next*R,B+Next*S,B+Prev*S,Tint);
                N[k]=N[k+3]=Lower; N[k+1]=N[k+2]=Upper;
                if(Caps){
                    if(S>.001)Tri(B,B+Prev*S,B+Next*S,Tint*1.06f);
                    if(R>.001)Tri(A,A+Next*R,A+Prev*R,Tint*.84f);
                }
                Prev=Next;Lower=Upper;
            }
        }
        void Rounded(V O,V H,double Radius,Col Hue,FRotator Spin=FRotator::ZeroRotator)
        {
            const double R=FMath::Min(Radius,.87*FMath::Min3(H.X,H.Y,H.Z));
            const FQuat Rot=Spin.Quaternion();
            const V F=Rot.GetAxisX(),Right=Rot.GetAxisY(),Up=Rot.GetAxisZ();
            V Bottom[8],Lower[8],Upper[8],Top[8];
            for(int i=0;i<4;i++){
                const V X=F*((i==0||i==3)?1.:-1.);
                const V Y=Right*(i<2?1.:-1.);
                const V Corner=O+X*H.X+Y*H.Y;
                for(int j=0;j<2;j++){
                    const int k=i*2+j;
                    bool AlongX=((i+j)%2)==0;
                    const V A=AlongX?X:Y,B=AlongX?Y:X;
                    const V P0=Corner-B*R;
                    const V P1=Corner-(A+B*1.43)*R;
                    Bottom[k]=P1-Up*H.Z;Lower[k]=P0-Up*(H.Z-R);
                    Top[k]=P1+Up*H.Z;Upper[k]=P0+Up*(H.Z-R);
                }
            }
            if(Compact){
                int Start=Vertices.Num();
                Vert(O+Up*H.Z,Up,Hue);
                Vert(O-Up*H.Z,-Up,Hue*.84f);
                for(int j=0;j<8;j++){
                    Vert(Top[j],Up,Hue);
                    Vert(Bottom[j],-Up,Hue*.84f);
                    int Now=Start+2+2*j,Next=Start+2+2*((j+1)%8);
                    I.Add(Start);I.Add(Next);I.Add(Now);
                    I.Add(Start+1);I.Add(Now+1);I.Add(Next+1);
                }
            }
            for(int i=0;i<8;i++){
                int j=(i+1)%8;
                Quad(Bottom[i],Bottom[j],Lower[j],Lower[i],Hue*.8f);
                Quad(Lower[i],Lower[j],Upper[j],Upper[i],Hue);
                Quad(Upper[i],Upper[j],Top[j],Top[i],Hue*1.12f);
                if(Compact)continue;
                Tri(O+Up*H.Z,Top[i],Top[j],Hue);
                Tri(O-Up*H.Z,Bottom[j],Bottom[i],Hue*.84f);
            }
        }
        void Ellipsoid(V O,V R,Col Color,int Sides=8,int Bands=5, double Twist=0)
        {
            auto Pole=[&](int i,int j) {
                double h=Tau*(.5*j/Bands-.25);
                V E=Dir(Tau*(i+.3*(j%2))/Sides+Twist)*cos(h)+Up3*sin(h);
                return O+R*E;
            };
            for(int j=0;j<Bands;j++)for(int i=0;i<Sides;i++)
            {
                V A=Pole(i,j),B=Pole(i+1,j),D=Pole(i+1,j+1),E=Pole(i,j+1);
                Col L=Color*float(.9+.12*j/Bands+.035*sin(7*i+j));
                if(j>0)Tri(A,B,D,L);
                if(j<Bands-1)Tri(A,D,E,L*1.04f);
            }
        }
        void Arc(V O,V Nrm,double R,double T,Col Tint,int M=36,double A=0,double Sweep=Tau,int S=6)
        {
            V U,W;Plane(Nrm,U,W);
            auto Rad=[&](double t){return U*cos(t)+W*sin(t);};
            if(Compact){
                const int Start=Vertices.Num();
                for(int i=0;i<=M;i++){
                    V Axis=Rad(A+Sweep*i/M);
                    for(int j=0;j<S;j++){
                        double Angle=Tau*j/S;
                        V Normal=Axis*cos(Angle)+Nrm*sin(Angle);
                        Vert(O+Axis*R+Normal*T,Normal,Tint);
                        if(i>0){
                            const int K=Start+i*S+j,Q=Start+i*S+(j+1)%S;
                            I.Add(K-S);I.Add(Q);I.Add(K);
                            I.Add(K-S);I.Add(Q-S);I.Add(Q);
                        }
                    }
                }
                return;
            }
            V Prev=Rad(A);
            for(int i=1;i<=M;i++)
            {
                V Curr=Rad(A+Sweep*i/M);
                auto Point=[&](V Axis,int k){double a=k*Tau/S;return O+Axis*(R+T*cos(a))+Nrm*(T*sin(a));};
                for(int j=0;j<S;j++)Quad(Point(Prev,j),Point(Curr,j),Point(Curr,j+1),Point(Prev,j+1),Tint);
                Prev=Curr;
            }
        }
        void Jewel(V O,double Radius,double Height,double Spin,Col A,Col B)
        {
            for(int i=0;i<5;i++){
                V L=O+Dir(Spin+i*Tau/5.)*Radius,K=O+Dir(Spin+(i+1)*Tau/5.)*Radius;
                Tri(L,K,O+Up3*Height,(i%2)?A:Mix(A,B,.32f));
                Tri(K,L,O-Up3*Height,(i%2)?Mix(A,B,.6f):B);
            }
        }
        void Cylinder(V Base, double Radius, double Height, Col Tint, int Nums=12)
        {
            Cone(Base,Base+Up3*Height,Radius,Radius,Tint,Nums);
        }
        void Bar(V A,V B,double Width,Col Tint, double Depth=0)
        {
            Box((A+B)*.5,V((B-A).Size()*.5,Width,Depth>0?Depth:Width),Tint,(B-A).Rotation());
        }
        void FlatRing(P M,double Z,double R,double Thickness,Col Tint,int Seg=36,double Start=0,double Sweep=Tau)
        {
            V O=At(M,Z),L=Dir(Start);
            for(int j=1;j<=Seg;j++){
                V K=Dir(Start+Sweep*j/Seg);
                Quad(O+L*(R-Thickness),O+L*R,O+K*R,O+K*(R-Thickness),Tint);
                L=K;
            }
        }
        void Disc(P M,double Z,double R,Col Tint,int Seg=32){
            V O=At(M,Z),A=O+AxisE*R;
            for(int j=1;j<=Seg;j++){V B=O+Dir(Tau*j/Seg)*R;Tri(O,A,B,Tint);A=B;}
        }
        // A single translucent draw per batch. No screen-space decals or lights per unit.
        void Haze(V O,V Width,V Height,Col Hue,double Opacity,int Count=14)
        {
            if(Opacity<.002)return;
            const V Normal=(Width^Height).GetSafeNormal();
            auto Point=[&](V Q,double W){
                Vert(Q,Normal,Hue);
                Colors.Last().A=uint8(FMath::Clamp(Opacity*W*255.,0.,255.)+.49);
            };
            int Mid=Vertices.Num();
            Point(O,1.);
            for(int i=0;i<=Count;i++){
                double Theta=Tau*i/Count;
                const V Axis=Width*cos(Theta)+Height*sin(Theta);
                int k=Vertices.Num();
                Point(O+Axis*.42,.61);
                Point(O+Axis*.72,.19);
                Point(O+Axis,0.);
                if(i>0){
                    I.Add(Mid);I.Add(k);I.Add(k-3);
                    for(int j=k;j<=k+1;j++){
                        I.Add(j-3);I.Add(j);I.Add(j-2);
                        I.Add(j-2);I.Add(j);I.Add(j+1);
                    }
                }
            }
        }
        void Contact(P Center,double Z,double R,Col Hue,double Opacity=.52)
        {
            Haze(At(Center,Z),AxisE*R,AxisS*R,Hue,Opacity);
        }
        void Halo(V O,double R,Col Hue,double Opacity=.26)
        {
            Haze(O,AxisE*R,V(.04,-.77,.64)*R,Hue,Opacity,12);
        }
        void Reset(){FinishKind=Coat::Plain;Vertices.Reset();N.Reset();I.Reset();Colors.Reset();}
        void Send(UProceduralMeshComponent* Target, UMaterialInterface* Material, bool Collision=false, int Section=0)
        {
            if(Vertices.IsEmpty()){if(Target->GetNumSections()>Section)Target->ClearMeshSection(Section);return;}
            const FProcMeshSection* Old=Target->GetProcMeshSection(Section);
            if(!Collision&&Old&&!Old->bEnableCollision&&Old->ProcVertexBuffer.Num()==Vertices.Num()
                &&Old->ProcIndexBuffer.Num()==I.Num()
                &&FMemory::Memcmp(Old->ProcIndexBuffer.GetData(),I.GetData(),I.Num()*sizeof(int32))==0){
                Target->UpdateMeshSection(Section,Vertices,N,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>());
            }else{
                Target->CreateMeshSection(Section,Vertices,I,N,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),Collision);
            }
            if(Target->GetMaterial(Section)!=Material) Target->SetMaterial(Section,Material);
        }
    };
    struct FinishScope
    {
        Mesh& Target;
        const Coat Previous;
        FinishScope(Mesh& In,Coat Style):Target(In),Previous(In.FinishKind){Target.FinishKind=Style;}
        ~FinishScope(){Target.FinishKind=Previous;}
        FinishScope(const FinishScope&)=delete;
        FinishScope& operator=(const FinishScope&)=delete;
    };
}
