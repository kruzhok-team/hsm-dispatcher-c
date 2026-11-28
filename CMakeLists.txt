# -----------------------------------------------------------------------------
# The Cyberiada C/C++ simple dispatcher
#
# The build: the test and the Debian package of the dispatcher sources
#
# Copyright (C) 2026 Alexey Fedoseev <aleksey@fedoseev.net>
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 3 of the License, or (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with this program. If not, see https://www.gnu.org/licenses/
#
# -----------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.16)

# the code generators copy the sources into their programs: the package
# installs the sources, the build compiles the test only
project(hsm-dispatcher-c VERSION 0.1.0 LANGUAGES C)

set(SOURCE_INSTALL_DIR "share/hsm-dispatcher-c")
set(DOC_INSTALL_DIR "share/doc/hsm-dispatcher-c")
# the package directories do not follow the umask of the build
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
    GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/hsm.c
              ${CMAKE_CURRENT_SOURCE_DIR}/hsm.h
        DESTINATION ${SOURCE_INSTALL_DIR})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/README.md
              ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
        DESTINATION ${DOC_INSTALL_DIR})
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/debian-copyright
        DESTINATION ${DOC_INSTALL_DIR} RENAME copyright)

# a small depth makes the test reach the depth guard
add_executable(hsm_test test/hsm_test.c hsm.c)
target_include_directories(hsm_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(hsm_test PRIVATE CYB_MAX_DEPTH=4)
set_target_properties(hsm_test PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(hsm_test PRIVATE -Wall -Wextra -pedantic -Werror)
endif()

enable_testing()
add_test(NAME dispatcher COMMAND hsm_test)

configure_file("${PROJECT_SOURCE_DIR}/HsmDispatcherCPackOptions.cmake.in"
               "${PROJECT_BINARY_DIR}/HsmDispatcherCPackOptions.cmake"
               @ONLY)
set(CPACK_PROJECT_CONFIG_FILE "${PROJECT_BINARY_DIR}/HsmDispatcherCPackOptions.cmake")

include(CPack)
