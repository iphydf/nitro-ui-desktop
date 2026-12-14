# Like nitro-ui-runtime/android/cmake/ImportHostCompilers.cmake: use prebuilt hermesc and shermes (staged as
# packages/nitro-hermes-compilers) instead of building host compilers, which nitro-hermes' copy of Hermes can't.
add_executable(imported-hermesc IMPORTED)
set_target_properties(imported-hermesc PROPERTIES IMPORTED_LOCATION "${NITRO_HERMESC}")
add_executable(imported-shermes IMPORTED)
set_target_properties(imported-shermes PROPERTIES IMPORTED_LOCATION "${NITRO_SHERMES}")
