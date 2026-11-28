cmake_minimum_required(VERSION 3.21)
project(BonatesQtStyle VERSION 1.0 LANGUAGES CXX)
# Bonates Qt Style: dark editor styles for Qt 6 Widgets in four variants
# (bonates-qt-style, bonates-qt-style-mint, bonates-qt-style-phosphor, bonates-qt-style-alt).
#   PanelStyle      static library: the styles, the panel widgets and the fonts.
#   bonatesqtstyle  Qt style plugin, written to <build>/plugins/styles.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
set(CMAKE_AUTOMOC ON)

add_library(PanelStyle STATIC
  src/panel_style.h src/panel_style.cpp
  src/panels.h src/panels.cpp
  src/engines/main_style.h src/engines/main_style.cpp
  src/engines/alt_style.h src/engines/alt_style.cpp
  src/engines/fonts.h src/engines/fonts.cpp)
add_library(BonatesQtStyle::PanelStyle ALIAS PanelStyle)
target_include_directories(PanelStyle PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(PanelStyle PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets)
set_target_properties(PanelStyle PROPERTIES POSITION_INDEPENDENT_CODE ON)
# IBM Plex Sans, IBM Plex Mono and Barlow Condensed (SIL Open Font License).
qt_add_resources(PanelStyle bonates_fonts PREFIX /bonates FILES
  fonts/BarlowCondensed-Medium.ttf fonts/BarlowCondensed-SemiBold.ttf
  fonts/IBMPlexSans-Regular.ttf fonts/IBMPlexSans-Medium.ttf fonts/IBMPlexSans-SemiBold.ttf
  fonts/IBMPlexMono-Regular.ttf fonts/IBMPlexMono-Medium.ttf)

qt_add_plugin(bonatesqtstyle CLASS_NAME BonatesStylePlugin plugin/style_plugin.cpp)
target_link_libraries(bonatesqtstyle PRIVATE PanelStyle)
set_target_properties(bonatesqtstyle PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/styles)
