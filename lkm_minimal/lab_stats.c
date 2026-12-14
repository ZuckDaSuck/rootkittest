#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/timekeeping.h>
#include <linux/atomic.h>
#include <linux/errno.h>

#define PROC_NAME "lab_stats"

static struct proc_dir_entry *lab_entry;
static atomic_t show_count = ATOMIC_INIT(0);

/* Funkcija koja proizvodi sadržaj /proc datoteke. */
static int lab_stats_show(struct seq_file *m, void *v)
{
    int count = atomic_inc_return(&show_count);
    unsigned long long uptime =
        (unsigned long long)ktime_get_boottime_seconds();

    seq_printf(m, "uptime_seconds: %llu\n", uptime);
    seq_printf(m, "show_count: %d\n", count);

    return 0;
}

static int lab_stats_open(struct inode *inode, struct file *file)
{
    return single_open(file, lab_stats_show, NULL);
}

static const struct proc_ops lab_stats_ops = {
    .proc_open    = lab_stats_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int __init lab_stats_init(void)
{
    lab_entry = proc_create(PROC_NAME, 0444, NULL, &lab_stats_ops);

    if (!lab_entry) {
        pr_err("lab_stats: nije moguce stvoriti /proc unos\n");
        return -ENOMEM;
    }

    pr_info("lab_stats: modul ucitan, /proc/%s dostupan\n", PROC_NAME);
    return 0;
}

static void __exit lab_stats_exit(void)
{
    proc_remove(lab_entry);
    pr_info("lab_stats: modul uklonjen\n");
}

module_init(lab_stats_init);
module_exit(lab_stats_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Edukacijski LKM s /proc uptimeom i brojacem");
MODULE_VERSION("1.0");