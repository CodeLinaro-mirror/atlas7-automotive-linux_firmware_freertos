/******************************************************************************
 * utils.h - Header file for utils
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __UTILS_H__
#define __UTILS_H__

int vTaskRemoteprocCreate(void);

void vRegisterSampleCLICommands(void);

#define mainUART_COMMAND_CONSOLE_STACK_SIZE     ( configMINIMAL_STACK_SIZE * 2UL )
#define mainUART_COMMAND_CONSOLE_TASK_PRIORITY  ( configMAX_PRIORITIES - 2 )

void vUARTCommandConsoleStart(uint16_t usStackSize,
				unsigned portBASE_TYPE uxPriority);

#endif /* __UTILS_H__ */



