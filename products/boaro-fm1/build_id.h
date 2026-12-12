/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include "version.h"

/* CI replaces this fallback with g<short-commit> before building. */
#define BOARO_BUILD_ID "local"
#define BOARO_BUILD_LABEL "BOARO " BOARO_VERSION_DISPLAY " " BOARO_BUILD_ID
