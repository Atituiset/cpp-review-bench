// AUTO-DRAFT from torvalds/linux PR #6320ee84a35854bb5d2af67975857ffad33b4b23
/* 标准头由采集器按切片用到的 libc 符号推断补齐 */
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
  // <<< BUG ANCHOR
struct acpi_gpio_info {
	struct acpi_device *adev;
	enum gpiod_flags flags;
	bool gpioint;
	bool wake_capable;
	int pin_config;
	int polarity;
	int triggering;
	unsigned int debounce;
	unsigned int quirks;
};
/* …（同文件无关代码省略）… */
static struct gpio_desc *acpi_get_gpiod(acpi_handle parent, char *path, unsigned int pin)
{
	acpi_handle handle;
	acpi_status status;

	status = acpi_get_handle(parent, path, &handle);
	if (ACPI_FAILURE(status))
		return ERR_PTR(-ENODEV);

	struct gpio_device *gdev __free(gpio_device_put) =
				gpio_device_find(handle, acpi_gpiochip_find);
	if (!gdev)
		return ERR_PTR(-EPROBE_DEFER);

	return gpio_device_get_desc(gdev, pin);
}
/* …（同文件无关代码省略）… */
static enum gpiod_flags
acpi_gpio_to_gpiod_flags(const struct acpi_resource_gpio *agpio, int polarity)
{
	/* GpioInt() implies input configuration */
	if (agpio->connection_type == ACPI_RESOURCE_GPIO_TYPE_INT)
		return GPIOD_IN;

	switch (agpio->io_restriction) {
	case ACPI_IO_RESTRICT_INPUT:
		return GPIOD_IN;
	case ACPI_IO_RESTRICT_OUTPUT:
		/*
		 * ACPI GPIO resources don't contain an initial value for the
		 * GPIO. Therefore we deduce that value from the pull field
		 * and the polarity instead. If the pin is pulled up we assume
		 * default to be high, if it is pulled down we assume default
		 * to be low, otherwise we leave pin untouched. For active low
		 * polarity values will be switched. See also
		 * Documentation/firmware-guide/acpi/gpio-properties.rst.
		 */
		switch (agpio->pin_config) {
		case ACPI_PIN_CONFIG_PULLUP:
			return polarity == GPIO_ACTIVE_LOW ? GPIOD_OUT_LOW : GPIOD_OUT_HIGH;
		case ACPI_PIN_CONFIG_PULLDOWN:
			return polarity == GPIO_ACTIVE_LOW ? GPIOD_OUT_HIGH : GPIOD_OUT_LOW;
		default:
			break;
		}
		break;
	default:
		break;
	}

	/*
	 * Assume that the BIOS has configured the direction and pull
	 * accordingly.
	 */
	return GPIOD_ASIS;
}
/* …（同文件无关代码省略）… */
static bool acpi_gpio_irq_is_wake(struct device *parent,
				  const struct acpi_resource_gpio *agpio)
{
	unsigned int pin;

	if (agpio->pin_table_length == 0)
		return false;

	pin = agpio->pin_table[0];

	if (agpio->wake_capable != ACPI_WAKE_CAPABLE)
		return false;

	if (acpi_gpio_in_ignore_list(ACPI_GPIO_IGNORE_WAKE, dev_name(parent), pin)) {
		dev_info(parent, "Ignoring wakeup on pin %u\n", pin);
		return false;
	}

	return true;
}
/* …（同文件无关代码省略）… */
static bool acpi_get_driver_gpio_data(struct acpi_device *adev,
				      const char *name, int index,
				      struct fwnode_reference_args *args,
				      unsigned int *quirks)
{
	const struct acpi_gpio_mapping *gm;

	if (!adev || !adev->driver_gpios)
		return false;

	for (gm = adev->driver_gpios; gm->name; gm++)
		if (!strcmp(name, gm->name) && gm->data && index < gm->size) {
			const struct acpi_gpio_params *params = gm->data + index;

			args->fwnode = acpi_fwnode_handle(adev);
			args->args[0] = params->crs_entry_index;
			args->args[1] = params->line_index;
			args->args[2] = params->active_low;
			args->nargs = 3;

			*quirks = gm->quirks;
			return true;
		}

	return false;
}
/* …（同文件无关代码省略）… */
struct acpi_gpio_lookup {
	struct acpi_gpio_params params;
	struct acpi_gpio_info *info;
	struct gpio_desc *desc;
	int n;
};
/* …（同文件无关代码省略）… */
static int acpi_populate_gpio_lookup(struct acpi_resource *ares, void *data)
{
	struct acpi_gpio_lookup *lookup = data;
	struct acpi_gpio_params *params = &lookup->params;
	struct acpi_gpio_info *info = lookup->info;

	if (ares->type != ACPI_RESOURCE_TYPE_GPIO)
		return 1;

	if (!lookup->desc) {
		const struct acpi_resource_gpio *agpio = &ares->data.gpio;
		bool gpioint = agpio->connection_type == ACPI_RESOURCE_GPIO_TYPE_INT;
		struct gpio_desc *desc;
		u16 pin_index;

		if (info->quirks & ACPI_GPIO_QUIRK_ONLY_GPIOIO && gpioint)
			params->crs_entry_index++;

		if (lookup->n++ != params->crs_entry_index)
			return 1;

		pin_index = params->line_index;
		if (pin_index >= agpio->pin_table_length)
			return 1;

		if (info->quirks & ACPI_GPIO_QUIRK_ABSOLUTE_NUMBER)
			desc = gpio_to_desc(agpio->pin_table[pin_index]);
		else
			desc = acpi_get_gpiod(acpi_device_handle(info->adev),
					      agpio->resource_source.string_ptr,
					      agpio->pin_table[pin_index]);
		lookup->desc = desc;
		info->pin_config = agpio->pin_config;
		info->debounce = agpio->debounce_timeout;
		info->gpioint = gpioint;
		info->wake_capable = acpi_gpio_irq_is_wake(&info->adev->dev, agpio);

		/*
		 * Polarity and triggering are only specified for GpioInt
		 * resource.
		 * Note: we expect here:
		 * - ACPI_ACTIVE_LOW == GPIO_ACTIVE_LOW
		 * - ACPI_ACTIVE_HIGH == GPIO_ACTIVE_HIGH
		 */
		if (info->gpioint) {
			info->polarity = agpio->polarity;
			info->triggering = agpio->triggering;
		} else {
			info->polarity = params->active_low;
		}

		info->flags = acpi_gpio_to_gpiod_flags(agpio, info->polarity);
	}

	return 1;
}
/* …（同文件无关代码省略）… */
static int acpi_gpio_resource_lookup(struct acpi_gpio_lookup *lookup)
{
	struct acpi_gpio_info *info = lookup->info;
	struct acpi_device *adev = info->adev;
	struct list_head res_list;
	int ret;

	INIT_LIST_HEAD(&res_list);

	ret = acpi_dev_get_resources(adev, &res_list,
				     acpi_populate_gpio_lookup,
				     lookup);
	if (ret < 0)
		return ret;

	acpi_dev_free_resource_list(&res_list);

	if (!lookup->desc)
		return -ENOENT;

	return 0;
}
/* …（同文件无关代码省略）… */
static int acpi_gpio_property_lookup(struct fwnode_handle *fwnode, const char *propname,
				     struct acpi_gpio_lookup *lookup)
{
	struct fwnode_reference_args args;
	struct acpi_gpio_params *params = &lookup->params;
	struct acpi_gpio_info *info = lookup->info;
	unsigned int index = params->crs_entry_index;
	unsigned int quirks = 0;
	int ret;

	memset(&args, 0, sizeof(args));

	ret = __acpi_node_get_property_reference(fwnode, propname, index, 3, &args);
	if (ret) {
		struct acpi_device *adev;

		adev = to_acpi_device_node(fwnode);
		if (!acpi_get_driver_gpio_data(adev, propname, index, &args, &quirks))
			return ret;
	}
	/*
	 * The property was found and resolved, so need to lookup the GPIO based
	 * on returned args.
	 */
	if (!to_acpi_device_node(args.fwnode))
		return -EINVAL;
	if (args.nargs != 3)
		return -EPROTO;

	params->crs_entry_index = args.args[0];
	params->line_index = args.args[1];
	params->active_low = !!args.args[2];

	info->adev = to_acpi_device_node(args.fwnode);
	info->quirks = quirks;

	return 0;
}
/* …（同文件无关代码省略）… */
static int acpi_get_gpiod_by_index(struct acpi_device *adev, const char *propname,
				   struct acpi_gpio_lookup *lookup)
{
	struct acpi_gpio_params *params = &lookup->params;
	struct acpi_gpio_info *info = lookup->info;
	int ret;

	if (propname) {
		dev_dbg(&adev->dev, "GPIO: looking up %s\n", propname);

		ret = acpi_gpio_property_lookup(acpi_fwnode_handle(adev), propname, lookup);
		if (ret)
			return ret;

		dev_dbg(&adev->dev, "GPIO: _DSD returned %s %u %u %u\n",
			dev_name(&info->adev->dev),
			params->crs_entry_index, params->line_index, params->active_low);
	} else {
		dev_dbg(&adev->dev, "GPIO: looking up %u in _CRS\n", params->crs_entry_index);
		info->adev = adev;
	}

	return acpi_gpio_resource_lookup(lookup);
}
/* …（同文件无关代码省略）… */
static int acpi_get_gpiod_from_data(struct fwnode_handle *fwnode, const char *propname,
				    struct acpi_gpio_lookup *lookup)
{
	int ret;

	if (!is_acpi_data_node(fwnode))
		return -ENODEV;

	if (!propname)
		return -EINVAL;

	ret = acpi_gpio_property_lookup(fwnode, propname, lookup);
	if (ret)
		return ret;

	return acpi_gpio_resource_lookup(lookup);
}
/* …（同文件无关代码省略）… */
static struct gpio_desc *
__acpi_find_gpio(struct fwnode_handle *fwnode, const char *con_id, unsigned int idx,
		 bool can_fallback, struct acpi_gpio_info *info)
{
	struct acpi_device *adev = to_acpi_device_node(fwnode);
	struct acpi_gpio_lookup lookup;
	struct gpio_desc *desc;
	char propname[32];
	int ret;

	memset(&lookup, 0, sizeof(lookup));
	lookup.params.crs_entry_index = idx;
	lookup.info = info;

	/* Try first from _DSD */
	for_each_gpio_property_name(propname, con_id) {
		if (adev)
			ret = acpi_get_gpiod_by_index(adev, propname, &lookup);
		else
			ret = acpi_get_gpiod_from_data(fwnode, propname, &lookup);
		if (ret)
			continue;

		desc = lookup.desc;
		if (PTR_ERR(desc) == -EPROBE_DEFER)
			return desc;

		if (!IS_ERR(desc))
			return desc;
	}

	/* Then from plain _CRS GPIOs */
	if (can_fallback) {
		ret = acpi_get_gpiod_by_index(adev, NULL, &lookup);
		if (ret)
			return ERR_PTR(ret);

		return lookup.desc;
	}

	return ERR_PTR(-ENOENT);
}
/* …（同文件无关代码省略）… */
		struct acpi_gpio_info info = {};
		struct gpio_desc *desc;

		/* Ignore -EPROBE_DEFER, it only matters if idx matches */
		desc = __acpi_find_gpio(fwnode, con_id, i, true, &info);
		if (IS_ERR(desc) && PTR_ERR(desc) != -EPROBE_DEFER)
			return PTR_ERR(desc);

		if (info.gpioint && idx++ == index) {
			unsigned long lflags = GPIO_LOOKUP_FLAGS_DEFAULT;
