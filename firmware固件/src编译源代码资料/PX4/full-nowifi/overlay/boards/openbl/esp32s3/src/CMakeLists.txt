############################################################################
#
#   Copyright (c) 2015 PX4 Development Team. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in
#    the documentation and/or other materials provided with the
#    distribution.
# 3. Neither the name PX4 nor the names of its contributors may be
#    used to endorse or promote products derived from this software
#    without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
# FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
# COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
# INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
# BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
# OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
# AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
# LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
# ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
#
############################################################################

# cmake/kconfig.cmake adds this directory to config_module_list; the NuttX
# link expects drivers_board. Never link the reference board's pins or drivers.
add_library(drivers_board STATIC init.c i2c.cpp timer_config.cpp
	openbl_battery_adc.c)
target_link_libraries(drivers_board PRIVATE px4_layer nuttx_arch)
add_dependencies(drivers_board prebuild_targets)
target_include_directories(drivers_board PRIVATE ${PX4_SOURCE_DIR}/platforms/nuttx/NuttX/apps/include
	${PX4_SOURCE_DIR}/platforms/nuttx/NuttX/nuttx/arch/xtensa/src
	${PX4_SOURCE_DIR}/platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3)

if(NOT CONFIG MATCHES "^openbl_esp32s3_nowifi$")
px4_add_module(
	MODULE openbl__esp32s3_wifi
	MAIN openbl_wifi
	STACK_MAIN 8192
	SRCS openbl_wifi.cpp openbl_wifi_net.cpp openbl_wifi_control.cpp
		openbl_wifi_profile.c openbl_wifi_flash.c
	COMPILE_FLAGS -Wno-address-of-packed-member -Wno-cast-align
)
# Avoid mavlink_c INTERFACE_SOURCES: the pinned CMake generated-file scope
# does not extend to this board directory. Depend on generation explicitly.
target_link_libraries(openbl__esp32s3_wifi PRIVATE modules__mavlink)
add_dependencies(openbl__esp32s3_wifi mavlink_c_generate mavlink_c_generate_uavionix)
target_include_directories(modules__mavlink PRIVATE ${PX4_SOURCE_DIR}/boards/openbl/esp32s3/src)
target_include_directories(openbl__esp32s3_wifi PRIVATE
	"${PX4_BINARY_DIR}/mavlink"
	"${PX4_BINARY_DIR}/mavlink/${CONFIG_MAVLINK_DIALECT}"
	"${PX4_BINARY_DIR}/mavlink/uAvionix"
	"${PX4_SOURCE_DIR}/platforms/nuttx/NuttX/apps/include")
target_compile_definitions(openbl__esp32s3_wifi PRIVATE OPENBL_WIFI_PROVISIONING=1)
endif()
# px4_add_module registers this directory for parameter generation.
# openbl_wifi_params.c is scanned only; it must not be compiled in SRCS.
# The no-WiFi build keeps those WIFI_* definitions in the parameter table
# because the battery/diag modules still register this directory, but no WiFi
# code is compiled and rcS never starts it.
if(CONFIG MATCHES "^openbl_esp32s3_(full|nowifi)$")
	set(openbl_battery_src openbl_battery_flight.cpp)
else()
	set(openbl_battery_src openbl_battery.cpp)
endif()
px4_add_module(
	MODULE openbl__esp32s3_battery
	MAIN openbl_battery
	STACK_MAIN 4096
	SRCS ${openbl_battery_src}
)
px4_add_module(
	MODULE openbl__esp32s3_diag
	MAIN openbl_diag
	STACK_MAIN 2048
	SRCS openbl_diag.c
)
target_link_libraries(openbl__esp32s3_diag PRIVATE px4_layer)
# The standalone build's land detector needs these parameter definitions.
if(CONFIG STREQUAL "openbl_esp32s3_wifi")
	set_property(GLOBAL APPEND PROPERTY PX4_MODULE_PATHS
		"${PX4_SOURCE_DIR}/src/modules/mc_pos_control"
		"${PX4_SOURCE_DIR}/src/modules/navigator")
endif()
