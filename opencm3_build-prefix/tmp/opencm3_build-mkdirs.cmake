# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/workspaces/stm32_pm2025/libopencm3"
  "/workspaces/stm32_pm2025/opencm3_build-prefix/src/opencm3_build-build"
  "/workspaces/stm32_pm2025/opencm3_build-prefix"
  "/workspaces/stm32_pm2025/opencm3_build-prefix/tmp"
  "/workspaces/stm32_pm2025/opencm3_build-prefix/src/opencm3_build-stamp"
  "/workspaces/stm32_pm2025/opencm3_build-prefix/src"
  "/workspaces/stm32_pm2025/opencm3_build-prefix/src/opencm3_build-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/workspaces/stm32_pm2025/opencm3_build-prefix/src/opencm3_build-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/workspaces/stm32_pm2025/opencm3_build-prefix/src/opencm3_build-stamp${cfgdir}") # cfgdir has leading slash
endif()
