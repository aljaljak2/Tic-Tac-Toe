function(ttt_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ttt_core ttt_warnings Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    # Qt Test's own watchdog thread is reported as a leak. Data races are still reported.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "TSAN_OPTIONS=report_thread_leaks=0")
endfunction()

ttt_add_test(test_game)
ttt_add_test(test_manager)

