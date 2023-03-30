option(SK_SIP_USE_OLD_CLI_ARGUMENTS "Use the old CLI arguments in the SIP test" NO)

find_package(pjsip REQUIRED)

add_executable(siprtpjitter_client)

target_sources(
    siprtpjitter_client
    PRIVATE
        src/siprtpjitter_client.c
        src/utils.c
        $<IF:$<BOOL:${SK_SIP_USE_OLD_CLI_ARGUMENTS}>,src/old_cli_argument_parsing.c,src/cli_argument_parsing.c>
)

target_link_libraries(
    siprtpjitter_client
    PRIVATE
        pjsip::pjsip
)

target_link_options(
    siprtpjitter_client
    PRIVATE
        -w
)

install(TARGETS siprtpjitter_client)
