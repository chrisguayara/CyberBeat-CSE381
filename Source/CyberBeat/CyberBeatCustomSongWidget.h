#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CyberBeatCustomSongWidget.generated.h"

class UButton;
class UTextBlock;
class UEditableTextBox;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCustomSongBack);

UCLASS()
class CYBERBEAT_API UCyberBeatCustomSongWidget : public UUserWidget
{
    GENERATED_BODY()

public:

    UPROPERTY(BlueprintAssignable)
    FOnCustomSongBack OnBack;

protected:

    virtual void NativeConstruct() override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BrowseButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> PlayButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BackButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> SelectedSongText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> ErrorText;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEditableTextBox> BPMInput;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEditableTextBox> OffsetInput;

private:

    FString SelectedFilePath;

    UFUNCTION()
    void HandleBrowseClicked();

    UFUNCTION()
    void HandlePlayClicked();

    UFUNCTION()
    void HandleBackClicked();

    void ShowError(const FString& Message);
};

