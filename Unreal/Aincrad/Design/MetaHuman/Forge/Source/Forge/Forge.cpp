#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "UObject/UObjectIterator.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, Forge)
static FAutoConsoleCommand DumpFace(TEXT("Forge.DumpFace"),TEXT("Save generated local face mip"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args){
 if(Args.Num()!=2)return;
 for(TObjectIterator<UTexture2D> It;It;++It){
 if(It->GetName()!=Args[0] || !Args[0].StartsWith(TEXT("T_Face_Editable_")))continue;
 auto* P=It->GetPlatformData();if(!P || !P->Mips.Num())continue;
 auto& M=P->Mips[0];auto& B=M.BulkData;
 UE_LOG(LogTemp,Display,TEXT("MIP %s %dx%d %s %lld"),*Args[1],M.SizeX,M.SizeY,GPixelFormats[P->PixelFormat].Name,(long long)B.GetBulkDataSize());
 const uint8* Bytes=(const uint8*)B.LockReadOnly();
 if(Bytes)FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes,B.GetBulkDataSize()),*(FPaths::ProjectDir()/FPaths::GetCleanFilename(Args[1])+TEXT(".raw")));
 B.Unlock();
 }
}));
