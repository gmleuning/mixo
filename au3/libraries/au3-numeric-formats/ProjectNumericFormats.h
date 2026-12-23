/**********************************************************************

 mixo: A Digital Audio Editor

 @file ProjectNumericFormats.cpp

 Paul Licameli split from ProjectSettings.cpp

 **********************************************************************/
#ifndef __MIXO_PROJECT_NUMERIC_FORMATS__
#define __MIXO_PROJECT_NUMERIC_FORMATS__

#include "au3-registries/ClientData.h"
#include "au3-components/ComponentInterfaceSymbol.h"
#include "NumericConverterType.h"
#include "au3-utility/Observer.h"

class MixoProject;

struct ProjectNumericFormatsEvent {
    const enum Type : int {
        ChangedSelectionFormat,
        ChangedAudioTimeFormat,
        ChangedFrequencyFormat,
        ChangedBandwidthFormat,
    } type;
    const NumericFormatID oldValue;
    const NumericFormatID newValue;
};

class NUMERIC_FORMATS_API ProjectNumericFormats final : public ClientData::Base, public Observer::Publisher<ProjectNumericFormatsEvent>
{
public:
    static ProjectNumericFormats& Get(MixoProject& project);
    static const ProjectNumericFormats& Get(const MixoProject& project);

    explicit ProjectNumericFormats(const MixoProject& project);
    ~ProjectNumericFormats() override;

    // Selection Format
    void SetSelectionFormat(const NumericFormatID& format);
    NumericFormatID GetSelectionFormat() const;

    // AudioTime format
    void SetAudioTimeFormat(const NumericFormatID& format);
    NumericFormatID GetAudioTimeFormat() const;

    // Spectral Selection Formats
    void SetFrequencySelectionFormatName(const NumericFormatID& format);
    NumericFormatID GetFrequencySelectionFormatName() const;

    void SetBandwidthSelectionFormatName(const NumericFormatID& format);
    NumericFormatID GetBandwidthSelectionFormatName() const;

    NumericFormatSymbol LookupFormat(const NumericConverterType& type, const wxString& identifier);

private:
    const MixoProject& mProject;

    NumericFormatID mSelectionFormat;
    NumericFormatID mFrequencySelectionFormatName;
    NumericFormatID mBandwidthSelectionFormatName;
    NumericFormatID mAudioTimeFormat;
};

#endif
