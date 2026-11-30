#
# MIT License
#
#           ░░░░░░░
#          ░██▓▓▓▓▒
# ░▓▓▓▓▓▓░ ░█▓░░░    ▓▓▒▓█ ▒█▒   ██░ ░▓▓▒▓██▓
# ▒█▓░░░░░ ▒██▓▓▓█▓  ██▓   ▓█▓   ██░ ▒██░  ▓█▒
#  ░▒▓▓██▒       ██▒ ██░   ▓█▓   ██░ ▒█▓   ▓█▒
# ▒▓▒░░▒█▓ ▒█▓▒▒▓█▓  ██░   ▒██▒░▒██░ ▒█▓   ▓█▒
#  ░▒▒▒▒░   ░▒▒▒▒░   ▒▒░    ░▒▒▒ ▒▒░ ░▒▒   ░▒░
#
# Copyright (c) 2026 Evgenii Sopov
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
# Original repository: https://github.com/sea5kg/s5run
#

file(GLOB ALL_TESTS
     "test_*.cpp"
)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY tests)

list (APPEND TEST_S5RUN_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../")

list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/engine/s5run_variable.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/engine/s5run_engine_quickjs.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/server/s5run_variable_wire.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/protocol/s5run_protocol.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/protocol/s5run_channel.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/generators/s5run_schema_options.cpp")
list (APPEND TEST_S5RUN_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/generators/s5run_schema.cpp")
list (APPEND TEST_S5RUN_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/include/")
list (APPEND TEST_S5RUN_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/s5run/")
list (APPEND TEST_S5RUN_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/third_party/")
list (APPEND TEST_S5RUN_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../src/third_party/quickjs/")

include_directories(${TEST_S5RUN_INCLUDE_DIRS})

foreach(_TEST ${ALL_TESTS})
  get_filename_component(TEST_NAME ${_TEST} NAME_WE)
  add_executable(${TEST_NAME}
    ${_TEST}
    ${TEST_S5RUN_SOURCES}
  )
  target_link_libraries(${TEST_NAME} -lpthread -lssl -lcrypto quickjs_static ${WSJCPP_LIBRARIES})

  add_test(
    NAME ${TEST_NAME}
    COMMAND $<TARGET_FILE:${TEST_NAME}> $<TARGET_FILE:s5run>
  )
  message(${CMAKE_CURRENT_BINARY_DIR}/tests)
  set_target_properties (${TEST_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY tests)
endforeach()
