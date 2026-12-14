#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageArena.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** Builds the courtyard's geometry, cover, lighting and floor markings. */
UCLASS()
class MAGEVSZOMBIES_API AMageArena : public AActor
{
    GENERATED_BODY()

public:
    AMageArena();

protected:
    virtual void PostRegisterAllComponents() override;

private:
    void BuildFloor();
    void BuildWalls();
    void BuildCover();
    void BuildLighting();
    void AddPillar(const FString& Name, const FVector2D& Position, float Height);
    void AddLamp(const FString& Name, const FVector& Position, bool bCold);
    void AddMesh(const FString& Name, UStaticMesh* Mesh, const FVector& Position,
        const FVector& Dimensions, const FLinearColor& Color, const FRotator& Rotation, bool bSolid,
        bool bEmissive = false);

    UPROPERTY()
    TObjectPtr<UStaticMesh> CubeMesh;

    UPROPERTY()
    TObjectPtr<UStaticMesh> CylinderMesh;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> StoneMaterial;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> EmissiveMaterial;

    UPROPERTY()
    TMap<FName, FLinearColor> MeshColors;
};
