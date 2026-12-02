if(CONFIG_ZMK_DISPLAY AND CONFIG_VISTA508_WIDGET_STATUS)
  target_include_directories(app PRIVATE ${CMAKE_SOURCE_DIR}/include)
  target_sources(app PRIVATE
    custom_status_screen.c
    assets/images.c
    widgets/util.c
  )

  if(CONFIG_VISTA508_WIDGET_INVERTED)
    target_compile_definitions(app PRIVATE CONFIG_NICE_OLED_WIDGET_INVERTED=1)
  else()
    target_compile_definitions(app PRIVATE CONFIG_NICE_OLED_WIDGET_INVERTED=0)
  endif()
  target_compile_definitions(app PRIVATE CONFIG_NICE_OLED_WIDGET_OUTPUT_BACKGROUND=0)

  if(NOT CONFIG_ZMK_SPLIT OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    target_sources(app PRIVATE
      assets/profile.c
      assets/profile_active.c
      assets/wizard_charging.c
      assets/modifiers_sym.c
      widgets/status.c
    )
  else()
    target_sources(app PRIVATE
      widgets/art.c
      widgets/peripheral_status.c
    )
  endif()
endif()
