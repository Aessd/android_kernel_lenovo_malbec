// SPDX-License-Identifier: GPL-2.0-or-later
#include <linux/module.h>
#include <linux/tinno_kallsyms.h>
#include <linux/of.h>

bool is_factory_build;
EXPORT_SYMBOL_GPL(is_factory_build);
bool is_commercial;
EXPORT_SYMBOL_GPL(is_commercial);
bool is_bootmode;
EXPORT_SYMBOL_GPL(is_bootmode);
#ifdef CONFIG_KPROBES
static unsigned long (*g_kallsyms_lookup_name)(const char *name);

static int __nocfi tinno_get_kallsyms(void)
{
	struct kprobe kp;
	int ret;

	memset(&kp, 0, sizeof(kp));
	kp.symbol_name = "kallsyms_lookup_name";
	kp.pre_handler = NULL;
	kp.addr = NULL;
	ret = register_kprobe(&kp);
	if (ret < 0) {
		pr_err("register kallsyms_lookup_name kporbe failed!, ret = %d\n", ret);
		return ret;
	}
	g_kallsyms_lookup_name = (unsigned long (*)(const char *))((unsigned long)kp.addr);
	if (!g_kallsyms_lookup_name)
		pr_err("g_kallsyms_lookup_name is null\n");
	unregister_kprobe(&kp);
	return 0;
}
#endif

unsigned long __nocfi tinno_kallsyms_lookup_name(const char *name)
{
	pr_info("%s: %s\n", __func__, name);
#ifdef CONFIG_KPROBES
	pr_info("%s: by g_kallsyms_lookup_name!\n", __func__);
	if (unlikely(!g_kallsyms_lookup_name)) {
		pr_err("%s: g_kallsyms_lookup_name not init\n", __func__);
		return 0;
	}
	return g_kallsyms_lookup_name(name);
#else
	pr_info("%s: by orgin kallsyms_lookup_name!\n", __func__);
	return kallsyms_lookup_name(name);
#endif
}
EXPORT_SYMBOL_GPL(tinno_kallsyms_lookup_name);

static void get_cmd_bootargs(void)
{
	struct device_node *of_chosen;
	const char *bootargs;

	is_factory_build = false;
	is_commercial = false;
	is_bootmode = false;

	of_chosen = of_find_node_by_path("/chosen");
	if (of_chosen) {
		bootargs = of_get_property(of_chosen, "bootargs", NULL);
		if (bootargs) {
			if (strstr(bootargs, "factory_build=1"))
				is_factory_build = true;
			if (strstr(bootargs, "commercial"))
				is_commercial = true;
			if (strstr(bootargs, "bootmode=charger"))
				is_bootmode = true;
		}
	}

	pr_info("%s: kernel factory_build = %d, is_commercial = %d\n",
		__func__, is_factory_build, is_commercial);
}

static int __init tinno_kallsyms_init(void)
{
	int ret = 0;

	pr_info("%s Entry\n", __func__);

	get_cmd_bootargs();
#ifdef CONFIG_KPROBES
	ret = tinno_get_kallsyms();
	if (unlikely(ret)) {
		pr_err("%s: tinno_get_kallsyms failed!\n", __func__);
		return 0;
	}
#endif

	return 0;
}

static void __exit tinno_kallsyms_exit(void)
{
	pr_info("%s Entry\n", __func__);
}

early_initcall(tinno_kallsyms_init);
module_exit(tinno_kallsyms_exit);

MODULE_AUTHOR("hq bsp system team");
MODULE_DESCRIPTION("hq common kernel kallsyms driver");
MODULE_LICENSE("GPL");
