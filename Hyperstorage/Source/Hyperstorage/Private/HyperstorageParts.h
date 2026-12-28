#pragma once
// What the containers and the tanks share: their assets, and their lights.
#include "Components/StaticMeshComponent.h"
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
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
} // namespace HyperstorageParts
