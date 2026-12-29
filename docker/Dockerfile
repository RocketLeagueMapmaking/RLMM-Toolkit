# escape=`

# Build environment for RLMM Toolkit, matching .github/workflows/release.yml.
# The image holds only the tools. The repo is mounted at C:\src when the container runs,
# and the finished app is written to its dist folder.
#
#   docker build -t rlmm-toolkit-build -m 4g docker
#   docker run --rm -m 4g -v "${PWD}:C:\src" rlmm-toolkit-build

# ltsc2022 runs on any Windows 11 host. ltsc2025 needs Windows 11 24H2 or later.
ARG WINDOWS=ltsc2022
FROM mcr.microsoft.com/dotnet/framework/runtime:4.8.1-windowsservercore-${WINDOWS}

SHELL ["cmd", "/S", "/C"]

# Qt's tools and Python need the Visual C++ runtime. Exit code 3010 means "reboot required".
RUN curl -fSL -o C:\setup.exe https://aka.ms/vc14/vc_redist.x64.exe `
 && powershell -NoProfile -Command "$p = Start-Process C:\setup.exe '/install /quiet /norestart' -Wait -PassThru; if ($p.ExitCode -notin 0, 3010) { exit $p.ExitCode }" `
 && del C:\setup.exe

# Visual Studio 2026 Build Tools: MSBuild, the v145 toolset and the Windows SDK.
RUN curl -fSL -o C:\setup.exe https://aka.ms/vs/18/stable/vs_buildtools.exe `
 && powershell -NoProfile -Command "$p = Start-Process C:\setup.exe '--quiet --wait --norestart --nocache --installPath C:\BuildTools --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 --add Microsoft.VisualStudio.Component.Windows11SDK.26100' -Wait -PassThru; if ($p.ExitCode -notin 0, 3010) { exit $p.ExitCode }" `
 && del C:\setup.exe

# Qt, from the same source as install-qt-action in CI. Python is only needed for this step.
# aqtinstall 3.3.0 cannot install Qt 6.11 or later on Windows.
ARG QT_VERSION=6.10.2
RUN curl -fSL -o C:\python.zip https://www.nuget.org/api/v2/package/python/3.13.17 `
 && mkdir C:\python `
 && tar -xf C:\python.zip -C C:\python `
 && C:\python\tools\python.exe -m pip install --no-cache-dir aqtinstall==3.3.0 `
 && C:\python\tools\python.exe -m aqt install-qt --outputdir C:\Qt windows desktop %QT_VERSION% win64_msvc2022_64 `
 && rmdir /s /q C:\python `
 && del C:\python.zip

ENV QT_ROOT_DIR=C:\Qt\${QT_VERSION}\msvc2022_64
RUN setx /M PATH "%PATH%;C:\BuildTools\MSBuild\Current\Bin;%QT_ROOT_DIR%\bin"

# Shown on the splash screen and compared with the latest GitHub release at startup.
ENV APP_VERSION=0.0.0-dev

# Builds in a copy inside the container, because writing MSVC's .pdb files can fail on mounted
# folders. This also keeps the host's x64 folder untouched. Robocopy's codes below 8 are successes.
#
# The dist folder is also made in here, and then mirrored to the host. Deleting the one on the host
# and making it again fails with "Access is denied" if a program there still has the folder open.
WORKDIR C:\build
CMD robocopy C:\src C:\build /MIR /XD .git .vs x64 dist /XF *.user /NFL /NDL /NJH /NJS `
  & (if errorlevel 8 exit 1) `
  & msbuild RLMMToolkit.slnx /m /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 /p:AppVersion=%APP_VERSION% /p:QtInstall=%QT_ROOT_DIR% `
 && (if exist dist rmdir /s /q dist) `
 && mkdir dist `
 && copy /y x64\Release\RLMMToolkit.exe dist\ `
 && copy /y x64\Release\RLMMUpdater.exe dist\ `
 && copy /y external\qlementine-icons\LICENSE dist\LICENSE-qlementine-icons.txt `
 && windeployqt dist\RLMMToolkit.exe --release --no-translations `
 && (robocopy dist C:\src\dist /MIR /R:5 /W:1 /NFL /NDL /NJH /NJS /NP & if errorlevel 8 (exit 1) else exit 0)