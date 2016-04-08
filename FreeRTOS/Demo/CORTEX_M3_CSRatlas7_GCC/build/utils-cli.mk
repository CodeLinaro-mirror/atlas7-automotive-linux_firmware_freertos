#*****************************************************************************
# utils-cli.mk - Rules for building the utils
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/utils/cli

# Objects for utils
OBJS += ${OBJDIR}/uart_console.o
OBJS += ${OBJDIR}/cli_commands.o
OBJS += ${OBJDIR}/sysstat_cli.o
