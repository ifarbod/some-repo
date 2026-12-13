# Tooling

How to reproduce the compiler / analyzer / sanitizer runs for this repo.
Commands are given for the machine they were run on: Windows with LLVM 23,
Visual Studio, xmake, zig; WSL2 Debian with GCC 16 and xmake.

Notes that apply everywhere:

- xmake keeps one platform configuration in `build/`, so always reconfigure
  with `xmake f -c ...` when switching platform, arch or toolchain.
- In WSL, `/tmp` does not survive between separate `wsl.exe` invocations. Put
  tool installs under `$HOME` and logs in the repo's `build/logs/`.
- The repo's `build/logs/` holds the logs from the last run of each tool.

## Warning matrix

`xmake.lua` enables the warning sets and treats warnings as errors:

- GCC: `-Wall -Wextra -Wpedantic` plus `-Wshadow -Wcast-align -Wcast-qual
  -Wconversion -Wsign-conversion -Wdouble-promotion -Wnull-dereference
  -Wformat=2 -Wimplicit-fallthrough -Wnon-virtual-dtor -Woverloaded-virtual
  -Wsuggest-override -Wold-style-cast`, `-Werror`.
- clang / zigcc: `-Wall -Wextra -Wpedantic -Wold-style-cast`, `-Werror`.
- MSVC: `/W4 /WX /w14265 /w15038 /diagnostics:caret` (the warning set from
  Microsoft's STL CMakeLists).

### GCC 16 (WSL2 Debian)

```bash
wsl -d Debian -- bash -lc 'cd /mnt/c/Dev/cali/ib-monorepo &&
  xmake f -c -p linux -a x86_64 -m debug -y &&
  xmake -j$(nproc) &&
  ./build/linux/x86_64/debug/ib-test'
```

### zigcc (Linux cross build from Windows)

```powershell
xmake f -c -p linux -a x86_64 -m debug --toolchain=zigcc -y
xmake -j8
```

The ELF binary is `build/linux/x86_64/debug/ib-test`. Run it in WSL; copy it
under a name that contains `ib-test` because `env::current_exe` tests assert on
the name:

```bash
wsl -d Debian -- bash -lc 'cp /mnt/c/Dev/cali/ib-monorepo/build/linux/x86_64/debug/ib-test /tmp/ib-test-zigcc &&
  chmod +x /tmp/ib-test-zigcc && /tmp/ib-test-zigcc'
```

### clang / clang-cl / MSVC (Windows)

```powershell
# clang
xmake f -c -p windows -a x64 -m debug --toolchain=clang -y
# clang-cl
xmake f -c -p windows -a x64 -m debug --toolchain=clang-cl -y
# MSVC (default toolchain)
xmake f -c -p windows -a x64 -m debug -y
# 32-bit MSVC, catches size_t / pointer-width warnings
xmake f -c -p windows -a x86 -m releasedbg -y

xmake -r -j8
.\build\windows\x64\debug\ib-test.exe
```

## MSVC /analyze

The same analyzer setup the STL uses (`/analyze:autolog-`, plus `/wd28286`
for a broken SAL annotation in the Windows SDK's `consoleapi.h`). Takes about
10 minutes on a full build.

```powershell
xmake f -c -p windows -a x64 -m debug --cxflags="/analyze:autolog- /wd28286" -y
xmake -r -j8
```

## clang-tidy

clang-tidy 23 resolves the repo's `.clang-tidy` to an empty check set, so pass
the checks explicitly. It needs a clang-generated compilation database:

```powershell
xmake f -c -p windows -a x64 -m debug --toolchain=clang -y
xmake -r -j8
New-Item -ItemType Directory -Force build\tidy-db | Out-Null
Copy-Item compile_commands.json build\tidy-db\compile_commands.json -Force
python "C:\Program Files\LLVM\bin\run-clang-tidy" -p build\tidy-db -j 8 -quiet `
  -checks="clang-analyzer-*,clang-diagnostic-*" `
  -header-filter=".*src[\\/]ib[\\/].*"
```

`run-clang-tidy` is a Python script without an extension, so invoke it through
`python` on Windows.

## clang-format

The repo ships `.clang-format`. `<Windows.h>` has its own include category so
the Windows SDK headers keep their required order.

```powershell
# check
Get-ChildItem src -Recurse -Include *.cpp,*.hpp | ForEach-Object { clang-format --dry-run --Werror $_.FullName }
# apply
Get-ChildItem src -Recurse -Include *.cpp,*.hpp | ForEach-Object { clang-format -i $_.FullName }
```

## cppcheck

The Windows package is self-contained (the Debian package needs its `cfg`
directory at a hard-coded path). Install the MSI without admin rights:

```powershell
Invoke-WebRequest -Uri 'https://github.com/cppcheck-opensource/cppcheck/releases/download/2.23.0/cppcheck-2.23.0-x64-Setup.msi' -OutFile $env:TEMP\cppcheck.msi
Start-Process msiexec -ArgumentList "/a `"$env:TEMP\cppcheck.msi`" /qb TARGETDIR=`"$env:TEMP\cppcheck-extract`"" -Wait
```

Run it against a clang compile database (`__has_cpp_attribute` in `#if` is not
understood by cppcheck, so define it away):

```powershell
& "$env:TEMP\cppcheck-extract\PFiles\Cppcheck\cppcheck.exe" `
  --project=build\tidy-db\compile_commands.json `
  --enable=warning,style,performance,portability --inline-suppr `
  --suppress=missingIncludeSystem '-D__has_cpp_attribute(x)=0' `
  --output-file=build\logs\cppcheck.log -j 8
```

Known false positives: `uninitMemberVar*` (union storage and members set in
constructors), `noCopyConstructor` (move-only resource types),
`shadowFunction` (parameters named like free functions), `unreadVariable`
(writes through output pointers).

## valgrind

Installed locally in WSL (`$HOME/opt/valgrind-new`) because the distro glibc is
newer than the packaged valgrind. valgrind needs the matching `libc6-dbg`
debug info in `/usr/lib/debug` (root copy, once):

```bash
# once: get the libc6-dbg that matches the installed glibc
# (the mirror drops old versions; snapshot.debian.org keeps them)
wsl -d Debian -u root -- bash -lc 'mkdir -p /usr/lib/debug && cp -a /path/to/libc6-dbg/usr/lib/debug/. /usr/lib/debug/'

# build a debug binary, then
wsl -d Debian -- bash -lc 'cd /mnt/c/Dev/cali/ib-monorepo &&
  xmake f -c -p linux -a x86_64 -m debug -y && xmake -j$(nproc) &&
  export VALGRIND_LIB=$HOME/opt/valgrind-new/usr/libexec/valgrind &&
  $HOME/opt/valgrind-new/usr/bin/valgrind --error-exitcode=99 --leak-check=full \
    ./build/linux/x86_64/debug/ib-test'
```

## Sanitizers

xmake drives them through policies, e.g. `--policies=build.sanitizer.address`.
Combine them with a comma. GCC supports ASAN, TSAN, UBSAN (and ASAN+UBSAN);
ASAN+TSAN is rejected as incompatible. MSAN needs clang.

```bash
# GCC in WSL
xmake f -c -p linux -a x86_64 -m debug --policies=build.sanitizer.address -y
xmake -j$(nproc) && ./build/linux/x86_64/debug/ib-test

# clang in WSL, local install at $HOME/opt/llvm21 (clang 21 + libclang-rt)
export PATH="$HOME/opt/llvm21/usr/bin:$PATH"
export LD_LIBRARY_PATH="$HOME/opt/llvm21/usr/lib/x86_64-linux-gnu"
xmake f -c -p linux -a x86_64 -m debug --toolchain=clang \
  --policies=build.sanitizer.memory --cxflags="-fPIE -pie -fno-omit-frame-pointer" \
  --ldflags="-fPIE -pie" -y
xmake -j$(nproc) && ./build/linux/x86_64/debug/ib-test
```

Combinations: `--policies=build.sanitizer.address,build.sanitizer.undefined`
works; `address,thread` and `address,memory` are rejected by the compilers.
The xmake sanitizer flags are not added for zigcc (its tool kind is `zig_cxx`);
pass `--cxflags`/`--ldflags` explicitly there.

## fil-c

<https://github.com/pizlonator/fil-c> - memory-safe C/C++ compiler, clang-based.
Fil-C 0.687 is clang 20.1.8 (C++20), while this project requires clang 21 and
uses C++26, so it is outside the supported compiler range. The version check is
forced for this experiment only.

```bash
# download and unpack the Linux x86_64 release into $HOME/opt/filc
cd $HOME/opt/filc/filc-0.687-linux-x86_64
./setup.sh            # needs patchelf; the compiler still works without it
./build/bin/filcc --version
```

Full project build through xmake (fil-c's musl libc has no `execinfo.h`, which
`sys/posix/backtrace.cpp` handles through `__has_include`):

```bash
xmake f -c -p linux -a x86_64 -m debug \
  --cc=$HOME/opt/filc/filc-0.687-linux-x86_64/build/bin/filcc \
  --cxx=$HOME/opt/filc/filc-0.687-linux-x86_64/build/bin/fil++ \
  --ld=$HOME/opt/filc/filc-0.687-linux-x86_64/build/bin/fil++ \
  --cxflags="-D__clang_major__=21 -Wno-builtin-macro-redefined" -y
xmake -j$(nproc)
./build/linux/x86_64/debug/ib-test
```

Last run: build succeeded, 254/254 tests passed. Reconfigure with
`xmake f -c ...` before returning to the normal toolchains.

## safe-c

<https://github.com/safe-c-project/safe-c> - checked subset of C/C++.
Release `safe-c-v0.5.10` ships `safe-c-linux-x86_64.tar.gz`:

```bash
mkdir -p $HOME/opt/safe-c && cd $HOME/opt/safe-c
curl -fsSL -o safe-c.tar.gz https://github.com/safe-c-project/safe-c/releases/download/safe-c-v0.5.10/safe-c-linux-x86_64.tar.gz
tar xzf safe-c.tar.gz
./safe-c-linux-x86_64/bin/safec++ --version

# check only, keep your normal compiler
cd /mnt/c/Dev/cali/ib-monorepo
$HOME/opt/safe-c/safe-c-linux-x86_64/bin/safec++ -std=c++2c -I src \
  -fsyntax-only src/ib/core/str.cpp
```

The checked subset refuses raw pointers, pointer arithmetic and lowering
diagnostics, so this codebase needs adoption annotations or `__unsafe` blocks
before it can pass.

## PVS-Studio

Installed at `C:\Program Files (x86)\PVS-Studio`; the license on this machine
has expired, so analysis cannot run until it is renewed (`PVS-Studio_Cmd.exe
credentials` enters a new one).

CLI flow (imgui's CI uses the Linux `pvs-studio-analyzer`; on Windows the
equivalent is tracing the build):

```powershell
& "C:\Program Files (x86)\PVS-Studio\CLMonitor.exe" monitor
xmake -r -j8
& "C:\Program Files (x86)\PVS-Studio\CLMonitor.exe" analyze -l build\pvs.plog
& "C:\Program Files (x86)\PVS-Studio\PlogConverter.exe" -t errorfile -o build\logs build\pvs.plog
```

## SonarLint / SonarQube

There is no SonarLint CLI, but the VS Code extension bundles the language
server (`server/sonarlint-ls.jar`) and the C/C++ analyzer can be loaded from
the on-demand folder, so it can be driven headlessly over LSP:

```powershell
python tools\sonarlint_run.py src\ib\core\str.cpp
```

The client (`tools/sonarlint_run.py`) answers the SonarLint-specific requests
(`isOpenInEditor`, `listFilesInFolder`, `hasJoinedIdeLabs`, ...) and supplies
`sonarlint.pathToCompileCommands`. Two constraints on that database:

- paths must be Windows paths, so regenerate it with a Windows build
  (`xmake f -c -p windows -a x64 -m debug --toolchain=clang -y; xmake -r`);
- CFamily 6.78 rejects C++26, so use a copy with `-std=c++26` replaced by
  `-std=c++23`.

Last run on `str.cpp`: 17 code smells (S7040 escape sequences, S1121
assignment inside an expression, S6004 init-statement, S924 nested break,
S1110 redundant parentheses, plus S5945/S6022 which suggest STL types this
project does not use).

A full SonarQube analysis still needs `sonar-scanner` plus a server and token:

```powershell
sonar-scanner -Dsonar.projectKey=ib -Dsonar.host.url=<url> -Dsonar.token=<token>
```
