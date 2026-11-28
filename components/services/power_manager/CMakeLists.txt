idf_component_register(
        SRCS "power_manager.c"
        INCLUDE_DIRS "include"
        PRIV_REQUIRES event_bus log
)