#include <assert.h>
#include <string.h>

#include "../../projects/ct_transition_v0_1/ct_build_info.h"
#include "../../projects/ct_transition_v0_1/ct_build_display.h"

int main()
{
    assert(strcmp(ctBuildBranchDisplayValue("release/1.2"), "release/1.2") == 0);
    assert(strcmp(ctBuildBranchDisplayValue(""), "не указана (сборка по SHA)") == 0);
    assert(strcmp(ctBuildBranchDisplayValue(nullptr), "не указана (сборка по SHA)") == 0);
#ifdef EXPECT_INTEGRATION_METADATA
    assert(strcmp(CT_APP_BUILD_NAME, "Example Application") == 0);
    assert(strcmp(CT_APP_BUILD_VERSION, "2.4.1") == 0);
    assert(strcmp(CT_APP_BUILD_COMMIT, "0123456789abcdef") == 0);
    assert(strcmp(CT_APP_BUILD_BRANCH, "feature/example") == 0);
    assert(strcmp(CT_APP_BUILD_PR, "42") == 0);
    assert(strcmp(CT_APP_BUILD_RUN, "105") == 0);
    assert(strcmp(CT_APP_BUILD_TYPE, "pull_request") == 0);
#else
    assert(strcmp(CT_APP_BUILD_NAME, "") == 0);
    assert(strcmp(CT_APP_BUILD_VERSION, "") == 0);
    assert(strcmp(CT_APP_BUILD_COMMIT, "") == 0);
    assert(strcmp(CT_APP_BUILD_BRANCH, "") == 0);
    assert(strcmp(CT_APP_BUILD_PR, "") == 0);
    assert(strcmp(CT_APP_BUILD_RUN, "") == 0);
    assert(strcmp(CT_APP_BUILD_TYPE, "standalone") == 0);
#endif
    return 0;
}
