# RLMM Toolkit

## Cool beans

Qt 6.11.0 (6.10.2 in pipeline)

NSIS
Add NSIS to path

# Once after cloning, downloads the icons
git submodule update --init

# Once, or when the Dockerfile changes (downloads several GB)
docker build -t rlmm-toolkit-build -m 4g docker

# Every build
docker run --rm -m 4g -e APP_VERSION=0.0.8-dev -v "${PWD}:C:\src" rlmm-toolkit-build