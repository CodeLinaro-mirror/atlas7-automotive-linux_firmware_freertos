#*****************************************************************************
# utils-cli.mk - Rules for building the utils
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/utils/cli

# Objects for utils
OBJS += ${COMPILER}/uart_console.o
OBJS += ${COMPILER}/cli_commands.o
OBJS += ${COMPILER}/sysstat_cli.o
