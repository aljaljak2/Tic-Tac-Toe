add_library(ttt_core STATIC
    Types.h
    Types.cpp
    Board.h
    Board.cpp
    Game.h
    Game.cpp
    GameManager.h
    GameManager.cpp
    Logging.h
    Logging.cpp
)
target_include_directories(ttt_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ttt_core PUBLIC Qt6::Core PRIVATE ttt_warnings)

