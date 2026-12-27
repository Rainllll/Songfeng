#include "Core/Session.h"
#include "Async/Async.h"

using namespace Pine;

void FPassSession::BeginReview()
{
    Lesson={};Analysis.Reset();RetrySite=-1;
    if(Game.End!=Defeat)return;
    // A worker owns independent copies. Nothing in its lifetime refers back to
    // a world, a widget, or an actor. Retry discards any outstanding result.
    Analysis=Async(EAsyncExecution::ThreadPool,
        [Layout=static_cast<const Rules&>(Game),Start=Game.Opening,Kind=Game.LostKind](){
            return EvaluateOpening(Layout,Start,Kind);
        });
}

void FPassSession::SeeField(bool AtStart)
{
    ReviewingStart=AtStart&&Game.End==Defeat;
    if(!ReviewField){
        ReviewField=MakeUnique<Pass>();
        static_cast<Rules&>(*ReviewField)=static_cast<const Rules&>(Game);
        ResetCamera();
    }
    // Show an inert board, including the exact original purchase state on retry.
    // The actual results, saved state, coins, effects and score stay untouched.
    ReviewField->ResetBoard(ReviewingStart?Game.Opening:static_cast<const Plan&>(Game));
    ReviewField->T=Game.T;
    Change(EViewPage::Review);
}

void FPassSession::FieldControls(APassTable& Table)
{
    const int Id=Ctrl.Button;
    if(Ctrl.Right||Ctrl.Tap(EKeys::F)||Ctrl.Tap(EKeys::Escape)||Id==Action::ReviewBack){
        Change(EViewPage::Report);Table.PlayCue(Touch);return;
    }
    if(Id>=Action::ReviewSite&&Id<Action::ReviewSite+Game.Sites.Num()){
        ReviewSite=Id-Action::ReviewSite;
        Table.PlayCue(Touch);return;
    }
    if(Game.End==Defeat&&(Id==Action::FinalView||Id==Action::RetryView)){
        SeeField(Id==Action::RetryView);
        Table.PlayCue(Touch);return;
    }
    if(Game.End==Defeat&&(Id==112||Ctrl.Tap(EKeys::R)||(Id<0&&Ctrl.Accept()))){
        Retry(Table,ReviewSite);return;
    }
    if(Game.End==Victory&&Id<0&&Ctrl.Accept()){
        Change(EViewPage::Report);Table.PlayCue(Touch);
    }
}
