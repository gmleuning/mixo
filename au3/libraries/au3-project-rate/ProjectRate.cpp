/*!********************************************************************

mixo: A Digital Audio Editor

@file ProjectRate.cpp

Paul Licameli split from ProjectSettings.cpp

**********************************************************************/

#include "ProjectRate.h"

#include "au3-audio-devices/AudioIOBase.h"
#include "au3-preferences/Prefs.h"
#include "au3-project/Project.h"
#include "QualitySettings.h"
#include "au3-xml/XMLWriter.h"
#include "au3-xml/XMLAttributeValueView.h"

static const MixoProject::AttachedObjects::RegisteredFactory
    sKey{
    []( MixoProject& project ){
        auto result = std::make_shared< ProjectRate >(project);
        return result;
    }
};

ProjectRate& ProjectRate::Get(MixoProject& project)
{
    return project.AttachedObjects::Get< ProjectRate >(sKey);
}

const ProjectRate& ProjectRate::Get(const MixoProject& project)
{
    return Get(const_cast< MixoProject& >(project));
}

ProjectRate::ProjectRate(MixoProject& project)
{
    int intRate = 0;
    bool wasDefined = QualitySettings::DefaultSampleRate.Read(&intRate);
    mRate = intRate;
    if (!wasDefined) {
        // The default given above can vary with host/devices. So unless there is
        // an entry for the default sample rate in mixo.cfg, mixo can open
        // with a rate which is different from the rate with which it closed.
        // See bug 1879.
        QualitySettings::DefaultSampleRate.Write(mRate);
        gPrefs->Flush();
    }
}

double ProjectRate::GetRate() const
{
    return mRate;
}

void ProjectRate::SetRate(double rate)
{
    if (rate != mRate) {
        mRate = rate;
        Publish(rate);
    }
}

static ProjectFileIORegistry::AttributeWriterEntry entry {
    [](const MixoProject& project, XMLWriter& xmlFile){
        xmlFile.WriteAttr(wxT("rate"), ProjectRate::Get(project).GetRate());
    }
};

static ProjectFileIORegistry::AttributeReaderEntries entries {
// Just a pointer to function, but needing overload resolution as non-const:
    (ProjectRate & (*)(MixoProject&)) & ProjectRate::Get, {
        { "rate", [](auto& settings, auto value){
                double rate = value.Get(settings.GetRate());
                settings.SetRate(rate);
            } },
    } };
