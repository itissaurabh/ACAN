# ----- User configuration starts ----- #

### configure project name
SET(APP_NAME "ASDK ACAN M0plus application")

### assign name to generate the elf, srec and hex file
SET(APP_ELF_NAME "app_m0plus")

### configure LD file
SET(APP_LINKER_FILE
    ${CMAKE_CURRENT_SOURCE_DIR}/app/linker_files/cyt2b75_cm0plus.ld
)


### add source files and include paths
                      
# NOTE: you must add include paths under 'APP_USER_INC' variable
    # add other includes from here
    # example:
    #${CMAKE_CURRENT_SOURCE_DIR}/app/app_imu
SET(APP_USER_INC 
    
    # SRC includes
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src_m0plus/
)

# NOTE: you must add source paths under 'APP_USER_SRC' variable
# add other source paths from here
# example:
# AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/app_imu APP_USER_SRC)

# SRC includes

AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/app/src_m0plus/ APP_USER_SRC)


MESSAGE("APP_USER_SRC")
MESSAGE(${APP_USER_SRC})

# ----- User confiugration ends ----- #
