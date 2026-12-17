idf_component_register(SRCS "main.c" "tp_config.c" "setup_mode.c"
                       INCLUDE_DIRS "."
                       REQUIRES pad_core drum_synth esp_adc driver esp_timer nvs_flash esp_wifi esp_netif esp_event esp_http_server
                       EMBED_TXTFILES "setup_page.html")
