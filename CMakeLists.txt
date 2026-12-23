cmake_minimum_required(VERSION 3.21)
project(WeatherTracker VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)   # compiles resources/resources.qrc (the images) into the program

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network Test Svg)

# Core: GUI-free logic shared by the app and the tests
add_library(WeatherCore STATIC
    src/Period.h
    src/PeriodMath.cpp
    src/PeriodMath.h
    src/WeatherDay.h
    src/Repository.cpp
    src/Repository.h
    src/Format.cpp
    src/Format.h
    src/EventTypes.h
    src/WeatherInput.cpp
    src/WeatherInput.h
    src/Units.cpp
    src/Units.h
    src/TextSize.cpp
    src/TextSize.h
    src/Stats.cpp
    src/Stats.h
    src/StatsRows.cpp
    src/StatsRows.h
    src/History.cpp
    src/History.h
    src/ChartMath.cpp
    src/ChartMath.h
    src/AppLog.cpp
    src/AppLog.h
    src/ProblemReport.cpp
    src/ProblemReport.h
    src/Theme.cpp
    src/Theme.h
    src/Records.cpp
    src/Records.h
    src/Backups.cpp
    src/Backups.h
    src/UpdateCheck.cpp
    src/UpdateCheck.h
    src/Design.h
    src/Responsive.cpp
    src/Responsive.h
    src/BannerPlan.cpp
    src/BannerPlan.h
    src/BoxBlur.cpp
    src/BoxBlur.h
)
target_include_directories(WeatherCore PUBLIC src)
target_link_libraries(WeatherCore PUBLIC Qt6::Core Qt6::Gui Qt6::Sql)

# The application
add_executable(WeatherTracker WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/AppState.cpp
    src/AppState.h
    src/PeriodSelector.cpp
    src/PeriodSelector.h
    src/MonthGridWidget.cpp
    src/MonthGridWidget.h
    src/CalendarTile.cpp
    src/CalendarTile.h
    src/Card.cpp
    src/Card.h
    src/Markers.cpp
    src/Markers.h
    src/DatePicker.cpp
    src/DatePicker.h
    src/DialogSmoke.h
    src/DayView.cpp
    src/DayView.h
    src/EarlierYearsTable.cpp
    src/EarlierYearsTable.h
    src/WeekView.cpp
    src/WeekView.h
    src/WeekStrip.cpp
    src/WeekStrip.h
    src/YearView.cpp
    src/YearView.h
    src/NumberField.cpp
    src/NumberField.h
    src/EditorView.cpp
    src/EditorView.h
    src/ChoiceGroup.cpp
    src/ChoiceRow.cpp
    src/ChoiceRow.h
    src/ChoiceGroup.h
    src/FieldError.cpp
    src/FieldError.h
    src/Confirm.cpp
    src/Confirm.h
    src/Display.cpp
    src/Display.h
    src/SettingsView.cpp
    src/SettingsView.h
    src/StatsView.cpp
    src/StatsView.h
    src/TempChart.cpp
    src/TempChart.h
    src/ChartsView.cpp
    src/ChartsView.h
    src/ChartLabels.h
    src/BarChart.cpp
    src/BarChart.h
    src/LineChart.cpp
    src/LineChart.h
    src/RecordRows.cpp
    src/RecordRows.h
    src/RecordsView.cpp
    src/RecordsView.h
    src/PanelHost.cpp
    src/PanelRow.cpp
    src/PanelRow.h
    src/PanelHost.h
    src/SearchPanel.cpp
    src/SearchPanel.h
    src/RestoreDialog.cpp
    src/RestoreDialog.h
    src/UpdateChecker.cpp
    src/UpdateChecker.h
    src/TourOverlay.cpp
    src/TourOverlay.h
    src/GuideDialog.cpp
    src/GuideDialog.h
    src/GoToDatePanel.cpp
    src/GoToDatePanel.h
    src/CrashGuard.cpp
    src/CrashGuard.h
    src/ThemeManager.cpp
    src/TitleBar.cpp
    src/TitleBar.h
    src/ThemeManager.h
    src/ClayPaint.cpp
    src/ClayPaint.h
    src/ClayStyle.cpp
    src/ClayStyle.h
    src/Artwork.cpp
    src/Artwork.h
    src/WeatherIcons.cpp
    src/WeatherIcons.h
    src/Typography.h
    src/Icons.cpp
    src/Icons.h
    src/Motion.cpp
    src/Motion.h
    src/HoverFade.cpp
    src/HoverFade.h
    src/KeyboardNav.h
    src/PageHints.h
    src/WrapLabel.h
    src/EnterKey.h
    src/UndoBar.cpp
    src/UndoBar.h
    src/ChoiceButtons.cpp
    src/ChoiceButtons.h
    src/FlowLayout.cpp
    src/FrameLog.cpp
    src/FrameLog.h
    src/FlowLayout.h
    src/Glass.cpp
    src/Glass.h
    src/FloatingBars.cpp
    src/FloatingBars.h
    src/PageArea.cpp
    src/PageArea.h
    src/PageHeader.cpp
    src/PageHeader.h
    src/CommandPanel.cpp
    src/CommandPanel.h
    src/ViewTransition.cpp
    src/ViewTransition.h
    resources/app-icon/app.rc
    resources/resources.qrc
    resources/icons.qrc
)

target_link_libraries(WeatherTracker PRIVATE Qt6::Widgets Qt6::Network Qt6::Svg WeatherCore)
if(WIN32)
    target_link_libraries(WeatherTracker PRIVATE user32 gdi32 dwmapi)   # Windows' settings; the title bar's shadow (RZ6)
endif()

# Tests
enable_testing()
add_executable(tst_periodmath tests/tst_periodmath.cpp)
target_link_libraries(tst_periodmath PRIVATE WeatherCore Qt6::Test)
add_test(NAME periodmath COMMAND tst_periodmath)

add_executable(tst_repository tests/tst_repository.cpp)
target_link_libraries(tst_repository PRIVATE WeatherCore Qt6::Test)
add_test(NAME repository COMMAND tst_repository)

add_executable(tst_format tests/tst_format.cpp)
target_link_libraries(tst_format PRIVATE WeatherCore Qt6::Test)
add_test(NAME format COMMAND tst_format)

add_executable(tst_weatherinput tests/tst_weatherinput.cpp)
target_link_libraries(tst_weatherinput PRIVATE WeatherCore Qt6::Test)
add_test(NAME weatherinput COMMAND tst_weatherinput)

add_executable(tst_units tests/tst_units.cpp)
target_link_libraries(tst_units PRIVATE WeatherCore Qt6::Test)
add_test(NAME units COMMAND tst_units)

add_executable(tst_stats tests/tst_stats.cpp)
target_link_libraries(tst_stats PRIVATE WeatherCore Qt6::Test)
add_test(NAME stats COMMAND tst_stats)

add_executable(tst_textsize tests/tst_textsize.cpp)
target_link_libraries(tst_textsize PRIVATE WeatherCore Qt6::Test)
add_test(NAME textsize COMMAND tst_textsize)

add_executable(tst_statsrows tests/tst_statsrows.cpp)
target_link_libraries(tst_statsrows PRIVATE WeatherCore Qt6::Test)
add_test(NAME statsrows COMMAND tst_statsrows)

add_executable(tst_history tests/tst_history.cpp)
target_link_libraries(tst_history PRIVATE WeatherCore Qt6::Test)
add_test(NAME history COMMAND tst_history)

add_executable(tst_chartmath tests/tst_chartmath.cpp)
target_link_libraries(tst_chartmath PRIVATE WeatherCore Qt6::Test)
add_test(NAME chartmath COMMAND tst_chartmath)

add_executable(tst_theme tests/tst_theme.cpp)
target_link_libraries(tst_theme PRIVATE WeatherCore Qt6::Test)
add_test(NAME theme COMMAND tst_theme)

add_executable(tst_records tests/tst_records.cpp)
target_link_libraries(tst_records PRIVATE WeatherCore Qt6::Test)
add_test(NAME records COMMAND tst_records)

add_executable(tst_dateparse tests/tst_dateparse.cpp)
target_link_libraries(tst_dateparse PRIVATE WeatherCore Qt6::Test)
add_test(NAME dateparse COMMAND tst_dateparse)

add_executable(tst_backups tests/tst_backups.cpp)
target_link_libraries(tst_backups PRIVATE WeatherCore Qt6::Test)
add_test(NAME backups COMMAND tst_backups)

add_executable(tst_updatecheck tests/tst_updatecheck.cpp)
target_link_libraries(tst_updatecheck PRIVATE WeatherCore Qt6::Test)
add_test(NAME updatecheck COMMAND tst_updatecheck)

add_executable(tst_filecheck tests/tst_filecheck.cpp)
target_link_libraries(tst_filecheck PRIVATE WeatherCore Qt6::Test)
add_test(NAME filecheck COMMAND tst_filecheck)

add_executable(tst_design tests/tst_design.cpp)
target_link_libraries(tst_design PRIVATE WeatherCore Qt6::Test)
add_test(NAME design COMMAND tst_design)

add_executable(tst_bannerplan tests/tst_bannerplan.cpp)
target_link_libraries(tst_bannerplan PRIVATE WeatherCore Qt6::Test)
add_test(NAME bannerplan COMMAND tst_bannerplan)

add_executable(tst_boxblur tests/tst_boxblur.cpp)
target_link_libraries(tst_boxblur PRIVATE WeatherCore Qt6::Test)
add_test(NAME boxblur COMMAND tst_boxblur)

add_executable(tst_flowlayout tests/tst_flowlayout.cpp src/FlowLayout.cpp src/FlowLayout.h)
target_link_libraries(tst_flowlayout PRIVATE WeatherCore Qt6::Widgets Qt6::Test)
add_test(NAME flowlayout COMMAND tst_flowlayout)
set_tests_properties(flowlayout PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_choicegroup tests/tst_choicegroup.cpp src/ChoiceGroup.cpp src/ChoiceGroup.h
               src/ChoiceRow.cpp src/ChoiceRow.h src/FlowLayout.cpp src/FlowLayout.h src/EnterKey.h)
target_link_libraries(tst_choicegroup PRIVATE WeatherCore Qt6::Widgets Qt6::Test)
add_test(NAME choicegroup COMMAND tst_choicegroup)
set_tests_properties(choicegroup PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")


# Tools
add_executable(bench_cells tools/bench_cells.cpp)
target_link_libraries(bench_cells PRIVATE Qt6::Widgets)

add_executable(make_demo_data tools/make_demo_data.cpp)
target_link_libraries(make_demo_data PRIVATE WeatherCore)

# Measuring program for the 1.2.0 plan (Stage 4, step 5): times drawing, glass and motion
# on this PC, and checks every screen's layout against the design rules. Never shipped,
# and only built when asked for:
#   cmake --build build-release --target wt_measure
# Run 1: .\build-release\wt_measure.exe   Run 2 (frame timing): add --timing
# Layout check: .\build-release\wt_measure.exe --layout
get_target_property(WT_APP_SOURCES WeatherTracker SOURCES)
list(REMOVE_ITEM WT_APP_SOURCES src/main.cpp resources/app-icon/app.rc)
add_executable(wt_measure EXCLUDE_FROM_ALL tools/wt_measure.cpp tools/layout_check.cpp ${WT_APP_SOURCES})
target_link_libraries(wt_measure PRIVATE Qt6::Widgets Qt6::Network Qt6::Test Qt6::Svg WeatherCore)
if(WIN32)
    target_link_libraries(wt_measure PRIVATE user32 gdi32 dwmapi dxgi)   # screen-refresh tests
endif()
