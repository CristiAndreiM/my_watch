idf_component_register(
    SRCS "watch_face.c"
    INCLUDE_DIRS "include"
    REQUIRES display_driver
    PRIV_REQUIRES power_manager
)