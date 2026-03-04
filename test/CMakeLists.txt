cmake_minimum_required(VERSION 3.25)

find_package(GTest CONFIG REQUIRED)

add_executable(test_decoder
  unit/test_decoder.cpp
)

target_link_libraries(test_decoder
  PRIVATE
    itch
    GTest::gtest_main
)

# On macOS, add rpath so the test executable can find GTest dylibs at runtime
# (needed when using shared GTest from Anaconda/Homebrew)
if(APPLE)
  set_target_properties(test_decoder PROPERTIES
    BUILD_RPATH "$<TARGET_FILE_DIR:GTest::gtest_main>"
  )
endif()

add_test(NAME test_decoder COMMAND test_decoder)


