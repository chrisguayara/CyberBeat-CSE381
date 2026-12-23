#include "CyberBeatCustomSongWidget.h"
#include "CyberBeatAudioImporter.h"
#include "CyberBeatGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

void UCyberBeatCustomSongWidget::NativeConstruct()
{
    Super::NativeConstruct();

    BrowseButton->OnClicked.AddUniqueDynamic(this, &UCyberBeatCustomSongWidget::HandleBrowseClicked);
    PlayButton->OnClicked.AddUniqueDynamic(this, &UCyberBeatCustomSongWidget::HandlePlayClicked);
    BackButton->OnClicked.AddUniqueDynamic(this, &UCyberBeatCustomSongWidget::HandleBackClicked);

    BPMInput->SetText(FText::FromString(TEXT("120")));
    OffsetInput->SetText(FText::FromString(TEXT("0.0")));
    SelectedSongText->SetText(FText::FromString(TEXT("No song selected")));

    SelectedFilePath.Empty();
    PlayButton->SetIsEnabled(false);

    ShowError(TEXT(""));
}

void UCyberBeatCustomSongWidget::HandleBrowseClicked()
{
    FString FilePath;

    if (!UCyberBeatAudioImporter::OpenWavFileDialog(FilePath)) return;

    FString ErrorMessage;

    USoundWaveProcedural* ImportedSound = UCyberBeatAudioImporter::ImportWavFile(FilePath, ErrorMessage);

    if (!ImportedSound)
    {
        ShowError(ErrorMessage);
        return;
    }

    SelectedFilePath = FilePath;

    SelectedSongText->SetText(FText::FromString(FPaths::GetBaseFilename(FilePath)));

    PlayButton->SetIsEnabled(true);

    ShowError(TEXT(""));
}

void UCyberBeatCustomSongWidget::HandlePlayClicked()
{
    if (SelectedFilePath.IsEmpty())
    {
        ShowError(TEXT("Please select a WAV file."));
        return;
    }

    const FString BPMString = BPMInput->GetText().ToString().TrimStartAndEnd();
    const FString OffsetString = OffsetInput->GetText().ToString().TrimStartAndEnd();

    if (BPMString.IsEmpty() || !BPMString.IsNumeric())
    {
        ShowError(TEXT("Please enter a valid BPM."));
        return;
    }

    const float BPM = FCString::Atof(*BPMString);

    if (!FMath::IsFinite(BPM) || BPM < 1.0f || BPM > 400.0f)
    {
        ShowError(TEXT("Please enter a valid BPM between 1 and 400."));
        return;
    }

    if (!OffsetString.IsEmpty() && !OffsetString.IsNumeric())
    {
        ShowError(TEXT("Please enter a valid beat offset."));
        return;
    }

    const float Offset = OffsetString.IsEmpty() ? 0.0f : FCString::Atof(*OffsetString);

    if (!FMath::IsFinite(Offset))
    {
        ShowError(TEXT("Please enter a valid beat offset."));
        return;
    }

    if (!FPaths::FileExists(SelectedFilePath))
    {
        ShowError(TEXT("The selected audio file no longer exists."));
        return;
    }

    UCyberBeatGameInstance* GI = Cast<UCyberBeatGameInstance>(GetGameInstance());

    if (!GI)
    {
        ShowError(TEXT("Unable to access GameInstance."));
        return;
    }

    GI->SetCustomSong(SelectedFilePath, BPM, Offset);

    UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/TopDown/Lvl_Custom")));
}

void UCyberBeatCustomSongWidget::HandleBackClicked()
{
    OnBack.Broadcast();
}

void UCyberBeatCustomSongWidget::ShowError(const FString& Message)
{
    ErrorText->SetText(FText::FromString(Message));
}

