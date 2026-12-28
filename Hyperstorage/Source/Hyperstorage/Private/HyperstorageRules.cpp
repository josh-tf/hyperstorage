// The rules: what a container keeps, and what each of its outputs gives.
#include "HyperstorageRules.h"
#include "Resources/FGBuildDescriptor.h"
#include "FGFactoryColoringTypes.h"
#include "FGPlayerCustomizationDesc.h"
#include "HyperstorageContainer.h"
#include "Net/UnrealNetwork.h"

bool FHyperstorageRules::IsItem(const UClass *Class)
{
    // As Hyperspawner's list: build gun and player customizations have names and icons too.
    if (!Class || !Class->IsChildOf(UFGItemDescriptor::StaticClass()) || Class->IsChildOf(UFGBuildDescriptor::StaticClass()) || Class->IsChildOf(UFGFactoryCustomizationDescriptor::StaticClass()) ||
        Class->IsChildOf(UFGPlayerCustomizationDesc::StaticClass()) || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
        return false;
    const TSubclassOf<UFGItemDescriptor> Item(const_cast<UClass *>(Class));
    return UFGItemDescriptor::GetForm(Item) == EResourceForm::RF_SOLID && !UFGItemDescriptor::GetItemName(Item).IsEmpty();
}

void FHyperstorageRules::Fit(int32 InputCount, int32 OutputCount)
{
    const auto Clean = [](FHyperstorageItems &List) {
        FHyperstorageItems Good;
        for (const TSubclassOf<UFGItemDescriptor> &Item : List)
            if (Good.Num() < MaxItems && IsItem(Item))
                Good.AddUnique(Item);
        List = MoveTemp(Good);
    };
    Outputs.SetNum(OutputCount);
    Closed.SetNumZeroed(InputCount);
    if (Keep > EHyperstorageKeep::Asked)
        Keep = EHyperstorageKeep::Anything;
    Most = FMath::Max(0, Most);
    Clean(Items);
    const auto FitOutput = [&](FHyperstorageOutput &Each) {
        if (Each.Give > EHyperstorageGive::Off)
            Each.Give = EHyperstorageGive::Off;
        Each.Leave = FMath::Max(0, Each.Leave);
        Clean(Each.Items);
    };
    for (FHyperstorageOutput &Each : Outputs)
        FitOutput(Each);
    FitOutput(Reject);
}

FHyperstorageRules FHyperstorageRules::Preset(EHyperstoragePreset Which, const FHyperstorageItems &Inside) const
{
    FHyperstorageRules New;
    New.Outputs.SetNum(Outputs.Num());
    New.Closed.SetNumZeroed(Closed.Num());
    if (Which == EHyperstoragePreset::One)
        New.Keep = EHyperstorageKeep::Only;
    if (Which == EHyperstoragePreset::Sorter)
    {
        New.Keep = EHyperstorageKeep::Asked;
        New.Most = 1000; // or one item takes all the room from the others
    }
    for (int32 Index = 0; Index < Outputs.Num(); ++Index)
        if (Which == EHyperstoragePreset::Overflow)
            New.Outputs[Index].Give = EHyperstorageGive::Leftovers;
        else if (Which == EHyperstoragePreset::Sorter)
        {
            New.Outputs[Index].Give = EHyperstorageGive::Only;
            if (Inside.IsValidIndex(Index))
                New.Outputs[Index].Items = {Inside[Index]};
        }
    return New;
}

bool FHyperstorageRules::Keeps(const UClass *Item) const
{
    const auto Has = [Item](const FHyperstorageItems &List) { return List.ContainsByPredicate([Item](const TSubclassOf<UFGItemDescriptor> &Each) { return Each.Get() == Item; }); };
    const auto Asks = [&](const FHyperstorageOutput &Each) { return Each.Give == EHyperstorageGive::Anything || (Each.Give == EHyperstorageGive::Only && Has(Each.Items)); };
    switch (Keep)
    {
    case EHyperstorageKeep::Only:
        return Items.IsEmpty() || Has(Items);
    case EHyperstorageKeep::Except:
        return !Has(Items);
    case EHyperstorageKeep::Asked:
        return Asks(Reject) || Outputs.ContainsByPredicate(Asks);
    default:
        return true;
    }
}

void UHyperstorageRemoteCallObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHyperstorageRemoteCallObject, mForceNetField_UHyperstorageRemoteCallObject);
}

void UHyperstorageRemoteCallObject::Server_SetRules_Implementation(AHyperstorageContainer *Box, const FHyperstorageRules &Rules)
{
    if (Box)
        Box->SetRules(Rules);
}

void UHyperstorageRemoteCallObject::Server_SetTankRules_Implementation(AHyperstorageTank *Tank, const FHyperstorageTankRules &Rules)
{
    if (Tank)
        Tank->SetRules(Rules);
}

void UHyperstorageRemoteCallObject::Server_EmptyTank_Implementation(AHyperstorageTank *Tank, int32 Room, bool bPipes)
{
    if (Tank)
        Tank->Empty(Room, bPipes);
}
