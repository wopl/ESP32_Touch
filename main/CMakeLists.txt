idf_component_register(
    SRCS
        "main.cpp"
        "Application.cpp"
        "ClockDesign/AviatorClockDesign.cpp"
        "ClockDesign/LocomotiveClockDesignV2.cpp"
        "Display.cpp"
        "MessageScreen.cpp"
        "ScreenManager.cpp"
        "TimeService.cpp"
        "WifiManager.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_event esp_netif esp_wifi nvs_flash
    EMBED_FILES
        "ClockDesign/aviator_clock_background_rgb565.bin"
        "ClockDesign/aviator_clock_pivot_argb8888.bin"
        "ClockDesign/aviator_clock_hour_hand_argb8888.bin"
        "ClockDesign/aviator_clock_minute_hand_argb8888.bin"
        "ClockDesign/aviator_clock_utc_hand_argb8888.bin"
        "ClockDesign/aviator_clock_seconds_hand_argb8888.bin"
        "ClockDesign/locomotive_clock_v2_background_i8.bin"
)
