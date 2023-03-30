add_subdirectory(misc)

find_package(pjsip REQUIRED)

add_executable(sksip_server)

target_sources(sksip_server
    PRIVATE
        siprtpjitter_server.c
)

target_link_libraries(sksip_server
    PRIVATE
        pjsip::pjsip
)

install(
    TARGETS sksip_server
    COMPONENT sip_server
)

set_property(GLOBAL PROPERTY sksip_server_version 3.10.0)
