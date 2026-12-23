// Copyright Epic Games, Inc. All Rights Reserved.

#include "ModelManager.h"
#include "ProductDataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/WidgetComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/Light.h"
#include "Kismet/GameplayStatics.h"
#include "OrbitCameraPawn.h"

AModelManager::AModelManager()
{
    PrimaryActorTick.bCanEverTick = true;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = RootSceneComponent;

    MainMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainMesh"));
    MainMeshComponent->SetupAttachment(RootComponent);
    MainMeshComponent->SetVisibility(false);
    MainMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MainMeshComponent->SetCastShadow(false);
    MainMeshComponent->bCastDynamicShadow = false;

    ModuleMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModuleMesh"));
    ModuleMeshComponent->SetupAttachment(RootComponent);
    ModuleMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ModuleMeshComponent->SetCastShadow(false);
    ModuleMeshComponent->bCastDynamicShadow = false;

    // ── Background Sphere (White Studio) ──
    BackgroundSphereComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackgroundSphere"));
    BackgroundSphereComponent->SetupAttachment(RootComponent);
    BackgroundSphereComponent->SetMobility(EComponentMobility::Movable);
    BackgroundSphereComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BackgroundSphereComponent->SetCastShadow(false);
    BackgroundSphereComponent->bCastDynamicShadow = false;
    BackgroundSphereComponent->SetUsingAbsoluteRotation(true);
    BackgroundSphereComponent->SetUsingAbsoluteLocation(true);
    BackgroundSphereComponent->bHiddenInSceneCapture = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (SphereMesh.Succeeded())
    {
        BackgroundSphereComponent->SetStaticMesh(SphereMesh.Object);
    }
    BackgroundSphereComponent->SetRelativeScale3D(FVector(-2000.0f, 2000.0f, 2000.0f));

    // Studio Key Light
    ExplodedKeyLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ExplodedKeyLight"));
    ExplodedKeyLight->SetupAttachment(RootComponent);
    ExplodedKeyLight->SetMobility(EComponentMobility::Movable);
    ExplodedKeyLight->SetUsingAbsoluteRotation(true);
    ExplodedKeyLight->SetRelativeRotation(FRotator(-50.0f, -35.0f, 0.0f));
    ExplodedKeyLight->SetIntensity(NormalKeyIntensity);
    ExplodedKeyLight->SetCastShadows(false);
    ExplodedKeyLight->SetVisibility(true);

    // Studio Fill Light
    ExplodedFillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ExplodedFillLight"));
    ExplodedFillLight->SetupAttachment(RootComponent);
    ExplodedFillLight->SetMobility(EComponentMobility::Movable);
    ExplodedFillLight->SetUsingAbsoluteRotation(true);
    ExplodedFillLight->SetRelativeRotation(FRotator(-25.0f, 145.0f, 0.0f));
    ExplodedFillLight->SetIntensity(NormalFillIntensity);
    ExplodedFillLight->SetCastShadows(false);
    ExplodedFillLight->SetVisibility(true);

    // Studio Sky Light
    ExplodedSkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("ExplodedSkyLight"));
    ExplodedSkyLight->SetupAttachment(RootComponent);
    ExplodedSkyLight->SetMobility(EComponentMobility::Movable);
    ExplodedSkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
    ExplodedSkyLight->Intensity = NormalSkyIntensity;
    ExplodedSkyLight->bLowerHemisphereIsBlack = false;
    ExplodedSkyLight->bRealTimeCapture = false;
    ExplodedSkyLight->SetVisibility(true);

    // Studio Post Process
    ExplodedPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("ExplodedPostProcess"));
    ExplodedPostProcess->SetupAttachment(RootComponent);
    ExplodedPostProcess->bUnbound = true;
    ExplodedPostProcess->bEnabled = true;

    ExplodedPostProcess->Settings.bOverride_BloomIntensity = true;
    ExplodedPostProcess->Settings.BloomIntensity = 0.0f;

    ExplodedPostProcess->Settings.bOverride_MotionBlurAmount = true;
    ExplodedPostProcess->Settings.MotionBlurAmount = 0.0f;

    ExplodedPostProcess->Settings.bOverride_VignetteIntensity = true;
    ExplodedPostProcess->Settings.VignetteIntensity = 0.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureMethod = true;
    ExplodedPostProcess->Settings.AutoExposureMethod = AEM_Histogram;

    ExplodedPostProcess->Settings.bOverride_AutoExposureMinBrightness = true;
    ExplodedPostProcess->Settings.AutoExposureMinBrightness = 1.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureMaxBrightness = true;
    ExplodedPostProcess->Settings.AutoExposureMaxBrightness = 1.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureSpeedUp = true;
    ExplodedPostProcess->Settings.AutoExposureSpeedUp = 0.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureSpeedDown = true;
    ExplodedPostProcess->Settings.AutoExposureSpeedDown = 0.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureBias = true;
    ExplodedPostProcess->Settings.AutoExposureBias = NormalExposureCompensation;
}

void AModelManager::BeginPlay()
{
    Super::BeginPlay();

    InitializeBackgroundSphere();
    ApplyGhostingFreeRendering();
    UpdateStudioLightingForMode(false);

#if !PLATFORM_ANDROID
    GetWorld()->GetTimerManager().SetTimerForNextTick([this]()
        {
            if (ExplodedSkyLight)
            {
                ExplodedSkyLight->RecaptureSky();
            }
        });
#endif

    OpenMainMenu();
}

void AModelManager::InitializeBackgroundSphere()
{
    if (!BackgroundSphereComponent) return;

    BackgroundSphereComponent->SetRelativeScale3D(FVector(-BackgroundSphereScale, BackgroundSphereScale, BackgroundSphereScale));
    BackgroundSphereComponent->SetVisibility(true);

    if (BackgroundMID)
    {
        BackgroundMID->SetVectorParameterValue(TEXT("BackgroundColor"), StudioBackgroundColor);
        BackgroundMID->SetScalarParameterValue(TEXT("EmissiveStrength"), BackgroundEmissiveStrength);
        BackgroundSphereComponent->SetMaterial(0, BackgroundMID);
        return;
    }

    UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, *BackgroundMaterialPath);
    if (!BaseMat)
    {
        FString PathOnly = BackgroundMaterialPath;
        int32 DotIdx;
        if (PathOnly.FindChar(TEXT('.'), DotIdx))
        {
            PathOnly = PathOnly.Left(DotIdx);
        }
        BaseMat = LoadObject<UMaterialInterface>(nullptr, *PathOnly);
    }

    if (BaseMat)
    {
        BackgroundMID = UMaterialInstanceDynamic::Create(BaseMat, this);
        if (BackgroundMID)
        {
            BackgroundMID->SetVectorParameterValue(TEXT("BackgroundColor"), StudioBackgroundColor);
            BackgroundMID->SetScalarParameterValue(TEXT("EmissiveStrength"), BackgroundEmissiveStrength);
            BackgroundSphereComponent->SetMaterial(0, BackgroundMID);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("ModelManager: Background material not found at '%s'. Create an Unlit material named 'M_StudioBackground' in /Game/Materials/ with parameters 'BackgroundColor' and 'EmissiveStrength'."), *BackgroundMaterialPath);
    }
}

void AModelManager::SetBackgroundColor(FLinearColor NewColor)
{
    StudioBackgroundColor = NewColor;
    if (BackgroundMID)
    {
        BackgroundMID->SetVectorParameterValue(TEXT("BackgroundColor"), StudioBackgroundColor);
        BackgroundMID->SetScalarParameterValue(TEXT("EmissiveStrength"), BackgroundEmissiveStrength);
    }
}

void AModelManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    bool bAnyMeshVisible = MainMeshComponent->IsVisible() || ModuleMeshComponent->IsVisible() || bIsExploded;
    if (!bIsIsolated && bAutoRotate && bAnyMeshVisible && (GetWorld()->GetTimeSeconds() - LastInteractionTime > IdleDelay))
    {
        AddActorLocalRotation(FRotator(0.0f, AutoRotateSpeed * DeltaTime, 0.0f));
    }
}

void AModelManager::NotifyUserInteraction()
{
    LastInteractionTime = GetWorld()->GetTimeSeconds();
}

void AModelManager::OpenMainMenu()
{
    UnloadCurrentProduct();

    if (MainUIWidget)
    {
        MainUIWidget->RemoveFromParent();
        MainUIWidget = nullptr;
        ModelNameTextBlock = nullptr;
        ExplodeSliderWidget = nullptr;
    }

    if (MainMenuWidgetClass && !MainMenuWidget)
    {
        MainMenuWidget = CreateWidget<UUserWidget>(GetWorld(), MainMenuWidgetClass);
        if (MainMenuWidget)
        {
            MainMenuWidget->AddToViewport(10);
        }
    }
}

void AModelManager::LoadProductAsync(UProductDataAsset* ProductToLoad)
{
    if (!ProductToLoad) return;

    CurrentProduct = ProductToLoad;

    if (MainMenuWidget)
    {
        MainMenuWidget->RemoveFromParent();
        MainMenuWidget = nullptr;
    }

    if (MainUIClass)
    {
        if (!MainUIWidget)
        {
            MainUIWidget = CreateWidget<UUserWidget>(GetWorld(), MainUIClass);
        }

        if (MainUIWidget)
        {
            MainUIWidget->AddToViewport(10);
            MainUIWidget->SetVisibility(ESlateVisibility::Visible);

            if (!ModelNameTextBlock)
            {
                ModelNameTextBlock = Cast<UTextBlock>(MainUIWidget->GetWidgetFromName(TEXT("ModelNameText")));
            }
            if (!ExplodeSliderWidget)
            {
                ExplodeSliderWidget = Cast<USlider>(MainUIWidget->GetWidgetFromName(TEXT("ExplodeSlider")));
            }

            if (ModelNameTextBlock)
            {
                ModelNameTextBlock->SetText(FText::FromString(CurrentProduct->ProductName));
            }
            if (ExplodeSliderWidget)
            {
                ExplodeSliderWidget->SetValue(0.0f);
            }
        }
    }

    if (LoadingScreenWidgetClass)
    {
        LoadingScreenWidget = CreateWidget<UUserWidget>(GetWorld(), LoadingScreenWidgetClass);
        if (LoadingScreenWidget)
        {
            LoadingScreenWidget->AddToViewport(999);
        }
    }

    MainMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetVisibility(false);
    ClearExplodedView();

    bIsExploded = false;
    bIsIsolated = false;
    bIsSliderDragging = false;
    CurrentModuleIndex = -1;
    CurrentIsolatedIndex = -1;
    CurrentExplodeAlpha = 0.0f;
    TargetExplodeAlpha = 0.0f;

    InitializeBackgroundSphere();
    ApplyGhostingFreeRendering();
    UpdateStudioLightingForMode(false);
    RefreshPanBoundsForCurrentView();

    TArray<FSoftObjectPath> AssetsToLoad;
    AssetsToLoad.Add(CurrentProduct->MainMesh.ToSoftObjectPath());

    for (const TSoftObjectPtr<UStaticMesh>& Module : CurrentProduct->ModularMeshes)
    {
        AssetsToLoad.Add(Module.ToSoftObjectPath());
    }

    CurrentLoadHandle = StreamableManager.RequestAsyncLoad(
        AssetsToLoad,
        FStreamableDelegate::CreateUObject(this, &AModelManager::OnProductLoaded)
    );
}

void AModelManager::OnProductLoaded()
{
    if (!CurrentProduct) return;

    UStaticMesh* LoadedMainMesh = Cast<UStaticMesh>(CurrentProduct->MainMesh.Get());
    if (LoadedMainMesh)
    {
        MainMeshComponent->SetStaticMesh(LoadedMainMesh);
    }

    CurrentModuleIndex = -1;

    if (LoadingScreenWidget)
    {
        LoadingScreenWidget->RemoveFromParent();
        LoadingScreenWidget = nullptr;
    }

    GetWorld()->GetTimerManager().SetTimerForNextTick(this, &AModelManager::FrameCameraOnLoadedMesh);
    OnProductLoadedEvent.Broadcast();
}

void AModelManager::FrameCameraOnLoadedMesh()
{
    if (!MainMeshComponent || !MainMeshComponent->GetStaticMesh()) return;

    FBoxSphereBounds LocalBounds = MainMeshComponent->GetStaticMesh()->GetBounds();
    FVector Size = LocalBounds.BoxExtent * 2.0f;
    float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);

    if (MaxDim > 0.001f)
    {
        float TargetSizeUU = 1000.0f;
        float ScaleFactor = TargetSizeUU / MaxDim;
        MainMeshComponent->SetRelativeScale3D(FVector(ScaleFactor));

        FVector ScaledCenter = LocalBounds.Origin * ScaleFactor;
        FVector ScaledExtents = LocalBounds.BoxExtent * ScaleFactor;

        FVector Offset(
            -ScaledCenter.X,
            -ScaledCenter.Y,
            -ScaledCenter.Z - ScaledExtents.Z
        );
        MainMeshComponent->SetRelativeLocation(Offset);

        MainMeshComponent->UpdateComponentToWorld();
        MainMeshComponent->UpdateBounds();
    }

    BaseMeshLocation = MainMeshComponent->GetRelativeLocation();
    BaseMeshScale = MainMeshComponent->GetRelativeScale3D();

    ApplyExplosionToParts(0.0f);

    MainMeshComponent->SetVisibility(true);
    ModuleMeshComponent->SetVisibility(false);
    UpdateCenterText(CurrentProduct->ProductName);

    UpdateStudioLightingForMode(false);
    RefreshPanBoundsForCurrentView();

#if !PLATFORM_ANDROID
    if (ExplodedSkyLight)
    {
        ExplodedSkyLight->RecaptureSky();
    }
#endif

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(MainMeshComponent, false);
    }
}

void AModelManager::UnloadCurrentProduct()
{
    if (CurrentLoadHandle.IsValid())
    {
        CurrentLoadHandle->CancelHandle();
        CurrentLoadHandle.Reset();
    }

    if (CurrentProduct)
    {
        StreamableManager.Unload(CurrentProduct->MainMesh.ToSoftObjectPath());
        for (const TSoftObjectPtr<UStaticMesh>& Module : CurrentProduct->ModularMeshes)
        {
            StreamableManager.Unload(Module.ToSoftObjectPath());
        }
    }

    MainMeshComponent->SetStaticMesh(nullptr);
    MainMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetStaticMesh(nullptr);
    ModuleMeshComponent->SetVisibility(false);

    ClearExplodedView();

    CurrentProduct = nullptr;
    CurrentModuleIndex = -1;
    CurrentIsolatedIndex = -1;
    bIsExploded = false;
    bIsIsolated = false;
    bIsSliderDragging = false;
    CurrentExplodeAlpha = 0.0f;
    TargetExplodeAlpha = 0.0f;

    RefreshPanBoundsForCurrentView();
}

void AModelManager::UpdateMeshVisibility()
{
    if (!CurrentProduct || bIsExploded) return;

    bool bShowMainMesh = (CurrentModuleIndex == -1 || CurrentModuleIndex == CurrentProduct->ModularMeshes.Num());

    if (bShowMainMesh)
    {
        MainMeshComponent->SetVisibility(true);
        ModuleMeshComponent->SetVisibility(false);
        UpdateCenterText(CurrentProduct->ProductName);
    }
    else
    {
        MainMeshComponent->SetVisibility(false);
        ModuleMeshComponent->SetVisibility(true);

        UStaticMesh* ModuleMesh = Cast<UStaticMesh>(CurrentProduct->ModularMeshes[CurrentModuleIndex].Get());
        if (ModuleMesh)
        {
            ModuleMeshComponent->SetStaticMesh(ModuleMesh);
            ModuleMeshComponent->SetRelativeScale3D(BaseMeshScale);
            ModuleMeshComponent->SetRelativeLocation(BaseMeshLocation);

            ModuleMeshComponent->UpdateComponentToWorld();
            ModuleMeshComponent->UpdateBounds();

            UpdateCenterText(GetModuleDisplayName(CurrentModuleIndex));
        }
    }

    RefreshPanBoundsForCurrentView();
}

void AModelManager::UpdateCenterText(const FString& NewText)
{
    if (ModelNameTextBlock)
    {
        ModelNameTextBlock->SetText(FText::FromString(NewText));
    }
}

void AModelManager::ResetView()
{
    SetActorRotation(FRotator::ZeroRotator);

    if (bIsIsolated && ExplodedMeshes.IsValidIndex(CurrentIsolatedIndex))
    {
        UStaticMeshComponent* SelectedPart = ExplodedMeshes[CurrentIsolatedIndex];
        if (SelectedPart)
        {
            SelectedPart->SetRelativeScale3D(BaseMeshScale);
            SelectedPart->SetRelativeLocation(BaseMeshLocation);
            SelectedPart->UpdateComponentToWorld();
            SelectedPart->UpdateBounds();

            RefreshPanBoundsForCurrentView();

            if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
            {
                CameraPawn->FrameModel(SelectedPart, true);
            }
        }
        return;
    }

    if (bIsExploded)
    {
        FrameExplodedStack();
        return;
    }

    RefreshPanBoundsForCurrentView();

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (MainMeshComponent->IsVisible())
        {
            CameraPawn->FrameModel(MainMeshComponent, true);
        }
        else if (ModuleMeshComponent->IsVisible())
        {
            CameraPawn->FrameModel(ModuleMeshComponent, true);
        }
    }
}

TArray<FString> AModelManager::GetModuleNames()
{
    TArray<FString> Names;
    if (!CurrentProduct) return Names;

    Names.Add("Full Assembly");

    for (int32 i = 0; i < CurrentProduct->ModularMeshes.Num(); i++)
    {
        Names.Add(GetModuleDisplayName(i));
    }
    return Names;
}

FString AModelManager::GetModuleDisplayName(int32 ModuleIndex) const
{
    if (!CurrentProduct) return FString("Module");
    if (!CurrentProduct->ModularMeshes.IsValidIndex(ModuleIndex)) return FString("Module");

    if (CurrentProduct->ModularMeshNames.IsValidIndex(ModuleIndex) && !CurrentProduct->ModularMeshNames[ModuleIndex].IsEmpty())
    {
        return CurrentProduct->ModularMeshNames[ModuleIndex];
    }
    if (CurrentProduct->ModularMeshes[ModuleIndex].IsValid())
    {
        return CurrentProduct->ModularMeshes[ModuleIndex]->GetName();
    }
    return FString::Printf(TEXT("Module %d"), ModuleIndex + 1);
}

void AModelManager::SelectModuleByIndex(int32 Index)
{
    if (!CurrentProduct) return;

    if (Index == 0)
    {
        ReturnToNormalView();
        return;
    }

    int32 PartIndex = Index - 1;

    if (!bIsExploded)
    {
        SetExplodeAmount(1.0f);
        if (ExplodeSliderWidget)
        {
            ExplodeSliderWidget->SetValue(1.0f);
        }
        EndExplodeSliderDrag();
    }

    IsolatePart(PartIndex);
}

FVector AModelManager::GetExplodedOffsetForIndex(int32 Index) const
{
    if (CurrentProduct && CurrentProduct->ExplodedOffsets.IsValidIndex(Index))
    {
        FVector Custom = CurrentProduct->ExplodedOffsets[Index];
        if (!Custom.IsNearlyZero(1.0f))
        {
            return Custom;
        }
    }
    return FVector(0.0f, 0.0f, (Index + 1) * ExplodeSpacing);
}

void AModelManager::SpawnExplodedPartComponents()
{
    ClearExplodedView();
    if (!CurrentProduct) return;

    for (int32 i = 0; i < CurrentProduct->ModularMeshes.Num(); i++)
    {
        UStaticMesh* Mesh = CurrentProduct->ModularMeshes[i].Get();
        if (!Mesh)
        {
            Mesh = CurrentProduct->ModularMeshes[i].LoadSynchronous();
        }
        if (!Mesh) continue;

        UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
        Part->RegisterComponent();
        Part->AttachToComponent(RootSceneComponent, FAttachmentTransformRules::KeepRelativeTransform);
        Part->SetStaticMesh(Mesh);
        Part->SetRelativeScale3D(BaseMeshScale);
        Part->SetRelativeLocation(BaseMeshLocation);
        Part->SetVisibility(false);
        Part->SetCastShadow(false);
        Part->bCastDynamicShadow = false;
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->UpdateComponentToWorld();
        Part->UpdateBounds();

        ExplodedMeshes.Add(Part);

        if (bShowExplodedLabels && PartLabelClass)
        {
            UWidgetComponent* Label = NewObject<UWidgetComponent>(this);
            Label->RegisterComponent();
            Label->AttachToComponent(Part, FAttachmentTransformRules::SnapToTargetIncludingScale);
            Label->SetWidgetClass(PartLabelClass);
            Label->SetWidgetSpace(EWidgetSpace::Screen);
            Label->SetDrawSize(FVector2D(400.f, 100.f));
            Label->SetRelativeLocation(FVector(0.f, 150.f, 0.f));
            Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Label->SetVisibility(false);

            FString ModuleName = GetModuleDisplayName(i);
            GetWorld()->GetTimerManager().SetTimerForNextTick([Label, ModuleName]() {
                if (UUserWidget* LabelUI = Label->GetUserWidgetObject()) {
                    if (UTextBlock* Text = Cast<UTextBlock>(LabelUI->GetWidgetFromName(TEXT("PartText")))) {
                        Text->SetText(FText::FromString(ModuleName));
                    }
                }
                });
            ExplodedLabels.Add(Label);
        }
    }
}

void AModelManager::ApplyExplosionToParts(float Alpha)
{
    if (!CurrentProduct) return;

    const bool bShowParts = Alpha > 0.001f;

    if (!bIsIsolated)
    {
        MainMeshComponent->SetVisibility(!bShowParts);
        MainMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    for (int32 i = 0; i < ExplodedMeshes.Num(); i++)
    {
        UStaticMeshComponent* Part = ExplodedMeshes[i];
        if (!Part) continue;

        FVector Offset = GetExplodedOffsetForIndex(i) * Alpha;
        Part->SetRelativeLocation(BaseMeshLocation + Offset, false, nullptr, ETeleportType::None);
        Part->SetVisibility(bShowParts && !bIsIsolated);

        if (bShowParts && !bIsIsolated)
        {
            Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Part->SetCollisionResponseToAllChannels(ECR_Ignore);
            Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
            Part->RecreatePhysicsState();
        }
        else
        {
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }

    for (int32 i = 0; i < ExplodedLabels.Num(); i++)
    {
        if (ExplodedLabels[i])
        {
            ExplodedLabels[i]->SetVisibility(bShowParts && bShowExplodedLabels && !bIsIsolated);
        }
    }
}

void AModelManager::BeginExplodeSliderDrag()
{
    bIsSliderDragging = true;
    NotifyUserInteraction();
}

void AModelManager::EndExplodeSliderDrag()
{
    bIsSliderDragging = false;
    NotifyUserInteraction();

    for (UStaticMeshComponent* Part : ExplodedMeshes)
    {
        if (Part)
        {
            Part->UpdateComponentToWorld();
            Part->UpdateBounds();
        }
    }

    if (bIsExploded && !bIsIsolated)
    {
        FrameExplodedStack();
    }
    else
    {
        RefreshPanBoundsForCurrentView();
    }
}

void AModelManager::SetExplodeAmount(float NewAlpha)
{
    if (!CurrentProduct) return;

    if (ExplodedMeshes.Num() == 0 && NewAlpha > 0.001f)
    {
        SpawnExplodedPartComponents();
    }

    TargetExplodeAlpha = FMath::Clamp(NewAlpha, 0.0f, 1.0f);
    CurrentExplodeAlpha = TargetExplodeAlpha;

    if (bIsIsolated)
    {
        bIsIsolated = false;
        CurrentIsolatedIndex = -1;
    }

    bool bWantExplodedState = TargetExplodeAlpha > 0.001f;
    bool bStateChanged = (bWantExplodedState != bIsExploded);
    bIsExploded = bWantExplodedState;

    if (MainUIWidget)
    {
        MainUIWidget->SetVisibility(ESlateVisibility::Visible);
    }

    if (bStateChanged)
    {
        UpdateStudioLightingForMode(bIsExploded);
    }

    if (bIsExploded)
    {
        UpdateCenterText(CurrentProduct->ProductName + " - Exploded View");
    }
    else
    {
        UpdateCenterText(CurrentProduct->ProductName);
    }

    ApplyExplosionToParts(CurrentExplodeAlpha);
    RefreshPanBoundsForCurrentView();

    if (TargetExplodeAlpha >= 0.99f && !bIsIsolated && !bIsSliderDragging)
    {
        FrameExplodedStack();
    }
}

void AModelManager::FrameExplodedStack()
{
    if (!bIsExploded || ExplodedMeshes.Num() == 0) return;

    FBox TotalBox(ForceInit);
    for (UStaticMeshComponent* Mesh : ExplodedMeshes)
    {
        if (Mesh && Mesh->IsVisible())
        {
            Mesh->UpdateComponentToWorld();
            Mesh->UpdateBounds();
            TotalBox += Mesh->Bounds.GetBox();
        }
    }

    if (TotalBox.IsValid)
    {
        FBoxSphereBounds TotalBounds(TotalBox);
        TotalBounds.SphereRadius *= 1.15f;

        RefreshPanBoundsForCurrentView();

        if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
        {
            CameraPawn->FrameBounds(TotalBounds, true);
        }
    }
}

void AModelManager::ToggleExplodedView()
{
    if (!CurrentProduct || !MainMeshComponent->GetStaticMesh()) return;

    if (bIsExploded)
    {
        ReturnToNormalView();
    }
    else
    {
        SetExplodeAmount(1.0f);
        if (ExplodeSliderWidget) ExplodeSliderWidget->SetValue(1.0f);
        EndExplodeSliderDrag();
    }
}

void AModelManager::ExitExplodedView()
{
    if (bIsIsolated)
    {
        ExitIsolation();
        return;
    }
    ReturnToNormalView();
}

void AModelManager::ReturnToNormalView()
{
    if (!CurrentProduct) return;

    bIsIsolated = false;
    bIsExploded = false;
    bIsSliderDragging = false;
    CurrentIsolatedIndex = -1;
    TargetExplodeAlpha = 0.0f;
    CurrentExplodeAlpha = 0.0f;

    SetActorRotation(FRotator::ZeroRotator);

    for (UStaticMeshComponent* Part : ExplodedMeshes)
    {
        if (Part)
        {
            Part->SetVisibility(false);
            Part->SetRelativeLocation(BaseMeshLocation, false, nullptr, ETeleportType::None);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RecreatePhysicsState();
        }
    }
    for (UWidgetComponent* Label : ExplodedLabels)
    {
        if (Label) Label->SetVisibility(false);
    }

    MainMeshComponent->SetVisibility(true);
    MainMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ModuleMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    if (MainUIWidget)
    {
        MainUIWidget->SetVisibility(ESlateVisibility::Visible);
    }
    if (ExplodeSliderWidget)
    {
        ExplodeSliderWidget->SetValue(0.0f);
    }

    UpdateCenterText(CurrentProduct->ProductName);
    UpdateStudioLightingForMode(false);
    RefreshPanBoundsForCurrentView();

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(MainMeshComponent, true);
    }
}

void AModelManager::HandleBackButton()
{
    if (bIsIsolated)
    {
        ExitIsolation();
        return;
    }

    if (bIsExploded)
    {
        ReturnToNormalView();
        return;
    }

    return;
}

void AModelManager::ClearExplodedView()
{
    for (UStaticMeshComponent* Mesh : ExplodedMeshes)
    {
        if (Mesh) Mesh->DestroyComponent();
    }
    for (UWidgetComponent* Label : ExplodedLabels)
    {
        if (Label) Label->DestroyComponent();
    }
    ExplodedMeshes.Empty();
    ExplodedLabels.Empty();
}

void AModelManager::IsolatePart(int32 Index)
{
    if (ExplodedMeshes.Num() == 0)
    {
        SpawnExplodedPartComponents();
    }

    if (Index < 0 || Index >= ExplodedMeshes.Num()) return;

    bIsExploded = true;
    bIsIsolated = true;
    CurrentIsolatedIndex = Index;
    TargetExplodeAlpha = 1.0f;
    CurrentExplodeAlpha = 1.0f;

    if (MainUIWidget)
    {
        MainUIWidget->SetVisibility(ESlateVisibility::Visible);
    }

    for (UStaticMeshComponent* Mesh : ExplodedMeshes)
    {
        if (Mesh)
        {
            Mesh->SetVisibility(false);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->RecreatePhysicsState();
        }
    }
    for (UWidgetComponent* Label : ExplodedLabels)
    {
        Label->SetVisibility(false);
    }

    UStaticMeshComponent* SelectedPart = ExplodedMeshes[Index];
    SelectedPart->SetVisibility(true);
    SelectedPart->SetRelativeScale3D(BaseMeshScale);
    SelectedPart->SetRelativeLocation(BaseMeshLocation);
    SelectedPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SelectedPart->RecreatePhysicsState();
    SelectedPart->UpdateComponentToWorld();
    SelectedPart->UpdateBounds();

    FString ModuleName = GetModuleDisplayName(Index);
    UpdateCenterText(ModuleName + " (Isolated)");

    UpdateStudioLightingForMode(true);
    RefreshPanBoundsForCurrentView();

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(SelectedPart, true);
    }
}

void AModelManager::ExitIsolation()
{
    if (!bIsIsolated) return;

    bIsIsolated = false;
    CurrentIsolatedIndex = -1;

    ApplyExplosionToParts(CurrentExplodeAlpha);
    UpdateCenterText(CurrentProduct->ProductName + " - Exploded View");
    UpdateStudioLightingForMode(true);
    RefreshPanBoundsForCurrentView();
    FrameExplodedStack();
}

void AModelManager::UpdateStudioLightingForMode(bool bExplodedMode)
{
    if (!bUseSeparateExplodedLighting) return;

    float KeyInt = bExplodedMode ? NormalKeyIntensity * ExplodedLightingScale : NormalKeyIntensity;
    float FillInt = bExplodedMode ? NormalFillIntensity * ExplodedLightingScale : NormalFillIntensity;
    float SkyInt = bExplodedMode ? NormalSkyIntensity * ExplodedLightingScale : NormalSkyIntensity;
    float ExpBias = bExplodedMode ? ExplodedExposureCompensation : NormalExposureCompensation;

    if (ExplodedKeyLight)
    {
        ExplodedKeyLight->SetIntensity(KeyInt);
        ExplodedKeyLight->SetVisibility(true);
    }
    if (ExplodedFillLight)
    {
        ExplodedFillLight->SetIntensity(FillInt);
        ExplodedFillLight->SetVisibility(true);
    }
    if (ExplodedSkyLight)
    {
        ExplodedSkyLight->Intensity = SkyInt;
        ExplodedSkyLight->SetVisibility(true);
    }
    if (ExplodedPostProcess)
    {
        ExplodedPostProcess->bEnabled = true;
        ExplodedPostProcess->Settings.AutoExposureMethod = AEM_Histogram;
        ExplodedPostProcess->Settings.AutoExposureMinBrightness = 1.0f;
        ExplodedPostProcess->Settings.AutoExposureMaxBrightness = 1.0f;
        ExplodedPostProcess->Settings.AutoExposureSpeedUp = 0.0f;
        ExplodedPostProcess->Settings.AutoExposureSpeedDown = 0.0f;
        ExplodedPostProcess->Settings.AutoExposureBias = ExpBias;
        ExplodedPostProcess->Settings.BloomIntensity = 0.0f;
        ExplodedPostProcess->Settings.MotionBlurAmount = 0.0f;
        ExplodedPostProcess->SetVisibility(true);
    }

    if (bSuppressNormalLevelLights)
    {
        if (SuppressedNormalLights.Num() == 0)
        {
            TArray<AActor*> FoundLights;
            UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALight::StaticClass(), FoundLights);

            for (AActor* Actor : FoundLights)
            {
                if (!Actor) continue;
                if (Actor == this || Actor->GetOwner() == this) continue;

                if (ALight* LightActor = Cast<ALight>(Actor))
                {
                    if (ULightComponent* Comp = LightActor->GetLightComponent())
                    {
                        if (Comp->IsVisible())
                        {
                            Comp->SetVisibility(false);
                            SuppressedNormalLights.Add(LightActor);
                        }
                    }
                }
            }
        }
    }
}

void AModelManager::ApplyGhostingFreeRendering()
{
    if (bRenderSettingsApplied) return;
    bRenderSettingsApplied = true;

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        PC->ConsoleCommand(TEXT("r.DefaultFeature.AutoExposure 0"), true);
        PC->ConsoleCommand(TEXT("r.Mobile.EyeAdaptation 0"), true);
        PC->ConsoleCommand(TEXT("r.EyeAdaptationQuality 0"), true);

        PC->ConsoleCommand(TEXT("r.DefaultFeature.Bloom 0"), true);
        PC->ConsoleCommand(TEXT("r.DefaultFeature.MotionBlur 0"), true);
        PC->ConsoleCommand(TEXT("r.BloomQuality 0"), true);
        PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"), true);
        PC->ConsoleCommand(TEXT("r.FilmGrain 0"), true);

        PC->ConsoleCommand(TEXT("r.ScreenPercentage 100"), true);
        PC->ConsoleCommand(TEXT("sg.ResolutionQuality 100"), true);
        PC->ConsoleCommand(TEXT("r.DynamicRes.OperationMode 0"), true);

        PC->ConsoleCommand(TEXT("r.DynamicGlobalIlluminationMethod 0"), true);
        PC->ConsoleCommand(TEXT("r.ReflectionMethod 0"), true);
        PC->ConsoleCommand(TEXT("r.Lumen.DiffuseIndirect.Allow 0"), true);
        PC->ConsoleCommand(TEXT("r.Lumen.Reflections.Allow 0"), true);
        PC->ConsoleCommand(TEXT("r.SSR.Quality 0"), true);
        PC->ConsoleCommand(TEXT("r.Shadow.Virtual.Enable 0"), true);
    }
}

// Updates the camera pawn's pan bounds based on the current view state
void AModelManager::RefreshPanBoundsForCurrentView()
{
    AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!CameraPawn) return;

    if (!CurrentProduct)
    {
        CameraPawn->ClearPanBounds();
        return;
    }

    if (bIsIsolated && ExplodedMeshes.IsValidIndex(CurrentIsolatedIndex))
    {
        CameraPawn->SetPanBoundsFromComponent(ExplodedMeshes[CurrentIsolatedIndex], RootSceneComponent);
        return;
    }

    if (bIsExploded)
    {
        TArray<UStaticMeshComponent*> VisibleParts;
        for (UStaticMeshComponent* Part : ExplodedMeshes)
        {
            if (Part && Part->IsVisible())
            {
                VisibleParts.Add(Part);
            }
        }

        if (VisibleParts.Num() > 0)
        {
            CameraPawn->SetPanBoundsFromComponents(VisibleParts, RootSceneComponent);
        }
        else
        {
            CameraPawn->ClearPanBounds();
        }
        return;
    }

    if (MainMeshComponent && MainMeshComponent->IsVisible() && MainMeshComponent->GetStaticMesh())
    {
        CameraPawn->SetPanBoundsFromComponent(MainMeshComponent, RootSceneComponent);
    }
    else if (ModuleMeshComponent && ModuleMeshComponent->IsVisible() && ModuleMeshComponent->GetStaticMesh())
    {
        CameraPawn->SetPanBoundsFromComponent(ModuleMeshComponent, RootSceneComponent);
    }
    else
    {
        CameraPawn->ClearPanBounds();
    }
}