#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/thermal.h>
#include <linux/workqueue.h>

#define TEMP_NODE_SENSOR_NAMES "lenovo,temperature-names"
#define SENSOR_LISTENER_NAMES "lenovo,sensor-listener-names"
#define DEFAULT_TEMPERATURE 0
#define LENOVO_SYS_TEMP_NAME_LENGTH 20

#define MODEL_VERSION		3

struct lenovo_sys_temp_sensor {
	struct thermal_zone_device *tz_dev;
	const char *name;
	int temp;
};

struct lenovo_sys_temp_dev {
	struct platform_device *pdev;
	int num_sensors;
	int num_sensors_listener;
	struct lenovo_sys_temp_sensor *sensor;
	struct lenovo_sys_temp_sensor *sensor_listener;
	struct delayed_work temp_changed_work;
};

static struct lenovo_sys_temp_dev *sys_temp_dev;

static int lenovo_sys_temp_get(struct thermal_zone_device *thermal,
			    int *temp)
{
	struct lenovo_sys_temp_sensor *sensor = thermal->devdata;

	if (!sensor)
		return -EINVAL;

	*temp = sensor->temp;
	return 0;
}

static struct thermal_zone_device_ops lenovo_sys_temp_ops = {
	.get_temp = lenovo_sys_temp_get,
};

static int tz_init;
static int tz_count;
static void temp_changed_work_func(struct work_struct *work)
{
	int num_sensors_listener, i, desc = 0;
	char buf[1024];
	int front_temp, back_temp, user_front, user_backleft, user_backright, max_temp, user_max_temp;
	int delay_time = 200;
	int ret;
	int prod = 0;
	struct device_node *node;

	if (!sys_temp_dev)
		return;

	num_sensors_listener = sys_temp_dev->num_sensors_listener;

	if (!tz_init) {
		if (tz_count > 10)
			return;
		else
			tz_count++;

		node = sys_temp_dev->pdev->dev.of_node;
		for (i = 0; i < num_sensors_listener; i++) {
			ret = of_property_read_string_index(node,
							SENSOR_LISTENER_NAMES, i,
							&sys_temp_dev->sensor_listener[i].name);
			if (ret) {
				dev_err(&sys_temp_dev->pdev->dev, "Unable to read of_prop string\n");
				goto work_exit;
			}

			sys_temp_dev->sensor_listener[i].temp = DEFAULT_TEMPERATURE;
			if (sys_temp_dev->sensor_listener[i].name) {
				sys_temp_dev->sensor_listener[i].tz_dev =
				thermal_zone_get_zone_by_name(sys_temp_dev->sensor_listener[i].name);
				if (IS_ERR(sys_temp_dev->sensor_listener[i].tz_dev)) {
					dev_err(&sys_temp_dev->pdev->dev,
						"thermal_zone_get_zone_by_name() failed."
						"name %s, i %d\n", sys_temp_dev->sensor_listener[i].name, i);
					goto work_exit;
				}
			} else {
				dev_err(&sys_temp_dev->pdev->dev,
					"Invalid sensor listener name\n");
				goto work_exit;
			}
		}
		tz_init = 1;
	}

	for (i = 0; i < num_sensors_listener; i++) {
		if (sys_temp_dev->sensor_listener[i].tz_dev) {

			thermal_zone_get_temp(sys_temp_dev->sensor_listener[i].tz_dev,
					&sys_temp_dev->sensor_listener[i].temp);
		} else {
			dev_err(&sys_temp_dev->pdev->dev,
				"Invalid thermal zone\n");
			return;
		}
	}

	for (i = 0; i < num_sensors_listener; i++) {
		desc +=
			sprintf(buf + desc, "[%d]%s=%d ",
			i,
			sys_temp_dev->sensor_listener[i].name,
			sys_temp_dev->sensor_listener[i].temp);
	}

	prod = 1;
	front_temp = (sys_temp_dev->sensor_listener[0].temp * 603
			+ sys_temp_dev->sensor_listener[1].temp * -176
			+ sys_temp_dev->sensor_listener[2].temp * 27
			+ sys_temp_dev->sensor_listener[3].temp * 251
			+ sys_temp_dev->sensor_listener[4].temp * 593
			+ sys_temp_dev->sensor_listener[5].temp * -125
			+ sys_temp_dev->sensor_listener[6].temp * -156
			- 114809)
			/ 1000;
	front_temp += 1000;
	back_temp = (sys_temp_dev->sensor_listener[0].temp * 540
			+ sys_temp_dev->sensor_listener[1].temp * -126
			+ sys_temp_dev->sensor_listener[2].temp * 51
			+ sys_temp_dev->sensor_listener[3].temp * 225
			+ sys_temp_dev->sensor_listener[4].temp * 477
			+ sys_temp_dev->sensor_listener[5].temp * -166
                        + sys_temp_dev->sensor_listener[6].temp * -37
			+ 1240430)
			/ 1000;
	back_temp += 1000;
	user_front = (sys_temp_dev->sensor_listener[0].temp * -117
			+ sys_temp_dev->sensor_listener[1].temp * 352
			+ sys_temp_dev->sensor_listener[2].temp * 1191
			+ sys_temp_dev->sensor_listener[3].temp * -354
			+ sys_temp_dev->sensor_listener[4].temp * -18
			+ 733673)
			/ 1000;
	user_backleft = (sys_temp_dev->sensor_listener[0].temp * 81
			+ sys_temp_dev->sensor_listener[1].temp * 299
			+ sys_temp_dev->sensor_listener[2].temp * -105
			+ sys_temp_dev->sensor_listener[3].temp * 367
			+ sys_temp_dev->sensor_listener[4].temp * 215
			+ 3341326)
			/ 1000;
	user_backright = (sys_temp_dev->sensor_listener[0].temp * 167
			+ sys_temp_dev->sensor_listener[1].temp * -51
			+ sys_temp_dev->sensor_listener[2].temp * 265
			+ sys_temp_dev->sensor_listener[3].temp * 304
			+ sys_temp_dev->sensor_listener[4].temp * 180
			+ 3167134)
			/ 1000;
	max_temp = max(front_temp, back_temp);
	user_max_temp = max(user_front, user_backleft);
	user_max_temp = max(user_max_temp, user_backright);

	dev_info(&sys_temp_dev->pdev->dev,
		"temperature front_temp=%d back_temp=%d user_temp=%d "
		"user_front=%d user_backleft=%d user_backright=%d "
		"quiet-therm=%d ap-therm=%d\n",
		front_temp, back_temp, user_max_temp,
		user_front, user_backleft, user_backright,
		sys_temp_dev->sensor_listener[0].temp,
		sys_temp_dev->sensor_listener[1].temp);

	for (i = 0; i < sys_temp_dev->num_sensors; i++) {
		if (!strncasecmp(sys_temp_dev->sensor[i].name,
				 "front_temp",
				 LENOVO_SYS_TEMP_NAME_LENGTH)) {
			sys_temp_dev->sensor[i].temp = front_temp;
		} else if (!strncasecmp(sys_temp_dev->sensor[i].name,
				 "back_temp",
				 LENOVO_SYS_TEMP_NAME_LENGTH)) {
			sys_temp_dev->sensor[i].temp = max_temp;
		} else if (!strncasecmp(sys_temp_dev->sensor[i].name,
				 "user_temp",
				 LENOVO_SYS_TEMP_NAME_LENGTH)) {
			sys_temp_dev->sensor[i].temp = user_max_temp;
		} else if (!strncasecmp(sys_temp_dev->sensor[i].name,
				 "user_front_temp",
				 LENOVO_SYS_TEMP_NAME_LENGTH)) {
			sys_temp_dev->sensor[i].temp = user_front;
		} else if (!strncasecmp(sys_temp_dev->sensor[i].name,
				 "user_back_temp",
				 LENOVO_SYS_TEMP_NAME_LENGTH)) {
			sys_temp_dev->sensor[i].temp = max(user_backright, user_backleft);
		}
	}

	for (i = 0; i < sys_temp_dev->num_sensors; i++) {
		desc +=
			sprintf(buf + desc, "[%d]%s=%d ",
			i,
			sys_temp_dev->sensor[i].name,
			sys_temp_dev->sensor[i].temp);
	}

	//dev_info(&sys_temp_dev->pdev->dev, "V=%d prod=%d %s\n", MODEL_VERSION, prod, buf);
	delay_time = 5000;

work_exit:
	schedule_delayed_work(&sys_temp_dev->temp_changed_work, msecs_to_jiffies(delay_time));
	return;
}

static int lenovo_sys_temp_probe(struct platform_device *pdev)
{
	int ret = 0;
	int i;
	struct device_node *node;
	int num_sensors;
	int num_registered = 0;
	int num_sensors_listener;

	dev_err(&pdev->dev, "Enter\n");

	if (!pdev)
		return -ENODEV;

	node = pdev->dev.of_node;
	if (!node) {
		dev_err(&pdev->dev, "bad of_node\n");
		return -ENODEV;
	}

	num_sensors = of_property_count_strings(node, TEMP_NODE_SENSOR_NAMES);
	if (num_sensors <= 0) {
		dev_err(&pdev->dev,
			"bad number of sensors: %d\n", num_sensors);
		return -EINVAL;
	}

	num_sensors_listener = of_property_count_strings(node, SENSOR_LISTENER_NAMES);
	if (num_sensors_listener <= 0) {
		dev_err(&pdev->dev,
			"bad number of sensors-listener: %d\n", num_sensors_listener);
	}

	sys_temp_dev = devm_kzalloc(&pdev->dev, sizeof(struct lenovo_sys_temp_dev),
				    GFP_KERNEL);
	if (!sys_temp_dev) {
		dev_err(&pdev->dev,
			"Unable to alloc memory for sys_temp_dev\n");
		return -ENOMEM;
	}

	sys_temp_dev->pdev = pdev;
	sys_temp_dev->num_sensors = num_sensors;

	sys_temp_dev->sensor =
		(struct lenovo_sys_temp_sensor *)devm_kzalloc(&pdev->dev,
		(num_sensors * sizeof(struct lenovo_sys_temp_sensor)), GFP_KERNEL);
	if (!sys_temp_dev->sensor) {
		dev_err(&pdev->dev,
			"Unable to alloc memory for sensor\n");
		return -ENOMEM;
	}

	for (i = 0; i < num_sensors; i++) {
		ret = of_property_read_string_index(node,
						TEMP_NODE_SENSOR_NAMES, i,
						&sys_temp_dev->sensor[i].name);
		if (ret) {
			dev_err(&pdev->dev, "Unable to read of_prop string\n");
			goto err_thermal_unreg;
		}

		sys_temp_dev->sensor[i].temp = DEFAULT_TEMPERATURE;
		sys_temp_dev->sensor[i].tz_dev =
		   thermal_zone_device_register_with_trips(sys_temp_dev->sensor[i].name,
						NULL, 0, 0,
						&sys_temp_dev->sensor[i],
						&lenovo_sys_temp_ops,
						NULL, 0, 0);
		if (IS_ERR(sys_temp_dev->sensor[i].tz_dev)) {
			dev_err(&pdev->dev,
				"thermal_zone_device_register_with_trips() failed.\n");
			ret = -ENODEV;
			goto err_thermal_unreg;
		}
		num_registered = i + 1;
	}

	platform_set_drvdata(pdev, sys_temp_dev);

	if (num_sensors_listener <= 0) {
		dev_info(&sys_temp_dev->pdev->dev,
				"No configure sensors listener !\n");
		goto err_sensors_listener;
	}

	sys_temp_dev->num_sensors_listener = num_sensors_listener;
	sys_temp_dev->sensor_listener =
		(struct lenovo_sys_temp_sensor *)devm_kzalloc(&pdev->dev,
		(num_sensors_listener * sizeof(struct lenovo_sys_temp_sensor)),
				       GFP_KERNEL);
	if (!sys_temp_dev->sensor_listener) {
		dev_err(&pdev->dev,
			"Unable to alloc memory for sensor_listener\n");
		goto err_sensors_listener;
	}

	INIT_DELAYED_WORK(&sys_temp_dev->temp_changed_work, temp_changed_work_func);
	schedule_delayed_work(&sys_temp_dev->temp_changed_work, msecs_to_jiffies(5000));

	dev_err(&pdev->dev, "Done\n");
	return 0;

err_sensors_listener:
	return ret;

err_thermal_unreg:
	for (i = 0; i < num_registered; i++)
		thermal_zone_device_unregister(sys_temp_dev->sensor[i].tz_dev);

	devm_kfree(&pdev->dev, sys_temp_dev);
	return ret;
}

static int lenovo_sys_temp_remove(struct platform_device *pdev)
{
	int i;
	struct lenovo_sys_temp_dev *dev =  platform_get_drvdata(pdev);

	for (i = 0; i < dev->num_sensors; i++)
		thermal_zone_device_unregister(dev->sensor[i].tz_dev);

	platform_set_drvdata(pdev, NULL);
	devm_kfree(&pdev->dev, sys_temp_dev);
	return 0;
}

static const struct of_device_id lenovo_sys_temp_match_table[] = {
	{.compatible = "lenovo,sys-temp"},
	{},
};
MODULE_DEVICE_TABLE(of, lenovo_sys_temp_match_table);

static struct platform_driver lenovo_sys_temp_driver = {
	.probe = lenovo_sys_temp_probe,
	.remove = lenovo_sys_temp_remove,
	.driver = {
		.name = "lenovo_sys_temp",
		.owner = THIS_MODULE,
		.of_match_table = lenovo_sys_temp_match_table,
	},
};

static int __init lenovo_sys_temp_init(void)
{
	return platform_driver_register(&lenovo_sys_temp_driver);
}

static void __exit lenovo_sys_temp_exit(void)
{
	platform_driver_unregister(&lenovo_sys_temp_driver);
}

late_initcall(lenovo_sys_temp_init);
module_exit(lenovo_sys_temp_exit);

MODULE_SOFTDEP("pre: qcom_spmi_adc5_gen3");
MODULE_ALIAS("platform:lenovo_sys_temp");
MODULE_AUTHOR("Lenovo");
MODULE_DESCRIPTION("Lenovo Thermal");
MODULE_LICENSE("GPL");
