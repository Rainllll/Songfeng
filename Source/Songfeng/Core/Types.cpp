#include "Core/Types.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace Pine
{
    Json ReadDesign(const TCHAR* Name)
    {
        FString Text;
        Json File;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Design")/(FString(Name)+TEXT(".json"));
        if(FFileHelper::LoadFileToString(Text,*Path)){
            auto Reader=TJsonReaderFactory<>::Create(Text);
            if(FJsonSerializer::Deserialize(Reader,File)&&File.IsValid()){
                UE_LOG(LogTemp,Display,TEXT("PINE_DATA loaded %s"),Name);
                return File;
            }
        }
        UE_LOG(LogTemp,Warning,TEXT("PINE_DATA fallback %s"),Name);
        return MakeShared<FJsonObject>();
    }
    double Num(const Json& Obj,const TCHAR* Field,double Default,double Low,double High){
        double Value;
        return Obj && Obj->TryGetNumberField(Field,Value) && FMath::IsFinite(Value)?FMath::Clamp(Value,Low,High):Default;
    }
    FString Word(const Json& Obj,const TCHAR* Field,const TCHAR* Default){
        FString S;
        return Obj && Obj->TryGetStringField(Field,S) && !S.IsEmpty()?S:FString(Default);
    }
}
