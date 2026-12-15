// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseCar.h"

#include "LilyPlatform.h"
#include "DrawDebugHelpers.h"

// Sets default values
ABaseCar::ABaseCar()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	CarMesh = CreateDefaultSubobject<UStaticMeshComponent>("CarMesh");
	RootComponent = CarMesh;
	
	CarMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CarMesh->SetCollisionResponseToAllChannels(ECR_Block);
	
	FLWheel = CreateDefaultSubobject<UStaticMeshComponent>("FLWheel");
	FRWheel = CreateDefaultSubobject<UStaticMeshComponent>("FRWheel");
	BLWheel	= CreateDefaultSubobject<UStaticMeshComponent>("BLWheel");
	BRWheel = CreateDefaultSubobject<UStaticMeshComponent>("BRWheel");
	
	FLWheel->SetupAttachment(CarMesh);
	FRWheel->SetupAttachment(CarMesh);	
	BLWheel->SetupAttachment(CarMesh);
	BRWheel->SetupAttachment(CarMesh);	
	
	FLWheel->SetSimulatePhysics(false);
	FRWheel->SetSimulatePhysics(false);
	BLWheel->SetSimulatePhysics(false);
	BRWheel->SetSimulatePhysics(false);
	
	FLWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FRWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BLWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BRWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	
	FLWheel->SetRelativeLocation(FVector(75.f, -60.f, -20.f));
	FRWheel->SetRelativeLocation(FVector(75.f, 60.f, -20.f));
	BLWheel->SetRelativeLocation(FVector(-75.f, -60.f, -20.f));
	BRWheel->SetRelativeLocation(FVector(-75.f, 60.f, -20.f));
	
	WheelData.Add(EWheelType::FL, FWheelData());
	WheelData.Add(EWheelType::FR, FWheelData());
	WheelData.Add(EWheelType::BL, FWheelData());
	WheelData.Add(EWheelType::BR, FWheelData());
}

// Called when the game starts or when spawned
void ABaseCar::BeginPlay()
{
	Super::BeginPlay();

	CarMesh->SetSimulatePhysics(true);
	
	// set FL wheel data
	FWheelData& FLWheelData = WheelData[EWheelType::FL];	
	FLWheelData.SuspensionLocation = FLWheel->GetRelativeLocation() + CarMesh->GetUpVector() * SuspensionLength/2;
	if (WheelRadiusOverride)
	{
		FLWheelData.WheelRadius = WheelRadiusOverride;
	}
	else
	{
		FLWheelData.WheelRadius = FLWheel->Bounds.BoxExtent.Z * 0.3f;
	}	
	FLWheelData.WheelMesh = FLWheel;
	
	// set FR wheel data
	FWheelData& FRWheelData = WheelData[EWheelType::FR];
	FRWheelData.SuspensionLocation = FRWheel->GetRelativeLocation() + CarMesh->GetUpVector() * SuspensionLength/2;
	
	if (WheelRadiusOverride)
		FRWheelData.WheelRadius = WheelRadiusOverride;
	else
		FRWheelData.WheelRadius = FRWheel->Bounds.BoxExtent.Z * 0.3f;
	
	FRWheelData.WheelMesh = FRWheel;
	
	// set BL wheel data
	FWheelData& BLWheelData = WheelData[EWheelType::BL];
	BLWheelData.SuspensionLocation = BLWheel->GetRelativeLocation() + CarMesh->GetUpVector() * SuspensionLength/2;
	
	if (WheelRadiusOverride)
		BLWheelData.WheelRadius = WheelRadiusOverride;
	else
		BLWheelData.WheelRadius = BLWheel->Bounds.BoxExtent.Z * 0.3f;
	
	BLWheelData.WheelMesh = BLWheel;
	
	// set BR wheel data 
	FWheelData& BRWheelData = WheelData[EWheelType::BR];
	BRWheelData.SuspensionLocation = BRWheel->GetRelativeLocation() + CarMesh->GetUpVector() * SuspensionLength/2;
	
	if (WheelRadiusOverride)
		BRWheelData.WheelRadius = WheelRadiusOverride;
	else
		BRWheelData.WheelRadius = BRWheel->Bounds.BoxExtent.Z * 0.3f;
	
	BRWheelData.WheelMesh = BRWheel;
	
	WheelBase = FLWheel->GetRelativeLocation().X - BLWheel->GetRelativeLocation().X;
	FrontTrackWidth = FRWheel->GetRelativeLocation().Y - FLWheel->GetRelativeLocation().Y;
}

// Called every frame
void ABaseCar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);	
	
	
	// for each wheel apply Steering using relevant wheel data
	for (const auto& Pair : WheelData)
	{
		ApplySteeringAngle(Pair.Key);
	}
	
	
	if (bIsSuspensionActive)
	{
		// for each wheel apply suspension forces using relevant wheel data
		for (const auto& Pair : WheelData)
		{
			ApplySuspensionForce(Pair.Key, DeltaTime);
		}		
		
		// for each wheel get Brake forces using relevant wheel data
		for (const auto& Pair : WheelData)
		{
			GetBrakeForce(Pair.Key);
		}
	
		// for each wheel apply Grip forces using relevant wheel data
		for (const auto& Pair : WheelData)
		{
			GetGripForce(Pair.Key);
		}

		// for each wheel get Acceleration forces using relevant wheel data
		for (const auto& Pair : WheelData)
		{
			GetAccelerationForce(Pair.Key);
		}
	
		for (const auto& Pair : WheelData)
		{
			ApplyWheelForces(Pair.Key);
		}
	}
	else
	{
		// timer for deactivating suspension after jumping
		SuspensionDeactivationTimer -= DeltaTime;
		if (SuspensionDeactivationTimer <= 0)
		{
			SuspensionDeactivationTimer = SuspensionDeactivationTime;
			bIsSuspensionActive = true;
		}
	}
	
	for (const auto& Pair : WheelData)
	{
		ApplyWheelRotation(Pair.Key, DeltaTime);
	}	
}


void ABaseCar::ApplySuspensionForce(EWheelType WheelType, float DeltaTime)
{
	FWheelData* Data = WheelData.Find(WheelType);
	
	FHitResult Hit;
	FVector Start = CarMesh->GetComponentTransform().TransformPosition(Data->SuspensionLocation);
	FVector End = Start - CarMesh->GetUpVector() * (SuspensionLength + Data->WheelRadius);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.bReturnPhysicalMaterial = true;
	
	bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);
	
	

	if (bHit)
	{
		Data->bIsInContact = true;
		Data->SurfaceLocation = Hit.Location;

		UPrimitiveComponent* HitComponent = Hit.GetComponent();

		if (HitComponent)
		{
			AActor* HitActor = HitComponent->GetOwner();

			if (HitActor)
			{
				// Cast to your Lily Pad Blueprint
				ALilyPlatform* LilyPlatform = Cast<ALilyPlatform>(HitActor);

				if (LilyPlatform)
				{
					Data->PlatformVelocity = LilyPlatform->Velocity;					
				}
				else
				{
					Data->PlatformVelocity = FVector::ZeroVector;
				}
			}
		}

		
		

		UPhysicalMaterial* PhysMat = Hit.PhysMaterial.Get();

		if (PhysMat == DirtMaterial)
		{
			Data->FrictionCoefficient = DirtFriction;
			Data->SurfaceType = ESurfaceType::Dirt;
		}
		else if (PhysMat == SandMaterial)
		{
			Data->FrictionCoefficient = SandFriction;
			Data->SurfaceType = ESurfaceType::Sand;
		}
		else if (PhysMat == CarpetMaterial)
		{
			Data->FrictionCoefficient = CarpetFriction;
			Data->SurfaceType = ESurfaceType::Carpet;
		}
		else if (PhysMat == RoadMaterial)
		{
			Data->FrictionCoefficient = RoadFriction;
			Data->SurfaceType = ESurfaceType::Road;
		}
		else if (PhysMat == OilMaterial)
		{
			Data->FrictionCoefficient = OilFriction;
			Data->SurfaceType = ESurfaceType::Oil;
		}
		else if (PhysMat == GrippyMaterial)
		{
			Data->FrictionCoefficient = GrippyFriction;
			Data->SurfaceType = ESurfaceType::GrippySurface;
			
		}
		else
		{
			Data->SurfaceType = ESurfaceType::None;	
			Data->FrictionCoefficient = NoneFriction;
		}

		
		
		float Distance = (Hit.Location - Start).Size();
		
		// Spring Force
		float Compression = SuspensionLength/2 - (Distance - Data->WheelRadius);	
		Data->WheelCompression = Compression;
		
		FVector SpringForce = CarMesh->GetUpVector() * Compression * SuspensionForce; 		
		CarMesh->AddForceAtLocation(SpringForce, Start);
		
	
		
		
		// Damper Force
		FVector DamperForce = (
			(Data->WheelCompression - Data->PreviousWheelCompression)
			/ DeltaTime
			*DamperRate 
			*CarMesh->GetUpVector());	
		
		CarMesh->AddForceAtLocation(DamperForce, Start);
		
		
		
		
		Data->WheelMesh->SetRelativeLocation(
				Data->SuspensionLocation -
				(FVector::UpVector * SuspensionLength/2) +
				(FVector::UpVector * Compression) 				
		);
		
		FVector TotalForce = SpringForce + DamperForce;
		Data->WheelLoad = (FVector::DotProduct(TotalForce, CarMesh->GetUpVector())/ 100);

		Data->PreviousWheelCompression = Compression;
	}

	else
	{
		Data->bIsInContact = false;
		Data->WheelCompression = 0.f;
		Data->PreviousWheelCompression = 0.f;
		
		
		if (Data->WheelLoad >= 0.1f) Data->WheelLoad -= .1f;
		else Data->WheelLoad = 0.f;
		
		Data->WheelMesh->SetRelativeLocation(
				Data->SuspensionLocation -
				(FVector::UpVector * SuspensionLength/2) 				
		);
		
		UpdateTyreSmoke(WheelType, ESurfaceType::None, false);
	}
}

void ABaseCar::GetAccelerationForce(EWheelType Wheel)
{
	// Rear-wheel drive, so it ignores front wheels
	if (Wheel == EWheelType::FL || Wheel == EWheelType::FR)
	{
		return;
	}
	
	FWheelData* Data = WheelData.Find(Wheel);
	
	if (Data->bIsInContact)
	{

		// Get speed at the point of the wheel
		FVector wheelVelocity = CarMesh->GetPhysicsLinearVelocityAtPoint(Data->SurfaceLocation);


		// Get the speed in the forward direction of the wheel
		FVector wheelForward = Data->WheelForwardVector;
		float CurrentSpeed = FVector::DotProduct(wheelVelocity, wheelForward);


		// Rate that reduces engine power by how close the speed is to the max speed
		FVector AccelerationForce;
		if (!bIsInReverse)
		{
			float SpeedRate = CurrentSpeed / MaxSpeed;
			float EngineReductionRate = 1.f - (SpeedRate);
			AccelerationForce = Data->WheelForwardVector * (EngineReductionRate * EnginePower * ThrottleAmount);
			
			SpeedFactor = EngineReductionRate * EnginePower * ThrottleAmount / EnginePower;
		}
		else
		{
			float SpeedRate = -CurrentSpeed / ReverseMaxSpeed;
			float EngineReductionRate = 1.f - (SpeedRate);
			AccelerationForce = -Data->WheelForwardVector * (EngineReductionRate * EnginePower * ThrottleAmount);
			SpeedFactor = EngineReductionRate * EnginePower * ThrottleAmount / EnginePower;

		}
		 	
		if (Data->SurfaceType == ESurfaceType::GrippySurface)
		{
			Data->WantedAccelerationForce = AccelerationForce * BoostedEnginePowerRate;	
		}
		else
		{
			Data->WantedAccelerationForce = AccelerationForce;	
		}
					
	}
	else
	{
		Data->WantedAccelerationForce = FVector::ZeroVector;     
	}

}

void ABaseCar::GetBrakeForce(EWheelType Wheel)
{
	FWheelData* Data = WheelData.Find(Wheel);

	if (Data->bIsInContact)
	{
		// Get speed at the point of the wheel
		FVector wheelVelocity = CarMesh->GetPhysicsLinearVelocityAtPoint(Data->SurfaceLocation);		
		
		// Get the speed in the forward direction of the wheel
		FVector wheelForward = Data->WheelForwardVector;
		float linearVelocity = FVector::DotProduct(wheelVelocity,wheelForward);
		
		// Get the force of brakes
		float LinearBrakeForce = -linearVelocity * BrakeStrength * BrakeAmount;  
		
		// Get the force of the handbrake
		float LinearHandBrakeForce = 0.f;
		if (bISHandbrakeOn && (Wheel == EWheelType::BL || Wheel == EWheelType::BR))
		{
			LinearHandBrakeForce = -linearVelocity * HandbrakeStrength;
		}
		
		// apply the highest force betweeen handbrake and brake 
		float LinearForce;
		float HighestForce = FMath::Max(FMath::Abs(LinearBrakeForce), FMath::Abs(LinearHandBrakeForce));	
		if (HighestForce == FMath::Abs(LinearBrakeForce))
		{
			LinearForce = LinearBrakeForce;
		}
		else
		{
			LinearForce = LinearHandBrakeForce;
		}
		
		// Static holding force when nearly stationary
		if (bISHandbrakeOn && FMath::Abs(linearVelocity) < 5.f)
		{
			FVector Gravity = FVector(0.f, 0.f, GetWorld()->GetGravityZ());

			float GravityAlongWheel = FVector::DotProduct(Gravity, wheelForward);

			float HoldForce = -GravityAlongWheel * CarMesh->GetMass() / 2.f;

			LinearForce += HoldForce;
		}
		
		// Calculate final force to be applied
		FVector wantedWheelBrakeForce = LinearForce * wheelForward;
				
		
		Data->WantedBrakeForce = wantedWheelBrakeForce;	
	}
	else
	{
		Data->WantedBrakeForce = FVector::ZeroVector;
	}
}

void ABaseCar::GetGripForce(EWheelType Wheel)
{
	FWheelData* Data = WheelData.Find(Wheel);

	if (Data->bIsInContact)
	{
		FVector wheelVelocity = CarMesh->GetPhysicsLinearVelocityAtPoint(Data->SurfaceLocation) - Data->PlatformVelocity;	
		
		Data->WheelForwardSpeed = FVector::DotProduct(wheelVelocity,	Data->WheelForwardVector);
		
		FVector WheelUp = CarMesh->GetUpVector();

		FVector WheelRight =
			FVector::CrossProduct(
				WheelUp,
				Data->WheelForwardVector
			).GetSafeNormal();
		float sideVelocity = FVector::DotProduct(wheelVelocity,	WheelRight);
		
		float SideForce = -sideVelocity * Data->WheelLoad * LateralStiffness;
		
		FVector wantedWheelSideForce = SideForce * WheelRight;
		
		Data->WantedSteeringForce = wantedWheelSideForce;		
	}
	else
	{
		Data->WantedSteeringForce = FVector::ZeroVector;
	}
}

void ABaseCar::ApplyWheelForces(EWheelType Wheel)
{
	FWheelData* Data = WheelData.Find(Wheel);

	
	FVector CombinedForce =
	Data->WantedSteeringForce +
	Data->WantedAccelerationForce + 
	Data->WantedBrakeForce;

	float ForceMagnitude = CombinedForce.Size();
	
	FVector Direction = CombinedForce.GetSafeNormal();
	
	float MaxWheelForce = Data->FrictionCoefficient * Data->WheelLoad * GripFactor * 100;
	
	float ClampedWheelForceMagnitude = FMath::Clamp(ForceMagnitude, 0, MaxWheelForce);
	FVector CombinedClampedWheelForce = Direction * ClampedWheelForceMagnitude;

	CarMesh->AddForceAtLocation(CombinedClampedWheelForce, Data->SurfaceLocation);			
	
	
	switch (Data->SurfaceType)
	{
		case ESurfaceType::Road:
		{
			if (ForceMagnitude / MaxWheelForce > TyreSmokeRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
				TyreScreech(Wheel, ForceMagnitude / MaxWheelForce - TyreSmokeRate );
			}
			else
			{
				UpdateTyreSmoke(Wheel,  Data->SurfaceType,false);
				TyreScreech(Wheel, 0);
			}		
			
			break;
		}
		
		case ESurfaceType::Sand:
		{
			TyreScreech(Wheel, 0);

			if (ForceMagnitude / MaxWheelForce > DirtEffectRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
			}
			else
			{
				UpdateTyreSmoke(Wheel,  Data->SurfaceType,false);
			}		
			break;
		}
		
		case ESurfaceType::Dirt:
		{
			TyreScreech(Wheel, 0);

			if (ForceMagnitude / MaxWheelForce > DirtEffectRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
			}
			else
			{
				UpdateTyreSmoke(Wheel,  Data->SurfaceType,false);
			}		
			break;
		}
		
		case ESurfaceType::Carpet:
		{
			break;
		}
		
		case ESurfaceType::Oil:
		{
			TyreScreech(Wheel, 0);

			if (ForceMagnitude / MaxWheelForce > OilEffectRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
			}
			else
			{
				UpdateTyreSmoke(Wheel,  Data->SurfaceType,false);
			}		
			
			break;	
		}


		case ESurfaceType::None:
		{
			if (ForceMagnitude / MaxWheelForce > TyreSmokeRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
				TyreScreech(Wheel, ForceMagnitude / MaxWheelForce - TyreSmokeRate );

			}
			else
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, false);
				TyreScreech(Wheel, 0);

			}

			break;
		}

		case ESurfaceType::GrippySurface:
		{
			if (ForceMagnitude / MaxWheelForce > TyreSmokeRate)
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, true);
				TyreScreech(Wheel, ForceMagnitude / MaxWheelForce - TyreSmokeRate );

			}
			else
			{
				UpdateTyreSmoke(Wheel, Data->SurfaceType, false);
				TyreScreech(Wheel, 0);

			}

			break;
		}
	}

}

void ABaseCar::ApplySteeringAngle(EWheelType Wheel)
{
	FWheelData* Data = WheelData.Find(Wheel);

	if (Wheel == EWheelType::BL || Wheel == EWheelType::BR)
	{
		Data->WheelForwardVector = CarMesh->GetForwardVector();
		return;
	}
	
	float TargetSteeringAngle = FMath::DegreesToRadians(SteerAmount * MaxSteeringAngle);
	bool bIsWheelInner; 
	
	// Find the inner and outer wheels for steering
	if ((Wheel == EWheelType::FL && TargetSteeringAngle < 0)|| Wheel == EWheelType::FR && TargetSteeringAngle > 0)
	{
		bIsWheelInner = true;
	}
	else
	{
		bIsWheelInner = false;
	}
	
	float SinAngle = FMath::Sin(TargetSteeringAngle);
	float CosAngle = FMath::Cos(TargetSteeringAngle);

	float Top = 2.0f * WheelBase * SinAngle;
	
	float Bottom;
	if (bIsWheelInner)
	{
		Bottom =
			2.0f * WheelBase * CosAngle -
			FrontTrackWidth * SinAngle;
	}
	else
	{
		Bottom =
			2.0f * WheelBase * CosAngle +
			FrontTrackWidth * SinAngle;
	}
	
	Data->SteerAngle = FMath::RadiansToDegrees(FMath::Atan2(Top, Bottom));
	
	Data->WheelForwardVector =
		CarMesh->GetForwardVector().RotateAngleAxis(
			Data->SteerAngle,
			CarMesh->GetUpVector()
		);
	
}

void ABaseCar::ApplyWheelRotation(EWheelType Wheel, float DeltaTime)
{
	FWheelData* Data = WheelData.Find(Wheel);

	
	if (Wheel == EWheelType::FL || Wheel == EWheelType::FR)
	{
		
		float AngularVelocity = Data->WheelForwardSpeed / Data->WheelRadius;
		float ChangeInDegrees =  FMath::RadiansToDegrees(AngularVelocity) * DeltaTime;
		
		Data->WheelRotation -= ChangeInDegrees;
		if (Data->WheelRotation > 360.f) Data->WheelRotation -= 360.f; // Keeps value within 0 -360
		if (Data->WheelRotation < 0.f) Data->WheelRotation += 360.f; // Keeps value within 0 -360
		
		Data->WheelMesh->SetRelativeRotation(FRotator(Data->WheelRotation, Data->SteerAngle, 0));
	}
	else
	{
		float NormalAngularVelocity = Data->WheelForwardSpeed / Data->WheelRadius;
		float EngineAddedVelocity = 0.f;
		
		if (Data->WantedAccelerationForce.Size() > Data->MaxTotalWheelForce)
		{
			float Slippage = Data->WantedAccelerationForce.Size() - Data->MaxTotalWheelForce;
			
			float WheelSpinFactor = 0.00005f;
			EngineAddedVelocity = Slippage * WheelSpinFactor;	
		}
		
		float AngularVelocity = NormalAngularVelocity + EngineAddedVelocity;		
		float ChangeInDegrees =  FMath::RadiansToDegrees(AngularVelocity) * DeltaTime;		
		
		if (bISHandbrakeOn)
		{
			ChangeInDegrees = 0.f;
		}
		
		Data->WheelRotation -= ChangeInDegrees;
		if (Data->WheelRotation > 360.f) Data->WheelRotation -= 360.f; // Keeps value within 0 -360
		if (Data->WheelRotation < 0.f) Data->WheelRotation += 360.f; // Keeps value within 0 -360		
		
		Data->WheelMesh->SetRelativeRotation(FRotator(Data->WheelRotation, 0, 0));
	}
}

void ABaseCar::SetEngineBoosted()
{
	EnginePower *= BoostedEnginePowerRate;
}

void ABaseCar::SetEngineSlowed()
{
	EnginePower *= SlowedEnginePower;
}

void ABaseCar::ResetEngine()
{
	EnginePower = StandardEnginePower;
	MaxSpeed = StandardMaxSpeed;
}


void ABaseCar::Accelerate(float Throttle)
{
	FVector Velocity = CarMesh->GetPhysicsLinearVelocity();
	float CurrentSpeed = Velocity.Size();
	
	if (!bIsInReverse)
	{
		ThrottleAmount = Throttle;
	}
	else
	{
		BrakeAmount = Throttle;
		if (CurrentSpeed < MinSpeedForReverse)
		{
			bIsInReverse = false;
			ThrottleAmount = 0.f;
			BrakeAmount = 0.f;
		}
	}
	
}

void ABaseCar::Brake(float BrakeInput)
{
	FVector Velocity = CarMesh->GetPhysicsLinearVelocity();
	float CurrentSpeed = Velocity.Size();
	
	if (!bIsInReverse)
	{
		BrakeAmount = BrakeInput;
		if (CurrentSpeed < MinSpeedForReverse)
		{
			bIsInReverse = true;
			BrakeAmount = 0.f;
			ThrottleAmount = 0.f;
		}
	}
	else
	{
		ThrottleAmount = BrakeInput;
	}
	
}

void ABaseCar::Steer(float SteerInput)
{ 
	SteerAmount = SteerInput;
}

void ABaseCar::ToggleHandbrake(bool HandbrakeState)
{
	bISHandbrakeOn = HandbrakeState;
}

void ABaseCar::Jump()
{
	// Get how many wheels are touching the ground
	int WheelsInContact = 0;
	for (const auto& Pair : WheelData)
	{
		if (Pair.Value.bIsInContact == true)
		{
			WheelsInContact++;
		}
	}
	
	// if enough wheels are touching ground, perform jump
	if (WheelsInContact >= MinContactedWheelsForJump)
	{
		FVector UpImpulse = FVector::UpVector * JumpStrength;
		CarMesh->AddImpulse(UpImpulse);
		CarMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		//CarMesh->SetRelativeRotation(FRotator(0, CarMesh->GetRelativeRotation().Yaw, 0));
		bIsSuspensionActive = false;
	}

}



