# Guition JC3248W535 speaker: the board's I2S amplifier (BCLK 42, LRCLK 2,
# DOUT 41).  Used by jc3248-remote; the display, touch and microSD card are
# ESP32Klipper's components/jc3248_board.  ESP32-S3 only.
if(IDF_TARGET STREQUAL "esp32s3")
    set(JC3248_SOUND_SRCS src/jc3248_sound.cpp)
else()
    set(JC3248_SOUND_SRCS)
endif()
idf_component_register(SRCS ${JC3248_SOUND_SRCS}
                       INCLUDE_DIRS include
                       REQUIRES esp_driver_i2s freertos)
