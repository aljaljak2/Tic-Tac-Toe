function(ttt_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ttt_core ttt_warnings Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

ttt_add_test(test_game)

