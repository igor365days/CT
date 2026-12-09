#pragma once

// Generated firmware identity. CI replaces these defaults in the staged
// Arduino sketch with the exact GitHub Actions source revision.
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
  #define CT_BUILD_STAGE "UART raw receive"
#endif
