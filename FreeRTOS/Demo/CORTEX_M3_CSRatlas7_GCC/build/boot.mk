#*****************************************************************************
# boot.mk - Rules for building the boot source code
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Source Directories
DIR_INIT = ${DIR_PROJECT}/boot

# Virtual Path for Compiler
VPATH += ${DIR_INIT}

# Objects for Boot
ASRC:=$(wildcard $(DIR_INIT)/*.S)
INIT_OBJS=$(ASRC:$(DIR_INIT)/%.S=$(COMPILER)/%.o)
