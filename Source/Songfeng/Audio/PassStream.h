#pragma once
#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "Audio/Mixer.h"
#include "PassStream.generated.h"

UCLASS(Transient)
class SONGFENG_API UPassStream final : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    Pine::Sound::EnginePtr Source;
    virtual int32 GeneratePCMData(uint8* Buffer,const int32 NumSamples) override;
};
