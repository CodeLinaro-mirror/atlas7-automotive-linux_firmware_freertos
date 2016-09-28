#
# Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are
# met:
#
#    * Redistributions of source code must retain the above copyright
#      notice, this list of conditions and the following disclaimer.
#
#    * Redistributions in binary form must reproduce the above
#      copyright notice, this list of conditions and the following
#      disclaimer in the documentation and/or other materials provided
#      with the distribution.
#
#    * Neither the name of The Linux Foundation nor the names of its
#      contributors may be used to endorse or promote products derived
#      from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
# WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
# MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
# ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
# BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
# BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
# OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
# IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#

TARGET?=RTOSDemo

#
#include the project config file
#
include build/config.mk

# config file for boot
include build/boot.mk

# config file for FreeRTOS
include build/freertos.mk

# config file for FreeRTOS-Plus
include build/freertos-plus.mk

# config file for system resource
include build/system.mk

# config file for canbus
include build/canbus.mk

# config file for rpmsg
include build/rpmsg.mk

#config file for audio
include build/audio.mk

#config file for kcm
include build/audio-kcm.mk
include build/audio-kcm-op.mk

# config file for utils
include build/utils.mk

# config file for main
include build/main.mk

CFLAGS+=${INC_DIR}

SCATTER_${TARGET}=${OBJDIR}/CM3_CSRatlas7.lds

#
# The default rule, which causes init to be built.
#

all:	${COMPILER}			\
		${OBJDIR}			\
		${SCATTER_${TARGET}}			\
		${COMPILER}/${TARGET}.axf
#
# The rule build bootloader recover and wakeup firmware
#
brw:
	@(cd bootloader;make all)
	@(cd recover;make all)
	@(cd recover/tool-util;make all)
	@(cd wakeup;make all)


#
# The rule to clean out all the build products
#

clean:
	@rm -rf ${COMPILER} ${wildcard *.bin} ${TARGET}.axf ${wildcard *.lds}
	
cleanall:clean
	@(cd bootloader;make clean)
	@(cd recover;make clean)
	@(cd recover/tool-util;make clean)
	@(cd wakeup;make clean)

#
# The rule to create the target directory
#
${SCATTER_${TARGET}}:
	@bash ${SCRIPTS_DIR}/lds.gen $@
	
${OBJDIR}:
	@mkdir -p $@

${COMPILER}:	
	@mkdir -p $@

${COMPILER}/${TARGET}.axf: ${INIT_OBJS} ${OBJS} ${LIBS}

ENTRY_${TARGET}=Reset_Handler

#
#
# Include the automatically generated dependency files.
#
-include ${wildcard ${OBJDIR}/*.d} __dummy__
