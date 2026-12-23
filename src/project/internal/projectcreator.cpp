/*
* mixo: A Digital Audio Editor
*/
#include "projectcreator.h"

#include "mixoproject.h"

using namespace au::project;

IMixoProjectPtr ProjectCreator::newProject() const
{
    return std::make_shared<Mixo4Project>(iocContext());
}

muse::RetVal<IMixoProjectPtr> ProjectCreator::loadProject(const muse::io::path_t& path) const
{
    IMixoProjectPtr project = std::make_shared<Mixo4Project>(iocContext());

    const muse::Ret ret = project->load(path);
    if (!ret) {
        return muse::RetVal<IMixoProjectPtr>::make_ret(ret);
    }

    return muse::RetVal<IMixoProjectPtr>::make_ok(project);
}
