#!/bin/bash
set -e

PROJ_ROOT="$(pwd)"
BUILD_DIR="${PROJ_ROOT}/build"

# 创建 build 目录
if [ ! -d "${BUILD_DIR}" ]; then
    mkdir "${BUILD_DIR}"
fi

# 清空 build
rm -rf "${BUILD_DIR:?}"/*

# 编译
cd "${BUILD_DIR}"
cmake ..
make
cd "${PROJ_ROOT}"

# 目标路径
INC_DIR="/usr/local/include/mymuduo"
LIB_DST="/usr/local/lib"

if [ ! -d "${INC_DIR}" ]; then
    sudo mkdir -p "${INC_DIR}"
fi

# 拷贝头文件
for header in "${PROJ_ROOT}"/*.h; do
    if [ -f "${header}" ]; then
        sudo cp "${header}" "${INC_DIR}"
    fi
done

# 校验库文件存在
LIB_SRC="${PROJ_ROOT}/lib/libmymuduo.so"
if [ ! -f "${LIB_SRC}" ]; then
    echo "Error: ${LIB_SRC} not found!"
    exit 1
fi

# 拷贝 so
sudo cp "${LIB_SRC}" "${LIB_DST}"

# 更新动态链接缓存，分开写 echo
sudo ldconfig
echo "install done"
