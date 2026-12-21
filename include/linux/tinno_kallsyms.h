#ifndef __TINNO_KALLSYMS_H__
#define __TINNO_KALLSYMS_H__

#include <linux/kprobes.h>
#include <linux/kallsyms.h>

unsigned long __nocfi tinno_kallsyms_lookup_name(const char *name);

extern bool is_factory_build;
extern bool is_commercial;
extern bool is_bootmode;

#endif /* __RPMB_H__ */