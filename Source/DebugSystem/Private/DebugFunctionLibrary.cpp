// Fill out your copyright notice in the Description page of Project Settings.


#include "DebugFunctionLibrary.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DebugFunctionLibrary)

// Shipping build'de tüm debug fonksiyonlar compile edilmez
#if !UE_BUILD_SHIPPING

// ==================== LOGGING FUNCTIONS ====================

void UDebugFunctionLibrary::PrintDebug(
	const FString& Message,
	const FString& Category,
	FLinearColor Color,
	bool bPrintToScreen,
	bool bPrintToLog,
	float Duration)
{
	// Category check
	if (!IsDebugCategoryEnabled(Category))
	{
		return;
	}

	// Screen print
	if (bPrintToScreen && GEngine)
	{
		const FString FormattedMessage = FString::Printf(TEXT("[%s] %s"), *Category, *Message);
		GEngine->AddOnScreenDebugMessage(-1, Duration, Color.ToFColor(true), FormattedMessage);
	}

	// Log print
	if (bPrintToLog)
	{
		UE_LOG(LogTemp, Log, TEXT("[%s] %s"), *Category, *Message);
	}

	// History'e ekle
	UDebugMessageHistory::Get()->AddMessage(Message, Category, Color);
}

void UDebugFunctionLibrary::PrintDebugAutoCategory(
	UObject* CallingObject,
	const FString& Message,
	FLinearColor Color,
	bool bPrintToScreen,
	bool bPrintToLog,
	float Duration)
{
	if (!CallingObject)
	{
		// ✅ FIX: Red literal
		PrintDebug(Message, TEXT("Unknown"), FLinearColor(1.0f, 0.0f, 0.0f, 1.0f), bPrintToScreen, bPrintToLog, Duration);
		return;
	}

	// Auto category = object name
	const FString Category = CallingObject->GetName();
	PrintDebug(Message, Category, Color, bPrintToScreen, bPrintToLog, Duration);
}

void UDebugFunctionLibrary::PrintActorInfo(
	AActor* Actor,
	FLinearColor Color,
	float Duration)
{
	if (!Actor)
	{
		// ✅ FIX: Red literal
		PrintDebug(TEXT("PrintActorInfo: Invalid Actor"), TEXT("Error"), FLinearColor(1.0f, 0.0f, 0.0f, 1.0f), true, true, Duration);
		return;
	}

	const FVector Location = Actor->GetActorLocation();
	const FString Message = FString::Printf(
		TEXT("Actor: %s | Location: (X=%.2f, Y=%.2f, Z=%.2f)"),
		*Actor->GetName(),
		Location.X,
		Location.Y,
		Location.Z
	);

	PrintDebug(Message, TEXT("ActorInfo"), Color, true, true, Duration);
}

// ==================== VISUAL DEBUG FUNCTIONS ====================

void UDebugFunctionLibrary::DrawDebugTextAtActor(
	const UObject* WorldContextObject,
	AActor* Actor,
	const FString& Text,
	FVector Offset,
	FLinearColor Color,
	float Duration,
	float Scale)
{
	if (!Actor || !WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	const FVector Location = Actor->GetActorLocation() + Offset;
	
	DrawDebugString(
		World,
		Location,
		Text,
		nullptr,
		Color.ToFColor(true),
		Duration,
		true,
		Scale
	);
}

void UDebugFunctionLibrary::DrawDebugCapsuleSimple(
	const UObject* WorldContextObject,
	FVector Location,
	float Radius,
	float HalfHeight,
	FRotator Rotation,
	FLinearColor Color,
	float Duration,
	float Thickness)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	DrawDebugCapsule(
		World,
		Location,
		HalfHeight,
		Radius,
		Rotation.Quaternion(),
		Color.ToFColor(true),
		false,
		Duration,
		0,
		Thickness
	);
}

void UDebugFunctionLibrary::DrawDebugArrowFromActor(
	const UObject* WorldContextObject,
	AActor* Actor,
	EDebugArrowDirection Direction,
	float Length,
	FLinearColor Color,
	float Duration,
	float Thickness)
{
	if (!Actor || !WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	const FVector Start = Actor->GetActorLocation();
	const FVector DirectionVector = GetDirectionVector(Actor, Direction);
	const FVector End = Start + DirectionVector * Length;

	DrawDebugDirectionalArrow(
		World,
		Start,
		End,
		50.0f, // Arrow size
		Color.ToFColor(true),
		false,
		Duration,
		0,
		Thickness
	);
}

void UDebugFunctionLibrary::DrawDebugPath(
	const UObject* WorldContextObject,
	const TArray<FVector>& PathPoints,
	FLinearColor Color,
	float Duration,
	float Thickness,
	bool bDrawArrows)
{
	if (!WorldContextObject || PathPoints.Num() < 2)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	// Draw lines between points
	for (int32 i = 0; i < PathPoints.Num() - 1; ++i)
	{
		const FVector& Start = PathPoints[i];
		const FVector& End = PathPoints[i + 1];

		if (bDrawArrows)
		{
			DrawDebugDirectionalArrow(
				World,
				Start,
				End,
				30.0f,
				Color.ToFColor(true),
				false,
				Duration,
				0,
				Thickness
			);
		}
		else
		{
			DrawDebugLine(
				World,
				Start,
				End,
				Color.ToFColor(true),
				false,
				Duration,
				0,
				Thickness
			);
		}

		// Draw sphere at each point
		DrawDebugSphere(
			World,
			Start,
			10.0f,
			8,
			Color.ToFColor(true),
			false,
			Duration
		);
	}

	// Draw last point sphere
	if (PathPoints.Num() > 0)
	{
		DrawDebugSphere(
			World,
			PathPoints.Last(),
			10.0f,
			8,
			Color.ToFColor(true),
			false,
			Duration
		);
	}
}

void UDebugFunctionLibrary::DrawDebugSphereArray(
	const UObject* WorldContextObject,
	const TArray<FVector>& Locations,
	float Radius,
	FLinearColor Color,
	float Duration)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	for (const FVector& Location : Locations)
	{
		DrawDebugSphere(
			World,
			Location,
			Radius,
			12,
			Color.ToFColor(true),
			false,
			Duration
		);
	}
}

void UDebugFunctionLibrary::HighlightActorOnce(
	const UObject* WorldContextObject,
	AActor* Actor,
	FLinearColor Color,
	float Duration,
	float Thickness)
{
	if (!Actor || !WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	// Actor bounds
	FVector Origin, BoxExtent;
	Actor->GetActorBounds(false, Origin, BoxExtent);

	DrawDebugBox(
		World,
		Origin,
		BoxExtent,
		Actor->GetActorQuat(),
		Color.ToFColor(true),
		false,
		Duration,
		0,
		Thickness
	);
}

// ==================== TRACE DEBUG ====================

void UDebugFunctionLibrary::DebugTraceResult(
	const UObject* WorldContextObject,
	const FHitResult& HitResult,
	bool bDidHit,
	FVector TraceStart,
	FVector TraceEnd,
	float Duration)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	if (bDidHit)
	{
		// Hit success - green line + impact point
		DrawDebugLine(World, TraceStart, HitResult.ImpactPoint, FColor::Green, false, Duration, 0, 2.0f);
		DrawDebugPoint(World, HitResult.ImpactPoint, 15.0f, FColor::Yellow, false, Duration);
		DrawDebugLine(World, HitResult.ImpactPoint, HitResult.ImpactPoint + HitResult.ImpactNormal * 50.0f,
			FColor::Blue, false, Duration, 0, 3.0f);

		// Log hit info
		const FString Message = FString::Printf(
			TEXT("Trace Hit: %s | Distance: %.2f"),
			*HitResult.GetActor()->GetName(),
			HitResult.Distance
		);
		// ✅ FIX: Green literal
		PrintDebug(Message, TEXT("Trace"), FLinearColor(0.0f, 1.0f, 0.0f, 1.0f), true, true, Duration);
	}
	else
	{
		// Miss - red line
		DrawDebugLine(World, TraceStart, TraceEnd, FColor::Red, false, Duration, 0, 1.0f);
		// ✅ FIX: Red literal
		PrintDebug(TEXT("Trace Miss"), TEXT("Trace"), FLinearColor(1.0f, 0.0f, 0.0f, 1.0f), true, true, Duration);
	}
}

// ==================== UTILITY FUNCTIONS ====================

void UDebugFunctionLibrary::LogActorComponentHierarchy(
	AActor* Actor,
	bool bPrintToScreen)
{
	if (!Actor)
	{
		// ✅ FIX: Red literal
		PrintDebug(TEXT("LogActorComponentHierarchy: Invalid Actor"), TEXT("Error"), FLinearColor(1.0f, 0.0f, 0.0f, 1.0f), true, true, 2.0f);
		return;
	}

	FString LogOutput = FString::Printf(TEXT("\n=== Component Hierarchy: %s ===\n"), *Actor->GetName());

	// Root component'ten başla
	USceneComponent* RootComponent = Actor->GetRootComponent();
	if (RootComponent)
	{
		LogComponentHierarchyRecursive(RootComponent, 0, LogOutput);
	}
	else
	{
		LogOutput += TEXT("  No Root Component\n");
	}

	LogOutput += TEXT("=================================\n");

	// Print
	UE_LOG(LogTemp, Log, TEXT("%s"), *LogOutput);
	
	if (bPrintToScreen && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Cyan, LogOutput);
	}

	// ✅ FIX: Cyan literal
	UDebugMessageHistory::Get()->AddMessage(LogOutput, TEXT("ComponentHierarchy"), FLinearColor(0.0f, 1.0f, 1.0f, 1.0f));
}

void UDebugFunctionLibrary::RunDebugConsoleCommand(
	const UObject* WorldContextObject,
	const FString& Command)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	// Execute console command
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PC->ConsoleCommand(Command, true);
		
		const FString Message = FString::Printf(TEXT("Executed Console Command: %s"), *Command);
		// ✅ FIX: Yellow literal
		PrintDebug(Message, TEXT("Console"), FLinearColor(1.0f, 1.0f, 0.0f, 1.0f), true, true, 3.0f);
	}
}

void UDebugFunctionLibrary::LogDebugToFile(
	const FString& Message,
	const FString& FolderName,
	const FString& FileName)
{
	// File path: [Project]/Saved/[FolderName]/[FileName].txt
	const FString Directory = FPaths::ProjectSavedDir() / FolderName;
	const FString FilePath = Directory / (FileName + TEXT(".txt"));

	// Directory oluştur
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.DirectoryExists(*Directory))
	{
		PlatformFile.CreateDirectoryTree(*Directory);
	}

	// Timestamp
	const FDateTime Now = FDateTime::Now();
	const FString Timestamp = Now.ToString(TEXT("%Y-%m-%d %H:%M:%S"));
	const FString LogEntry = FString::Printf(TEXT("[%s] %s\n"), *Timestamp, *Message);

	// Append to file
	// Performance Warning: Disk I/O blocking operation!
	if (FFileHelper::SaveStringToFile(LogEntry, *FilePath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append))
	{
		UE_LOG(LogTemp, Log, TEXT("Debug log written to: %s"), *FilePath);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to write debug log to: %s"), *FilePath);
	}
}

// ==================== HISTORY & CATEGORY MANAGEMENT ====================

TArray<FDebugMessage> UDebugFunctionLibrary::GetRecentDebugMessages()
{
	return UDebugMessageHistory::Get()->GetRecentMessages();
}

void UDebugFunctionLibrary::ClearAllDebugLines(
	const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return;
	}

	// Flush all persistent debug shapes
	FlushPersistentDebugLines(World);
	
	// ✅ FIX: Green literal
	PrintDebug(TEXT("All debug lines cleared"), TEXT("Debug"), FLinearColor(0.0f, 1.0f, 0.0f, 1.0f), true, true, 2.0f);
}

void UDebugFunctionLibrary::SetDebugCategoryEnabled(
	const FString& Category,
	bool bEnabled)
{
	UDebugMessageHistory::Get()->SetCategoryEnabled(Category, bEnabled);

	const FString Message = FString::Printf(
		TEXT("Category '%s' %s"),
		*Category,
		bEnabled ? TEXT("Enabled") : TEXT("Disabled")
	);
	// ✅ FIX: Yellow literal
	PrintDebug(Message, TEXT("CategoryManagement"), FLinearColor(1.0f, 1.0f, 0.0f, 1.0f), true, true, 2.0f);
}

bool UDebugFunctionLibrary::IsDebugCategoryEnabled(
	const FString& Category)
{
	return UDebugMessageHistory::Get()->IsCategoryEnabled(Category);
}

// ==================== INTERNAL HELPERS ====================

void UDebugFunctionLibrary::LogComponentHierarchyRecursive(
	USceneComponent* Component,
	int32 Depth,
	FString& OutLog)
{
	if (!Component)
	{
		return;
	}

	// Indentation
	FString Indent;
	for (int32 i = 0; i < Depth; ++i)
	{
		Indent += TEXT("  ");
	}

	// Component info
	const FString ComponentInfo = FString::Printf(
		TEXT("%s|- %s (%s)\n"),
		*Indent,
		*Component->GetName(),
		*Component->GetClass()->GetName()
	);
	OutLog += ComponentInfo;

	// Recursive children
	TArray<USceneComponent*> Children;
	Component->GetChildrenComponents(false, Children);

	for (USceneComponent* Child : Children)
	{
		LogComponentHierarchyRecursive(Child, Depth + 1, OutLog);
	}
}

FVector UDebugFunctionLibrary::GetDirectionVector(AActor* Actor, EDebugArrowDirection Direction)
{
	if (!Actor)
	{
		return FVector::ForwardVector;
	}

	switch (Direction)
	{
	case EDebugArrowDirection::Forward:
		return Actor->GetActorForwardVector();
	case EDebugArrowDirection::Backward:
		return -Actor->GetActorForwardVector();
	case EDebugArrowDirection::Right:
		return Actor->GetActorRightVector();
	case EDebugArrowDirection::Left:
		return -Actor->GetActorRightVector();
	case EDebugArrowDirection::Up:
		return Actor->GetActorUpVector();
	case EDebugArrowDirection::Down:
		return -Actor->GetActorUpVector();
	default:
		return FVector::ForwardVector;
	}
}

#else // UE_BUILD_SHIPPING

// Shipping build'de tüm fonksiyonlar boş implementation
// Link error'ları önlemek için stub functions

void UDebugFunctionLibrary::PrintDebug(const FString&, const FString&, FLinearColor, bool, bool, float) {}
void UDebugFunctionLibrary::PrintDebugAutoCategory(UObject*, const FString&, FLinearColor, bool, bool, float) {}
void UDebugFunctionLibrary::PrintActorInfo(AActor*, FLinearColor, float) {}
void UDebugFunctionLibrary::DrawDebugTextAtActor(const UObject*, AActor*, const FString&, FVector, FLinearColor, float, float) {}
void UDebugFunctionLibrary::DrawDebugCapsuleSimple(const UObject*, FVector, float, float, FRotator, FLinearColor, float, float) {}
void UDebugFunctionLibrary::DrawDebugArrowFromActor(const UObject*, AActor*, EDebugArrowDirection, float, FLinearColor, float, float) {}
void UDebugFunctionLibrary::DrawDebugPath(const UObject*, const TArray<FVector>&, FLinearColor, float, float, bool) {}
void UDebugFunctionLibrary::DrawDebugSphereArray(const UObject*, const TArray<FVector>&, float, FLinearColor, float) {}
void UDebugFunctionLibrary::HighlightActorOnce(const UObject*, AActor*, FLinearColor, float, float) {}
void UDebugFunctionLibrary::DebugTraceResult(const UObject*, const FHitResult&, bool, FVector, FVector, float) {}
void UDebugFunctionLibrary::LogActorComponentHierarchy(AActor*, bool) {}
void UDebugFunctionLibrary::RunDebugConsoleCommand(const UObject*, const FString&) {}
void UDebugFunctionLibrary::LogDebugToFile(const FString&, const FString&, const FString&) {}
TArray<FDebugMessage> UDebugFunctionLibrary::GetRecentDebugMessages() { return TArray<FDebugMessage>(); }
void UDebugFunctionLibrary::ClearAllDebugLines(const UObject*) {}
void UDebugFunctionLibrary::SetDebugCategoryEnabled(const FString&, bool) {}
bool UDebugFunctionLibrary::IsDebugCategoryEnabled(const FString&) { return false; }
void UDebugFunctionLibrary::LogComponentHierarchyRecursive(USceneComponent*, int32, FString&) {}
FVector UDebugFunctionLibrary::GetDirectionVector(AActor*, EDebugArrowDirection) { return FVector::ForwardVector; }

#endif // !UE_BUILD_SHIPPING