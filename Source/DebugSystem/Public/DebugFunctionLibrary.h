// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DebugTypes.h"
#include "DebugMessageHistory.h"
#include "DebugFunctionLibrary.generated.h"

/**
 * Debug Function Library
 * 
 * Performance Considerations:
 * - Tüm debug fonksiyonlar shipping build'de compile edilmez (#if !UE_BUILD_SHIPPING)
 * - Screen message rendering minimal overhead (~0.01ms per message)
 * - File I/O async değil - dikkatli kullan (disk bottleneck)
 * - Component hierarchy traversal recursive - derin hierarchy'lerde dikkat
 * 
 * Thread Safety:
 * - Message history thread-safe (FCriticalSection)
 * - File yazma operasyonları main thread'de çalışmalı
 * - Draw debug fonksiyonlar game thread'de çalışır
 * 
 * Memory Management:
 * - Message history ring buffer (50 entry fixed size)
 * - File logging append-only (manual cleanup gerekli)
 * - Debug draw primitives engine tarafından manage edilir
 */
UCLASS()
class DEBUGSYSTEM_API UDebugFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:

	// ==================== LOGGING FUNCTIONS ====================

	/**
	 * Category-tagged debug message print
	 * 
	 * Performance: ~0.01ms overhead per call
	 * Shipping build'de otomatik disable
	 * 
	 * @param Message - Debug message
	 * @param Category - Message category (filtering için)
	 * @param Color - Screen display color
	 * @param bPrintToScreen - Screen'de göster
	 * @param bPrintToLog - Output log'a yaz
	 * @param Duration - Screen display duration
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly, AdvancedDisplay = "Duration"))
	static void PrintDebug(
		const FString& Message,
		const FString& Category = TEXT("Default"),
		FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f),  // White
		bool bPrintToScreen = true,
		bool bPrintToLog = true,
		float Duration = 2.0f
	);

	/**
	 * Otomatik category tagging - calling object name kullanır
	 * 
	 * @param CallingObject - Category name için kullanılacak object (self ref)
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly, DefaultToSelf = "CallingObject", AdvancedDisplay = "Duration"))
	static void PrintDebugAutoCategory(
		UObject* CallingObject,
		const FString& Message,
		FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f),  // White
		bool bPrintToScreen = true,
		bool bPrintToLog = true,
		float Duration = 2.0f
	);

	/**
	 * Actor information debug print
	 * Actor name ve location'ı screen'e yazdırır
	 * 
	 * @param Actor - Target actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly, AdvancedDisplay = "Color,Duration"))
	static void PrintActorInfo(
		AActor* Actor,
		FLinearColor Color = FLinearColor(0.0f, 1.0f, 1.0f, 1.0f),  // Cyan
		float Duration = 2.0f
	);

	// ==================== VISUAL DEBUG FUNCTIONS ====================

	/**
	 * Actor location'da floating text çizer
	 * 
	 * Performance: ~0.02ms per call
	 * Batched draw kullanır - multiple call'lar efficient
	 * 
	 * @param Actor - Target actor
	 * @param Text - Display text
	 * @param Offset - Actor location'dan offset
	 * @param Scale - Text scale
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "Color,Duration,Scale"))
	static void DrawDebugTextAtActor(
		const UObject* WorldContextObject,
		AActor* Actor,
		const FString& Text,
		FVector Offset = FVector(0.0f, 0.0f, 100.0f),
		FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f),  // White
		float Duration = 2.0f,
		float Scale = 1.0f
	);

	/**
	 * Simple capsule çizimi
	 * Character collision visualization için ideal
	 * 
	 * @param Location - Capsule center
	 * @param Radius - Capsule radius
	 * @param HalfHeight - Capsule half height
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "Rotation,Color,Duration,Thickness"))
	static void DrawDebugCapsuleSimple(
		const UObject* WorldContextObject,
		FVector Location,
		float Radius,
		float HalfHeight,
		FRotator Rotation = FRotator::ZeroRotator,
		FLinearColor Color = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f),  // Green
		float Duration = 2.0f,
		float Thickness = 2.0f
	);

	/**
	 * Actor'dan directional arrow çizer
	 * Forward/Backward/Up/Down/Left/Right support
	 * 
	 * @param Actor - Source actor
	 * @param Direction - Arrow direction enum
	 * @param Length - Arrow length
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "Color,Duration,Thickness"))
	static void DrawDebugArrowFromActor(
		const UObject* WorldContextObject,
		AActor* Actor,
		EDebugArrowDirection Direction,
		float Length = 200.0f,
		FLinearColor Color = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f),  // Red
		float Duration = 2.0f,
		float Thickness = 3.0f
	);

	/**
	 * Path visualization - array of points'i line'larla bağlar
	 * AI pathfinding, spline paths için kullanışlı
	 * 
	 * Performance: O(n) - path point count'a linear
	 * Çok uzun path'ler için frame drop riski
	 * 
	 * @param PathPoints - Path locations array
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AutoCreateRefTerm = "PathPoints", AdvancedDisplay = "Color,Duration,Thickness,bDrawArrows"))
	static void DrawDebugPath(
		const UObject* WorldContextObject,
		const TArray<FVector>& PathPoints,
		FLinearColor Color = FLinearColor(1.0f, 1.0f, 0.0f, 1.0f),  // Yellow
		float Duration = 2.0f,
		float Thickness = 3.0f,
		bool bDrawArrows = true
	);

	/**
	 * Sphere array çizimi
	 * Multiple spawn points, patrol points için ideal
	 * 
	 * @param Locations - Sphere center locations
	 * @param Radius - Sphere radius
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AutoCreateRefTerm = "Locations", AdvancedDisplay = "Radius,Color,Duration"))
	static void DrawDebugSphereArray(
		const UObject* WorldContextObject,
		const TArray<FVector>& Locations,
		float Radius = 25.0f,
		FLinearColor Color = FLinearColor(0.0f, 0.0f, 1.0f, 1.0f),  // Blue
		float Duration = 2.0f
	);

	/**
	 * Actor bounds highlight
	 * Actor'un collision bounds'unu box olarak çizer
	 * 
	 * @param Actor - Target actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "Color,Duration,Thickness"))
	static void HighlightActorOnce(
		const UObject* WorldContextObject,
		AActor* Actor,
		FLinearColor Color = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f),  // Green
		float Duration = 2.0f,
		float Thickness = 3.0f
	);

	// ==================== TRACE DEBUG ====================

	/**
	 * Trace result debug visualization
	 * Hit/miss durumunu screen'e yazdırır ve impact point çizer
	 * 
	 * @param HitResult - Trace hit result
	 * @param bDidHit - Trace successful oldu mu
	 * @param TraceStart - Trace başlangıç
	 * @param TraceEnd - Trace bitiş
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly, AdvancedDisplay = "Duration"))
	static void DebugTraceResult(
		const UObject* WorldContextObject,
		const FHitResult& HitResult,
		bool bDidHit,
		FVector TraceStart,
		FVector TraceEnd,
		float Duration = 2.0f
	);

	// ==================== UTILITY FUNCTIONS ====================

	/**
	 * Component hierarchy log
	 * Actor'un tüm component tree'sini recursive olarak log'lar
	 * 
	 * Performance Warning: Derin hierarchy'lerde expensive
	 * Runtime'da sık kullanma - debugging tool olarak kullan
	 * 
	 * @param Actor - Target actor
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly))
	static void LogActorComponentHierarchy(
		AActor* Actor,
		bool bPrintToScreen = true
	);

	/**
	 * Console command execution
	 * Runtime'da console command çalıştırır ve log'lar
	 * 
	 * Security Note: User input'la kullanma - command injection riski
	 * 
	 * @param Command - Console command string
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly))
	static void RunDebugConsoleCommand(
		const UObject* WorldContextObject,
		const FString& Command
	);

	/**
	 * File logging
	 * Debug message'ı timestamp ile file'a append eder
	 * 
	 * Performance Warning: Disk I/O - async değil!
	 * Frequent logging frame drop yapabilir
	 * 
	 * Location: [Project]/Saved/[FolderName]/[FileName].txt
	 * 
	 * @param Message - Log message
	 * @param FolderName - Saved içinde folder name
	 * @param FileName - Log file name (extension otomatik .txt)
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly))
	static void LogDebugToFile(
		const FString& Message,
		const FString& FolderName = TEXT("Logs"),
		const FString& FileName = TEXT("DebugLog")
	);

	// ==================== HISTORY & CATEGORY MANAGEMENT ====================

	/**
	 * Recent debug messages getter
	 * Runtime history'den son 50 message'ı döner
	 * 
	 * Performance: Array copy overhead - cache result
	 * 
	 * @return Recent debug messages
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly))
	static TArray<FDebugMessage> GetRecentDebugMessages();

	/**
	 * Tüm debug visuals'ı temizler
	 * Persistent debug lines/shapes flush eder
	 * 
	 * @param WorldContextObject - World context
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (WorldContext = "WorldContextObject", DevelopmentOnly))
	static void ClearAllDebugLines(
		const UObject* WorldContextObject
	);

	/**
	 * Category enable/disable
	 * Runtime'da category filtering için
	 * 
	 * @param Category - Category name
	 * @param bEnabled - Enable state
	 */
	UFUNCTION(BlueprintCallable, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly))
	static void SetDebugCategoryEnabled(
		const FString& Category,
		bool bEnabled
	);

	/**
	 * Category enabled check
	 * 
	 * @param Category - Category name
	 * @return True if enabled
	 */
	UFUNCTION(BlueprintPure, Category = "Debug|Advanced", 
		meta = (DevelopmentOnly))
	static bool IsDebugCategoryEnabled(
		const FString& Category
	);

private:

	// ==================== INTERNAL HELPERS ====================

	/**
	 * Component hierarchy recursive traversal
	 * 
	 * @param Component - Current component
	 * @param Depth - Recursion depth (indentation)
	 * @param OutLog - Output log string
	 */
	static void LogComponentHierarchyRecursive(
		USceneComponent* Component,
		int32 Depth,
		FString& OutLog
	);

	/**
	 * Direction enum'dan vector dönüşüm
	 * 
	 * @param Actor - Reference actor (for local space)
	 * @param Direction - Direction enum
	 * @return World space direction vector
	 */
	static FVector GetDirectionVector(AActor* Actor, EDebugArrowDirection Direction);
};