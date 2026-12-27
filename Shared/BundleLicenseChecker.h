#pragma once
// The licence chain is the PRIVATE submodule Shared/licence (repo rone-licence, out of this
// public repo since 27.12.2026). Every product keeps including this path; edit it there.
#if defined (__has_include)
 #if ! __has_include ("licence/BundleLicenseChecker.h")
  #error "Shared/licence is empty - run in the monorepo: git submodule update --init Shared/licence"
 #endif
#endif
#include "licence/BundleLicenseChecker.h"
