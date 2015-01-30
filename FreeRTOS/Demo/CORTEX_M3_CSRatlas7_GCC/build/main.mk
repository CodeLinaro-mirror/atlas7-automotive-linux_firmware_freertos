#*****************************************************************************
# main.mk - Rules for building the main source code
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************


# Include Directories
INC_DIR += -I ${DIR_PROJECT}
INC_DIR += -I ${DIR_PROJECT}/include

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}

# Objects for Main
OBJS += ${COMPILER}/main.o
