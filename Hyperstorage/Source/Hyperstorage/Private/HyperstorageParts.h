#pragma once
// What the containers and the tanks share: their assets, and their lights.
#include "Components/StaticMeshComponent.h"
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "FGColoredInstanceMeshProxy.h"
#include "Buildables/FGBuildable.h"
#include "Hyperstorage.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace HyperstorageParts
{
/** Loaded once, by the class default objects, and kept. */
template <typename T> T *Asset(const FString &Name)
{
    static TMap<FString, TStrongObjectPtr<UObject>> Loaded;
    if (const TStrongObjectPtr<UObject> *Known = Loaded.Find(Name))
        return Cast<T>(Known->Get());
    T *Found = LoadObject<T>(nullptr, *FString::Printf(TEXT("/Hyperstorage/Models/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn);
    if (!Found)
    {
#if WITH_EDITOR
        UE_LOG(LogHyperstorage, Warning, TEXT("No %s yet"), *Name); // a build's first editor run is the one that imports them
#else
        UE_LOG(LogHyperstorage, Error, TEXT("Could not load %s; it shows without that"), *Name);
#endif
    }
    Loaded.Add(Name, TStrongObjectPtr<UObject>(Found));
    return Found;
}
inline UMaterialInterface *Colour(const TCHAR *Name) { return Asset<UMaterialInterface>(FString(TEXT("MI_HyperstorageLight")) + Name); }
inline UStaticMesh *Mesh(const FString &Name) { return Asset<UStaticMesh>(TEXT("SM_Hyperstorage") + Name); }

/** What glows: no collision, and not drawn past 250 m. */
inline void Light(UStaticMeshComponent *Part, USceneComponent *Root, const FString &Model, const TCHAR *Colour = nullptr)
{
    Part->SetupAttachment(Root);
    Part->SetStaticMesh(Mesh(Model));
    Part->SetCollisionProfileName(TEXT("NoCollision"));
    Part->SetCastShadow(false);
    Part->LDMaxDrawDistance = Part->CachedMaxDrawDistance = 25000.f;
    if (Colour)
        if (UMaterialInterface *Material = HyperstorageParts::Colour(Colour))
            Part->SetMaterial(0, Material);
}

/** The game's black fade in a belt opening, where items appear and vanish. The plane is 198 by 199 cm, stands on its edge and faces +Y. */
inline void Fade(UStaticMeshComponent *Part, USceneComponent *Root, const FVector &At, float Yaw)
{
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Plane(TEXT("/Game/FactoryGame/Buildable/-Shared/Material/InputFogPlane.InputFogPlane"));
    static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Black(TEXT("/Game/FactoryGame/Buildable/-Shared/Material/InputFog.InputFog"));
    Part->SetupAttachment(Root);
    Part->SetStaticMesh(Plane.Get());
    Part->SetMaterial(0, Black.Get());
    Part->SetRelativeLocationAndRotation(At, FRotator(0, Yaw, 0));
    Part->SetRelativeScale3D(FVector(.99, 1, .965)); // the opening is 200 by 196
    Part->SetCollisionProfileName(TEXT("NoCollision"));
    Part->SetGenerateOverlapEvents(false);
    Part->SetCastShadow(false);
    Part->ComponentTags = {TEXT("HologramIgnore"), TEXT("BuildEffectIgnore")};
    Part->LDMaxDrawDistance = Part->CachedMaxDrawDistance = 25000.f;
}

/** Under a building of this kind that stands Up cm above it, a building wears Model, its support frame; alone it takes it off. Each machine sees to its own.
    A skin finds only a class's own parts, so the frame takes Body's material, and is made again once that changes. */
inline void ShowFrame(AFGBuildable &Under, const UStaticMeshComponent &Body, TObjectPtr<UFGColoredInstanceMeshProxy> &Frame, double Up, const UClass *Kind, const FString &Model)
{
    const FVector Top = Under.GetActorLocation() + FVector(0, 0, Up);
    FHitResult Hit;
    FCollisionQueryParams Not(SCENE_QUERY_STAT(HyperstorageFrame), false, &Under);
    Under.GetWorld()->LineTraceSingleByChannel(Hit, Top - FVector(0, 0, 20), Top + FVector(0, 0, 100), ECC_Visibility, Not);
    const AActor *On = Hit.GetActor();
    const bool bStacked = On && On->IsA(Kind) && On->GetActorLocation().Equals(Top, 5);
    static const FName Factory(TEXT("factory")); // the painted slot, in every model
    UMaterialInterface *Look = Body.GetMaterial(Body.GetMaterialIndex(Factory));
    if (Frame && (!bStacked || (Look && Frame->GetMaterial(Frame->GetMaterialIndex(Factory)) != Look)))
    {
        Frame->DestroyComponent();
        Frame = nullptr;
    }
    if (!bStacked || Frame)
        return;
    // Made when needed, as Hyperpipes' lights are: hiding a part does not take it out of the game's instances.
    Frame = NewObject<UFGColoredInstanceMeshProxy>(&Under);
    Frame->SetStaticMesh(Mesh(Model));
    if (Look)
        Frame->SetMaterial(Frame->GetMaterialIndex(Factory), Look);
    Frame->SetCollisionProfileName(TEXT("BlockAll"));
    Frame->SetMobility(EComponentMobility::Static);
    Frame->SetOptimizationCategory(EDistanceCullCategory::FGDCC_BuildingBig);
    Frame->SetupAttachment(Under.GetRootComponent());
    Frame->RegisterComponent();
    Frame->SetCustomizationData(Under.GetCustomizationData_Native()); // the building's paint; later paint reaches it with the rest
}
} // namespace HyperstorageParts
