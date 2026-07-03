QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    core/boss_battle.cpp \
    core/maze_manager.cpp \
    core/dp_resource.cpp \
    core/maze_backtrack.cpp \
    core/maze_base.cpp \
    core/maze_branch_bound.cpp \
    core/maze_divide_conquer.cpp \
    core/maze_greedy_mst.cpp \
    main.cpp \
    ui/mainwindow.cpp \
    ui/page_boss_battle.cpp \
    ui/page_dp_resource.cpp \
    ui/page_home.cpp \
    ui/page_maze_compare.cpp \
    ui/page_maze_generate.cpp \
    ui/page_play_test.cpp \
    ui/widgets/boss_battle_widget.cpp \
    ui/widgets/maze_grid_widget.cpp

HEADERS += \
    core/boss_battle.h \
    core/dp_resource.h \
    core/maze_manager.h \
    core/maze_backtrack.h \
    core/maze_base.h \
    core/maze_branch_bound.h \
    core/maze_divide_conquer.h \
    core/maze_greedy_mst.h \
    ui/mainwindow.h \
    ui/page_boss_battle.h \
    ui/page_dp_resource.h \
    ui/page_home.h \
    ui/page_maze_compare.h \
    ui/page_maze_generate.h \
    ui/page_play_test.h \
    ui/widgets/boss_battle_widget.h \
    ui/widgets/maze_grid_widget.h

FORMS += \
    ui/mainwindow.ui \
    ui/page_boss_battle.ui \
    ui/page_dp_resource.ui \
    ui/page_home.ui \
    ui/page_maze_compare.ui \
    ui/page_maze_generate.ui \
    ui/page_play_test.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
