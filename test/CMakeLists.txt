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

add_executable(test_price_ladder
  unit/test_price_ladder.cpp
)

add_executable(test_order_map
  unit/test_order_map.cpp
)

add_executable(test_lob_engine
  unit/test_lob_engine.cpp
)

target_link_libraries(test_price_ladder
  PRIVATE
    itch
    GTest::gtest_main
)

target_link_libraries(test_order_map
  PRIVATE
    itch
    GTest::gtest_main
)

target_link_libraries(test_lob_engine
  PRIVATE
    itch
    GTest::gtest_main
)

if(APPLE)
  set_target_properties(test_decoder PROPERTIES
    BUILD_RPATH "$<TARGET_FILE_DIR:GTest::gtest_main>"
  )
  set_target_properties(test_price_ladder PROPERTIES
    BUILD_RPATH "$<TARGET_FILE_DIR:GTest::gtest_main>"
  )
  set_target_properties(test_order_map PROPERTIES
    BUILD_RPATH "$<TARGET_FILE_DIR:GTest::gtest_main>"
  )
  set_target_properties(test_lob_engine PROPERTIES
    BUILD_RPATH "$<TARGET_FILE_DIR:GTest::gtest_main>"
  )
endif()

add_test(NAME test_decoder COMMAND test_decoder)
add_test(NAME test_price_ladder COMMAND test_price_ladder)
add_test(NAME test_order_map COMMAND test_order_map)
add_test(NAME test_lob_engine COMMAND test_lob_engine)

