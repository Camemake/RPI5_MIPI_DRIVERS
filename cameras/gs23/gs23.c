// SPDX-License-Identifier: GPL-2.0
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/minmax.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/regulator/consumer.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-fwnode.h>
#include <media/v4l2-subdev.h>

#define GS23_REG_CHIP_ID		0x3000
#define GS23_CHIP_ID			0x2021
#define GS23_REG_DELAY			0xffff
#define GS23_REG_MODE			0x300e
#define GS23_MODE_STANDBY		0x00

#define GS23_WIDTH			1920
#define GS23_HEIGHT			1200
#define GS23_XCLK_HZ			27000000
#define GS23_LANES			4
#define GS23_LINK_HZ			405000000ULL
#define GS23_LINE_LENGTH		2200
#define GS23_FRAME_LENGTH		2222
#define GS23_PIXEL_RATE			293333333ULL
#define GS23_VTS_MAX			13334

struct gs23_reg {
	u16 addr;
	u8 val;
};

static const struct gs23_reg gs23_1920x1200[] = {
#include "regs.inc"
};

static const struct v4l2_mbus_framefmt gs23_fmt = {
	.width = GS23_WIDTH,
	.height = GS23_HEIGHT,
	.code = MEDIA_BUS_FMT_SRGGB10_1X10,
	.field = V4L2_FIELD_NONE,
	.colorspace = V4L2_COLORSPACE_RAW,
	.ycbcr_enc = V4L2_YCBCR_ENC_601,
	.quantization = V4L2_QUANTIZATION_FULL_RANGE,
	.xfer_func = V4L2_XFER_FUNC_NONE,
};

static const s64 gs23_link_freq[] = {
	GS23_LINK_HZ,
};

struct gs23 {
	struct v4l2_subdev sd;
	struct media_pad pad;
	struct v4l2_ctrl_handler ctrl_handler;
	struct i2c_client *client;
	struct clk *xclk;
	struct gpio_desc *reset_gpio;
	struct regulator_bulk_data supplies[3];
	struct mutex lock;
	struct v4l2_ctrl *vblank;
	struct v4l2_ctrl *exposure;
	struct v4l2_ctrl *analogue_gain;
	u16 vts;
	u16 exposure_lines;
	u16 gain_code;
	bool streaming;
};

static inline struct gs23 *to_gs23(struct v4l2_subdev *sd)
{
	return container_of(sd, struct gs23, sd);
}

static int gs23_write(struct gs23 *sensor, u16 reg, u8 val)
{
	u8 buf[3] = { reg >> 8, reg & 0xff, val };
	int ret;

	ret = i2c_master_send(sensor->client, buf, sizeof(buf));
	if (ret == sizeof(buf))
		return 0;
	dev_err(&sensor->client->dev, "write 0x%04x failed: %d\n", reg, ret);
	return ret < 0 ? ret : -EIO;
}

static int gs23_read16(struct gs23 *sensor, u16 reg, u16 *val)
{
	struct i2c_msg msgs[2];
	u8 addr[2] = { reg >> 8, reg & 0xff };
	u8 buf[2];
	int ret;

	msgs[0].addr = sensor->client->addr;
	msgs[0].flags = 0;
	msgs[0].len = 2;
	msgs[0].buf = addr;
	msgs[1].addr = sensor->client->addr;
	msgs[1].flags = I2C_M_RD;
	msgs[1].len = 2;
	msgs[1].buf = buf;

	ret = i2c_transfer(sensor->client->adapter, msgs, 2);
	if (ret != 2)
		return ret < 0 ? ret : -EIO;
	*val = ((u16)buf[0] << 8) | buf[1];
	return 0;
}

static int gs23_power(struct gs23 *sensor, bool on)
{
	int ret;

	if (!on) {
		gpiod_set_value_cansleep(sensor->reset_gpio, 1);
		regulator_bulk_disable(ARRAY_SIZE(sensor->supplies),
				       sensor->supplies);
		clk_disable_unprepare(sensor->xclk);
		return 0;
	}

	ret = clk_set_rate(sensor->xclk, GS23_XCLK_HZ);
	if (ret)
		dev_warn(&sensor->client->dev,
			 "xclk set_rate(%u) failed: %d, rate is %lu\n",
			 GS23_XCLK_HZ, ret, clk_get_rate(sensor->xclk));

	ret = clk_prepare_enable(sensor->xclk);
	if (ret)
		return ret;

	gpiod_set_value_cansleep(sensor->reset_gpio, 1);
	ret = regulator_bulk_enable(ARRAY_SIZE(sensor->supplies),
				    sensor->supplies);
	if (ret) {
		clk_disable_unprepare(sensor->xclk);
		return ret;
	}
	msleep(2);
	gpiod_set_value_cansleep(sensor->reset_gpio, 0);
	msleep(300);
	return 0;
}

static int gs23_identify(struct gs23 *sensor)
{
	u16 id;
	int ret;

	ret = gs23_read16(sensor, GS23_REG_CHIP_ID, &id);
	if (ret)
		return ret;
	if (id != GS23_CHIP_ID) {
		dev_err(&sensor->client->dev,
			"chip id 0x%04x is not 0x%04x at i2c 0x%02x\n",
			id, GS23_CHIP_ID, sensor->client->addr);
		return -ENODEV;
	}
	dev_info(&sensor->client->dev,
		 "GS23 id 0x%04x, %u lanes, link %llu Hz, xclk %u\n",
		 id, GS23_LANES, GS23_LINK_HZ, GS23_XCLK_HZ);
	return 0;
}

static int gs23_start(struct gs23 *sensor)
{
	unsigned int i;
	int ret;

	for (i = 0; i < ARRAY_SIZE(gs23_1920x1200); i++) {
		if (gs23_1920x1200[i].addr == GS23_REG_DELAY) {
			msleep(gs23_1920x1200[i].val);
			continue;
		}
		if (gs23_1920x1200[i].addr == GS23_REG_MODE)
			continue;
		ret = gs23_write(sensor, gs23_1920x1200[i].addr,
				 gs23_1920x1200[i].val);
		if (ret)
			return ret;
	}
	ret = gs23_write(sensor, 0x3110, sensor->vts >> 8);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3111, sensor->vts & 0xff);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3102, sensor->exposure_lines >> 8);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3103, sensor->exposure_lines & 0xff);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3108, sensor->gain_code >> 8);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3109, sensor->gain_code & 0xff);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x4a00, 0x00);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x4a02, 0x01);
	if (ret)
		return ret;
	return gs23_write(sensor, GS23_REG_MODE, 0x01);
}

static int gs23_stop(struct gs23 *sensor)
{
	return gs23_write(sensor, GS23_REG_MODE, GS23_MODE_STANDBY);
}

static int gs23_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct gs23 *sensor = to_gs23(sd);
	int ret;

	mutex_lock(&sensor->lock);
	if (enable == sensor->streaming) {
		ret = 0;
		goto out;
	}
	if (enable)
		ret = gs23_start(sensor);
	else
		ret = gs23_stop(sensor);
	if (!ret)
		sensor->streaming = enable;
out:
	mutex_unlock(&sensor->lock);
	return ret;
}

static int gs23_init_state(struct v4l2_subdev *sd,
			      struct v4l2_subdev_state *state)
{
	*v4l2_subdev_state_get_format(state, 0) = gs23_fmt;
	return 0;
}

static int gs23_enum_mbus_code(struct v4l2_subdev *sd,
				  struct v4l2_subdev_state *state,
				  struct v4l2_subdev_mbus_code_enum *code)
{
	if (code->index)
		return -EINVAL;
	code->code = MEDIA_BUS_FMT_SRGGB10_1X10;
	return 0;
}

static int gs23_enum_frame_size(struct v4l2_subdev *sd,
				   struct v4l2_subdev_state *state,
				   struct v4l2_subdev_frame_size_enum *fse)
{
	if (fse->index || fse->code != MEDIA_BUS_FMT_SRGGB10_1X10)
		return -EINVAL;
	fse->min_width = fse->max_width = GS23_WIDTH;
	fse->min_height = fse->max_height = GS23_HEIGHT;
	return 0;
}

static int gs23_get_fmt(struct v4l2_subdev *sd,
			   struct v4l2_subdev_state *state,
			   struct v4l2_subdev_format *fmt)
{
	fmt->format = *v4l2_subdev_state_get_format(state, fmt->pad);
	return 0;
}

static int gs23_set_fmt(struct v4l2_subdev *sd,
			   struct v4l2_subdev_state *state,
			   struct v4l2_subdev_format *fmt)
{
	*v4l2_subdev_state_get_format(state, fmt->pad) = gs23_fmt;
	fmt->format = gs23_fmt;
	return 0;
}

static int gs23_get_selection(struct v4l2_subdev *sd,
				 struct v4l2_subdev_state *state,
				 struct v4l2_subdev_selection *sel)
{
	if (sel->target != V4L2_SEL_TGT_CROP &&
	    sel->target != V4L2_SEL_TGT_CROP_BOUNDS &&
	    sel->target != V4L2_SEL_TGT_CROP_DEFAULT)
		return -EINVAL;
	sel->r.left = 0;
	sel->r.top = 0;
	sel->r.width = GS23_WIDTH;
	sel->r.height = GS23_HEIGHT;
	return 0;
}

static const struct v4l2_subdev_video_ops gs23_video_ops = {
	.s_stream = gs23_s_stream,
};

static const struct v4l2_subdev_pad_ops gs23_pad_ops = {
	.enum_mbus_code = gs23_enum_mbus_code,
	.enum_frame_size = gs23_enum_frame_size,
	.get_fmt = gs23_get_fmt,
	.set_fmt = gs23_set_fmt,
	.get_selection = gs23_get_selection,
};

static const struct v4l2_subdev_internal_ops gs23_internal_ops = {
	.init_state = gs23_init_state,
};

static const struct v4l2_subdev_ops gs23_subdev_ops = {
	.video = &gs23_video_ops,
	.pad = &gs23_pad_ops,
};

static int gs23_s_ctrl(struct v4l2_ctrl *ctrl)
{
	struct gs23 *sensor = container_of(ctrl->handler, struct gs23,
					   ctrl_handler);
	u16 vts;
	int ret = 0;

	if (ctrl->id == V4L2_CID_EXPOSURE) {
		sensor->exposure_lines = ctrl->val;
		if (!sensor->streaming)
			return 0;
		ret = gs23_write(sensor, 0x3102, sensor->exposure_lines >> 8);
		if (ret)
			return ret;
		return gs23_write(sensor, 0x3103, sensor->exposure_lines & 0xff);
	}

	if (ctrl->id == V4L2_CID_ANALOGUE_GAIN) {
		sensor->gain_code = ctrl->val;
		if (!sensor->streaming)
			return 0;
		ret = gs23_write(sensor, 0x3108, sensor->gain_code >> 8);
		if (ret)
			return ret;
		return gs23_write(sensor, 0x3109, sensor->gain_code & 0xff);
	}

	if (ctrl->id != V4L2_CID_VBLANK)
		return 0;

	vts = GS23_HEIGHT + ctrl->val;
	sensor->vts = vts;
	__v4l2_ctrl_modify_range(sensor->exposure, 1, vts - 50, 1,
				 min_t(s32, sensor->exposure->val, vts - 50));
	if (sensor->exposure_lines > vts - 50)
		sensor->exposure_lines = vts - 50;
	if (!sensor->streaming)
		return 0;

	ret = gs23_write(sensor, 0x3110, vts >> 8);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3111, vts & 0xff);
	if (ret)
		return ret;
	ret = gs23_write(sensor, 0x3102, sensor->exposure_lines >> 8);
	if (ret)
		return ret;
	return gs23_write(sensor, 0x3103, sensor->exposure_lines & 0xff);
}

static const struct v4l2_ctrl_ops gs23_ctrl_ops = {
	.s_ctrl = gs23_s_ctrl,
};

static int gs23_init_controls(struct gs23 *sensor)
{
	struct v4l2_ctrl_handler *hdl = &sensor->ctrl_handler;
	const s32 hblank = GS23_LINE_LENGTH - GS23_WIDTH;
	const s32 vblank = GS23_FRAME_LENGTH - GS23_HEIGHT;
	const s32 vblank_max = GS23_VTS_MAX - GS23_HEIGHT;
	int ret;

	ret = v4l2_ctrl_handler_init(hdl, 6);
	if (ret)
		return ret;

	hdl->lock = &sensor->lock;
	v4l2_ctrl_new_int_menu(hdl, NULL, V4L2_CID_LINK_FREQ,
			       0, 0, gs23_link_freq);
	v4l2_ctrl_new_std(hdl, NULL, V4L2_CID_PIXEL_RATE,
			  GS23_PIXEL_RATE, GS23_PIXEL_RATE, 1, GS23_PIXEL_RATE);
	v4l2_ctrl_new_std(hdl, NULL, V4L2_CID_HBLANK, hblank, hblank, 1, hblank);
	sensor->vblank = v4l2_ctrl_new_std(hdl, &gs23_ctrl_ops, V4L2_CID_VBLANK,
					  vblank, vblank_max, 1, vblank);
	sensor->exposure = v4l2_ctrl_new_std(hdl, &gs23_ctrl_ops, V4L2_CID_EXPOSURE,
					     1, GS23_FRAME_LENGTH - 50, 1, 594);
	sensor->analogue_gain = v4l2_ctrl_new_std(hdl, &gs23_ctrl_ops,
						  V4L2_CID_ANALOGUE_GAIN,
						  0, 896, 1, 0);

	if (hdl->error)
		return hdl->error;

	sensor->sd.ctrl_handler = hdl;
	sensor->vts = GS23_FRAME_LENGTH;
	sensor->exposure_lines = 594;
	sensor->gain_code = 0;
	return 0;
}

static int gs23_parse_endpoint(struct gs23 *sensor)
{
	struct device *dev = &sensor->client->dev;
	struct fwnode_handle *endpoint;
	struct v4l2_fwnode_endpoint ep = {
		.bus_type = V4L2_MBUS_CSI2_DPHY,
	};
	unsigned int lanes;
	u64 link = 0;
	int ret;

	endpoint = fwnode_graph_get_next_endpoint(dev_fwnode(dev), NULL);
	if (!endpoint)
		return dev_err_probe(dev, -EINVAL, "missing CSI-2 endpoint\n");

	ret = v4l2_fwnode_endpoint_alloc_parse(endpoint, &ep);
	fwnode_handle_put(endpoint);
	if (ret)
		return dev_err_probe(dev, ret, "failed to parse endpoint\n");

	lanes = ep.bus.mipi_csi2.num_data_lanes;
	if (ep.nr_of_link_frequencies > 0)
		link = ep.link_frequencies[0];
	v4l2_fwnode_endpoint_free(&ep);

	if (lanes != GS23_LANES)
		return dev_err_probe(dev, -EINVAL,
				     "table is %u lanes, overlay has %u\n",
				     GS23_LANES, lanes);
	if (link && link != GS23_LINK_HZ)
		return dev_err_probe(dev, -EINVAL,
				     "link frequency %llu does not match %llu\n",
				     link, GS23_LINK_HZ);
	return 0;
}

static int gs23_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct gs23 *sensor;
	int ret;

	sensor = devm_kzalloc(dev, sizeof(*sensor), GFP_KERNEL);
	if (!sensor)
		return -ENOMEM;
	sensor->client = client;
	mutex_init(&sensor->lock);

	sensor->xclk = devm_clk_get(dev, "xclk");
	if (IS_ERR(sensor->xclk))
		return dev_err_probe(dev, PTR_ERR(sensor->xclk), "xclk\n");

	sensor->supplies[0].supply = "avdd";
	sensor->supplies[1].supply = "dovdd";
	sensor->supplies[2].supply = "dvdd";
	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(sensor->supplies),
				      sensor->supplies);
	if (ret)
		return dev_err_probe(dev, ret, "regulators\n");

	sensor->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(sensor->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(sensor->reset_gpio),
				     "reset gpio\n");

	ret = gs23_parse_endpoint(sensor);
	if (ret)
		return ret;

	v4l2_i2c_subdev_init(&sensor->sd, client, &gs23_subdev_ops);
	sensor->sd.internal_ops = &gs23_internal_ops;
	sensor->sd.flags |= V4L2_SUBDEV_FL_HAS_DEVNODE | V4L2_SUBDEV_FL_HAS_EVENTS;
	sensor->pad.flags = MEDIA_PAD_FL_SOURCE;
	sensor->sd.entity.function = MEDIA_ENT_F_CAM_SENSOR;
	ret = media_entity_pads_init(&sensor->sd.entity, 1, &sensor->pad);
	if (ret)
		return ret;

	ret = gs23_init_controls(sensor);
	if (ret)
		goto err_entity;

	sensor->sd.state_lock = &sensor->lock;
	ret = v4l2_subdev_init_finalize(&sensor->sd);
	if (ret)
		goto err_ctrls;

	ret = gs23_power(sensor, true);
	if (ret)
		goto err_subdev;
	ret = gs23_identify(sensor);
	if (ret)
		goto err_power;

	ret = v4l2_async_register_subdev_sensor(&sensor->sd);
	if (ret)
		goto err_power;

	return 0;

err_power:
	gs23_power(sensor, false);
err_subdev:
	v4l2_subdev_cleanup(&sensor->sd);
err_ctrls:
	v4l2_ctrl_handler_free(&sensor->ctrl_handler);
err_entity:
	media_entity_cleanup(&sensor->sd.entity);
	mutex_destroy(&sensor->lock);
	return ret;
}

static void gs23_remove(struct i2c_client *client)
{
	struct v4l2_subdev *sd = i2c_get_clientdata(client);
	struct gs23 *sensor = to_gs23(sd);

	v4l2_async_unregister_subdev(sd);
	gs23_power(sensor, false);
	v4l2_subdev_cleanup(sd);
	v4l2_ctrl_handler_free(&sensor->ctrl_handler);
	media_entity_cleanup(&sd->entity);
	mutex_destroy(&sensor->lock);
}

static const struct of_device_id gs23_of_match[] = {
	{ .compatible = "kaimou,gs23" },
	{ }
};
MODULE_DEVICE_TABLE(of, gs23_of_match);

static const struct i2c_device_id gs23_id[] = {
	{ "gs23" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, gs23_id);

static struct i2c_driver gs23_i2c_driver = {
	.driver = {
		.name = "gs23",
		.of_match_table = gs23_of_match,
	},
	.probe = gs23_probe,
	.remove = gs23_remove,
	.id_table = gs23_id,
};
module_i2c_driver(gs23_i2c_driver);

MODULE_DESCRIPTION("Kaimou GS2.3 CSI-2 sensor driver");
MODULE_LICENSE("GPL");
