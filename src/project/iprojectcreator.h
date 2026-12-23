/*
* mixo: A Digital Audio Editor
*/

#pragma once
#include "imixoproject.h"

#include "modularity/imoduleinterface.h"
#include "imixoproject.h"

namespace au::project {
class IProjectCreator : MODULE_EXPORT_INTERFACE
{
    INTERFACE_ID(IProjectCreator)

public:
    virtual ~IProjectCreator() = default;

    virtual IMixoProjectPtr newProject() const = 0;
    virtual muse::RetVal<IMixoProjectPtr> loadProject(const muse::io::path_t& path) const = 0;
};
}
