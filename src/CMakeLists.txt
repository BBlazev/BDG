add_library(libbdg libbdg.cpp)
add_library(bdg::libbdg ALIAS libbdg)

set_target_properties(
    libbdg
    PROPERTIES OUTPUT_NAME bdg
)

target_compile_features(libbdg PUBLIC cxx_std_23)

target_include_directories(
    libbdg
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include
    PUBLIC ${CMAKE_SOURCE_DIR}/include
)