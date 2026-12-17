#pragma once

// Canonical CT product version. Stable tags must match this value.
#ifndef CT_FIRMWARE_VERSION
  #define CT_FIRMWARE_VERSION "1.0.0"
#endif

// CT build identity. CI may replace this header in the staged firmware
// without changing the source tree or coupling CT to an APPLICATION.
#ifndef CT_BUILD_COMMIT
  #define CT_BUILD_COMMIT "local"
#endif

#ifndef CT_BUILD_BRANCH
  #define CT_BUILD_BRANCH "local"
#endif

#ifndef CT_BUILD_RUN
  #define CT_BUILD_RUN "manual"
#endif

#ifndef CT_BUILD_STAGE
  #define CT_BUILD_STAGE "standalone CT"
#endif

// Generic APPLICATION build metadata contract.
// APPLICATION repositories provide these values through the integration
// build's generated ct_build_info.h. Empty strings mean "not supplied".
#ifndef CT_APP_BUILD_NAME
  #define CT_APP_BUILD_NAME ""
#endif

#ifndef CT_APP_BUILD_VERSION
  #define CT_APP_BUILD_VERSION ""
#endif

#ifndef CT_APP_BUILD_COMMIT
  #define CT_APP_BUILD_COMMIT ""
#endif

#ifndef CT_APP_BUILD_BRANCH
  #define CT_APP_BUILD_BRANCH ""
#endif

#ifndef CT_APP_BUILD_PR
  #define CT_APP_BUILD_PR ""
#endif

#ifndef CT_APP_BUILD_RUN
  #define CT_APP_BUILD_RUN ""
#endif

#ifndef CT_APP_BUILD_TYPE
  #define CT_APP_BUILD_TYPE "standalone"
#endif
