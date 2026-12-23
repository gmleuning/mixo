/* SPDX-License-Identifier: GPL-2.0-or-later */
/**********************************************************************

  mixo: A Digital Audio Editor

  ImportExport.cpp

  Vitaly Sverchinsky

**********************************************************************/

#include "ImportExport.h"

#include "au3-project/Project.h"
#include "au3-xml/XMLWriter.h"
#include "au3-xml/XMLAttributeValueView.h"

static const MixoProject::AttachedObjects::RegisteredFactory
    sKey{
    []( MixoProject&){
        auto result = std::make_shared< ImportExport >();
        return result;
    }
};

ImportExport& ImportExport::Get(MixoProject& project)
{
    return project.AttachedObjects::Get<ImportExport>(sKey);
}

const ImportExport& ImportExport::Get(const MixoProject& project)
{
    return Get(const_cast<MixoProject&>(project));
}

ImportExport::ImportExport() = default;

double ImportExport::GetPreferredExportRate() const
{
    return mExportRate;
}

void ImportExport::SetPreferredExportRate(double rate)
{
    assert(rate > 0 || rate == InvalidRate);
    if (rate > 0 || rate == InvalidRate) {
        mExportRate = rate;
    }
}

static ProjectFileIORegistry::AttributeWriterEntry entry {
    [](const MixoProject& project, XMLWriter& xmlFile){
        xmlFile.WriteAttr(wxT("preferred_export_rate"), ImportExport::Get(project).GetPreferredExportRate());
    }
};

static ProjectFileIORegistry::AttributeReaderEntries entries {
// Just a pointer to function, but needing overload resolution as non-const:
    (ImportExport & (*)(MixoProject&)) & ImportExport::Get, {
        { "preferred_export_rate", [](auto& settings, auto value){
                const double rate = value.Get(settings.GetPreferredExportRate());
                settings.SetPreferredExportRate(rate);
            } }
    } };
