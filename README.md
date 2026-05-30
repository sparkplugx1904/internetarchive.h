# cppinternetarchive

C++17 port of [internetarchive Python library](https://github.com/jjjake/internetarchive) v5.9.0.
Provides access to the Internet Archive API with a Python-like interface.

```cpp
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

auto item = get_item("nasa");
for (auto& f : item.get_files({"JPEG"})) {
    f.download();
}
```

## Requirements

- C++17 compiler (GCC 8+, Clang 7+, MSVC 2019+)
- CMake 3.20+
- Dependencies fetched automatically: cpp-httplib v0.18.1, nlohmann/json v3.11.3

## Building

```bash
git clone <repo>
cd cppinternetarchive
cmake -B build -G "MinGW Makefiles"
cmake --build build -j1
ctest --test-dir build
```

Outputs: `build/libcppinternetarchive.a` (library), `build/ia.exe` (CLI).

## Table of Contents

- [Configuration](#configuration)
- [Session](#session)
- [Free Functions (API)](#free-functions-api)
- [Items](#items)
- [Downloading Files](#downloading-files)
- [Uploading Files](#uploading-files)
- [Modifying Metadata](#modifying-metadata)
- [File Operations](#file-operations)
- [Search](#search)
- [Tasks & Catalog](#tasks--catalog)
- [Reviews](#reviews)
- [Flags](#flags)
- [Account Management](#account-management)
- [Authentication](#authentication)
- [Request Builders](#request-builders)
- [Utilities](#utilities)
- [Exceptions](#exceptions)
- [CLI Tool](#cli-tool)

---

## Configuration

Configuration is stored in an INI file at `~/.config/internetarchive/ia.ini`
(or `%USERPROFILE%/.config/internetarchive/ia.ini` on Windows).

```cpp
#include <internetarchive/config.h>

// Parse config file
json cfg = parse_config_file();                     // reads ~/.config/...
json cfg2 = parse_config_file("/path/to/ia.ini");   // custom path

// Merge config (env vars IA_ACCESS_KEY_ID, IA_SECRET_ACCESS_KEY override)
json merged = get_config(json::object(), "");       // env + file

// Authenticate and write config
auto auth = get_auth_config("user@example.com", "password");
write_config_file(auth);                            // saves to ~/.config/...
```

Config sections:
```ini
[general]
screenname = myuser

[s3]
access = YOUR_ACCESS_KEY
secret = YOUR_SECRET_KEY

[cookies]
logged-in-user = user@example.com
logged-in-sig = ...
```

## Session

`ArchiveSession` is the core class that manages HTTP connections and authentication.

```cpp
#include <internetarchive/session.h>

// Create from config
ArchiveSession session;                                   // loads from default config
ArchiveSession session(cfg);                              // explicit config
ArchiveSession session(cfg, "/path/to/ia.ini", true);     // debug mode

// Properties
session.protocol;       // "https:" or "http:"
session.host;           // "archive.org"
session.access_key;     // S3 access key (may be empty)
session.secret_key;     // S3 secret key (may be empty)
session.user_email;     // logged-in user email
session.secure;         // true (https)
session.user_agent;     // "internetarchive/5.9.0 ..."
session.max_retries;    // default 3

// Raw HTTP methods (S3-signed when keys are available)
auto res = session.get("/metadata/nasa", {}, {});
auto res = session.post("/services/tasks.php", {}, body, headers);
auto res = session.put("/metadata/nasa", {}, body, headers);
auto res = session.del("/metadata/nasa/file.txt", {}, headers);

// Core operations
auto item = session.get_item("nasa");
auto md   = session.get_metadata("nasa");
auto search = session.search_items("nasa moon");
auto tasks  = session.get_tasks("nasa");
auto summary = session.get_tasks_summary("nasa");
auto result  = session.submit_task("nasa", "derive.php", "# re-derive");

// S3 overload check
bool overloaded = session.s3_is_overloaded("nasa");

// User info
std::string who = session.whoami();  // JSON string

// Logging
session.set_file_logger("debug", "/tmp/ia.log");
session.set_stream_logger("info");

// Connection info
auto info = session.get_connection_info();
```

## Free Functions (API)

Convenience functions that manage sessions internally.

```cpp
#include <internetarchive/api.h>

// Session
auto session = get_session();                           // loads default config
auto session = get_session(cfg, "/path/to/ia.ini");

// Items
auto item = get_item("nasa");                           // auto-creates session
auto item = get_item("nasa", cfg, "", &session);

// Search
auto search = search_items("nasa");
auto search = search_items("nasa", {"identifier","title"},
                            {"downloads desc"},
                            {{"rows","50"}}, false, false,
                            &session);

// Modify metadata
auto res = modify_metadata("nasa", {{"title","New Title"}});

// Upload / Download / Delete
auto uploads   = upload("nasa", {"/path/to/file.jpg"});
auto downloads = download("nasa", {}, {"JPEG"});
auto deletes   = delete_files("nasa", {}, {"TEXT"});

// Tasks
auto tasks = get_tasks("nasa");

// Configuration
std::string path = configure("user@example.com", "password");

// Account
std::string body = get_username(access_key, secret_key);
json info = get_user_info(access_key, secret_key);
```

## Items

```cpp
#include <internetarchive/item.h>

// Fetch item
auto item = session.get_item("nasa");
// or
auto item = get_item("nasa");

// Check existence
bool exists = item.exists;
bool dark   = item.is_dark;

// Metadata
json full     = item.item_metadata;       // complete API response
json md       = item.metadata;            // metadata section only
json files    = item.files_list;           // file listing
json reviews  = item.reviews_list;         // reviews
json tasks    = item.tasks;                // task information
int count     = item.files_count;
int64_t size  = item.item_size;
std::string created = item.created;
std::string updated = item.updated;

// Check if identifier is available
if (item.identifier_available()) {
    // identifier can be used for a new item
}

// Refresh metadata from server
item.refresh();

// URLs
item.urls.details;      // https://archive.org/details/nasa
item.urls.metadata;     // https://archive.org/metadata/nasa
item.urls.download;     // https://archive.org/download/nasa
item.urls.history;      // https://archive.org/history/nasa
item.urls.edit;         // https://archive.org/edit/nasa
item.urls.editxml;      // https://archive.org/editxml/nasa
item.urls.manage;       // https://archive.org/manage/nasa

// Wikilink format
item.wikilink;          // "* [https://...identifier...] -- Title"

// Collection (alias for Item)
Collection coll = session.get_item("library_of_congress");
```

## Downloading Files

### Item-level download

```cpp
// Download all files
std::vector<int> statuses = item.download();

// Filter by format
auto statuses = item.download({}, {"JPEG", "PDF"});

// Filter by name/glob
auto statuses = item.download({"file.txt"});
auto statuses = item.download({}, {}, "*.jpg");
auto statuses = item.download({}, {}, "*.jpg", "*thumb*");  // exclude pattern

// Options
item.download(
    {},             // files filter
    {},             // formats filter
    "",             // glob pattern
    "",             // exclude pattern
    false,          // dry_run (just print URLs)
    false,          // verbose
    false,          // ignore_existing (skip if file exists)
    false,          // checksum (skip if MD5 matches)
    false,          // checksum_archive
    "",             // destdir (output directory)
    false,          // no_directory (flat output, no subfolder)
    2,              // retries
    false,          // ignore_errors
    false,          // on_the_fly
    false,          // count_views
    nullptr         // progress callback
);

// Progress callback
item.download({}, {}, "*.jpg", "", false, false, false,
    false, false, "", false, 2, false, false, false,
    [](int64_t downloaded, int64_t total) {
        printf("\r%lld / %lld", downloaded, total);
    }
);

// Return: vector of HTTP status codes (200=success, -1=error)
```

### Per-file download

```cpp
auto files = item.get_files({"*.jpg"});
for (auto& f : files) {
    httplib::Result res = f.download(
        "",             // file_path (defaults to f.name)
        false,          // verbose
        false,          // ignore_existing
        false,          // checksum
        false,          // checksum_archive
        "",             // destdir
        2,              // retries
        false,          // ignore_errors
        false,          // return_responses
        false,          // no_change_timestamp
        json::object(), // params
        false,          // count_views
        "",             // source filter
        "",             // exclude source
        nullptr         // progress callback
    );
    if (res) {
        printf("Downloaded: %s (status %d)\n", f.name.c_str(), res->status);
    }
}
```

## Uploading Files

### Item-level upload

```cpp
// Upload with auto-derived key (filename)
auto statuses = item.upload({"/path/to/photo.jpg", "/path/to/doc.pdf"});

// With metadata
auto statuses = item.upload(
    {"/path/to/photo.jpg"},
    {{"title", "My Photo"}, {"subject", "vacation;travel"}},
    {},             // headers
    "",             // access_key (uses session keys)
    "",             // secret_key
    true,           // queue_derive (run derive after upload)
    true,           // verbose
    true,           // verify (check MD5 after upload)
    true,           // checksum (skip if already exists)
    false,          // delete_after (delete local file after upload)
    3               // retries
);
// Returns: vector of status codes (200=success, -1=error)
```

### Single file upload

```cpp
int status = item.upload_file(
    "/path/to/photo.jpg",
    "remote_name.jpg",  // key (optional, defaults to filename)
    {{"title","Photo"}},// metadata
    {},                 // file_metadata
    {},                 // headers
    "",                 // access_key
    "",                 // secret_key
    true,               // queue_derive
    true,               // verbose
    true,               // verify
    true,               // checksum
    false,              // delete_after
    3,                  // retries
    false,              // debug
    true                // validate_identifier
);
// Returns: HTTP status code (200=success, -1=error)
```

Upload uses S3 PUT to `s3.us.archive.org/<identifier>/<key>` with
`x-archive-meta-*`, `x-archive-queue-derive`, and S3 authentication headers.

## Modifying Metadata

### Item-level

```cpp
httplib::Result res = item.modify_metadata(
    {{"title", "New Title"}, {"subject", "updated"}}
);
```

### Append to existing values

```cpp
// Append to string metadata
item.modify_metadata({{"description", "additional text"}},
                     "", true);   // append=true

// Append to array/list metadata
item.modify_metadata({{"subject", "new-tag"}},
                     "", false, {}, true);  // append_list=true

// Insert at specific position using indexed keys
item.modify_metadata({{"subject[0]", "first"}},
                     "", false, {}, false, true);  // insert=true
```

### Partial update (target path)

```cpp
item.modify_metadata({{"name", "newfile.txt"}},
                     "files/file.txt");  // target path inside metadata
```

### Conditional update

```cpp
item.modify_metadata({{"title", "New Title"}},
                     "", false,
                     {{"title", "Old Title"}});  // expect: only apply if current title matches
```

### Priority & auth

```cpp
item.modify_metadata({{"title", "Urgent"}},
                     "", false, {}, false, false,
                     10,                         // priority
                     "custom_access_key",
                     "custom_secret_key",
                     false,                      // debug (preview patch)
                     true,                       // reduced_priority
                     true                        // refresh_after (default: true)
);
```

## File Operations

```cpp
#include <internetarchive/files.h>

// Get files from item
auto files = item.get_files({"file.txt"});
auto files = item.get_files({}, {"JPEG", "PDF"});
auto files = item.get_files({}, {}, "*.jpg", "*thumb*");
auto files = item.get_files({}, {}, "", "", true);  // include on-the-fly

// Individual file
File f = item.get_file("photo.jpg");

// File properties
f.identifier;    // "nasa"
f.name;          // "photo.jpg"
f.url;           // "https://archive.org/download/nasa/photo.jpg"
f.size;          // file size in bytes
f.source;        // "original" or "derivative"
f.format;        // "JPEG", "PDF", etc.
f.md5;           // MD5 checksum
f.sha1;          // SHA-1 checksum
f.crc32;         // CRC32 checksum
f.mtime;         // modification time
f.exists;        // whether file metadata was found
f.is_otf;        // on-the-fly generated file
f.metadata;      // raw file metadata JSON

// Delete file from archive
httplib::Result res = f.delete_file(
    true,               // cascade_delete (delete derivatives too)
    "",                 // access_key
    "",                 // secret_key
    true,               // verbose
    false,              // debug
    2,                  // retries
    {}                  // extra headers
);
```

## Search

### Basic search

```cpp
#include <internetarchive/search.h>

Search search = session.search_items("nasa moon landing");
// or
Search search = search_items("nasa moon landing");

// Iterate results (range-based for)
for (auto& result : search) {
    std::cout << result.value("identifier", "?") << std::endl;
}

// Iterator API
auto it = search.iter_as_results();
for (; it != SearchIterator{}; ++it) {
    json doc = *it;
    std::cout << doc["identifier"] << std::endl;
}
```

### Advanced search

```cpp
Search search = session.search_items(
    "nasa",
    {"identifier", "title", "downloads"},       // fields
    {"downloads desc"},                         // sorts
    {{"rows", "100"}, {"page", "1"}},           // params
    false,                                      // full_text_search
    false,                                      // dsl_fts
    {},                                         // request_kwargs
    5                                           // max_retries
);
```

### Full-text search

```cpp
Search search = session.search_items(
    "moon landing",
    {"identifier", "title"},
    {},
    {{"size", "50"}},
    true    // full_text_search
);
// Equivalent: query is prefixed with "!L " internally
```

### Search results as Items

```cpp
for (auto& result : search.iter_as_items()) {
    // Each result is fetched as a full Item (additional HTTP request per result)
    std::string id = result.value("identifier", "");
    // result is the item's item_metadata JSON
}
```

### Result count

```cpp
int total = search.num_found();
```

## Tasks & Catalog

### Task properties

```cpp
#include <internetarchive/catalog.h>

CatalogTask task(task_json);
task.identifier;    // item identifier
task.task_id;       // numeric task ID
task.server;        // server name
task.cmd;           // command ("derive.php", "fixer.php", etc.)
task.submitter;     // who submitted
task.submittime;    // submission time
task.color;         // status color

// Fetch task log
std::string log = task.task_log(session);
```

### Task management via Item

```cpp
// Derive
httplib::Result res = item.derive(
    0,                     // priority
    "old_derived",         // remove_derived (optional)
    false,                 // reduced_priority
    json::object(),        // data
    {}                     // headers
);

// Fixer
httplib::Result res = item.fixer(
    {"noop", "repair_mets"},   // operations
    0,
    false,
    json::object(),
    {}
);

// Make item dark (hidden)
httplib::Result res = item.dark("Violation of terms of service");

// Make item public again
httplib::Result res = item.undark("Content resolved");
```

### Task queries

```cpp
// Summary
json summary = item.get_task_summary();
// {"pending": 0, "running": 0, "failed": 0, "succeeded": 1}

bool done = item.no_tasks_pending();

// Full history
std::vector<CatalogTask> history = item.get_history();

// Catalog entries
std::vector<CatalogTask> catalog = item.get_catalog();

// All tasks combined
std::vector<CatalogTask> all = item.get_all_item_tasks();
```

### Catalog class

```cpp
Catalog catalog(session);

json summary = catalog.get_summary("nasa");

auto tasks = catalog.get_tasks("nasa", {{"limit","50"}});

auto iter_tasks = catalog.iter_tasks({{"catalog","1"},{"history","1"}});

httplib::Result res = catalog.submit_task(
    "nasa", "derive.php", "# re-derive from API", 0
);

json rate = catalog.get_rate_limit("derive.php");
```

## Reviews

```cpp
// Get reviews for item
httplib::Result reviews = item.get_review();
if (reviews) {
    json j = json::parse(reviews->body, nullptr, false);
}

// Submit a new review
httplib::Result res = item.review(
    "Great item!",      // title
    "I really enjoyed this content.",  // body
    5                   // stars (1-5)
);

// Index/Noindex review
httplib::Result res = item.index_review("username");
httplib::Result res = item.noindex_review("", "Screen Name");

// Delete review
httplib::Result res = item.delete_review("username");
```

## Flags

```cpp
// Get all flags
httplib::Result res = item.get_flags();
if (res) {
    json flags = json::parse(res->body, nullptr, false);
}

// Add flag
item.add_flag("category_name");         // uses current user
item.add_flag("category_name", "@username");  // specific user

// Delete flag
item.delete_flag("category_name");
item.delete_flag("category_name", "@username");
```

### Simple lists

```cpp
httplib::Result res = item.remove_from_simplelist(
    "parent_identifier",
    "list_name"
);
```

## Account Management

```cpp
#include <internetarchive/account.h>

// From API response
Account acct = Account::from_json(response_json, &session);

// From identifier lookup
Account acct = Account::from_account_lookup(
    "email",
    "user@example.com",
    &session
);

// Properties
acct.locked;
acct.verified;
acct.email;
acct.screenname;
acct.itemname;
acct.notifications;
acct.has_disability_access;
acct.lastlogin;
acct.createdate;

// Lock/unlock account
httplib::Result res = acct.lock("Spam account");
httplib::Result res = acct.unlock("Appeal approved");

// Serialize
json data = acct.to_json();
```

## Authentication

```cpp
#include <internetarchive/auth.h>

// S3Auth - signs requests with S3 authentication
S3Auth auth(access_key, secret_key);
httplib::Headers signed_headers = auth.apply(existing_headers);

// S3PostAuth - appends auth to POST body for metadata operations
S3PostAuth post_auth(access_key, secret_key);
std::string signed_body = post_auth.append_to_body(json_body);
```

## Request Builders

```cpp
#include <internetarchive/iarequest.h>

// S3Request - build headers for S3 upload
S3Request req(
    "PUT",
    "https://s3.us.archive.org/nasa/photo.jpg",
    {},                 // base headers
    "",                 // body data
    {{"title","Photo"}},// metadata
    {},                 // file metadata
    true,               // queue_derive
    access_key,
    secret_key
);
httplib::Headers h = req.prepare_headers();

// MetadataRequest - build JSON Patch request for metadata modifications
MetadataRequest md_req(
    "POST",
    "/metadata/nasa",
    {{"title","New Title"}},
    {},                 // headers
    current_metadata,   // source metadata
    "",                 // target
    0,                  // priority
    access_key,
    secret_key,
    false,              // append
    {},                 // expect
    false,              // append_list
    false,              // insert
    false               // reduced_priority
);
auto [body, headers] = md_req.prepare();

// Helper functions
json prepared = prepare_metadata(new_md, source_md, append, append_list, insert);
json patch    = prepare_patch(new_md, source_md, append, expect, append_list, insert);
json tgt_patch = prepare_target_patch(new_md, source_md, append, "files/file.txt");
json f_patch  = prepare_files_patch(new_md, files_md, "files/photo.jpg", false);
```

## Utilities

```cpp
#include <internetarchive/utils.h>

// MD5
std::string hash1 = get_md5(file_stream);
std::string hash2 = get_md5("/path/to/file");
std::string hash3 = get_md5(istream_object);

// File info
int64_t size = get_file_size("/path/to/file");
bool is_directory = is_dir("/path");

// Path normalization
std::string normal = norm_filepath("//path//to//file");

// Glob matching
std::vector<std::string> patterns = flatten_pipe_patterns("*.jpg;*.png");
bool match = fnmatch("*.jpg", "photo.jpg");      // true

// S3 identifier validation
bool valid = validate_s3_identifier("nasa");      // true

// URL encoding
std::string enc = url_encode("a/b");              // "a%2Fb"

// JSON utilities
json updated = deep_update(dest, source);
json cleaned = remove_none(obj);
json deleted = delete_items_from_dict(obj, "REMOVE_TAG");
bool needs_q = needs_quote("has space");          // true

// Metadata key validation
bool valid_key = is_valid_metadata_key("title");  // true

// Identifier mapping
IdentifierListAsItems ids(
    {"nasa", "library_of_congress"},
    [](const std::string& id) { return /* fetch metadata */ json(); }
);
json first = ids[0];
json by_id = ids["nasa"];

// Cookie parsing
auto cookies = parse_dict_cookies("key1=val1; key2=val2");

// Progress callback type
using ProgressCallback = std::function<void(int64_t downloaded, int64_t total)>;

// Directory iteration
auto entries = iter_directory("/path/to/files");
// Returns vector of pairs: (relative_path, absolute_path)

// Recursive file counting
auto [count, total_size] = recursive_file_count_and_size(
    {"/path/to/files"},
    [](const std::string& path) { return get_md5(path); }
);

// Error re-raising
try {
    // ...
} catch (const std::exception& e) {
    reraise_modify(e, " while processing " + filename, true);
}

// Windows path sanitization
std::string safe = sanitize_filename("file:name?.txt");   // "file_name_.txt"
bool on_windows = is_windows();
```

## Exceptions

```cpp
#include <internetarchive/exceptions.h>

// All exceptions inherit from std::runtime_error
try {
    item.upload_file("/nonexistent/file.jpg");
} catch (const AuthenticationError& e) {
    // S3 keys not configured
} catch (const ItemLocateError& e) {
    // "Item cannot be located because it is dark or does not exist."
} catch (const InvalidChecksumError& e) {
    // File corrupt, checksums do not match.
} catch (const InvalidIdentifierError& e) {
    // Invalid S3 identifier format
} catch (const AccountAPIError& e) {
    // Account API error
} catch (const DirectoryTraversalError& e) {
    // Path traversal detected
} catch (const IABaseError& e) {
    // Generic IA error
}
```

## CLI Tool

```
ia help                     Show command list
ia version                  Show version
ia configure --user ... --password ...
ia download <identifier>    Download all files
ia metadata <identifier>    Show item metadata
ia search <query>           Search items
```

The CLI is built as `build/ia.exe`.

---

## API Reference Summary

| Class / Function | Header | Description |
|---|---|---|
| `ArchiveSession` | `session.h` | Core session, manages HTTP and auth |
| `Item` | `item.h` | Archive.org item (also `Collection`) |
| `File` | `files.h` | Single file within an item |
| `Search` / `SearchIterator` | `search.h` | Search results iteration |
| `Catalog` / `CatalogTask` | `catalog.h` | Task management |
| `Account` | `account.h` | User account management |
| `S3Auth` / `S3PostAuth` | `auth.h` | Request signing |
| `S3Request` / `MetadataRequest` | `iarequest.h` | Request builder helpers |
| `get_session()` | `api.h` | Free function session creator |
| `get_item()` | `api.h` | Free function item fetcher |
| `search_items()` | `api.h` | Free function search |
| `configure()` | `api.h` | Auth configuration helper |
| `get_auth_config()` | `config.h` | Authenticate with email/password |
| `parse_config_file()` | `config.h` | Parse IA config INI file |
| `get_md5()`, `url_encode()`, etc. | `utils.h` | Utility functions |
