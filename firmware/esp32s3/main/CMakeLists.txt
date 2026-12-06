idf_component_register(
    SRCS "app_main.cpp" "esp_hal.cpp"
    INCLUDE_DIRS "."
    PRIV_INCLUDE_DIRS "../../../include"
    REQUIRES driver esp_timer nvs_flash esp_eth esp_netif esp_event
)
