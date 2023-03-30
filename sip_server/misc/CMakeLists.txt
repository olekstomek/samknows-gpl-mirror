install(
    FILES sysusers
    DESTINATION ${systemd_SYSUSERS_DIR}
    COMPONENT sip_server
    RENAME sksip_server.conf
)
