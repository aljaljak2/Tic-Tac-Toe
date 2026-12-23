function(ttt_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ttt_core ttt_warnings Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    # Qt Test's own watchdog thread is reported as a leak. Data races are still reported.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "TSAN_OPTIONS=report_thread_leaks=0")
endfunction()

ttt_add_test(test_game)
ttt_add_test(test_manager)
ttt_add_test(test_logging)
# Run the demo scripts too, so they cannot stop working without anyone noticing.
add_test(NAME demo_win_game COMMAND ttt_console ${CMAKE_SOURCE_DIR}/demo/win_game.txt)
set_tests_properties(demo_win_game PROPERTIES PASS_REGULAR_EXPRESSION "X won")
add_test(NAME demo_invalid_moves COMMAND ttt_console ${CMAKE_SOURCE_DIR}/demo/invalid_moves.txt)
set_tests_properties(demo_invalid_moves PROPERTIES PASS_REGULAR_EXPRESSION "already taken")

