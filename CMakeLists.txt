name: Build ASI (32-bit)

on:
  push:
    branches: [ "**" ]
  pull_request:
  workflow_dispatch:

permissions:
  contents: read

jobs:
  build:
    runs-on: windows-latest
    steps:
      - name: Checkout sources
        uses: actions/checkout@v4
        with:
          submodules: recursive

      - name: Install 32-bit MinGW toolchain
        uses: msys2/setup-msys2@v2
        with:
          msystem: MINGW32
          update: true
          install: >-
            mingw-w64-i686-toolchain
            mingw-w64-i686-cmake
            mingw-w64-i686-ninja
            git

      - name: Configure
        shell: msys2 {0}
        run: |
          cmake -S . -B build -G "Ninja" \
            -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
            -DCMAKE_C_COMPILER=/mingw32/bin/gcc.exe \
            -DCMAKE_CXX_COMPILER=/mingw32/bin/g++.exe \
            -DCMAKE_MAKE_PROGRAM=/mingw32/bin/ninja.exe \
            -DUPX=OFF -DALLOWRENAME=OFF

      - name: Build
        shell: msys2 {0}
        run: cmake --build build --config Release --parallel 2

      - name: Collect ASI
        shell: pwsh
        run: |
          Write-Host "=== Produced binaries in build ==="
          Get-ChildItem -Path build -Recurse -Include *.asi,*.dll,*.exe,*.a | Select-Object FullName, Length | Format-Table -AutoSize
          $bin = Get-ChildItem -Path . -Recurse -Filter *.asi | Where-Object { $_.FullName -notmatch '\\artifacts\\' } | Select-Object -First 1
          if (-not $bin) {
            $bin = Get-ChildItem -Path build -Recurse -Filter *.dll |
              Where-Object { $_.Name -notmatch '^(lib|Qt|SDL|glfw|imgui|d3d)' } |
              Sort-Object Length -Descending |
              Select-Object -First 1
          }
          if (-not $bin) { throw 'Build finished but no .asi or .dll file was produced.' }
          New-Item -ItemType Directory -Force -Path artifacts | Out-Null
          Copy-Item $bin.FullName artifacts/SilentAim.asi -Force

      - name: Upload ASI artifact
        uses: actions/upload-artifact@v4
        with:
          name: SilentAim-ASI-win32
          path: artifacts/SilentAim.asi
          if-no-files-found: error
