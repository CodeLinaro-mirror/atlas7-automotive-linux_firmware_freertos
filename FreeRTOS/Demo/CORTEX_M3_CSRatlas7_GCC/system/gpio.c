/******************************************************************************
 * gpio.c - Driver for Atlas7 GPIO RTCM Controller
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "FreeRTOS.h"
#include "semphr.h"

#include "ctypes.h"
#include "debug.h"
#include "errno.h"
#include "soc_gpio.h"

static SemaphoreHandle_t s_gpio_mutex;

void gpio_set_direction_input(u32 gpio)
{
	u32 ctrl_reg;
	volatile u32 val;

	xSemaphoreTake(s_gpio_mutex, portMAX_DELAY);

	ctrl_reg = A7DA_GPIO_RTCM_CTRL(gpio);

	val = SOC_REG(ctrl_reg);
	val &= ~A7DA_GPIO_CTL_OUT_EN_MASK;

	SOC_REG(ctrl_reg) = val;

	xSemaphoreGive(s_gpio_mutex);
}

void gpio_set_direction_output(u32 gpio, u32 value)
{
	u32 ctrl_reg;
	volatile u32 out_ctrl;

	xSemaphoreTake(s_gpio_mutex, portMAX_DELAY);

	ctrl_reg = A7DA_GPIO_RTCM_CTRL(gpio);

	out_ctrl = SOC_REG(ctrl_reg);
	if (value)
		out_ctrl |= A7DA_GPIO_CTL_DATAOUT_MASK;
	else
		out_ctrl &= ~A7DA_GPIO_CTL_DATAOUT_MASK;

	out_ctrl &= ~A7DA_GPIO_CTL_INTR_EN_MASK;
	out_ctrl |= A7DA_GPIO_CTL_OUT_EN_MASK;

	SOC_REG(ctrl_reg) = out_ctrl;

	xSemaphoreGive(s_gpio_mutex);
}


void __on_retain retain_gpio_set_direction_output(u32 gpio, u32 value)
{
	u32 ctrl_reg;
	volatile u32 out_ctrl;

	ctrl_reg = A7DA_GPIO_RTCM_CTRL(gpio);

	out_ctrl = SOC_REG(ctrl_reg);
	if (value)
		out_ctrl |= A7DA_GPIO_CTL_DATAOUT_MASK;
	else
		out_ctrl &= ~A7DA_GPIO_CTL_DATAOUT_MASK;

	out_ctrl &= ~A7DA_GPIO_CTL_INTR_EN_MASK;
	out_ctrl |= A7DA_GPIO_CTL_OUT_EN_MASK;

	SOC_REG(ctrl_reg) = out_ctrl;
}

u32 gpio_get_value(u32 gpio)
{
	volatile u32 val;

	xSemaphoreTake(s_gpio_mutex, portMAX_DELAY);

	val = SOC_REG(A7DA_GPIO_RTCM_CTRL(gpio));

	xSemaphoreGive(s_gpio_mutex);

	return !!(val & A7DA_GPIO_CTL_DATAIN_MASK);
}

void gpio_set_value(u32 gpio, u32 value)
{
	volatile u32 ctrl;

	xSemaphoreTake(s_gpio_mutex, portMAX_DELAY);

	ctrl = SOC_REG(A7DA_GPIO_RTCM_CTRL(gpio));
	if (value)
		ctrl |= A7DA_GPIO_CTL_DATAOUT_MASK;
	else
		ctrl &= ~A7DA_GPIO_CTL_DATAOUT_MASK;

	SOC_REG(A7DA_GPIO_RTCM_CTRL(gpio)) = ctrl;

	xSemaphoreGive(s_gpio_mutex);
}

int atlas7_gpio_rtcm_init(void)
{
	s_gpio_mutex = xSemaphoreCreateMutex();
	if (s_gpio_mutex == NULL) {
		LOG("create remoteproc mutex failed!\r\n");
		return -EINVAL;
	}

	return 0;
}
