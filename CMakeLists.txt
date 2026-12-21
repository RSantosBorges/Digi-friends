cmake_minimum_required(VERSION 3.20)
project(DigiFriends VERSION 1.5.0 LANGUAGES NONE)

find_program(CARGO_EXECUTABLE cargo REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(DIGI_ZIG_EXECUTABLE zig)
# Prefer the project-local asset pack on fresh builds. Keep legacy layouts
# and an explicit -DDIGI_ASSET_ROOT working for existing installations.
set(digi_default_asset_root "${CMAKE_CURRENT_SOURCE_DIR}/src/assets")
if(NOT IS_DIRECTORY "${digi_default_asset_root}")
  set(digi_default_asset_root "${CMAKE_CURRENT_SOURCE_DIR}/arte-local")
endif()
set(DIGI_ASSET_ROOT "${digi_default_asset_root}" CACHE PATH "Artwork tree")
set(DIGI_WINDOWS_ARCH "x86_64-pc-windows-gnu")
set(cargo_dir "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(manifest "${CMAKE_CURRENT_SOURCE_DIR}/Cargo.toml")
set(bundles "${CMAKE_CURRENT_BINARY_DIR}/bundles")
set(assemble "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble.py")
set(content "${CMAKE_CURRENT_SOURCE_DIR}/content")
file(GLOB_RECURSE rust_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.rs"
    "${CMAKE_CURRENT_SOURCE_DIR}/linux/*.rs"
    "${CMAKE_CURRENT_SOURCE_DIR}/windows/src/*.rs")
set(core_inputs "${manifest}" "${CMAKE_CURRENT_SOURCE_DIR}/Cargo.lock"
    "${content}/legado.json" "${content}/novas.json"
    "${content}/en.json" "${content}/es.json" ${rust_sources})

include(CTest)
if(BUILD_TESTING)
  add_test(NAME engine
    COMMAND "${CARGO_EXECUTABLE}" test --locked --manifest-path "${manifest}" --target-dir "${cargo_dir}")
endif()

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
  set(host_library "${cargo_dir}/release/libdigi_friends_core.so")
  set(host_static "${cargo_dir}/release/libdigi_friends_core.a")
  add_custom_command(OUTPUT "${host_library}" "${host_static}"
    COMMAND "${CARGO_EXECUTABLE}" build --locked --release --manifest-path "${manifest}" --target-dir "${cargo_dir}"
    DEPENDS ${core_inputs}
    VERBATIM)
  add_custom_target(digi-core ALL DEPENDS "${host_library}" "${host_static}")
  add_custom_target(digi-cosmic
    COMMAND "${Python3_EXECUTABLE}" -B "${assemble}" cosmic
      --art "${DIGI_ASSET_ROOT}" --output "${bundles}/DigiFriends-COSMIC" --library "${host_library}"
    DEPENDS digi-core
    VERBATIM)
  enable_language(C)
  set(digi_launcher_dir "${CMAKE_CURRENT_SOURCE_DIR}/linux/launcher")
  set(digi_linux_embed "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_linux.py")
  set(digi_linux_payload "${CMAKE_CURRENT_BINARY_DIR}/generated/digi-linux-payload.c")
  file(GLOB_RECURSE digi_linux_art CONFIGURE_DEPENDS "${DIGI_ASSET_ROOT}/cosmic/*.png")
  add_custom_command(OUTPUT "${digi_linux_payload}"
    COMMAND "${Python3_EXECUTABLE}" -B "${digi_linux_embed}"
      --art "${DIGI_ASSET_ROOT}" --library "${host_library}" --output "${digi_linux_payload}"
    DEPENDS "${digi_linux_embed}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/artwork.py"
      "${host_library}" ${digi_linux_art}
      "${digi_launcher_dir}/bootstrap.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/linux/cosmic/digifriends.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/linux/generic/digi_generic.py"
    VERBATIM)
  add_executable(digi-linux EXCLUDE_FROM_ALL linux/launcher/main.c "${digi_linux_payload}")
  add_dependencies(digi-linux digi-core)
  target_include_directories(digi-linux PRIVATE "${digi_launcher_dir}")
  target_link_libraries(digi-linux PRIVATE "${CMAKE_DL_LIBS}")
  set_target_properties(digi-linux PROPERTIES
    OUTPUT_NAME digi-friends RUNTIME_OUTPUT_DIRECTORY "${bundles}/Linux"
    C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
  option(DIGI_WITH_KDE "Build the Qt/QML plugin for Plasma" OFF)
  if(DIGI_WITH_KDE)
    enable_language(CXX)
    find_package(Qt6 REQUIRED COMPONENTS Core Qml)
    add_library(digi_plasma MODULE linux/kde/qt-engine.cpp)
    set_target_properties(digi_plasma PROPERTIES AUTOMOC ON CXX_STANDARD 17)
    target_link_libraries(digi_plasma PRIVATE Qt6::Core Qt6::Qml "${host_static}" "${CMAKE_DL_LIBS}")
    add_dependencies(digi_plasma digi-core)
    add_custom_target(digi-kde
      COMMAND "${Python3_EXECUTABLE}" -B "${assemble}" kde
        --art "${DIGI_ASSET_ROOT}" --output "${bundles}/DigiFriends-KDE"
        --library "$<TARGET_FILE:digi_plasma>"
      DEPENDS digi_plasma
      VERBATIM)
  endif()
endif()

if(DIGI_ZIG_EXECUTABLE)
  set(win_library "${cargo_dir}/${DIGI_WINDOWS_ARCH}/release/libdigi_friends_core.a")
  add_custom_command(OUTPUT "${win_library}"
    COMMAND "${CARGO_EXECUTABLE}" rustc --locked --release --lib --crate-type staticlib
      --target "${DIGI_WINDOWS_ARCH}" --manifest-path "${manifest}" --target-dir "${cargo_dir}"
    DEPENDS "${core_inputs}"
    VERBATIM)
  add_custom_target(digi-windows
    COMMAND "${Python3_EXECUTABLE}" -B "${assemble}" windows
      --art "${DIGI_ASSET_ROOT}" --output "${bundles}/Windows" --library "${win_library}" --zig "${DIGI_ZIG_EXECUTABLE}"
    DEPENDS "${win_library}"
    VERBATIM)
else()
  message(STATUS "Zig not found. Set DIGI_ZIG_EXECUTABLE to enable digi-windows.")
endif()
