idf_component_register(
    SRCS
        "main.cpp"
        "Application.cpp"
        "ClockScreen.cpp"
        "Display.cpp"
        "MessageScreen.cpp"
        "ScreenManager.cpp"
        "TimeService.cpp"
        "WifiManager.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_event esp_netif esp_wifi nvs_flash
)
