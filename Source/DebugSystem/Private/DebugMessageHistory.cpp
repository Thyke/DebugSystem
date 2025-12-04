// Fill out your copyright notice in the Description page of Project Settings.


#include "DebugMessageHistory.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(DebugMessageHistory)

UDebugMessageHistory* UDebugMessageHistory::Instance = nullptr;

UDebugMessageHistory::UDebugMessageHistory()
	: CurrentIndex(0)
{
	Messages.Reserve(MaxMessages);
}

UDebugMessageHistory* UDebugMessageHistory::Get()
{
	if (!Instance)
	{
		Instance = NewObject<UDebugMessageHistory>();
		Instance->AddToRoot(); // GC'den koru
	}
	return Instance;
}

void UDebugMessageHistory::AddMessage(const FString& Message, const FString& Category, const FLinearColor& Color)
{
	FScopeLock Lock(&CriticalSection);

	// Category disabled ise skip
	if (!IsCategoryEnabled(Category))
	{
		return;
	}

	// Ring buffer logic
	if (Messages.Num() < MaxMessages)
	{
		Messages.Add(FDebugMessage(Message, Category, Color));
	}
	else
	{
		// Circular array - oldest entry'yi override et
		Messages[CurrentIndex] = FDebugMessage(Message, Category, Color);
		CurrentIndex = (CurrentIndex + 1) % MaxMessages;
	}
}

TArray<FDebugMessage> UDebugMessageHistory::GetRecentMessages() const
{
	FScopeLock Lock(&CriticalSection);
	return Messages;
}

void UDebugMessageHistory::ClearHistory()
{
	FScopeLock Lock(&CriticalSection);
	Messages.Empty();
	CurrentIndex = 0;
}

void UDebugMessageHistory::SetCategoryEnabled(const FString& Category, bool bEnabled)
{
	FScopeLock Lock(&CriticalSection);
	CategoryStates.Add(Category, bEnabled);
}

bool UDebugMessageHistory::IsCategoryEnabled(const FString& Category) const
{
	FScopeLock Lock(&CriticalSection);
	
	// Default enabled if not in map
	const bool* State = CategoryStates.Find(Category);
	return State ? *State : true;
}