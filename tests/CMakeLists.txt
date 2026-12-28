add_executable(roundtrip roundtrip.c)
target_link_libraries(roundtrip PRIVATE faac faad3)
target_compile_definitions(roundtrip PRIVATE MAX_CHANNELS=${FAAC_MAX_CHANNELS})

add_test(NAME roundtrip COMMAND roundtrip)
