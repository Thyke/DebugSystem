
#pragma once

#include "CoreMinimal.h"
#include "DebugTypes.generated.h"

/**
 * Debug arrow direction enum
 * Actor'dan çizilecek arrow'un yönünü belirler
 */
UENUM(BlueprintType)
enum class EDebugArrowDirection : uint8
{
	Forward      UMETA(DisplayName = "Forward (X+)"),
	Backward     UMETA(DisplayName = "Backward (X-)"),
	Right        UMETA(DisplayName = "Right (Y+)"),
	Left         UMETA(DisplayName = "Left (Y-)"),
	Up           UMETA(DisplayName = "Up (Z+)"),
	Down         UMETA(DisplayName = "Down (Z-)")
};

/**
 * Debug message struct - history tracking için
 * Timestamp, category ve message content içerir
 */
USTRUCT(BlueprintType)
struct FDebugMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Debug")
	FString Message;

	UPROPERTY(BlueprintReadOnly, Category = "Debug")
	FString Category;

	UPROPERTY(BlueprintReadOnly, Category = "Debug")
	FDateTime Timestamp;

	UPROPERTY(BlueprintReadOnly, Category = "Debug")
	FLinearColor Color;

	FDebugMessage()
		: Message(TEXT(""))
		, Category(TEXT("Default"))
		, Timestamp(FDateTime::Now())
		, Color(FLinearColor::White)
	{}

	FDebugMessage(const FString& InMessage, const FString& InCategory, const FLinearColor& InColor)
		: Message(InMessage)
		, Category(InCategory)
		, Timestamp(FDateTime::Now())
		, Color(InColor)
	{}
};