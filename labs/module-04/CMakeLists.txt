set(M04_IMPL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/reference/src CACHE PATH "Thu muc chua quad.c")
set(INC ${CMAKE_CURRENT_SOURCE_DIR}/spec/include)

labs_test(m04_quad ${M04_IMPL_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/spec/test/test_quad.c SOURCES quad.c INCLUDES ${INC})
