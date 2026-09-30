# Build and resources

CMake-based, Qt 6.8+. Two top-level targets:

- `ReadaryCore` — STATIC library that holds all C++ code, the QML module,
  and bundled resources.
- `Readary` — executable that links `ReadaryCore` and provides
  `main.cpp` + `AppInitializer`.

Tests live in `src/tests/` as a separate sub-project guarded by
`option(BUILD_TESTS "Build unit tests" ON)`. Registering one is a single line —
`readary_add_test(api/FooTest.cpp)`, plus `LIBS Qt6::Network` for a test that
needs more than `ReadaryCore` and `Qt6::Test`. The target is named after the
file (`FooTest`) and the CTest name drops the suffix, so `ctest -R Foo` matches.

Shared test scaffolding sits in `src/tests/support/` and is reachable as
`#include "support/…"` from any test:

| Header | Provides |
|---|---|
| [FakeHttpServer.hpp](../../src/tests/support/FakeHttpServer.hpp) | Loopback HTTP stub for the network-backed API clients — a responder callback per request, plus canned failures for the retry paths |
| [SearchCapture.hpp](../../src/tests/support/SearchCapture.hpp) | Captures `searchListUpdated` (a `QList<BookDTO>` payload can't go through `QSignalSpy`) |
| [TempLibrary.hpp](../../src/tests/support/TempLibrary.hpp) | An in-memory database carrying the real `:/db/init.sql` schema, plus a `BookTable` over it and a `makeBook()` factory whose defaults satisfy every schema CHECK |

`TempLibrary` has one rule: `DatabaseManager` registers a single fixed Qt SQL
connection name, so only one instance may be alive at a time — `open()` from
`init()`, `close()` from `cleanup()`. A test that reads `:/db/init.sql` also
needs `Q_INIT_RESOURCE(db_scripts)` in `initTestCase()`, for the same reason
`main.cpp` does.

## CMakeLists overview

Key bits in [CMakeLists.txt](../../CMakeLists.txt):

- `set(CMAKE_AUTORCC ON)` — `.qrc` files added to a target are compiled
  automatically. Used for the SQL scripts qrc.
- `qt_add_library(ReadaryCore STATIC ${LIB_SOURCES})` — globs everything
  under `src/` (excluding `main.cpp`, `AppInitializer.cpp` which belong to
  the exe). See [Include paths](#include-paths) below for how the globs and
  the include directories are set up.
- `qt_add_qml_module(ReadaryCore URI Library QML_FILES ${QML_FILES})` —
  registers the QML module. QML singletons (`Geometry`, `Styles`, `Theme`)
  get `QT_QML_SINGLETON_TYPE TRUE` set per-source.
- `target_sources(ReadaryCore PRIVATE db/db_scripts.qrc)` — adds the SQL
  qrc to the library so AUTORCC compiles it.
- `qt_add_executable(Readary src/main.cpp src/core/app/AppInitializer.cpp ...)`
  — main exe.

### Qt PDF

`PdfMetadataReader` needs `Qt6::Pdf`, which is not part of qtbase:

- **Desktop** — [`vcpkg.json`](../../vcpkg.json) depends on `qtwebengine` with
  `default-features: false` and only the `pdf` feature, pinned to the same
  6.10.2 as the rest of Qt (a Qt module has to match its base exactly). That
  builds PDFium alone, not Chromium — but it is still by far the longest
  dependency build in the tree, so expect a first `bootstrap`/`compile` after
  a clean checkout to take a while.
- **Android** — Qt comes from aqt, and aqt serves **no** `qtpdf` for Android
  (checked for 6.8.0 through 6.12.0; only the desktop repo has it). So on
  Android `find_package` asks for `Pdf` as an `OPTIONAL_COMPONENT`; without it
  `READARY_HAS_QTPDF` stays undefined, `PdfMetadataReader::read` returns an
  empty (invalid) info, and `BookController` refuses to attach a PDF ("That
  file could not be read as a PDF"). Configure prints a warning saying so.
  Desktop still requires the module. `AqtProvider` requests `qtpdf` only for
  the host (desktop) Qt, and `_looks_installed` checks each requested module's
  own `Qt6<Name>Config.cmake`, so a prefix installed before a module joined
  the list gets it added on the next `bootstrap`.

### Include paths

`LIB_SOURCES` globs one entry per layer with `GLOB_RECURSE`, so a new
sub-folder inside a layer (`src/services/pdf/`, `src/models/books/proxy/`, …)
is picked up without touching the list.

`src` is the only **public** include directory. Every header is included by its
path below it, which makes the layer visible at the include site and stops two
layers shadowing each other's basenames:

```cpp
#include "services/dto/BookDTO.hpp"
#include "models/books/proxy/BookSearchProxyModel.hpp"
```

Each individual header folder is *also* added as a **private** include
directory, for one Qt-specific reason: moc records only a header's basename in
the metatypes JSON, so the generated `readarycore_qmltyperegistrations.cpp`
emits `#include <BookController.hpp>` for every QML-exposed type. Those bare
names have to resolve or the registration file fails to compile. The folder
list is derived from `LIB_SOURCES` in a loop, so it needs no maintenance.

Tests additionally get `src/tests` on their include path, which is what lets
them write `#include "support/TempLibrary.hpp"`.

## qrc resources

Three resource sets are bundled:

1. **QML files** — auto-managed by `qt_add_qml_module` based on `QML_FILES`.
   Accessible at `qrc:/qt/qml/Library/...`.
2. **SQL scripts** — declared in [db/db_scripts.qrc](../../db/db_scripts.qrc):

   ```xml
   <qresource prefix="/db">
     <file>init.sql</file>
     <file>test_data.sql</file>
   </qresource>
   ```

   Accessed at `:/db/init.sql` and `:/db/test_data.sql` from
   `DatabaseManager::runScript`.
3. **Translations** — declared in
   [translations/translations.qrc](../../translations/translations.qrc),
   with `library_<lang>.qm` files generated by
   `python bootstrap.py translate`. Accessed at `:/i18n/library_<lang>.qm`
   by [`LanguageModel`](../../src/models/settings/LanguageModel.cpp). The
   qrc is attached **conditionally** in CMake — only when all three `.qm`
   files exist on disk — so a fresh checkout still configures and builds:

   ```cmake
   if(_LIBRARY_QM_ALL_PRESENT)
       target_sources(ReadaryCore PRIVATE translations/translations.qrc)
       target_compile_definitions(ReadaryCore PUBLIC BL_HAS_TRANSLATIONS)
   endif()
   ```

   The `BL_HAS_TRANSLATIONS` macro guards `Q_INIT_RESOURCE(translations)`
   in `main.cpp`. End-to-end pipeline lives in [i18n.md](i18n.md).

### `Q_INIT_RESOURCE` quirk

Resources added to a **static** library may have their initializer dropped
by the linker (no symbol from the qrc translation unit is referenced from
the exe, so the static-init function is collected as dead code). Symptom:
`QFile(":/db/init.sql").open(...)` returns "No such file or directory".

Fix lives in [src/main.cpp](../../src/main.cpp):

```cpp
int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    // Resources from a static library can be stripped by the linker; force init.
    Q_INIT_RESOURCE(db_scripts);

    bl::core::AppEnvironment::installFileLogger();
    ...
}
```

`Q_INIT_RESOURCE(db_scripts)` references the qrc's init function explicitly,
keeping it in the link.

## App environment

[`AppEnvironment`](../../src/core/app/AppEnvironment.cpp) handles paths and
logging.

| Function | Purpose |
|----------|---------|
| `dataPath()` | App data directory (`%LOCALAPPDATA%/Readary` on Windows) |
| `databasePath()` | `<dataPath>/readary.db` |
| `bookFilesPath()` | `<dataPath>/books` — root for the files a book owns (its PDF and the cover rendered from it); `BookFileStore` lays out the subdirectories |
| `logFilePath()` | Time-stamped `<dataPath>/log_DD.MM.YYYY-HH.MM.SS.log` |
| `installFileLogger()` | Installs a `QtMessageHandler` that writes every message to the log file (and stderr in debug). Cleans up logs older than 7 days. |
| `shutdownFileLogger()` | Restores default handler, flushes and closes the file. |

The file logger is global (single static `QFile`, mutex-guarded). Output
format: `ISO timestamp [LEVEL] category: message`.

## Logging filter

[`main.cpp`](../../src/main.cpp) sets log filter rules per build type:

```cpp
#ifdef QT_NO_DEBUG
    QLoggingCategory::setFilterRules("bl.*.debug=false\nbl.*.info=false");
#else
    QLoggingCategory::setFilterRules("bl.*.debug=true");
#endif
```

- **Release** — `bl.*.debug` and `bl.*.info` suppressed; only warnings,
  criticals and fatals reach the log file.
- **Debug** — `bl.*.debug` explicitly enabled (Qt defaults debug categories
  to off unless declared otherwise).

This means `qCDebug(lcDb)` etc. only show up in the log file in debug builds.

## Build commands

The repo uses CMake presets (see [CMakePresets.json](../../CMakePresets.json)
if present) and a `bootstrap.py` wrapper:

```
python bootstrap.py compile                    # configure + build (debug, with static analysis)
python bootstrap.py compile --skip-analyze     # faster, no analyzers
python bootstrap.py compile --skip-vcpkg       # reconfigure without the vcpkg dependency check
python bootstrap.py analyze                    # standalone clang-tidy pass, no compile
python bootstrap.py translate                  # (re)generate translations/library_<lang>.{ts,qm}
```

### Skipping the vcpkg dependency check

The vcpkg toolchain runs `vcpkg install` against `vcpkg.json` on **every**
CMake configure — `bootstrap`, the reconfigure `compile` does when
`--skip-analyze` flips, and the one CMake starts by itself mid-build when a
glob or `vcpkg.json` changes. `--skip-vcpkg` (on `bootstrap` and `compile`,
desktop only) configures with `VCPKG_MANIFEST_INSTALL=OFF`, so CMake uses the
install tree in `deps_dir` exactly as it is. Useful offline, or when the check
would start a from-source rebuild you do not want right now.

- It is a per-run flag, not a mode. `VCPKG_MANIFEST_INSTALL` lives in the
  CMake cache, so the wrapper states it on every configure it runs, and a
  plain `compile` after a skipped one reconfigures to put it back to `ON`
  (see `CompileCommand._sync_cache_settings`). Left at `OFF`, a dependency
  added to `vcpkg.json` would silently never install.
- `bootstrap --skip-vcpkg` refuses to run when `deps_dir` holds no `qtbase` —
  there is nothing to fall back on, and the configure would otherwise die
  inside `find_package(Qt6)` without naming the flag. It also skips the
  qmlformat-port repair, which only a real install can complete.

`translate` is a separate stage — it scans `tr()`/`qsTr()` calls in
sources, auto-translates new strings via `deep-translator` (Google
backend), and runs `lrelease` to produce `.qm`. Re-run it whenever new
translatable strings are added; otherwise the build runs without it.
See [i18n.md](i18n.md) for the full pipeline.

For tests:

```
cmake --build build --target BookSearchProxyModelTest
ctest --test-dir build -V -R BookSearchProxy
```

### Qt host tools and a half-installed vcpkg tree

The Qt host tools live in `<deps>/x64-windows/tools/Qt6/bin`: `rcc`/`moc`/`uic`
from qtbase, the `qml*` tools (including **qmlformat**, which `compile` runs
before building) from qtdeclarative, and `lupdate`/`lrelease` from qttools.
They are not optional — Qt's own CMake package imports them by absolute path
(`Qt6QmlToolsTargets.cmake` -> `Qt6::qmlformat`), so a missing one fails the
configure, not just the formatting step.

They can go missing while vcpkg still lists the port as installed: vcpkg
removes a port's files before rebuilding it, so an install interrupted in
between leaves the registration without the files — and an MSVC upgrade
queues that rebuild for every port, because a new compiler changes each
port's ABI hash. vcpkg trusts its own listing, so a plain `install` reports
success and changes nothing.

`bootstrap` repairs this before it configures: if qmlformat is gone from
*vcpkg's own* tools directory while `qtdeclarative` is still registered, it
drops the registration
(`vcpkg remove --classic`) so the configure's `vcpkg install` re-extracts the
port — at the version [`vcpkg.json`](../../vcpkg.json) pins, which a
classic-mode `install` would not honour. Restoring from the vcpkg binary
cache takes seconds; a cold cache means a from-source Qt rebuild. See
`BootstrapCommand._repair_qmlformat_port`, and
`buildtools/tests/test_qmlformat_repair.py` for the covered cases.

The gate asks `QmlFormatProvider.vcpkg_tool_path()`, not `locate()`: the
latter accepts any qmlformat on `PATH` — a system Qt, Qt Creator or `aqt`
install — which formats fine but is not the path CMake imports, so trusting it
would skip the repair on exactly the machines that need it.

## Static analysis

`compile` gates the build through **MSVC `/analyze`** and **clang-tidy**
running on every TU. The clang-tidy profile in [`.clang-tidy`](../../.clang-tidy)
enables `bugprone-* cert-* clang-analyzer-* concurrency-* cppcoreguidelines-*
misc-* modernize-* performance-* portability-* readability-*` with
`WarningsAsErrors: '*'` — every finding fails the build. `--skip-analyze`
toggles `ENABLE_ANALYZE=OFF` and reconfigures CMake automatically.

### Always-on compiler-level checks

clang-tidy does **not** flag plain unused locals — that's a compiler-side
diagnostic. We promote two MSVC warnings to errors so they fail the
build regardless of the analysis gate:

```cmake
if(MSVC)
    add_compile_options(/we4189 /we4101)
endif()
```

| Code | What it catches |
|------|-----------------|
| `C4189` | local variable initialized but never referenced |
| `C4101` | local variable declared but never referenced |

`/W4` is intentionally **not** enabled — Qt's headers generate too much
noise at that level.

C4189/C4101 don't fire on **class instances with a non-trivial
destructor** because MSVC treats the dtor side effect as a pseudo-use
(this is the standard RAII rule — without it `std::lock_guard g(m);`
would warn). To plug that gap clang-tidy 17+ ships
[`bugprone-unused-local-non-trivial-variable`](https://clang.llvm.org/extra/clang-tidy/checks/bugprone/unused-local-non-trivial-variable.html).
The check is disabled by default; we enable it scoped to Qt types and
our own model/controller classes via `.clang-tidy`:

```yaml
CheckOptions:
  - key: bugprone-unused-local-non-trivial-variable.IncludeTypes
    value: '::Q.*;.*Model.*;.*Controller.*'
```

This catches `QString s; LanguageModel m;` patterns without warring
with legitimate RAII guards (`std::lock_guard`, `QSignalBlocker`).

### Wrapper around clang-tidy

CMake doesn't call clang-tidy directly. `CMAKE_CXX_CLANG_TIDY` points at a
Python wrapper:
[`buildtools/clang_tidy_wrapper.py`](../../buildtools/clang_tidy_wrapper.py).
It exists for two reasons that aren't fixable from the `.clang-tidy` config
alone:

1. **Skip machine-generated TUs.** Anything under `build/` (`*_autogen/`,
   `.rcc/qmlcache/`, `*_qmltyperegistrations.cpp`, `*plugin*.cpp`, `moc_*`,
   `qrc_*`, `*_qml.cpp`) is emitted by Qt's MOC/QML toolchain and trips
   identifier-naming, internal-linkage and member-init checks for no real
   reason. The wrapper detects these by path and returns success without
   linting.

2. **Lift MSVC flags that clang-cl silently drops under `--driver-mode=cl`.**
   When clang-tidy is invoked with cl-mode (which CMake does for MSVC
   projects), several flags inside the compile command are quietly ignored:
   - `-external:I<path>`, `/imsvc <path>`, `-imsvc <path>`, `-isystem <path>`
     — Qt include roots fail to register, so `<QString>` resolves to
     "file not found" and the whole TU bails.
   - `/std:c++17`, `/Zc:__cplusplus`, `/permissive-` — language mode stays
     at C++14; Qt 6 headers then fail with "Qt requires a C++17 compiler",
     `'auto' not allowed in template parameter`, etc.

   The wrapper rewrites these as `--extra-arg=-I<path>` and `--extra-arg=...`
   options before `--`. Clang-tidy's own driver applies them, bypassing
   cl-mode parsing.

`HeaderFilterRegex` in `.clang-tidy` (`^.*[/\\]src[/\\](?!.*[/\\]build[/\\]).*$`)
restricts diagnostics to `src/`, so warnings inside Qt headers stay
suppressed even when those headers are parsed.

### Tests use a relaxed sub-config

[`src/tests/.clang-tidy`](../../src/tests/.clang-tidy) inherits the project
config (`InheritParentConfig: true`) but disables checks that fight the
Qt Test idiom:

| Disabled | Why |
|----------|-----|
| `misc-use-internal-linkage` | `Q_OBJECT` test class can't move into anonymous namespace — MOC needs the class by name |
| `readability-convert-member-functions-to-static` | `private slots:` are invoked through MOC reflection, can't be `static` |
| `readability-identifier-naming` | Test methods follow `scenarioName_expectedBehaviour` convention (underscores) |
| `cppcoreguidelines-pro-bounds-avoid-unchecked-container-access` | Tests index into hand-built stubs |
| `misc-const-correctness` | `QCoreApplication app; app.exec();` can't be const |

### Standing carve-outs in the project config

A few global disables exist for clang-tidy checks that produce only false
positives on Qt code:

- `-cppcoreguidelines-avoid-do-while` — Qt macros (`QCOMPARE`, `QVERIFY`,
  `Q_UNREACHABLE_RETURN`, etc.) expand to `do { ... } while (0)`.
- `-misc-confusable-identifiers` — fires on our namespace `bl` against Qt
  internals (`b1` in `quuid.h`, etc.).

### Patterns to know when writing new code

- Wrap `Q_LOGGING_CATEGORY` in an anonymous namespace to satisfy
  `misc-use-internal-linkage`:
  ```cpp
  namespace {
  Q_LOGGING_CATEGORY(lcXxx, "bl.module.name")
  }
  ```
- Use `Q_UNUSED(name)` for unused parameters in QML `create()` overrides
  (parameter names stay intact, matches the .hpp declaration).
- Prefer `u"..."_s` from `Qt::StringLiterals` over the deprecated `_qs`. Use it
  for every QString-typed literal; `"..."_L1` for ASCII constants that feed
  `QAnyStringView`/`QLatin1StringView` APIs. Literals streamed into a
  `qCInfo`/`qCWarning` message stay plain. Pull the operators in with
  per-operator using-*declarations* — `using Qt::StringLiterals::operator""_s;`
  (and/or `..._L1;`) — not `using namespace Qt::StringLiterals;`, which
  `google-build-using-namespace` rejects. Declare only the operators the file
  actually uses: `misc-unused-using-decls` fails the build on a spare one. In a
  header, put the declaration inside the function that needs it.
- Naming: private members `_xxx`, anonymous-namespace globals `g_xxx`,
  class-scope compile-time constants `kXxx` (declare them `constexpr` —
  a non-constexpr `static const QString` trips
  `bugprone-throwing-static-initialization`), singleton instances `s_instance`,
  classes/structs/enums CamelCase, everything else camelBack.
- Header guards: `READARY_<PATH>_<FILE>_HPP`, mirroring the path under `src/`.
- Scoped enums carry an explicit `: std::uint8_t` underlying type; enumerators
  are CamelCase. Unscoped Qt role enums (`Roles`) keep `Qt::UserRole`-based
  values and so stay `int`-backed.
- Refer to sibling namespaces relatively (`models::`, `services::`) inside
  `readary::*`; only Q_PROPERTY/Q_INVOKABLE types QML resolves and code in
  global-scope anonymous namespaces spell out `readary::`.
- Same-directory headers are included by bare filename, everything else by a
  path relative to `src/`.
- `clang-format` owns brace placement (`InsertBraces: true`) and the trailing
  newline, so every `if`/`else` body is braced — don't hand-write brace-less
  bodies, they get expanded on the next `compile`.

## File map

| File | Purpose |
|------|---------|
| [CMakeLists.txt](../../CMakeLists.txt) | Top-level build config |
| [src/main.cpp](../../src/main.cpp) | Entry point + resource init + logging filter |
| [src/core/app/AppEnvironment.hpp](../../src/core/app/AppEnvironment.hpp) / [.cpp](../../src/core/app/AppEnvironment.cpp) | Paths, file logger |
| [src/core/app/AppInitializer.hpp](../../src/core/app/AppInitializer.hpp) / [.cpp](../../src/core/app/AppInitializer.cpp) | Bootstraps DB → models → controllers → QML engine |
| [db/db_scripts.qrc](../../db/db_scripts.qrc) | qrc manifest for SQL scripts |
| [.clang-tidy](../../.clang-tidy) | Strict static-analysis profile |
| [src/tests/.clang-tidy](../../src/tests/.clang-tidy) | Relaxed rules for Qt Test classes |
| [src/tests/CMakeLists.txt](../../src/tests/CMakeLists.txt) | `readary_add_test()` + the test roster |
| [src/tests/support/](../../src/tests/support/) | Shared scaffolding: HTTP stub, search capture |
| [buildtools/clang_tidy_wrapper.py](../../buildtools/clang_tidy_wrapper.py) | Wrapper that skips autogen TUs and lifts MSVC flags |
