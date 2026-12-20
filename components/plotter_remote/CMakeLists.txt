# The plotter's touch screen (ESP32Klipper/components/ui) as a remote:
# kl::UiBackend on the plotter's Moonraker API over WiFi (WebSocket, as
# Mainsail does), the WiFi station, card files, sounds and the splash
# screen.  Used by jc3248-remote and cyd32-remote; their main declares the
# WebSocket client (idf_component.yml).
idf_component_register(SRCS src/remote_backend.cpp src/remote_chime.cpp src/remote_files.cpp
                            src/remote_splash.cpp src/remote_wifi.cpp
                            src/splash_logo.c src/splash_logo_l.c
                       INCLUDE_DIRS include
                       REQUIRES ui json esp_wifi esp_netif esp_event
                                nvs_flash esp_timer heap log freertos
                                esp_websocket_client esp_http_client)
