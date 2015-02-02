/******************************************************************************
 * rproc.c - CSR Remote processor driver for FreeRTOS
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Standard includes. */
#include <string.h>
#include <stdio.h>
#include <stdint.h>

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* Platform includes. */
#include "ctypes.h"
#include "debug.h"
#include "errno.h"
#include "io.h"
#include "soc_irq.h"
#include "soc_ipc.h"
#include "core_cm3.h"

/* Internal includes */
#include "virtio.h"
#include "vring.h"
#include "rproc.h"

static struct rproc *ipc_rprocs[RPROC_TRGT2_MAX];

#if 0
void dump_hex(void *data, int len)
{
	int idx;
	u8 val, *ptr;

	for (idx = 0; idx < len; idx++) {
		ptr = data + idx;
		val = (*ptr) & 0xff;

		if (idx & 0xf)
			LOG(" %B", val);
		else
			LOG("\n%H: %B", ptr, val);
	}

	LOG("\n");
}
#endif

static int hwspin_lock_timeout(u32 lock, u32 to)
{
	volatile u32 reg;
	u32 time = 0;

	do {
		if (HW_SPINLOCK_FREE == SOC_REG(A7DA_IPC_TESTANDSET(lock)))
			return 0;
		else if (time >= to)
			break;

		vTaskDelay(HW_SPINLOCK_DELAY);
		time += HW_SPINLOCK_DELAY;
	} while (1);

	return -EBUSY;
}

static void hwspin_unlock(u32 lock)
{
	SOC_REG(A7DA_IPC_TESTANDSET(lock)) = HW_SPINLOCK_LOCKED;
}

static int fifo_write(struct fifo_buffer *fifo,
		const void *data, u32 len)
{
	u32 overflow, count;
	int err;

	err = hwspin_lock_timeout(fifo->lock, 10);
	if (err) {
		DebugMsg("Get hwspinlock failed!\n");
		return err;
	}

	if (len > fifo->size) {
		err = -EFBIG;
		goto err_exit;
	}

	count = *fifo->count;
	overflow = len > (fifo->size - count);
	if (overflow) {
		/* previous data hasn't been read, FIFO busy */
		err = -EBUSY;
		goto err_exit;
	}

	/* copy data to fifo buffer */
	memcpy(fifo->buffer + fifo->w_pos, data, len);
	/* update fifo position */
	fifo->w_pos = (fifo->w_pos + len) % fifo->size;
	*fifo->count = count + len;

	/* memory barrier */
	/* Fix it: TODO */

	err = 0;

err_exit:
	/* Trigger interrupt to remote side */
	SOC_REG(A7DA_IPC_TRGT1_INIT2_1) = 0x01;

	hwspin_unlock(fifo->lock);

	return err;
}

static int fifo_read(struct fifo_buffer *fifo,
		void *data, u32 len)
{
	int err;
	u32 count;

	err = hwspin_lock_timeout(fifo->lock, 100);
	if (err) {
		DebugMsg("Get hwspinlock failed!\n");
		return err;
	}

	count = *fifo->count;
	if (!count) {
		err = -ENOSPC;
		goto err_exit;
	}

	if (len > count)
		len = count;

	/* copy data from fifo buffer */
	memcpy(data, fifo->buffer + fifo->r_pos, len);
	/* update fifo position */
	fifo->r_pos = (fifo->r_pos + len) % fifo->size;
	*fifo->count = count - len;

	err = 0;

err_exit:
	hwspin_unlock(fifo->lock);

	return err;
}

static void fifo_init(struct fifo_buffer *fifo, void *buffer,
			int size, int hwlock_id)
{
	fifo->lock = hwlock_id;
	fifo->count = (u32 *)buffer;
	fifo->buffer = (u8 *)(buffer + sizeof(u32));
	fifo->w_pos = 0;
	fifo->r_pos = 0;
	fifo->size = size - 4;
	*fifo->count = 0;
}

/* kick the remote processor, and let it know which virtqueue to poke at */
static bool rproc_virtio_kick(struct rproc *rproc, int notify_id)
{
	int ret;

	xSemaphoreTake(rproc->xMutex, portMAX_DELAY);

	ret = fifo_write(&rproc->w_fifo, &notify_id, sizeof(notify_id));
	if (ret) {
		LOG("fifo_write could not completed, err=%d\n", ret);
		xSemaphoreGive(rproc->xMutex);
		return false;
	}

failed:
	xSemaphoreGive(rproc->xMutex);
	return true;
}

/* kick the remote processor, and let it know which virtqueue to poke at */
static bool rproc_virtio_notify(struct virtqueue *vq)
{
	struct rproc_vring *rvring = vq->priv;
	struct rproc *rproc = rvring->rvdev->rproc;

	return rproc_virtio_kick(rproc, rvring->notifyid);
}

static struct virtqueue *rp_find_vq(struct virtio_device *vdev,
				    unsigned id,
				    void (*callback)(struct virtqueue *vq),
				    const char *name)
{
	struct rproc *rproc;
	struct rproc_vdev *rvdev;
	struct rproc_vring *rvring;
	struct rsc_vdev *rsc;
	struct virtqueue *vq;
	int ret;

	rvdev = vdev_to_rvdev(vdev);
	if (id >= rvdev->num_of_vring) {
		LOG("rp_find_vq index[%d] out of range!\n", id);
		return NULL;
	}

	rproc = rvdev->rproc;
	/* resource entry of rvdev */
	rsc = (void *)rproc->table + rvdev->rsc_offset;

	/* Get A7 allocated vring dma address */
	rvring = &rvdev->vring[id];
	rvring->dma = rsc->vring[id].da;
	rvring->pa = (void *)TO_MCU_DRAM(rsc->vring[id].da);

	LOG("vring%d: pa %x dma %x size %x idr %d\n", id,
			rvring->pa, rvring->dma,
			PAGE_ALIGN(vring_size(rvring->len, rvring->align)),
			rvring->notifyid);
	/*
	 * Create the new vq, and tell virtio we're not interested in
	 * the 'weak' smp barriers, since we're talking with a real device.
	 */
	vq = vring_new_virtqueue(id, rvring->len, rvring->align, vdev, false,
			rvring->pa, rproc_virtio_notify, callback, name);
	if (!vq) {
		LOG("vring_new_virtqueue %s failed\n", name);
		return NULL;
	}

	rvring->vq = vq;
	vq->priv = rvring;

	return vq;
}

int rproc_virtio_find_vqs(struct virtio_device *vdev, unsigned nvqs,
		       struct virtqueue *vqs[],
		       vq_callback_t *callbacks[],
		       const char *names[])
{
	int i;

	for (i = 0; i < nvqs; i++) {
		vqs[i] = rp_find_vq(vdev, i, callbacks[i], names[i]);
		if (NULL == vqs[i])
			return -EINVAL;
	}

	return 0;
}

static u8 rproc_virtio_get_status(struct virtio_device *vdev)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);

	return rvdev->status;
}

static void rproc_virtio_set_status(struct virtio_device *vdev, u8 status)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);

	rvdev->status = status;
}

/* provide the vdev features as retrieved from the firmware */
u32 rproc_virtio_get_features(struct virtio_device *vdev)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);
	struct rproc *rproc = rvdev->rproc;
	struct rsc_vdev *rsc;

	rsc = (void *)rproc->table + rvdev->rsc_offset;

	return (rsc->dfeatures & ~(1 << VIRTIO_RPROC_F_FRONT))
			| (1 << VIRTIO_RPROC_F_BACK);

}

void rproc_virtio_get(struct virtio_device *vdev, unsigned offset,
							void *buf, unsigned len)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);
	struct rproc *rproc = rvdev->rproc;
	struct rsc_vdev *rsc;
	void *cfg;

	rsc = (void *)rproc->table + rvdev->rsc_offset;
	cfg = &rsc->vring[rsc->num_of_vrings];

	if (offset + len > rsc->config_len || offset + len < len) {
		LOG("rproc_virtio_get: access out of bounds\n");
		return;
	}

	memcpy(buf, cfg + offset, len);
}

void rproc_virtio_set(struct virtio_device *vdev, unsigned offset,
		      const void *buf, unsigned len)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);
	struct rproc *rproc = rvdev->rproc;
	struct rsc_vdev *rsc;
	void *cfg;

	rsc = (void *)rproc->table + rvdev->rsc_offset;
	cfg = &rsc->vring[rsc->num_of_vrings];

	if (offset + len > rsc->config_len || offset + len < len) {
		LOG("rproc_virtio_set: access out of bounds\n");
		return;
	}

	memcpy(cfg + offset, buf, len);
	rproc_virtio_kick(rproc,
		MK_DEV_NOTIFYID(rvdev->notifyid, offset));
}


static int rproc_vq_interrupt(struct rproc *rproc, int notifyid)
{
	struct rproc_vring *rvring;

	LOG("vq index %H is interrupted\n", notifyid);
	rvring = rproc->vrings[notifyid - RPROC_VRING_MIN_ID];
	if (rvring->vq)
		vring_interrupt(notifyid, rvring->vq);

	return 0;
}

static int rproc_bus_interrupt(struct rproc *rproc, int notifyid)
{
	LOG("vbus notifyid 0x%x is interrupted\n", notifyid);
	if (IS_DEV_NOTIFY(notifyid)) {
		struct rproc_vdev *rvdev;
		u32 vid, ofs;

		vid = GET_NOTIFY_ID(notifyid);
		ofs = GET_MMIO_OFFSET(notifyid);

		rvdev = &rproc->rvdevs[vid - RPROC_VDEV_MIN_ID];
		if (rvdev->mmio)
			rvdev->mmio(&rvdev->vdev, ofs);
		return 0;
	}

	if (IS_BUS_NOTIFY(notifyid)) {
		int bus_state_id = GET_NOTIFY_ID(notifyid);

		switch (bus_state_id) {
		case RPROC_BUS_STATE_RUNNING:
			rproc->state = RPROC_RUNNING;
			LOG("remote bus is running now.\n");
			break;

		case RPROC_BUS_STATE_SUSPENDED:
			rproc->state = RPROC_SUSPENDED;
			break;

		case RPROC_BUS_STATE_OFFLINE:
			rproc->state = RPROC_OFFLINE;
			break;

		case RPROC_BUS_STATE_CRASHED:
			rproc->state = RPROC_CRASHED;
			break;

		case RPROC_BUS_STATE_LAST:
		default:
			rproc->state = RPROC_LAST;
			goto failed;
		}

		return 0;
	}

failed:
	LOG("Unknown RPROC task notifyid:0x%x\n", notifyid);

	return -EINVAL;
}

/* A7_NS to M3 Interrupt#1 Handler */
void INT_IPC_TRGT2_INIT1_INTR1_Handler(void)
{
	portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;
	struct rproc *rproc = ipc_rprocs[RPROC_A7NS_M3_1];

	NVIC_DisableIRQ(INT_IPC_TRGT2_INIT1_INTR1_IRQn);
	/* Unblock the task by releasing the semaphore. */
	xSemaphoreGiveFromISR(rproc->xSemaphore, &xHigherPriorityTaskWoken);
}

/* A7_NS to M3 Interrupt#2 Handler */
void INT_IPC_TRGT2_INIT1_INTR2_Handler(void)
{
	volatile unsigned int reg;

	//read register to clear the interrupt
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT1_2);
	LOG("INT_IPC_TRGT2_INIT1_INTR2_Handler Unhandled!\n");
}

static int rproc_init_rsc(struct rproc *rproc)
{
	u32 index = 0, offset = 0;
	void *tx_buffer, *rx_buffer;
	struct rsc_hdr *rsc_hdr;

	/* initialize the vdev resource entry */
	/* first vdev resource entry offset */
	offset = (u32)&(rproc->table->offset[rproc->vdev_entries]);
	for (index = 0; index < rproc->vdev_entries; index++) {
		rsc_hdr = (struct rsc_hdr *)(offset +
				rproc->vdev_entry_size * index);
		/* Set each entry to UNUSED. */
		rsc_hdr->type = RSC_NULL;
		rproc->table->offset[index] = (u32)rsc_hdr - (u32)rproc->table;
	}

	/* Set the last entry to RSC_LAST to indicate end. */
	rsc_hdr->type = RSC_LAST;

	rx_buffer = rproc->fifo_base + rproc->fifo_sz * FIFO_LOGIC_CHN_0;
	tx_buffer = rproc->fifo_base + rproc->fifo_sz * FIFO_LOGIC_CHN_1;

	fifo_init(&rproc->r_fifo, rx_buffer,
			rproc->fifo_sz, rproc->fifo_rlock);
	fifo_init(&rproc->w_fifo, tx_buffer,
			rproc->fifo_sz, rproc->fifo_wlock);
	LOG("rx_fifo:0x%x tx_fifo:0x%x\n", rx_buffer, tx_buffer);
	return 0;
}

static struct rproc_vdev *rproc_setup_rproc_vdev(struct rproc *rproc,
				u32 virtio_id, u32 vq_number,
				u32 vq_length, u32 dfeatures)
{
	struct rsc_vdev *rsc;
	struct rsc_hdr *rsc_hdr;
	struct rproc_vdev *rvdev;
	void *cfg;
	u32 idx, offset, index;

	if (index >= rproc->vdev_entries) {
		LOG("rsc entry#%d out of range!\n");
		return NULL;
	}

	offset = rproc->table->offset[index];
	rsc_hdr = (struct rsc_hdr *)((void *)rproc->table + offset);
	if (rsc_hdr->type == RSC_VDEV) {
		LOG("rsc entry#%d has been used aleady!\n");
		return NULL;
	}

	index = rproc->vdev_notifyid_index - RPROC_VDEV_MIN_ID;
	rsc = (struct rsc_vdev *)rsc_hdr->data;
	rsc->id = virtio_id;
	rsc->notifyid = rproc->vdev_notifyid_index++;
	rsc->dfeatures = dfeatures;
	rsc->gfeatures = 0;
	rsc->num_of_vrings = vq_number;
	rsc->reserved[0] = 0;
	rsc->reserved[1] = 0;
	rsc->config_len = RPROC_VDEV_MMIO_SIZE;

	rvdev = &rproc->rvdevs[index];
	rvdev->rproc = rproc;
	rvdev->rsc_offset = offset + sizeof(struct rsc_hdr);
	rvdev->notifyid = rsc->notifyid;
	rvdev->num_of_vring = RVDEV_NUM_VRINGS;
	rvdev->features = rsc->dfeatures;
	rvdev->status = 0;
	rvdev->mmio = NULL;

	LOG("VDEV#%u RSCINFO:\n"
		"\tid        : %u\n"
		"\tnotifier  : %u\n"
		"\tdfeatures : 0x%x\n"
		"\tvring_num : %u\n"
		"\thdr_offset: 0x%x\n"
		"\tdat_offset: 0x%x\n"
		"\tconfig_len: %u\n", index,
		rsc->id, rsc->notifyid, rsc->dfeatures, rsc->num_of_vrings,
		offset, rvdev->rsc_offset, rsc->config_len);

	/* Setup vring resource */
	for (idx = 0; idx < vq_number; idx++) {
		rsc->vring[idx].notifyid = rproc->vq_notifyid_index++;
		rsc->vring[idx].align = RPROC_VRING_ALIGN_PAGE;
		rsc->vring[idx].num = vq_length;
		rsc->vring[idx].reserved = 0;
		rsc->vring[idx].da = 0;

		rvdev->vring[idx].rvdev = rvdev;
		rvdev->vring[idx].notifyid = rsc->vring[idx].notifyid;
		rvdev->vring[idx].align = RPROC_VRING_ALIGN_PAGE;
		rvdev->vring[idx].len = vq_length;
		rvdev->vring[idx].pa = 0;

		offset = rsc->vring[idx].notifyid - RPROC_VRING_MIN_ID;
		rproc->vrings[offset] = &rvdev->vring[idx];
		LOG("\n\tVRING#%u INFO:\n"
			"\t\tnotifier : %u\n"
			"\t\talign    : 0x%x\n"
			"\t\tlength   : %u\n"
			"\t\taddr     : 0x%x\n", idx,
			rsc->vring[idx].notifyid, rsc->vring[idx].align,
			rsc->vring[idx].num, rsc->vring[idx].da);
	}

	rproc->table->num++;
	rsc_hdr->type = RSC_VDEV;

	/* Setup device private data */
	cfg = &rsc->vring[rsc->num_of_vrings];
	memset(cfg, 0, RPROC_VDEV_MMIO_SIZE);

	return rvdev;
}

static struct virtio_config_ops s_vdev_cfg_ops = {
	.get = rproc_virtio_get,
	.set = rproc_virtio_set,
	.get_status = rproc_virtio_get_status,
	.set_status = rproc_virtio_set_status,
	.get_features = rproc_virtio_get_features,
};

void rproc_set_mmio_handler(struct virtio_device *vdev,
				rproc_dev_mmio *mmio)
{
	struct rproc_vdev *rvdev = vdev_to_rvdev(vdev);

	rvdev->mmio = mmio;
}

struct virtio_device *rproc_add_virtio_device(struct rproc *rproc,
				u32 virtio_id, u32 vq_number,
				u32 vq_length, u32 features)
{
	struct virtio_device *vdev;
	struct rproc_vdev *rvdev;

	rvdev = rproc_setup_rproc_vdev(rproc,
			virtio_id, vq_number, vq_length,
			features);
	if (!rvdev)
		return NULL;

	vdev = &rvdev->vdev;
	vdev->index = rvdev->notifyid;
	vdev->virtio_id = virtio_id;
	vdev->vq_number = vq_number;
	vdev->vq_length = vq_length;
	vdev->features = features;
	vdev->priv = NULL;
	vdev->config = &s_vdev_cfg_ops;

	return vdev;
}

static void *rproc_alloc(void *addr, u32 rsc_sz, u32 fifo_sz,
			 u32 rlock, u32 wlock)
{
	int ret;
	u32 entry_size = 0, table_size, vdev_entries;
	struct rproc *rproc;

	table_size = rsc_sz - fifo_sz * 2;
	entry_size = sizeof(struct rsc_hdr) + sizeof(struct rsc_vdev)
			+ sizeof(struct rsc_vdev_vring) * RVDEV_NUM_VRINGS
			+ RPROC_VDEV_MMIO_SIZE;

	/*
	 * Each Entry has one u32 offset, one rsc header, and
	 * one rsc vdev.
	 */
	vdev_entries = (table_size - sizeof(struct rsc_table))
				/ (sizeof(u32) + entry_size);

	rproc = pvPortMalloc(sizeof(*rproc) +
			sizeof(struct rproc_vdev) * vdev_entries +
			sizeof(void *) * vdev_entries * RVDEV_NUM_VRINGS);
	if (!rproc) {
		LOG("allocate rproc m3 failed!\n");
		return NULL;
	}

	memset(addr, 0, rsc_sz);
	rproc->table = addr;
	rproc->table_size = table_size;
	rproc->table->ver = 0x1;
	rproc->table->num = 0x0;
	rproc->vdev_entries = vdev_entries;
	rproc->vdev_entry_size = entry_size;
	rproc->vdev_notifyid_index = RPROC_VDEV_MIN_ID;
	rproc->vq_notifyid_index = RPROC_VRING_MIN_ID;
	rproc->fifo_base = addr + table_size;
	rproc->fifo_sz = fifo_sz;
	rproc->fifo_rlock = rlock;
	rproc->fifo_wlock = wlock;
	rproc->vrings = (struct rproc_vring **)&rproc->rvdevs[vdev_entries];

	LOG("RPROC info:\n"
		"rsc table       : 0x%x size :%uBytes\n"
		"fifo base       : 0x%x channel size :%uBytes\n"
		"fifo read lock  : %u write lock :%u\n"
		"vdev entries    : %u per entry size :%uBytes\n"
		"vdev notify id  : %u\n"
		"vring notify id : %u\n",
		rproc->table, rproc->table_size,
		rproc->fifo_base, rproc->fifo_sz,
		rproc->fifo_rlock, rproc->fifo_wlock,
		rproc->vdev_entries, rproc->vdev_entry_size,
		rproc->vdev_notifyid_index, rproc->vq_notifyid_index);
	return rproc;
}

extern int virtio_rpmsg_bus_init(struct rproc *rproc);

static void __rproc_init_virtio_devices(struct rproc *rproc)
{
	virtio_rpmsg_bus_init(rproc);
};

static void prvRemoteprocTask( void *pvParameters )
{
	volatile unsigned int reg;
	struct rproc *rproc = pvParameters;
	struct fifo_buffer *fifo;
	u32 notifyid;
	int err;

	__rproc_init_virtio_devices(rproc);

	fifo = &rproc->r_fifo;
	for( ;; ) {
		/* wait isr to release semaphore */
		xSemaphoreTake(rproc->xSemaphore, portMAX_DELAY);

		err = hwspin_lock_timeout(fifo->lock, 10);
		if (err)
			LOG("Get hwspinlock failed!\n");

		/* clear interrupt */
		reg = SOC_REG(A7DA_IPC_TRGT2_INIT1_1);
		hwspin_unlock(fifo->lock);

		do {
			err = fifo_read(fifo, &notifyid, sizeof(notifyid));
			if (err)
				break;
			/* We will handle vq, vdev, vbus in different route */
			if (IS_VQ_NOTIFY(notifyid))
				rproc_vq_interrupt(rproc, GET_NOTIFY_ID(notifyid));
			else
				rproc_bus_interrupt(rproc, notifyid);
		} while (1);


		NVIC_EnableIRQ(INT_IPC_TRGT2_INIT1_INTR1_IRQn);
	}
}

#define ARMM3_CACHE_BASE	0x20000000
#define ARMM3_INTERNAL_ICC	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA000))
#define ARMM3_INTERNAL_ICM	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA004))
#define ARMM3_INTERNAL_IRES	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA008))
#define ARMM3_ISTATUS		*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA00C))
#define ARMM3_INTERNAL_DCC	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA010))
#define ARMM3_INTERNAL_DCM	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA014))
#define ARMM3_INTERNAL_DRES	*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA018))
#define ARMM3_DSTATUS		*((volatile unsigned *)(ARMM3_CACHE_BASE + 0xA01C))

int cache_enable(void)
{
	/* enable icache */
	ARMM3_INTERNAL_ICM = 0x01;
	while(ARMM3_INTERNAL_ICM);
	ARMM3_INTERNAL_ICC = 0x01;
	__asm("ISB");

	/* enable dcache */
	ARMM3_INTERNAL_DCM = 0x01;
	while(ARMM3_INTERNAL_DCM);
	ARMM3_INTERNAL_DCC = 0x01;
	__asm("DSB");

	return 0;
}

int cache_disable(void)
{
	/* disable dcache */
	ARMM3_INTERNAL_DCC = 0x00;
	ARMM3_INTERNAL_DCM = 0x02;
	while(ARMM3_INTERNAL_DCM);
	__asm("DSB");

	/* disable icache */
	__asm(".align 5");
	ARMM3_INTERNAL_ICC = 0x00;
	__asm(".align 5");
	__asm("ISB");

	return 0;
}

int vTaskRemoteprocCreate(void)
{
	int ret;
	struct rproc *rproc;

	cache_disable();

	rproc = rproc_alloc((void *)RPROC_M3_RSC_ADDR,
				RPROC_M3_RSC_SIZE, RPROC_M3_FIFO_SIZE,
				M3_TO_A7NS0_RL, M3_TO_A7NS0_WL);
	if (!rproc)
		return -ENOMEM;

	ret = rproc_init_rsc(rproc);
	if (ret) {
		LOG("rsc table initialized failed!\n");
		goto failed;
	}

	rproc->xSemaphore = xSemaphoreCreateBinary();
	if (rproc->xSemaphore == NULL) {
		LOG("create remoteproc semaphore failed!\n");
		goto failed;
	}

	rproc->xMutex = xSemaphoreCreateMutex();
	if (rproc->xMutex == NULL) {
		LOG("create remoteproc mutex failed!\n");
		goto failed;
	}

	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT1_INTR1_IRQn);

	ret = xTaskCreate(prvRemoteprocTask, "rproc", configMINIMAL_STACK_SIZE,
			(void *)rproc, tskIDLE_PRIORITY + 1, &rproc->xTask);
	if (ret != pdTRUE) {
		LOG("create remoteproc task failed!ret=%d\n", ret);
		goto failed;
	}

	ipc_rprocs[RPROC_A7NS_M3_1] = rproc;

failed:
	return ret;
}
