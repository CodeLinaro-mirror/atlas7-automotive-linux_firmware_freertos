/* Virtio ring implementation.
 *
 *  Copyright 2007 Rusty Russell IBM Corporation
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */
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
#include "errno.h"
#include "io.h"
#include "debug.h"

/* Internal includes */
#include "virtio.h"
#include "vring.h"
#include "rproc.h"
#include "rpmsg.h"


struct vring_virtqueue
{
	struct virtqueue vq;

	/* Actual memory layout for this queue */
	struct vring vring;

	/* Can we use weak barriers? */
	bool weak_barriers;

	/* Other side has made a mess, don't try any more. */
	bool broken;

	/* Host supports indirect buffers */
	bool indirect;

	/* Host publishes avail event idx */
	bool event;

	/* Head of free buffer list. */
	unsigned int free_head;
	/* Number we've added since last sync. */
	unsigned int num_added;

	/* Last used index we've seen. */
	u16 last_used_idx;

	/* How to notify other side. FIXME: commonalize hcalls! */
	bool (*notify)(struct virtqueue *vq);

	/* Tokens for callbacks. */
	void *data[];
};

#define to_vvq(_vq) container_of(_vq, struct vring_virtqueue, vq)

/* Set up an indirect table of descriptors and add it to the queue. */
static int vring_add_indirect(struct vring_virtqueue *vq,
				struct scatterlist *sgs[],
				u32 total_sg,
				u32 out_sgs,
				u32 in_sgs)
{
	struct vring_desc *desc;
	struct scatterlist *sg;
	u32 head, i;

	desc = (void *)pvPortMalloc(sizeof(struct vring_desc) * total_sg);
	if (!desc)
		return -ENOMEM;

	/* Transfer entries from the sg lists into the indirect page */
	/* Transfer out sgs to desc */
	for (i = 0; i < out_sgs; i++) {
		sg = sgs[i];
		desc[i].flags = VRING_DESC_F_NEXT;
		desc[i].addr = sg->dma_address;
		desc[i].len = sg->length;
		desc[i].next = i + 1;
	}

	/* Transfer in sgs to desc, total_sg = out_sgs + in_sgs */
	for (i = out_sgs; i < total_sg; i++) {
		sg = sgs[i];
		desc[i].flags = VRING_DESC_F_NEXT|VRING_DESC_F_WRITE;
		desc[i].addr = sg->dma_address;
		desc[i].len = sg->length;
		desc[i].next = i + 1;
	}

	if (i != total_sg) {
		LOG("Handled sgs doesn't match the total sgs!\n");
		return -EINVAL;
	}

	/* Last one doesn't continue. */
	desc[i-1].flags &= ~VRING_DESC_F_NEXT;
	desc[i-1].next = 0;

	/* We're about to use a buffer */
	vq->vq.num_free--;

	/* Use a single buffer which doesn't continue */
	head = vq->free_head;
	vq->vring.desc[head].flags = VRING_DESC_F_INDIRECT;
	vq->vring.desc[head].addr = (dma_addr_t)TO_SOC_DRAM(desc);
	vq->vring.desc[head].len = i * sizeof(struct vring_desc);

	/* Update free pointer */
	vq->free_head = vq->vring.desc[head].next;

	return head;
}

static int virtqueue_add(struct virtqueue *_vq,
				struct scatterlist *sgs[],
				unsigned int out_sgs,
				unsigned int in_sgs,
				void *data)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	struct scatterlist *sg;
	unsigned int i, n, avail, prev, total_sg;
	int head;

	total_sg = out_sgs + in_sgs;
	if (vq->indirect && total_sg > 1 && vq->vq.num_free) {
		head = vring_add_indirect(vq, sgs, total_sg,
						out_sgs, in_sgs);
		if (head >= 0)
			goto add_head;
	}


	if(total_sg > vq->vring.num || total_sg == 0) {
		LOG("Total sgs[%d] has exceeded the vring size[%d]\n",
				total_sg, vq->vring.num);
		return -EINVAL;
	}

	if (vq->vq.num_free < total_sg) {
		LOG("Can't add buf len %i - avail = %i\n",
			 total_sg, vq->vq.num_free);
		/* FIXME: for historical reasons, we force a notify here if
		 * there are outgoing parts to the buffer.  Presumably the
		 * host should service the ring ASAP. */
		if (out_sgs)
			vq->notify(&vq->vq);
		return -ENOSPC;
	}

	/* We're about to use some buffers from the free list. */
	vq->vq.num_free -= total_sg;

	head = i = vq->free_head;
	prev = i;
	/* Transfer out sgs to desc */
	for (n = 0; n < out_sgs; n++) {
		sg = sgs[n];
		vq->vring.desc[i].flags = VRING_DESC_F_NEXT;
		vq->vring.desc[i].addr = sg->dma_address;
		vq->vring.desc[i].len = sg->length;
		prev = i;
		i = vq->vring.desc[i].next;
	}

	/* Transfer in sgs to desc */
	for (n = out_sgs; n < total_sg; n++) {
		sg = sgs[n];
		vq->vring.desc[i].flags = VRING_DESC_F_NEXT|VRING_DESC_F_WRITE;
		vq->vring.desc[i].addr = sg->dma_address;
		vq->vring.desc[i].len = sg->length;
		prev = i;
		i = vq->vring.desc[i].next;
	}

	/* Last one doesn't continue. */
	vq->vring.desc[prev].flags &= ~VRING_DESC_F_NEXT;

	/* Update free pointer */
	vq->free_head = i;

add_head:
	/* Set token. */
	vq->data[head] = data;

	/* Put entry in available array (but don't update avail->idx until they
	 * do sync). */
	avail = (vq->vring.avail->idx & (vq->vring.num-1));
	vq->vring.avail->ring[avail] = head;

	/* Descriptors and available array need to be set before we expose the
	 * new available array entries. */
//	virtio_wmb(vq->weak_barriers);
	vq->vring.avail->idx++;
	vq->num_added++;

	/* This is very unlikely, but theoretically possible.  Kick
	 * just in case. */
	if (vq->num_added == (1 << 16) - 1)
		virtqueue_kick(_vq);

//	DebugMsg("Added buffer head %i to %x\n", head, vq);

	return 0;
}

int virtqueue_add_sgs(struct virtqueue *_vq,
		      struct scatterlist *sgs[],
		      unsigned int out_sgs,
		      unsigned int in_sgs,
		      void *data)
{
	return virtqueue_add(_vq, sgs, out_sgs, in_sgs, data);
}

int virtqueue_add_outbuf(struct virtqueue *vq,
			 struct scatterlist sg[], unsigned int num,
			 void *data)
{
	return virtqueue_add(vq, &sg, num, 0, data);
}

int virtqueue_add_inbuf(struct virtqueue *vq,
			struct scatterlist sg[], unsigned int num,
			void *data)
{
	return virtqueue_add(vq, &sg, 0, num, data);
}

bool virtqueue_kick_prepare(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	u16 new, old;
	bool needs_kick;

//	virtio_mb(vq->weak_barriers);

	old = vq->vring.avail->idx - vq->num_added;
	new = vq->vring.avail->idx;
	vq->num_added = 0;

	if (vq->event)
		needs_kick = vring_need_event(vring_avail_event(&vq->vring),
					      new, old);
	else
		needs_kick = !(vq->vring.used->flags & VRING_USED_F_NO_NOTIFY);

	return needs_kick;
}

bool virtqueue_notify(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);

	if (vq->broken)
		return false;

	if (!vq->notify(_vq)) {
		vq->broken = true;
		return false;
	}

	return true;
}

bool virtqueue_kick(struct virtqueue *vq)
{
	if (virtqueue_kick_prepare(vq))
		return virtqueue_notify(vq);
	return true;
}

static void detach_buf(struct vring_virtqueue *vq, unsigned int head)
{
	unsigned int i;

	/* Clear data ptr. */
	vq->data[head] = NULL;

	/* Put back on free list: find end */
	i = head;

	/* Free the indirect table */
	if (vq->vring.desc[i].flags & VRING_DESC_F_INDIRECT)
		vPortFree((void *)TO_MCU_DRAM((ulong)vq->vring.desc[i].addr));

	while (vq->vring.desc[i].flags & VRING_DESC_F_NEXT) {
		i = vq->vring.desc[i].next;
		vq->vq.num_free++;
	}

	vq->vring.desc[i].next = vq->free_head;
	vq->free_head = head;
	/* Plus final descriptor */
	vq->vq.num_free++;
}

static inline bool more_used(const struct vring_virtqueue *vq)
{
	return vq->last_used_idx != vq->vring.used->idx;
}

static void *__virtqueue_get_buf(struct virtqueue *_vq,
			unsigned int *p_idx, unsigned int *len)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	void *ret;
	unsigned int i;
	u16 last_used;

	if (vq->broken || !more_used(vq))
		return NULL;

	/* Only get used array entries after they have been exposed by host. */
//	virtio_rmb(vq->weak_barriers);

	last_used = (vq->last_used_idx & (vq->vring.num - 1));
	i = vq->vring.used->ring[last_used].id;
	*len = vq->vring.used->ring[last_used].len;
	if (p_idx)
		*p_idx = i;

	if (i >= vq->vring.num) {
		LOG("id %u out of range\n", i);
		return NULL;
	}

	if (!vq->data[i]) {
		LOG("id %u is not a head!\n", i);
		return NULL;
	}

	/* detach_buf clears data, so grab it now. */
	ret = vq->data[i];
	detach_buf(vq, i);
	vq->last_used_idx++;
	/* If we expect an interrupt for the next entry, tell host
	 * by writing event index and flush out the write before
	 * the read in the next get_buf call. */
	if (!(vq->vring.avail->flags & VRING_AVAIL_F_NO_INTERRUPT)) {
		vring_used_event(&vq->vring) = vq->last_used_idx;
//		virtio_mb(vq->weak_barriers);
	}

	return ret;
}

void *virtqueue_get_buf(struct virtqueue *_vq, unsigned int *len)
{
	return __virtqueue_get_buf(_vq, NULL, len);
}

void *virtqueue_get_buf_with_idx(struct virtqueue *_vq,
			unsigned int *p_idx, unsigned int *len)
{
	return __virtqueue_get_buf(_vq, p_idx, len);
}

void virtqueue_disable_cb(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);

	vq->vring.avail->flags |= VRING_AVAIL_F_NO_INTERRUPT;
}

unsigned virtqueue_enable_cb_prepare(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	u16 last_used_idx;

	vq->vring.avail->flags &= ~VRING_AVAIL_F_NO_INTERRUPT;
	vring_used_event(&vq->vring) = last_used_idx = vq->last_used_idx;

	return last_used_idx;
}

bool virtqueue_poll(struct virtqueue *_vq, unsigned last_used_idx)
{
	struct vring_virtqueue *vq = to_vvq(_vq);

//	virtio_mb(vq->weak_barriers);
	return (u16)last_used_idx != vq->vring.used->idx;
}

bool virtqueue_enable_cb(struct virtqueue *_vq)
{
	unsigned last_used_idx = virtqueue_enable_cb_prepare(_vq);
	return !virtqueue_poll(_vq, last_used_idx);
}

bool virtqueue_enable_cb_delayed(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	u16 bufs;


	vq->vring.avail->flags &= ~VRING_AVAIL_F_NO_INTERRUPT;
	bufs = (u16)(vq->vring.avail->idx - vq->last_used_idx) * 3 / 4;
	vring_used_event(&vq->vring) = vq->last_used_idx + bufs;
//	virtio_mb(vq->weak_barriers);
	if ((u16)(vq->vring.used->idx - vq->last_used_idx) > bufs)
		return false;

	return true;
}

void *virtqueue_detach_unused_buf(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	unsigned int i;
	void *buf;


	for (i = 0; i < vq->vring.num; i++) {
		if (!vq->data[i])
			continue;
		/* detach_buf clears data, so grab it now. */
		buf = vq->data[i];
		detach_buf(vq, i);
		vq->vring.avail->idx--;
		return buf;
	}

	/* That should have freed everything. */
	if (vq->vq.num_free != vq->vring.num) {
		LOG("ERROR:That should have freed everything!!!\n");
	}

	return NULL;
}

bool virtqueue_set_used_buf(struct virtqueue *_vq,
			unsigned int idx, unsigned int len)
{
	struct vring_virtqueue *vq = to_vvq(_vq);
	struct vring_used_elem *used;

	if ((idx > vq->vring.num) || (idx < 0))
		return false;

	/*
	* The virtqueue contains a ring of used buffers.  Get a pointer to the
	* next entry in that used ring.
	*/
	used = &vq->vring.used->ring[vq->vring.used->idx % vq->vring.num];
	used->id = idx;
	used->len = len;

	vq->vring.used->idx++;

	return true;
}

int vring_interrupt(int irq, void *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);

	if (!more_used(vq)) {
		LOG("virtqueue interrupt with no work for %H\n", vq);
		return -EINVAL;
	}

	if (vq->broken)
		return 0;

	LOG("virtqueue callback for notifyid %x\n", irq);
	if (vq->vq.callback)
		vq->vq.callback(&vq->vq);

	return 0;
}

struct virtqueue *vring_new_virtqueue(unsigned int index,
				      unsigned int num,
				      unsigned int vring_align,
				      struct virtio_device *vdev,
				      bool weak_barriers,
				      void *phyaddr,
				      bool (*notify)(struct virtqueue *),
				      vq_callback_t *callback,
				      const char *name)
{
	struct vring_virtqueue *vq;
	unsigned int i;

	/* We assume num is a power of 2. */
	if (num & (num - 1)) {
		LOG("Bad virtqueue length %u\n", num);
		return NULL;
	}

	vq = pvPortMalloc(sizeof(*vq) + sizeof(void *) * num);
	if (!vq)
		return NULL;

	vring_init(&vq->vring, num, phyaddr, vring_align);
	vq->vq.callback = callback;
	vq->vq.vdev = vdev;
	vq->vq.name = name;
	vq->vq.num_free = num;
	vq->vq.index = index;
	vq->notify = notify;
	vq->weak_barriers = weak_barriers;
	vq->broken = false;
	vq->last_used_idx = 0;
	vq->num_added = 0;

	vq->indirect = virtio_has_feature(vdev, VIRTIO_RING_F_INDIRECT_DESC);
	vq->event = virtio_has_feature(vdev, VIRTIO_RING_F_EVENT_IDX);

	/* No callback?  Tell other side not to bother us. */
	if (!callback)
		vq->vring.avail->flags |= VRING_AVAIL_F_NO_INTERRUPT;

	/* Put everything in free lists. */
	vq->free_head = 0;
	for (i = 0; i < num - 1; i++) {
		vq->vring.desc[i].next = i + 1;
		vq->data[i] = NULL;
	}

	vq->data[i] = NULL;

	return &vq->vq;
}

void vring_del_virtqueue(struct virtqueue *vq)
{
	vPortFree(to_vvq(vq));
}

/* Manipulates transport-specific feature bits. */
void vring_transport_features(struct virtio_device *vdev)
{
	unsigned int i;

	for (i = VIRTIO_TRANSPORT_F_START; i < VIRTIO_TRANSPORT_F_END; i++) {
		switch (i) {
		case VIRTIO_RING_F_INDIRECT_DESC:
			break;
		case VIRTIO_RING_F_EVENT_IDX:
			break;
		default:
			/* We don't understand this bit. */
			clear_bit(i, vdev->features);
		}
	}
}

unsigned int virtqueue_get_vring_size(struct virtqueue *_vq)
{

	struct vring_virtqueue *vq = to_vvq(_vq);

	return vq->vring.num;
}

bool virtqueue_is_broken(struct virtqueue *_vq)
{
	struct vring_virtqueue *vq = to_vvq(_vq);

	return vq->broken;
}

