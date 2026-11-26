// © Skillbox, 2024

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "PlayerAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class HW_10_API UPlayerAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
    /** Current player health. Only GE_Damage changes it. The health bar reads this value. */
    UPROPERTY(BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData Health;
    ATTRIBUTE_ACCESSORS(UPlayerAttributeSet, Health)

    /** Upper bound of health. The starting value comes from DT_PlayerAttributes. */
    UPROPERTY(BlueprintReadOnly, Category = "Attributes")
    FGameplayAttributeData MaxHealth;
    ATTRIBUTE_ACCESSORS(UPlayerAttributeSet, MaxHealth)

    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHealthDepleted);

    /** Returns this attribute set from the actor's Ability System. */
    UFUNCTION(BlueprintCallable, Category = "Attributes", meta = (DefaultToSelf = "Actor"))
    static UPlayerAttributeSet* GetPlayerAttributeSet(const AActor* Actor);

    /** Fires once when health reaches 0 after an effect. */
    UPROPERTY(BlueprintAssignable, Category = "Attributes")
    FOnHealthDepleted OnHealthDepleted;

    /** Broadcasts OnHealthDepleted once, after an effect leaves health at 0. */
    void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

    /** Clamps Health to 0..MaxHealth before the base value is written. */
    void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

    /** Clamps Health to 0..MaxHealth before the current value is written. */
    void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

private:
    /** Blocks a second OnHealthDepleted while health stays at 0. */
    bool bOutOfHealth = false;
};
