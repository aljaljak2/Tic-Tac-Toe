add_executable(ttt_gui
    main.cpp
    MainWindow.h
    MainWindow.cpp
)
target_link_libraries(ttt_gui PRIVATE ttt_core ttt_warnings Qt6::Widgets)