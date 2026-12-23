add_executable(tst_bookstore tst_bookstore.cpp)
target_link_libraries(tst_bookstore PRIVATE book_core Qt6::Test)
add_test(NAME tst_bookstore COMMAND tst_bookstore)
