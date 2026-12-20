idf_component_register(
    SRCS main.cpp
    REQUIRES esp_app_format plotter_remote ui jc3248_board jc3248_sound lvgl esp_event nvs_flash log)
