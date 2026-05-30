#pragma once

// internetarchive - C++ port of the Python internetarchive library v5.9.0
// Provides access to Archive.org API with a Python-like interface.
//
// Usage:
//     #include <internetarchive/internetarchive.h>
//     using namespace internetarchive;
//
//     auto item = get_item("nasa");
//     for (auto& f : item.get_files({"JPEG"})) {
//         f.download();
//     }

// Version
#define INTERNETARCHIVE_VERSION "5.9.0"

// Core headers
#include "exceptions.h"
#include "auth.h"
#include "utils.h"
#include "config.h"
#include "session.h"
#include "iarequest.h"
#include "files.h"
#include "item.h"
#include "search.h"
#include "catalog.h"
#include "account.h"
#include "api.h"
