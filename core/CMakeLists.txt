add_library(horizon_core STATIC
    src/version.cpp
    src/error.cpp
    src/process.cpp
    src/module.cpp
    src/dll.cpp
    src/architecture.cpp
    src/injector.cpp
)
target_include_directories(horizon_core PUBLIC include)
target_compile_features(horizon_core PUBLIC cxx_std_23)
target_link_libraries(horizon_core PRIVATE horizon_options)