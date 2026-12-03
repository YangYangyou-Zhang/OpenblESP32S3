############################################################################
#
#   Copyright (c) 2019 PX4 Development Team. All rights reserved.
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

px4_add_library(battery battery.cpp)

set(battery_module_config "${CMAKE_CURRENT_SOURCE_DIR}/module.yaml")

# The OpenblESP32S3 full targets publish one onboard battery. Generate the
# single-instance schema for these builds; the unscoped build reads all YAML.
if(PX4_CONFIG MATCHES "^openbl_esp32s3_(full|nowifi)$" AND NOT DISABLE_PARAMS_MODULE_SCOPING)
	set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${battery_module_config}")
	file(READ "${battery_module_config}" battery_yaml)
	string(REPLACE "&max_num_config_instances 3" "&max_num_config_instances 1" battery_yaml "${battery_yaml}")
	string(REPLACE "&battery_source_defaults [0, -1, -1]" "&battery_source_defaults 0" battery_yaml "${battery_yaml}")
	set(battery_module_config "${CMAKE_CURRENT_BINARY_DIR}/module.yaml")
	file(GENERATE OUTPUT "${battery_module_config}" CONTENT "${battery_yaml}")
endif()

set_property(GLOBAL APPEND PROPERTY PX4_MODULE_CONFIG_FILES "${battery_module_config}")
