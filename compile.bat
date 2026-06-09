@echo off
setlocal
cd /d "%~dp0"

set "W64DEVKIT=E:\w64devkit"
set "PATH=%W64DEVKIT%\bin;%PATH%"
set "CXX=%W64DEVKIT%\bin\g++"
set "WINDRES=%W64DEVKIT%\bin\windres"

set CXXFLAGS=-std=c++17 -O2 -static -static-libgcc -static-libstdc++ -D_WIN32 -DUNICODE -Isrc -IE:\w64devkit\include -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include\c++ -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include\c++\x86_64-w64-mingw32 -IE:\w64devkit\lib\gcc\x86_64-w64-mingw32\16.1.0\include

set LDFLAGS=-lAdvapi32 -lntdll -lcomctl32 -lcomdlg32

set SRC=src\core\platform.cpp src\core\config.cpp src\core\logging.cpp src\system\registry.cpp src\system\service_manager.cpp src\system\process.cpp src\security\hde64.cpp src\security\rtcore64.cpp src\security\winio64.cpp src\security\dse_rtcore.cpp src\security\dse_hook.cpp src\vbs\vbs_manager.cpp src\launcher.cpp

echo.
echo ============================================
echo  J4valoader Refactored Build
echo  Using w64devkit from %W64DEVKIT%
echo  Working dir: %CD%
echo ============================================
echo.

echo [*] Compiling %SRC% ...
echo.

"%CXX%" %CXXFLAGS% -o launcher.exe %SRC% %LDFLAGS%

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [+] Build successful: launcher.exe
    echo.
    dir launcher.exe
) else (
    echo.
    echo [-] Build FAILED! Check errors above.
)

echo.
pause
endlocal