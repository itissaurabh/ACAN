# ----- User confiugration starts ----- #

### configure project name
SET(APP_NAME "ASDK ACAN M4 application")

### assign name to generate the elf, srec and hex file
SET(APP_ELF_NAME "app_m4")

### configure LD file
SET(APP_LINKER_FILE
    ${CMAKE_CURRENT_SOURCE_DIR}/app/linker_files/cyt2b75_cm4.ld
)


### add source files and include paths
                      
# NOTE: you must add include paths under 'APP_USER_INC' variable
    # add other includes from here
    # example:
    #${CMAKE_CURRENT_SOURCE_DIR}/app/app_imu
SET(APP_USER_INC

    # SRC includes
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/

    # Peripheral includes
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_can
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_gpio
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_timer
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_uart
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_wdt    

    # Middleware includes
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/scheduler
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/state_machine
    
    # Utility includes
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/utilities

)

# NOTE: you must add source paths under 'APP_USER_SRC' variable
# add other source paths from here
# example:
# AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/app_imu APP_USER_SRC)

# SRC

AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/ APP_USER_SRC)

# Peripheral source files
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_can APP_USER_SRC)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_gpio APP_USER_SRC)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_timer APP_USER_SRC)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_uart APP_USER_SRC)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/peripherals/per_wdt APP_USER_SRC)

# Middleware source files
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/scheduler APP_USER_SRC)
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/state_machine APP_USER_SRC)

# Utilities source files
AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m4/utilities APP_USER_SRC)


# ----- User confiugration ends ----- #
