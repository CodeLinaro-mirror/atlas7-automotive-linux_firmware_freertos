/*
 * Copyright (c) 2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "FreeRTOS.h"
#include "errno.h"

#include "../kasobj.h"
#include "../kasop.h"
#include "../kcm.h"
#include "../../kalimba.h"

#define MAX_BASS_OP_PAIR 12
#define CONTROL_NUM 9
#define PARAM_NUM 7
#define PARAM_LEN 12 /* ((PARAM_NUM + 1) * 3) / 2 */
#define MSG_LEN 15 /* 3 + PARAM_LEN */
#define MIN_DB (-32)
#define STEP_DB 1
#define MAXV (-MIN_DB / STEP_DB)
#define MINV (-MAX_DB / STEP_DB)

#define BASS_DEFAULT_UCID 0x01
#define BASS_CUST_UCID 0x02

/* the squence number of bass controls */
#define BASS_CNTL_EFFECT_STRENGTH 0
#define BASS_CNTL_AMP_LIMIT 1
#define BASS_CNTL_LP_FC 2
#define BASS_CNTL_HP_FC 3
#define BASS_CNTL_HARM_CONTENT 4
#define BASS_CNTL_XOVER_FC 5
#define BASS_CNTL_MIX_BALANCE 6
#define BASS_CNTL_SWITCH_MODE 7
#define BASS_CNTL_UCID 8

static const int param_min[CONTROL_NUM] = {
	0, 0, 50, 30, 0, 40, 0, 0, 1};	/* min value of control value */
static const int param_max[CONTROL_NUM] = {
	/* max value of control value */
	100, 32, 300, 300, 100, 1000, 100, 2, 2};

struct bass_ctx {
	int effect_strength;
	int amp_limit;
	int lp_fc;
	int hp_fc;
	int harm_content;
	int xover_fc;
	int mix_balance;
	int switch_mode;

	int ucid; /* 0x01: default ucid, 0x02: tier 1 predefined ucid */

	int have_control;
	int pair_idx;
};

struct bass_param_msg {
	u16 block;
	u16 offset;
	u16 param_num;
	u16 params[PARAM_LEN];
};

struct bass_mode_msg {
	u16 block;
	u16 ctrl_id;
	u16 value_h;
	u16 value_l;
};

static struct bass_param_msg __on_dram _bass_param_msg;
static struct bass_mode_msg __on_dram _bass_mode_msg;

/* the context of operator without controls */
static u16 __on_dram no_cntl_op_id[MAX_BASS_OP_PAIR];

static void set_bass_default_value(struct bass_ctx *ctx)
{
	ctx->xover_fc = 200 << 4;
	ctx->mix_balance = 50;
	ctx->effect_strength = 50;
	ctx->amp_limit = 32 << 12;
	ctx->lp_fc = 100 << 4;
	ctx->hp_fc = 100 << 4;
	ctx->harm_content = 50;
	ctx->switch_mode = 1; /* default: process */
	ctx->ucid = BASS_DEFAULT_UCID;
}

static int set_bass_ucid(struct kasobj_op *op, int create_op)
{
	struct bass_ctx *ctx = op->context;
	u16 ucid;
	int ret;

	if (!op->obj.life_cnt)
		return 0;

	ucid = ctx->ucid;
	if (ucid != BASS_DEFAULT_UCID && ucid != BASS_CUST_UCID) {
		kcm_debug("KASOBJ(%s): invalid UCID(0x%x)!\r\n", op->obj.name, ucid);
		return -EINVAL;
	}
	ret = kalimba_operator_message(op->op_id, OPERATOR_MSG_SET_UCID,
		1, &ucid, NULL, NULL, __kcm_resp);
	if (ret) {
		kcm_debug("KASOBJ(%s): set UCID failed(%d)!\r\n", op->obj.name, ret);
		return ret;
	}
	if (!create_op && no_cntl_op_id[ctx->pair_idx]) {
		ret = kalimba_operator_message(no_cntl_op_id[ctx->pair_idx],
			OPERATOR_MSG_SET_UCID, 1, &ucid, NULL, NULL,
			__kcm_resp);
		if (ret) {
			kcm_debug("KASOBJ(%s): set UCID failed(%d)!\r\n",
				op->obj.name, ret);
			return ret;
		}
	}

	return 0;
}

static int set_bass_params(struct kasobj_op *op, int create_op)
{
	int *ctx, ret, idx, m_idx;
	struct bass_ctx *ctx_op = op->context;
	struct bass_param_msg *msg = &_bass_param_msg;
	int tmp;

	/* IPC only if operator is instantiated */
	if (!op->obj.life_cnt)
		return 0;

	msg->block = 1;
	msg->offset = 1;
	msg->param_num = PARAM_NUM;

	/* Every time, send all the parameters to DSP */
	ctx = (int *)(op->context);
	for (idx = 0, m_idx = 0; (idx < CONTROL_NUM) && m_idx < PARAM_LEN;) {
		msg->params[m_idx++] = (u16)((ctx[idx] >> 8) & 0x0000ffff);
		tmp = (ctx[idx++] & 0x000000ff) << 8;
		msg->params[m_idx++] = (u16)(tmp |
			((ctx[idx] & 0x00ff0000) >> 16));
		msg->params[m_idx++] = (u16)(ctx[idx++] & 0x0000ffff);
	}

	ret = kalimba_operator_message(op->op_id, OPMSG_COMMON_SET_PARAMS,
		MSG_LEN, (u16 *)msg, NULL, NULL, __kcm_resp);
	if (ret) {
		kcm_debug("KASOBJ(%s): set parametor failed(%d)!\r\n",
			op->obj.name, ret);
		return ret;
	}

	if (!create_op && no_cntl_op_id[ctx_op->pair_idx]) {
		ret = kalimba_operator_message(no_cntl_op_id[ctx_op->pair_idx],
			OPMSG_COMMON_SET_PARAMS, MSG_LEN, (u16 *)msg, NULL,
			NULL, __kcm_resp);
		if (ret) {
			kcm_debug("KASOBJ(%s): set parametor failed(%d)!\r\n",
				op->obj.name, ret);
			return ret;
		}
	}

	return 0;
}

static int set_bass_mode(struct kasobj_op *op, int create_op)
{
	struct bass_ctx *ctx;
	struct bass_mode_msg *msg = &_bass_mode_msg;
	int ret;

	if (!op->obj.life_cnt)
		return 0;

	ctx = op->context;
	msg->block = 1;
	msg->ctrl_id = 1;
	msg->value_h = 0;
	msg->value_l = 0;
	msg->value_l = ctx->switch_mode + 1;	/* 0~2 -> 1~3 */
	ret = kalimba_operator_message(op->op_id, OPMSG_COMMON_SET_CONTROL,
		4, (u16 *)msg, NULL, NULL, __kcm_resp);
	if (ret) {
		kcm_debug("KASOBJ(%s): set bass mode failed(%d)!\r\n",
			op->obj.name, ret);
		return ret;
	}

	if (!create_op && no_cntl_op_id[ctx->pair_idx]) {
		ret = kalimba_operator_message(no_cntl_op_id[ctx->pair_idx],
			OPMSG_COMMON_SET_CONTROL, 4, (u16 *)msg, NULL, NULL,
			__kcm_resp);
		if (ret) {
			kcm_debug("KASOBJ(%s): set bass mode failed(%d)!\r\n",
				op->obj.name, ret);
			return ret;
		}
	}

	return 0;
}

static int bass_get(struct kasobj_op *op, u16 ctrl_id, u16 value_id)
{
	int value;
	int *ctx = (int *)(op->context);

	if (ctrl_id < 0 || ctrl_id >= CONTROL_NUM) {
		kcm_debug("%s invalid ctrl_id \r\n", __func__);
		return -EINVAL;
	}

	value = ctx[ctrl_id];
	switch (ctrl_id) {
	case BASS_CNTL_XOVER_FC:
	case BASS_CNTL_LP_FC:
	case BASS_CNTL_HP_FC:
		value >>= 4;
		break;
	case BASS_CNTL_AMP_LIMIT:
		value >>= 12;
		value -= MIN_DB;
		break;
	default:
		break;
	}
	return value;
}

static int bass_put(struct kasobj_op *op, u16 ctrl_id,
		u16 value_id, u32 value)
{
	int *ctx = (int *)(op->context);

	if (ctrl_id < 0 || ctrl_id >= CONTROL_NUM) {
		kcm_debug("%s invalid ctrl_id \r\n", __func__);
		return -EINVAL;
	}

	if (value < param_min[ctrl_id] || value > param_max[ctrl_id])
		return -EINVAL;

	switch (ctrl_id) {
	case BASS_CNTL_XOVER_FC:
	case BASS_CNTL_LP_FC:
	case BASS_CNTL_HP_FC:
		value <<= 4;	/* Q24: 20.N */
		break;
	case BASS_CNTL_AMP_LIMIT:
		value += MIN_DB;	/* 0 ~ 32 -> -32 ~ 0dB */
		value <<= 12;		/* Q24: 12.N */
		break;
	default:
		break;
	}

	kcm_lock();
	if (value != ctx[ctrl_id]) {
		ctx[ctrl_id] = value;
		if (ctrl_id == BASS_CNTL_SWITCH_MODE)
			set_bass_mode(op, 0);
		else if (ctrl_id == BASS_CNTL_UCID)
			set_bass_ucid(op, 0);
		else
			set_bass_params(op, 0);
	}
	kcm_unlock();

	return 0;
}

/* Create control interfaces */
static int bass_init(struct kasobj_op *op)
{
	struct bass_ctx *ctx;

	ctx = (struct bass_ctx *)kcm_get_cap_ctx_addr(sizeof(struct bass_ctx));
	if (ctx == NULL) {
		kcm_debug("%s ctx malloc failed\r\n", __func__);
		return -EINVAL;
	}

	op->context = ctx;
	set_bass_default_value(ctx);
	if (!(op->db->param.bass_pair_idx < MAX_BASS_OP_PAIR)) {
		kcm_debug("KASOP(%s): pair indx is %d, only support %d pair!\n",
			op->obj.name, op->db->param.bass_pair_idx,
			MAX_BASS_OP_PAIR);
		return -EINVAL;
	}
	ctx->pair_idx = op->db->param.bass_pair_idx;
	if (!op->db->ctrl_names) {
		ctx->have_control = 0;
		return 0;
	}
	ctx->have_control = 1;

	op->ctrl_put = bass_put;
	op->ctrl_get = bass_get;

	return 0;
}

/* Called after the operator is created */
static int bass_create(struct kasobj_op *op,
	const struct kasobj_param *param)
{
	struct bass_ctx *ctx = op->context;
	u16 sample_rate;
	int ret;

	if (!ctx->have_control)
		no_cntl_op_id[ctx->pair_idx] = op->op_id;

	ret = set_bass_ucid(op, 1);
	if (ret)
		return ret;
	/*
	 * The db->rate has two function:
	 * First, it is to decide which rate value will be used (db->rate
	 * or param->rate), which can be implemented by setting it with
	 * zero or non-zero value.
	 * Second, it is used to config sample rate with a non-zero value.
	 * For operator, there are two position within the audio pipeling:
	 * 1. Ahead of resampler, db->rate should be 0. Rate value from
	 *    app should be send to kalimba, and resampler will convert the
	 *    rate to the rate of codec.
	 * 2. Behind resampler, db->rate should not be 0 and should be
	 *    equal to the rate of codec.
	 */
	if (op->db->rate > 0 && op->db->rate <= KASOP_MAX_SAMPLE_RATE)
		sample_rate = op->db->rate / 25;
	else if (op->db->rate == 0)
		sample_rate = param->rate / 25; /* sample rate / 25 */
	else {
		kcm_debug("KASOBJ(%s): Invalid sample rate (%d)!\r\n",
			op->obj.name, op->db->rate);
		return -EINVAL;
	}
	ret = kalimba_operator_message(op->op_id, OPMSG_COMMON_SET_SAMPLE_RATE,
		1, &sample_rate, NULL, NULL, __kcm_resp);
	if (ret) {
		kcm_debug("KASOBJ(%s): set sample rate failed(%d)!\r\n",
			op->obj.name, ret);
		return ret;
	}
	ret = set_bass_params(op, 1);
	if (ret)
		return ret;

	ret = set_bass_mode(op, 1);

	return ret;
}

static const struct kasop_impl bass_impl = {
	.init = bass_init,
	.create = bass_create,
};

/* registe Bass operator */
int kasop_init_bass(void)
{
	return kcm_register_cap(CAPABILITY_ID_DBE_FULLBAND_IN_OUT, &bass_impl);
}
