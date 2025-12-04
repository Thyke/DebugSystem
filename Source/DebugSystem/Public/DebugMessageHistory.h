// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DebugTypes.h"
#include "DebugMessageHistory.generated.h"

/**
 * Debug Message History Singleton
 * 
 * Thread Safety: FCriticalSection ile protected
 * Memory Management: Ring buffer (50 message circular array)
 * Performance: O(1) insertion, O(n) retrieval
 * 
 * Shipping build'de compile edilmez - debug-only
 */
UCLASS()
class DEBUGSYSTEM_API UDebugMessageHistory : public UObject
{
	GENERATED_BODY()
public:
	
	/**
	 * Singleton instance getter
	 * Lazy initialization - ilk çağrıda oluşturulur
	 */
	static UDebugMessageHistory* Get();

	/**
	 * Message history'e yeni entry ekler
	 * Thread-safe: Critical section ile korunmuş
	 * 
	 * @param Message - Debug message
	 * @param Category - Message category
	 * @param Color - Display color
	 */
	void AddMessage(const FString& Message, const FString& Category, const FLinearColor& Color);

	/**
	 * Tüm message history'yi döner
	 * Performance: Array kopyalama overhead var - dikkatli kullan
	 * 
	 * @return Recent messages (max 50)
	 */
	TArray<FDebugMessage> GetRecentMessages() const;

	/**
	 * History'yi temizler
	 */
	void ClearHistory();

	/**
	 * Category enable/disable
	 * Runtime'da category filtering için kullanılır
	 * 
	 * @param Category - Category name
	 * @param bEnabled - Enable state
	 */
	void SetCategoryEnabled(const FString& Category, bool bEnabled);

	/**
	 * Category enabled state check
	 * 
	 * @param Category - Category name
	 * @return True if category enabled
	 */
	bool IsCategoryEnabled(const FString& Category) const;

private:
	
	// Singleton instance
	static UDebugMessageHistory* Instance;

	// Message ring buffer - max 50 entries
	static constexpr int32 MaxMessages = 50;
	TArray<FDebugMessage> Messages;
	int32 CurrentIndex;

	// Category enable/disable map
	// Key: Category name, Value: Enabled state
	TMap<FString, bool> CategoryStates;

	// Thread safety
	mutable FCriticalSection CriticalSection;

	UDebugMessageHistory();
};