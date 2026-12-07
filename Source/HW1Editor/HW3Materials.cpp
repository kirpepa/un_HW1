#include "HW3Materials.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionIf.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionNoise.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/SavePackage.h"

namespace
{
UMaterial* MakeMaterial(const TCHAR* Name)
{
    const FString Path = FString(TEXT("/Game/HW3/Materials/")) + Name;
    UMaterial* Material = LoadObject<UMaterial>(nullptr, *(Path + TEXT(".") + Name), nullptr, LOAD_NoWarn);
    if (!Material)
    {
        Material = NewObject<UMaterial>(CreatePackage(*Path), Name, RF_Public | RF_Standalone);
        FAssetRegistryModule::AssetCreated(Material);
    }
    Material->GetExpressionCollection().Empty();
    Material->SetShadingModel(MSM_Unlit);
    return Material;
}

template <typename T>
T* Node(UMaterial* Material, int32 X, int32 Y)
{
    T* Expression = NewObject<T>(Material, NAME_None, RF_Transactional);
    Expression->Material = Material;
    Expression->MaterialExpressionEditorX = X;
    Expression->MaterialExpressionEditorY = Y;
    Material->GetExpressionCollection().AddExpression(Expression);
    return Expression;
}

bool CompileAndSave(UMaterial* Material)
{
    Material->PostEditChange();
    UPackage* Package = Material->GetOutermost();
    const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(),
        FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename), true);
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    return UPackage::SavePackage(Package, Material, *Filename, Args);
}

void AuthorFireMaterial(UMaterial* Fire)
{
    auto* Color = Node<UMaterialExpressionVectorParameter>(Fire, -580, -180);
    Color->ParameterName = TEXT("FlameColor");
    Color->DefaultValue = FLinearColor(1.0, 0.24, 0.035);
    auto* Glow = Node<UMaterialExpressionScalarParameter>(Fire, -580, 30);
    Glow->ParameterName = TEXT("Glow");
    Glow->DefaultValue = 4.0f;
    auto* Emission = Node<UMaterialExpressionMultiply>(Fire, -270, -140);
    Emission->A.Connect(0, Color);
    Emission->B.Connect(0, Glow);
    Fire->GetEditorOnlyData()->EmissiveColor.Connect(0, Emission);
}

void AuthorGhostMaterial(UMaterial* Ghost)
{
    Ghost->BlendMode = BLEND_Translucent;
    Ghost->TwoSided = false;
    Ghost->SetMaterialUsage(MATUSAGE_SkeletalMesh);

    auto* Rim = Node<UMaterialExpressionFresnel>(Ghost, -1110, -50);
    Rim->Exponent = 2.8f;
    Rim->BaseReflectFraction = 0.12f;
    auto* Health = Node<UMaterialExpressionScalarParameter>(Ghost, -1410, -650);
    Health->ParameterName = TEXT("Health");
    Health->DefaultValue = 1.0f;
    auto* Wounded = Node<UMaterialExpressionVectorParameter>(Ghost, -1410, -1080);
    Wounded->ParameterName = TEXT("WoundedColor");
    Wounded->DefaultValue = FLinearColor(1.8, 0.18, 0.26);
    auto* Spectral = Node<UMaterialExpressionVectorParameter>(Ghost, -1410, -880);
    Spectral->ParameterName = TEXT("GhostColor");
    Spectral->DefaultValue = FLinearColor(0.13, 1.20, 1.55);
    auto* HealthTint = Node<UMaterialExpressionLinearInterpolate>(Ghost, -1090, -970);
    HealthTint->A.Connect(0, Wounded);
    HealthTint->B.Connect(0, Spectral);
    HealthTint->Alpha.Connect(0, Health);
    auto* Hit = Node<UMaterialExpressionScalarParameter>(Ghost, -1100, -475);
    Hit->ParameterName = TEXT("Hit");
    auto* RimAndHit = Node<UMaterialExpressionAdd>(Ghost, -785, -505);
    RimAndHit->A.Connect(0, Rim);
    RimAndHit->B.Connect(0, Hit);
    auto* Emission = Node<UMaterialExpressionMultiply>(Ghost, -360, -500);
    Emission->A.Connect(0, HealthTint);
    Emission->B.Connect(0, RimAndHit);

    auto* UV = Node<UMaterialExpressionTextureCoordinate>(Ghost, -1640, 320);
    auto* Zero = Node<UMaterialExpressionConstant>(Ghost, -1630, 520);
    Zero->R = 0.0f;
    auto* NoisePosition = Node<UMaterialExpressionAppendVector>(Ghost, -1400, 320);
    NoisePosition->A.Connect(0, UV);
    NoisePosition->B.Connect(0, Zero);
    auto* Noise = Node<UMaterialExpressionNoise>(Ghost, -1130, 290);
    Noise->Position.Connect(0, NoisePosition);
    Noise->Scale = 25.0f;
    Noise->Levels = 2;
    Noise->Quality = 1;
    Noise->OutputMin = 0.02f;
    Noise->OutputMax = 0.98f;

    auto* Dissolve = Node<UMaterialExpressionScalarParameter>(Ghost, -1160, 570);
    Dissolve->ParameterName = TEXT("Dissolve");
    auto* One = Node<UMaterialExpressionConstant>(Ghost, -1120, 750);
    One->R = 1.0f;
    auto* Mask = Node<UMaterialExpressionIf>(Ghost, -805, 280);
    Mask->A.Connect(0, Noise);
    Mask->B.Connect(0, Dissolve);
    Mask->AGreaterThanB.Connect(0, One);
    Mask->ALessThanB.Connect(0, Zero);

    auto* Translucency = Node<UMaterialExpressionAdd>(Ghost, -770, -35);
    Translucency->A.Connect(0, Rim);
    Translucency->ConstB = 0.19f;
    auto* Opacity = Node<UMaterialExpressionMultiply>(Ghost, -365, 60);
    Opacity->A.Connect(0, Translucency);
    Opacity->B.Connect(0, Mask);
    Ghost->GetEditorOnlyData()->EmissiveColor.Connect(0, Emission);
    Ghost->GetEditorOnlyData()->Opacity.Connect(0, Opacity);
}
}

bool BuildHW3Materials(UMaterial*& Ghost, UMaterial*& Fire)
{
    Ghost = MakeMaterial(TEXT("M_Ghost"));
    Fire = MakeMaterial(TEXT("M_FireGlow"));
    AuthorGhostMaterial(Ghost);
    AuthorFireMaterial(Fire);
    return CompileAndSave(Ghost) && CompileAndSave(Fire);
}
