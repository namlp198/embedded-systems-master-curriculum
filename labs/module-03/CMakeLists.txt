set(M03_IMPL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/reference/src CACHE PATH "Thu muc chua debounce.c")
set(INC ${CMAKE_CURRENT_SOURCE_DIR}/spec/include)

labs_test(m03_debounce ${M03_IMPL_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/spec/test/test_debounce.c SOURCES debounce.c INCLUDES ${INC})
