add_library(ttt_core STATIC
    Types.h
    Board.h
    Board.cpp
    Game.h
    Game.cpp
    GameManager.h
    GameManager.cpp
)
target_include_directories(ttt_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ttt_core PUBLIC Qt6::Core PRIVATE ttt_warnings)

