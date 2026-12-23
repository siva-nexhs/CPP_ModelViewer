// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "TimerManager.h"
#include "ModelManager.generated.h"

class UStaticMeshComponent;
class UProductDataAsset;
class UStaticMesh;
class UUserWidget;
class UTextBlock;
class UWidgetComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPostProcessComponent;
class UMaterialInstanceDynamic;
class USlider;
class ALight;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProductLoadedEvent);

UCLASS()
class CPP_MODELVIEWER_API AModelManager : public AActor
{
    GENERATED_BODY()

public:
    AModelManager();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void LoadProductAsync(UProductDataAsset* ProductToLoad);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void UnloadCurrentProduct();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ResetView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void OpenMainMenu();

    UFUNCTION(BlueprintCallable, Category = "Models")
    TArray<FString> GetModuleNames();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void SelectModuleByIndex(int32 Index);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void SetExplodeAmount(float NewAlpha);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void BeginExplodeSliderDrag();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void EndExplodeSliderDrag();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void FrameExplodedStack();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ToggleExplodedView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ExitExplodedView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ReturnToNormalView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void HandleBackButton();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void IsolatePart(int32 Index);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ExitIsolation();

    UFUNCTION(BlueprintCallable, Category = "Studio Background")
    void SetBackgroundColor(FLinearColor NewColor);

    bool GetIsExploded() const { return bIsExploded; }
    bool GetIsIsolated() const { return bIsIsolated; }
    bool IsSliderDragging() const { return bIsSliderDragging; }
    float GetExplodeAmount() const { return CurrentExplodeAlpha; }
    const TArray<TObjectPtr<UStaticMeshComponent>>& GetExplodedMeshes() const { return ExplodedMeshes; }

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnProductLoadedEvent OnProductLoadedEvent;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<UStaticMeshComponent> MainMeshComponent;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<UStaticMeshComponent> ModuleMeshComponent;

    // ── Studio Background Sphere ──
    UPROPERTY(VisibleAnywhere, Category = "Studio Background")
    TObjectPtr<UStaticMeshComponent> BackgroundSphereComponent;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> BackgroundMID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Studio Background")
    FLinearColor StudioBackgroundColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Studio Background")
    float BackgroundEmissiveStrength = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Studio Background")
    float BackgroundSphereScale = 2000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Studio Background")
    FString BackgroundMaterialPath = TEXT("/Game/Materials/M_StudioBackground.M_StudioBackground");

    // ── Studio Lighting Rig ──
    UPROPERTY(VisibleAnywhere, Category = "Studio Lighting")
    TObjectPtr<UDirectionalLightComponent> ExplodedKeyLight;

    UPROPERTY(VisibleAnywhere, Category = "Studio Lighting")
    TObjectPtr<UDirectionalLightComponent> ExplodedFillLight;

    UPROPERTY(VisibleAnywhere, Category = "Studio Lighting")
    TObjectPtr<USkyLightComponent> ExplodedSkyLight;

    UPROPERTY(VisibleAnywhere, Category = "Studio Lighting")
    TObjectPtr<UPostProcessComponent> ExplodedPostProcess;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    bool bUseSeparateExplodedLighting = true;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    bool bSuppressNormalLevelLights = false;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float NormalKeyIntensity = 10.0f;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float NormalFillIntensity = 5.0f;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float NormalSkyIntensity = 4.0f;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float NormalExposureCompensation = 1.5f;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float ExplodedLightingScale = 0.35f;

    UPROPERTY(EditAnywhere, Category = "Studio Lighting")
    float ExplodedExposureCompensation = 0.2f;

    // ── Explode Settings ──
    UPROPERTY(EditAnywhere, Category = "Exploded View")
    float ExplodeSpacing = 450.0f;

    UPROPERTY(EditAnywhere, Category = "Exploded View")
    bool bShowExplodedLabels = false;

    UPROPERTY(EditAnywhere, Category = "Exploded View")
    TSubclassOf<class UUserWidget> PartLabelClass;

    // ── UI Variables ──
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> MainUIClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> MainUIWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> ModelNameTextBlock;

    UPROPERTY()
    TObjectPtr<USlider> ExplodeSliderWidget;

    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> LoadingScreenWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> LoadingScreenWidget;

    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> MainMenuWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> MainMenuWidget;

public:
    UPROPERTY(EditAnywhere, Category = "Turntable")
    bool bAutoRotate = true;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float AutoRotateSpeed = 8.0f;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float IdleDelay = 3.0f;

    float LastInteractionTime = -10.0f;

    UFUNCTION(BlueprintCallable, Category = "Turntable")
    void NotifyUserInteraction();

private:
    UPROPERTY()
    TObjectPtr<UProductDataAsset> CurrentProduct;

    int32 CurrentModuleIndex = -1;
    int32 CurrentIsolatedIndex = -1;

    FStreamableManager StreamableManager;
    TSharedPtr<FStreamableHandle> CurrentLoadHandle;

    bool bIsExploded = false;
    bool bIsIsolated = false;
    bool bIsSliderDragging = false;
    bool bRenderSettingsApplied = false;

    float CurrentExplodeAlpha = 0.0f;
    float TargetExplodeAlpha = 0.0f;

    FVector BaseMeshLocation = FVector::ZeroVector;
    FVector BaseMeshScale = FVector::OneVector;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ExplodedMeshes;

    UPROPERTY()
    TArray<TObjectPtr<UWidgetComponent>> ExplodedLabels;

    UPROPERTY()
    TArray<TObjectPtr<ALight>> SuppressedNormalLights;

    void InitializeBackgroundSphere();
    void OnProductLoaded();
    void FrameCameraOnLoadedMesh();
    void UpdateMeshVisibility();
    void UpdateCenterText(const FString& NewText);
    void SpawnExplodedPartComponents();
    void ClearExplodedView();
    void ApplyExplosionToParts(float Alpha);
    FVector GetExplodedOffsetForIndex(int32 Index) const;
    void UpdateStudioLightingForMode(bool bExplodedMode);
    void ApplyGhostingFreeRendering();
    FString GetModuleDisplayName(int32 ModuleIndex) const;
    void RefreshPanBoundsForCurrentView();
};