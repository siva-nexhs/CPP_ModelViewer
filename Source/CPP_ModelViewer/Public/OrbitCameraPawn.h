// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OrbitCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USceneComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class CPP_MODELVIEWER_API AOrbitCameraPawn : public APawn
{
    GENERATED_BODY()

public:
    AOrbitCameraPawn();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> SpringArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> OrbitAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> ZoomAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> PanAction;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float OrbitSpeed = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float ZoomSensitivity = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float PanSensitivity = 0.3f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MinArmLength = 50.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MaxArmLength = 1000.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MinPitch = -80.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MaxPitch = 80.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float ResetInterpSpeed = 5.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings|Touch", meta = (ClampMin = "0.1", ClampMax = "10.0"))
    float TouchOrbitSensitivity = 2.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings|Touch", meta = (ClampMin = "0.1", ClampMax = "10.0"))
    float TouchZoomSensitivity = 2.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings|Touch", meta = (ClampMin = "0.1", ClampMax = "10.0"))
    float TouchPanSensitivity = 1.0f;

    // ── PAN BOUNDS ──
    UPROPERTY(EditAnywhere, Category = "Camera Settings|Pan Bounds")
    bool bClampPanToBounds = true;

    // 0 = strict mesh bounds, 0.05 = 5% extra margin around edges
    UPROPERTY(EditAnywhere, Category = "Camera Settings|Pan Bounds", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float PanBoundsPaddingFactor = 0.0f;

public:
    void HandleTouchOrbit(const FVector2D& Delta);
    void HandlePinchZoom(float DeltaDistance);
    void HandleTouchPan(const FVector2D& Delta);

    UFUNCTION(BlueprintCallable, Category = "Camera")
    void FrameModel(UStaticMeshComponent* TargetMesh, bool bAnimate = false);

    UFUNCTION(BlueprintCallable, Category = "Camera")
    void FrameBounds(FBoxSphereBounds Bounds, bool bAnimate = false);

    UFUNCTION(BlueprintCallable, Category = "Camera")
    void ApplyZoomMultiplier(float Multiplier);

    // ── PAN CLAMP API ──
    UFUNCTION(BlueprintCallable, Category = "Camera|Pan")
    void SetPanBoundsFromComponent(UStaticMeshComponent* MeshComponent, USceneComponent* Anchor = nullptr);

    UFUNCTION(BlueprintCallable, Category = "Camera|Pan")
    void SetPanBoundsFromComponents(const TArray<UStaticMeshComponent*>& MeshComponents, USceneComponent* Anchor = nullptr);

    UFUNCTION(BlueprintCallable, Category = "Camera|Pan")
    void ClearPanBounds();

    UFUNCTION(BlueprintCallable, Category = "Camera|Pan")
    void ClampActorToPanBounds();

private:
    void HandleOrbit(const FInputActionValue& Value);
    void HandleZoom(const FInputActionValue& Value);
    void HandlePan(const FInputActionValue& Value);

    bool bIsResetting = false;
    FVector TargetLocation;
    FRotator TargetRotation;
    float TargetArmLength;
    float TargetZoomLength;

    bool bHasPanBounds = false;
    FBox PanBoundsLocal = FBox(ForceInit);
    TWeakObjectPtr<USceneComponent> PanBoundsAnchor;
};