#include "Battle/Battle.h"
namespace Pine
{
    Collapse::Collapse(const Mob& Enemy):Body(Enemy)
    {
        const int K=Body.Kind;
        const P F=Body.Direction.IsNearlyZero()?P(1,0):Body.Direction.GetSafeNormal();
        Body.Direction=F;
        Body.Hurt=0;
        const P S(-F.Y,F.X);
        const double Lateral=Body.Impulse|S;
        Hand=FMath::Abs(Lateral)>.25?(Lateral<0?-1.:1.):((Body.Tag%2)?1.:-1.);
        // Deterministic variation, independent of frame rate and of the gameplay RNG.
        const double Jitter=.5+.5*sin(Body.Tag*4.21+K*1.36);
        const double Force=Body.FinalHit==3?1.35:Explosive()?1.:.38;
        const double Drift=(.21+.23*Jitter)*Hand;
        if(K==3){
            Heading=(-F+S*Drift*.7).GetSafeNormal();
            Slide=Heading*36.;
            Land=.87;Fade=1.33;Life=1.88;
        }else if(K==2){
            Heading=(-F*.66+S*Hand*.8+Body.Impulse*.19).GetSafeNormal();
            Slide=Heading*(17+Force*19);
            Land=.59+.05*Jitter;Fade=Land+.34;Life=Fade+.41;
        }else if(K==1){
            Heading=(F+S*Drift+Body.Impulse*.38).GetSafeNormal();
            Slide=Heading*(49+Force*21);
            Land=.34+.055*Jitter;Fade=Land+.31;Life=Fade+.33;
        }else{
            Heading=(-F+S*Drift+Body.Impulse*.64).GetSafeNormal();
            Slide=Heading*(20+Force*32);
            Land=.43+.06*Jitter;Fade=Land+.31;Life=Fade+.36;
        }
    }
    void Pass::StepFallen(double Dt)
    {
        // Use presentation time, like the hit flashes. Even at 4x an impact
        // stays readable. The pause menu freezes presentation along with play.
        for(int i=Fallen.Num()-1;i>=0;--i){
            auto& Fall=Fallen[i];
            const double Before=Fall.Age;
            Fall.Age+=Dt;
            if(Before<Fall.Land&&Fall.Age>=Fall.Land){
                if(Fall.Body.Kind==3){
                    Shake=FMath::Max(Shake,.16);
                    CueAt(StoneFall,Fall.Body.Pos);LastThump=T;
                }else if(T-LastThump>.16){
                    CueAt(Fall.Body.Kind==2?MailFall:BodyFall,Fall.Body.Pos);
                    LastThump=T;
                }
            }
            if(Fall.Age>=Fall.Life)Fallen.RemoveAtSwap(i,1,EAllowShrinking::No);
        }
    }
}
