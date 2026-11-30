idf_component_register(
    SRCS
        "main.cpp"
        "Application.cpp"
        "ClockDesign/LocomotiveClockDesignV2.cpp"
        "Display.cpp"
        "MessageScreen.cpp"
        "ScreenManager.cpp"
        "TimeService.cpp"
        "WifiManager.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_event esp_netif esp_wifi nvs_flash
    EMBED_FILES "ClockDesign/locomotive_clock_v2_background_i8.bin"
)
