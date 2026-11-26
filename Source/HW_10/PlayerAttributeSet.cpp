// © Skillbox, 2024

#include "PlayerAttributeSet.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayEffectExtension.h"

UPlayerAttributeSet* UPlayerAttributeSet::GetPlayerAttributeSet(const AActor* Actor)
{
    const UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
    return AbilitySystem ? const_cast<UPlayerAttributeSet*>(AbilitySystem->GetSet<UPlayerAttributeSet>()) : nullptr;
}

void UPlayerAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    // Health did not change, or the depleted event was already sent.
    if (Data.EvaluatedData.Attribute != GetHealthAttribute() || bOutOfHealth)
    {
        return;
    }

    if (GetHealth() <= 0.f)
    {
        bOutOfHealth = true;
        OnHealthDepleted.Broadcast();
    }
}

void UPlayerAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
    Super::PreAttributeBaseChange(Attribute, NewValue);

    // Called only when the base value changes, not when health is read.
    if (Attribute == GetHealthAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
    }
}

void UPlayerAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
    Super::PreAttributeChange(Attribute, NewValue);

    // Called only when the current value changes, not when health is read.
    if (Attribute == GetHealthAttribute())
    {
        NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
    }
}
