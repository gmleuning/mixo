/*
* mixo: A Digital Audio Editor
*/
#pragma once

#include "framework/global/modularity/ioc.h"

class MixoProject;

namespace au::au3 {
void setProjectIocContext(MixoProject& project, const muse::modularity::ContextPtr& context);

muse::modularity::ContextPtr projectIocContext(MixoProject& project);
} // namespace au::au3
