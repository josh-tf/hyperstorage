// Throwaway test: can one tank have a rule for each of its pipe ports? The game gives a building one flow limit for all its pipes,
// so here every port is a fluid box of its own, on a pipe network of its own, and the tank moves fluid between them.
#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildableFactory.h"
#include "FGFluidIntegrantInterface.h"
#include "FGPipeConnectionComponent.h"
#include "TankTest.generated.h"

UENUM()
enum class ETankOpen : uint8
{
    Always,
    Above, // an output that only takes what is over At
    Below, // an input that only fills up to At
    Batch, // an output that starts at At and stops at Stop
    Off
};

UCLASS()
class UTankPort : public UFGPipeConnectionComponent, public IFGFluidIntegrantInterface
{
    GENERATED_BODY()
  public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual FFluidBox *GetFluidBox() override { return &Box; }
    virtual TArray<UFGPipeConnectionComponent *> GetPipeConnections() override { return {this}; }
    float Fill() const { return Box.Content / Box.MaxContent; }

    UPROPERTY(SaveGame)
    FFluidBox Box;
    UPROPERTY(SaveGame)
    bool bIn = false;
    UPROPERTY(SaveGame)
    int32 Room = 0;
    UPROPERTY(SaveGame)
    ETankOpen Rule = ETankOpen::Off;
    UPROPERTY(SaveGame)
    float Head = 0; // m, an output's
    UPROPERTY(SaveGame)
    float At = 0;
    UPROPERTY(SaveGame)
    float Stop = 0;
    UPROPERTY(SaveGame)
    bool bRunning = false;
    double Moved = 0;
    int32 Starts = 0;
};

UCLASS()
class ATestTank : public AFGBuildableFactory
{
    GENERATED_BODY()
  public:
    static constexpr int32 Most = 4;
    ATestTank();
    virtual void Factory_Tick(float Dt) override;
    UPROPERTY()
    TArray<TObjectPtr<UTankPort>> Ports;
    UPROPERTY(SaveGame)
    int32 Rig = INDEX_NONE;
    UPROPERTY(SaveGame)
    float Holds = 100; // m³, each room
    UPROPERTY(SaveGame)
    float Limit = 10; // m³/s, each port
    UPROPERTY(SaveGame)
    float BoxScale = 1;
    UPROPERTY(SaveGame)
    TArray<float> Stored = {0, 0};
    UPROPERTY(SaveGame)
    TArray<TSubclassOf<UFGItemDescriptor>> Fluid = {nullptr, nullptr};
    UPROPERTY(SaveGame)
    bool bLocked = false; // keeps to its fluid when empty
    float Low = 1e9, High = 0;
};

/** An endless source or drain at the far end of a port's pipe, at a rate of its own. */
UCLASS()
class ATankEnd : public AActor, public IFGFluidIntegrantInterface
{
    GENERATED_BODY()
  public:
    ATankEnd();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual FFluidBox *GetFluidBox() override { return &Box; }
    virtual TArray<UFGPipeConnectionComponent *> GetPipeConnections() override { return {Pipe.Get()}; }
    void Step(float Dt);
    UPROPERTY()
    TObjectPtr<UFGPipeConnectionComponent> Pipe;
    FFluidBox Box;
    bool bSource = false;
    float Rate = 0; // m³/s, 0 for no limit
    double Moved = 0;
};

UCLASS()
class ATankTestManager : public AActor
{
    GENERATED_BODY()
  public:
    ATankTestManager();
    virtual void Tick(float Dt) override;

  private:
    struct FLine
    {
        class ATestTank *Tank;
        UTankPort *Port;
        ATankEnd *End;
        TArray<class AFGBuildablePipeline *> Pipes;
    };
    TArray<FLine> Lines;
    double Clock = 0, Window = 0;
    int32 Stage = 0, Good = 0, Bad = 0;
    bool bLoaded = false;
    void Build();
    void Attach(ATestTank *Tank);
    void Report();
};
