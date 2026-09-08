add_library(libbdg process.cpp pipe.cpp)
add_library(bdg::libbdg ALIAS libbdg)

set_target_properties(
    libbdg
    PROPERTIES OUTPUT_NAME bdg
)

target_compile_features(libbdg PUBLIC cxx_std_23)

target_include_directories(libbdg
    PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/include
)

include(GNUInstallDirs)
install(TARGETS libbdg
EXPORT bdg-targets
LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
DIRECTORY ${PROJECT_SOURCE_DIR}/include/
DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
EXPORT bdg-targets
FILE bdg-config.cmake
NAMESPACE bdg::
DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bdg
)

