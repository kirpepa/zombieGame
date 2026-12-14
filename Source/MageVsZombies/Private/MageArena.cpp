#include "MageArena.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FLinearColor Slate(0.055f, 0.073f, 0.097f);
    const FLinearColor Facade(0.080f, 0.101f, 0.129f);
    const FLinearColor Coping(0.135f, 0.153f, 0.175f);
    const FLinearColor Basalt(0.032f, 0.043f, 0.060f);
    const FLinearColor Brass(0.27f, 0.153f, 0.062f);
    const FLinearColor Amber(2.6f, 0.52f, 0.084f);
    const FLinearColor GlacialBlue(0.15f, 0.92f, 1.65f);
    const FName ColorParameter(TEXT("Color"));
    const FName EmissiveTag(TEXT("Emissive"));
}

AMageArena::AMageArena()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("CourtyardRoot"));
    RootComponent->SetMobility(EComponentMobility::Static);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Stone(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Emissive(
        TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
    CubeMesh = Cube.Object;
    CylinderMesh = Cylinder.Object;
    StoneMaterial = Stone.Object;
    EmissiveMaterial = Emissive.Object;

    BuildFloor();
    BuildWalls();
    BuildCover();
    BuildLighting();
}

void AMageArena::BuildFloor()
{
    AddMesh(TEXT("FloorFoundation"), CubeMesh, FVector(0, 0, -50),
        FVector(5620, 4720, 100), Basalt, FRotator::ZeroRotator, true);

    const FLinearColor TileColors[] = {
        FLinearColor(0.072f, 0.093f, 0.119f),
        FLinearColor(0.084f, 0.105f, 0.130f),
        FLinearColor(0.094f, 0.107f, 0.125f),
        FLinearColor(0.064f, 0.081f, 0.105f)
    };
    for (int32 Column = 0; Column < 8; ++Column)
    {
        for (int32 Row = 0; Row < 7; ++Row)
        {
            const int32 Tint = (Column * 13 + Row * 7 + Column * Row) % UE_ARRAY_COUNT(TileColors);
            AddMesh(FString::Printf(TEXT("Flagstone_%d_%d"), Column, Row), CubeMesh,
                FVector(-2450 + Column * 700, -1950 + Row * 650, -1.5),
                FVector(694, 644, 4), TileColors[Tint], FRotator::ZeroRotator, false);
        }
    }

    AddMesh(TEXT("SealStone"), CylinderMesh, FVector(0, 0, 0.8), FVector(630, 630, 2),
        Slate, FRotator::ZeroRotator, false);

    for (int32 Index = 0; Index < 24; ++Index)
    {
        const float Angle = Index * 15.0f;
        const float Radians = FMath::DegreesToRadians(Angle);
        const FVector Radial(FMath::Cos(Radians), FMath::Sin(Radians), 0);
        AddMesh(FString::Printf(TEXT("SealOuter_%02d"), Index), CubeMesh,
            Radial * 295.0f + FVector(0, 0, 2.0), FVector(10, 78, 1.3),
            Brass, FRotator(0, Angle, 0), false);
        AddMesh(FString::Printf(TEXT("SealInner_%02d"), Index), CubeMesh,
            Radial * 209.0f + FVector(0, 0, 2.0), FVector(5, 48, 1.3),
            Brass, FRotator(0, Angle, 0), false);
        if (Index % 3 == 0)
        {
            AddMesh(FString::Printf(TEXT("SealRune_%02d"), Index), CubeMesh,
                Radial * 252.0f + FVector(0, 0, 2.0), FVector(31, 8, 1.3),
                GlacialBlue * 0.46f, FRotator(0, Angle, 0), false, true);
        }
    }

    for (int32 Index = 0; Index < 4; ++Index)
    {
        const float Angle = 45.0f + Index * 90.0f;
        const float Radians = FMath::DegreesToRadians(Angle);
        const FVector Center(48.0f * FMath::Cos(Radians), 48.0f * FMath::Sin(Radians), 2.2);
        AddMesh(FString::Printf(TEXT("SealDiamond_%d"), Index), CubeMesh,
            Center, FVector(96, 5, 1.3), Brass, FRotator(0, Angle + 90.0f, 0), false);
    }
}

void AMageArena::BuildWalls()
{
    for (int32 Side : {-1, 1})
    {
        AddMesh(FString::Printf(TEXT("WallAcross_%d"), Side), CubeMesh,
            FVector(0, Side * 2290, 205), FVector(5580, 148, 410),
            Facade, FRotator::ZeroRotator, true);
        AddMesh(FString::Printf(TEXT("WallAcrossCoping_%d"), Side), CubeMesh,
            FVector(0, Side * 2290, 413), FVector(5590, 175, 34),
            Coping, FRotator::ZeroRotator, false);
        AddMesh(FString::Printf(TEXT("WallAlong_%d"), Side), CubeMesh,
            FVector(Side * 2730, 0, 205), FVector(148, 4580, 410),
            Facade, FRotator::ZeroRotator, true);
        AddMesh(FString::Printf(TEXT("WallAlongCoping_%d"), Side), CubeMesh,
            FVector(Side * 2730, 0, 413), FVector(175, 4580, 34),
            Coping, FRotator::ZeroRotator, false);

        for (int32 Index = -4; Index <= 4; ++Index)
        {
            const float X = Index * 580.0f;
            const float MerlonHeight = Index % 2 == 0 ? 116.0f : 66.0f;
            AddMesh(FString::Printf(TEXT("WallAcrossMerlon_%d_%d"), Side, Index), CubeMesh,
                FVector(X, Side * 2290, 425 + MerlonHeight * 0.5f),
                FVector(260, 145, MerlonHeight), Slate, FRotator::ZeroRotator, false);
        }
        for (int32 Index = -3; Index <= 3; ++Index)
        {
            AddMesh(FString::Printf(TEXT("WallAlongMerlon_%d_%d"), Side, Index), CubeMesh,
                FVector(Side * 2730, Index * 585, 472), FVector(150, 265, 100),
                Slate, FRotator::ZeroRotator, false);
        }

        for (int32 GateJamb : {-1, 1})
        {
            AddPillar(FString::Printf(TEXT("GateJamb_%d_%d"), Side, GateJamb),
                FVector2D(GateJamb * 325, Side * 2110), 478);
        }
        AddMesh(FString::Printf(TEXT("GateLintel_%d"), Side), CubeMesh,
            FVector(0, Side * 2110, 442), FVector(865, 170, 104),
            Facade, FRotator::ZeroRotator, true);
        AddMesh(FString::Printf(TEXT("GateLintelCoping_%d"), Side), CubeMesh,
            FVector(0, Side * 2110, 504), FVector(904, 193, 26),
            Coping, FRotator::ZeroRotator, false);
        AddMesh(FString::Printf(TEXT("GateEmblem_%d"), Side), CubeMesh,
            FVector(0, Side * 2019, 447), FVector(65, 16, 65), Brass,
            FRotator(45, 0, 0), false);

        for (int32 End : {-1, 1})
        {
            const FString CornerName = FString::Printf(TEXT("Tower_%d_%d"), Side, End);
            AddMesh(CornerName, CubeMesh, FVector(Side * 2660, End * 2190, 348),
                FVector(395, 370, 696), Facade, FRotator::ZeroRotator, true);
            AddMesh(CornerName + TEXT("Crown"), CubeMesh, FVector(Side * 2660, End * 2190, 695),
                FVector(447, 425, 46), Coping, FRotator::ZeroRotator, false);
            AddMesh(CornerName + TEXT("Finial"), CubeMesh, FVector(Side * 2660, End * 2190, 772),
                FVector(190, 190, 120), Slate, FRotator(0, 45, 0), false);
        }
    }
}

void AMageArena::BuildCover()
{
    AddPillar(TEXT("NorthwestArcadeA"), FVector2D(-1440, 770), 410);
    AddPillar(TEXT("NorthwestArcadeB"), FVector2D(-870, 770), 380);
    AddMesh(TEXT("NorthwestLintel"), CubeMesh, FVector(-1155, 770, 352), FVector(762, 136, 88),
        Facade, FRotator(0, 0, -3), true);

    AddMesh(TEXT("SoutheastTombBase"), CubeMesh, FVector(1210, -925, 40), FVector(490, 255, 80),
        Basalt, FRotator(0, 11, 0), true);
    AddMesh(TEXT("SoutheastTombBody"), CubeMesh, FVector(1210, -925, 106), FVector(437, 192, 90),
        Facade, FRotator(0, 11, 0), true);
    AddMesh(TEXT("SoutheastTombLid"), CubeMesh, FVector(1210, -925, 161), FVector(463, 213, 34),
        Coping, FRotator(0, 11, 0), true);
    AddPillar(TEXT("SoutheastBrokenStele"), FVector2D(1670, -1090), 218);

    AddMesh(TEXT("SouthwestWall"), CubeMesh, FVector(-1100, -840, 98), FVector(560, 165, 196),
        Facade, FRotator(0, -24, 0), true);
    AddMesh(TEXT("SouthwestWallCoping"), CubeMesh, FVector(-1100, -840, 206), FVector(583, 183, 26),
        Coping, FRotator(0, -24, 0), false);
    AddPillar(TEXT("SouthwestBrokenStele"), FVector2D(-1580, -610), 276);
    AddMesh(TEXT("SouthwestFallenStone"), CubeMesh, FVector(-880, -1200, 41), FVector(213, 131, 77),
        Slate, FRotator(6, -34, -9), true);

    AddMesh(TEXT("NortheastOssuary"), CubeMesh, FVector(1240, 845, 124), FVector(338, 360, 248),
        Facade, FRotator(0, 9, 0), true);
    AddMesh(TEXT("NortheastOssuaryCoping"), CubeMesh, FVector(1240, 845, 258), FVector(385, 407, 40),
        Coping, FRotator(0, 9, 0), false);
    AddPillar(TEXT("NortheastStele"), FVector2D(1670, 1090), 350);
}

void AMageArena::BuildLighting()
{
    UDirectionalLightComponent* Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moonlight"));
    Moon->SetupAttachment(RootComponent);
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetRelativeRotation(FRotator(-38, -38, 0));
    Moon->SetLightColor(FLinearColor(0.57f, 0.69f, 1.0f));
    Moon->SetIntensity(2.15f);
    Moon->SetIndirectLightingIntensity(0.65f);
    Moon->SetAtmosphereSunLight(false);
    Moon->SetForwardShadingPriority(1);

    UDirectionalLightComponent* Ambient = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("CourtyardFill"));
    Ambient->SetupAttachment(RootComponent);
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SetRelativeRotation(FRotator(-58, 143, 0));
    Ambient->SetLightColor(FLinearColor(0.47f, 0.63f, 1.0f));
    Ambient->SetIntensity(0.55f);
    Ambient->SetCastShadows(false);
    Ambient->SetAtmosphereSunLight(false);

    AddLamp(TEXT("LanternNorth"), FVector(-535, 1630, 0), false);
    AddLamp(TEXT("LanternSouth"), FVector(535, -1630, 0), false);
    AddLamp(TEXT("LanternWest"), FVector(-1870, -370, 0), false);
    AddLamp(TEXT("LanternEast"), FVector(1870, 420, 0), false);
    AddLamp(TEXT("WispNorthwest"), FVector(-660, 955, 0), true);
    AddLamp(TEXT("WispSoutheast"), FVector(860, -1180, 0), true);

    for (int32 Side : {-1, 1})
    {
        const FString Name = FString::Printf(TEXT("GateSpot_%d"), Side);
        USpotLightComponent* GateSpot = CreateDefaultSubobject<USpotLightComponent>(FName(*Name));
        GateSpot->SetupAttachment(RootComponent);
        GateSpot->SetMobility(EComponentMobility::Movable);
        const FVector Location(0, Side * 2030, 411);
        GateSpot->SetRelativeLocation(Location);
        GateSpot->SetRelativeRotation((FVector(0, Side * 1340, 0) - Location).Rotation());
        GateSpot->SetLightColor(FLinearColor(1.0f, 0.54f, 0.25f));
        GateSpot->SetIntensity(950.0f);
        GateSpot->SetAttenuationRadius(1540.0f);
        GateSpot->SetInnerConeAngle(28.0f);
        GateSpot->SetOuterConeAngle(50.0f);
        GateSpot->SetCastShadows(true);
    }

    UPointLightComponent* CircleFill = CreateDefaultSubobject<UPointLightComponent>(TEXT("CircleFill"));
    CircleFill->SetupAttachment(RootComponent);
    CircleFill->SetMobility(EComponentMobility::Movable);
    CircleFill->SetRelativeLocation(FVector(0, 0, 510));
    CircleFill->SetLightColor(FLinearColor(0.53f, 0.71f, 1.0f));
    CircleFill->SetAttenuationRadius(1650.0f);
    CircleFill->SetIntensity(720.0f);
    CircleFill->SetCastShadows(false);

    UExponentialHeightFogComponent* Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("LowMist"));
    Fog->SetupAttachment(RootComponent);
    Fog->SetRelativeLocation(FVector(0, 0, -45));
    Fog->SetFogDensity(0.026f);
    Fog->SetFogHeightFalloff(0.24f);
    Fog->SetFogInscatteringColor(FLinearColor(0.042f, 0.066f, 0.106f));
    Fog->SetFogMaxOpacity(0.62f);
    Fog->SetStartDistance(380.0f);

    UPostProcessComponent* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("CourtPostProcess"));
    Grade->SetupAttachment(RootComponent);
    Grade->bUnbound = true;
    Grade->Settings.bOverride_AutoExposureMinBrightness = true;
    Grade->Settings.bOverride_AutoExposureMaxBrightness = true;
    Grade->Settings.AutoExposureMinBrightness = 0.5f;
    Grade->Settings.AutoExposureMaxBrightness = 0.5f;
    Grade->Settings.bOverride_AutoExposureBias = true;
    Grade->Settings.AutoExposureBias = -0.5f;
    Grade->Settings.bOverride_BloomIntensity = true;
    Grade->Settings.BloomIntensity = 0.43f;
    Grade->Settings.bOverride_VignetteIntensity = true;
    Grade->Settings.VignetteIntensity = 0.26f;
}

void AMageArena::AddPillar(const FString& Name, const FVector2D& Position, float Height)
{
    AddMesh(Name + TEXT("Base"), CubeMesh, FVector(Position.X, Position.Y, 27), FVector(193, 183, 54),
        Basalt, FRotator::ZeroRotator, true);
    AddMesh(Name + TEXT("Shaft"), CubeMesh, FVector(Position.X, Position.Y, Height * 0.5f),
        FVector(147, 147, Height), Facade, FRotator::ZeroRotator, true);
    AddMesh(Name + TEXT("Cap"), CubeMesh, FVector(Position.X, Position.Y, Height), FVector(185, 181, 32),
        Coping, FRotator::ZeroRotator, true);
}

void AMageArena::AddLamp(const FString& Name, const FVector& Position, bool bCold)
{
    AddMesh(Name + TEXT("Plinth"), CubeMesh, Position + FVector(0, 0, 33), FVector(103, 103, 66),
        Basalt, FRotator(0, 45, 0), true);
    AddMesh(Name + TEXT("Stand"), CubeMesh, Position + FVector(0, 0, 96), FVector(51, 51, 140),
        Facade, FRotator(0, 45, 0), true);
    AddMesh(Name + TEXT("Casing"), CylinderMesh, Position + FVector(0, 0, 170), FVector(86, 86, 22),
        Brass, FRotator::ZeroRotator, false);
    AddMesh(Name + TEXT("Core"), CubeMesh, Position + FVector(0, 0, 193), FVector(24, 24, 33),
        bCold ? GlacialBlue : Amber, FRotator(16, 45, 14), false, true);

    UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(FName(*(Name + TEXT("Light"))));
    Light->SetupAttachment(RootComponent);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation(Position + FVector(0, 0, 224));
    Light->SetLightColor(bCold ? FLinearColor(0.16f, 0.61f, 1.0f) : FLinearColor(1.0f, 0.39f, 0.13f));
    Light->SetAttenuationRadius(bCold ? 900.0f : 1120.0f);
    Light->SetIntensity(bCold ? 510.0f : 690.0f);
    Light->SetSourceRadius(25.0f);
    Light->SetCastShadows(false);
}

void AMageArena::AddMesh(const FString& Name, UStaticMesh* Mesh, const FVector& Position,
    const FVector& Dimensions, const FLinearColor& Color, const FRotator& Rotation, bool bSolid, bool bEmissive)
{
    const FName ComponentName(*Name);
    UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
    Component->SetupAttachment(RootComponent);
    Component->SetMobility(EComponentMobility::Static);
    Component->SetStaticMesh(Mesh);
    Component->SetRelativeLocation(Position);
    Component->SetRelativeRotation(Rotation);
    Component->SetRelativeScale3D(Dimensions / 100.0);
    Component->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
    Component->SetCanEverAffectNavigation(bSolid);
    Component->SetCastShadow(bSolid);
    Component->SetMaterial(0, bEmissive ? EmissiveMaterial.Get() : StoneMaterial.Get());
    if (bEmissive)
    {
        Component->ComponentTags.Add(EmissiveTag);
    }
    MeshColors.Add(ComponentName, Color);
}

void AMageArena::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();

    TInlineComponentArray<UStaticMeshComponent*> Components(this);
    for (UStaticMeshComponent* Component : Components)
    {
        const FLinearColor* Color = MeshColors.Find(Component->GetFName());
        if (!Color)
        {
            continue;
        }
        UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
        if (!Material)
        {
            UMaterialInterface* Parent = Component->ComponentHasTag(EmissiveTag) ? EmissiveMaterial.Get() : StoneMaterial.Get();
            Material = Component->CreateDynamicMaterialInstance(0, Parent);
        }
        if (Material)
        {
            Material->SetFlags(RF_Transient);
            Material->SetVectorParameterValue(ColorParameter, *Color);
        }
    }
}
