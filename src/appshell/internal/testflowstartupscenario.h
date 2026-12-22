/*
 * Audacity: A Digital Audio Editor
 */
#pragma once

#include "startupscenario.h"

namespace au::appshell {
//! NOTE Starts empty, with no session restore unless `allowRecovery`
class TestflowStartupScenario : public StartupScenario
{
public:
    TestflowStartupScenario(const muse::modularity::ContextPtr& ctx, bool allowRecovery)
        : StartupScenario(ctx), m_allowRecovery(allowRecovery) {}

protected:
    StartupModeType resolveStartupModeType() const override;
    bool allowsRecoveryOverride() const override;

private:
    const bool m_allowRecovery;
};
}
