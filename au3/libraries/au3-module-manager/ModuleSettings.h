/**********************************************************************

  mixo: A Digital Audio Editor

  @file ModuleSettings.h

  Paul Licameli split from ModulePrefs.h

**********************************************************************/

#ifndef __MIXO_MODULE_SETTINGS__
#define __MIXO_MODULE_SETTINGS__

#include "au3-strings/Identifier.h"

enum {
    kModuleDisabled = 0,
    kModuleEnabled = 1,
    kModuleAsk = 2,    // Will ask, each time, when mixo starts.
    kModuleFailed = 3, // mixo thinks this is a bad module.
    kModuleNew = 4     // mixo will ask once, and remember the answer.
};

namespace ModuleSettings {
MODULE_MANAGER_API int GetModuleStatus(const FilePath& fname);
MODULE_MANAGER_API void SetModuleStatus(const FilePath& fname, int iStatus);
}

#endif
