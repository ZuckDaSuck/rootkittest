Minimal Linux Rootkit (teaching demo)
A small LKM that makes itself, its files, and chosen processes invisible to normal userland tools. Written for a Computer Security lab on Linux Mint 21.3 "Virginia" (kernel 5.15, x86_64).

Three primitives, one each:

Primitive	Mechanism	Visible effect
File hiding	getdents64 syscall hook	ls, find skip files prefixed rootkit_
Process hiding	kill syscall hook, signal 63	ps, top, /proc listing lose the PID
Module hiding	list_del_init(&THIS_MODULE->list)	lsmod, /proc/modules, rmmod lose the module
Requirements
sudo apt install build-essential linux-headers-$(uname -r)
Secure Boot must be off, or the module signed. Check with mokutil --sb-state. If it reports enabled, either disable Secure Boot in firmware or run sudo mokutil --disable-validation and complete the MOK enrolment on reboot.

Build
make
Load
sudo dmesg -C
sudo insmod rootkit.ko
dmesg | tail
To keep the module listed so rmmod still works, load with hide_self=0 instead.

Demonstrate
# 1. file hiding
touch rootkit_secret.txt notes.txt
ls                          # only notes.txt appears
stat rootkit_secret.txt     # direct path still works

# 2. process hiding
sleep 1000 &
PID=$!
kill -63 $PID               # hide
ps -p $PID                  # gone
ls /proc | grep $PID        # gone
kill -63 $PID               # toggle back
ps -p $PID                  # visible again

# 3. module hiding
lsmod | grep rootkit        # empty
Unload
sudo rmmod rootkit          # only if loaded with hide_self=0
With hide_self=1 the module is off the list and rmmod cannot find it. Reboot, or develop with hide_self=0.

How it works
sys_call_table is const and page-protected, so wp_off() clears CR0.WP with inline asm before the pointers are overwritten and wp_on() restores it. native_write_cr0() cannot be used because it re-pins the bit since 5.3. set_memory_rw() is the tidier alternative; the CR0 route is used because it shows exactly which protection is being defeated.

kallsyms_lookup_name stopped being exported in 5.7, so a throwaway kprobe on its own symbol is registered purely to read kp.addr.

getdents64 is hooked rather than readdir because every userland directory lister funnels through it. The hook copies the stream into kernel memory, folds hidden records into the preceding d_reclen, and copies it back, so userspace receives a shorter but well-formed buffer.

kill is a convenient covert channel: signal 63 is a free real-time signal, and the hook returns 0 without calling the original, so the process never sees it. PID hiding is restricted to /proc by checking s_magic on the directory fd, so a regular file named e.g. 1234 is unaffected.

Limitations
cat /proc/PID/status still works — only the directory entry is hidden.
/proc/kallsyms still lists the module's own symbols.
Nothing masks the hook: comparing sys_call_table entries against their __x64_sys_* originals reveals it instantly.
The module_mutex is not taken around list_del_init, so the unlink is technically unsynchronised.
No KPTI or SMEP/SMAP handling — it is a bare function-pointer swap.
PID hiding is a string compare, so a reused PID in one session is confusing.
Files
rootkit.c — module sourceMinimal Linux Rootkit (teaching demo)
A small LKM that makes itself, its files, and chosen processes invisible to normal userland tools. Written for a Computer Security lab on Linux Mint 21.3 "Virginia" (kernel 5.15, x86_64).

Three primitives, one each:

Primitive	Mechanism	Visible effect
File hiding	getdents64 syscall hook	ls, find skip files prefixed rootkit_
Process hiding	kill syscall hook, signal 63	ps, top, /proc listing lose the PID
Module hiding	list_del_init(&THIS_MODULE->list)	lsmod, /proc/modules, rmmod lose the module
Requirements
sudo apt install build-essential linux-headers-$(uname -r)
Secure Boot must be off, or the module signed. Check with mokutil --sb-state. If it reports enabled, either disable Secure Boot in firmware or run sudo mokutil --disable-validation and complete the MOK enrolment on reboot.

Build
make
Load
sudo dmesg -C
sudo insmod rootkit.ko
dmesg | tail
To keep the module listed so rmmod still works, load with hide_self=0 instead.

Demonstrate
# 1. file hiding
touch rootkit_secret.txt notes.txt
ls                          # only notes.txt appears
stat rootkit_secret.txt     # direct path still works

# 2. process hiding
sleep 1000 &
PID=$!
kill -63 $PID               # hide
ps -p $PID                  # gone
ls /proc | grep $PID        # gone
kill -63 $PID               # toggle back
ps -p $PID                  # visible again

# 3. module hiding
lsmod | grep rootkit        # empty
Unload
sudo rmmod rootkit          # only if loaded with hide_self=0
With hide_self=1 the module is off the list and rmmod cannot find it. Reboot, or develop with hide_self=0.

How it works
sys_call_table is const and page-protected, so wp_off() clears CR0.WP with inline asm before the pointers are overwritten and wp_on() restores it. native_write_cr0() cannot be used because it re-pins the bit since 5.3. set_memory_rw() is the tidier alternative; the CR0 route is used because it shows exactly which protection is being defeated.

kallsyms_lookup_name stopped being exported in 5.7, so a throwaway kprobe on its own symbol is registered purely to read kp.addr.

getdents64 is hooked rather than readdir because every userland directory lister funnels through it. The hook copies the stream into kernel memory, folds hidden records into the preceding d_reclen, and copies it back, so userspace receives a shorter but well-formed buffer.

kill is a convenient covert channel: signal 63 is a free real-time signal, and the hook returns 0 without calling the original, so the process never sees it. PID hiding is restricted to /proc by checking s_magic on the directory fd, so a regular file named e.g. 1234 is unaffected.

Limitations
cat /proc/PID/status still works — only the directory entry is hidden.
/proc/kallsyms still lists the module's own symbols.
Nothing masks the hook: comparing sys_call_table entries against their __x64_sys_* originals reveals it instantly.
The module_mutex is not taken around list_del_init, so the unlink is technically unsynchronised.
No KPTI or SMEP/SMAP handling — it is a bare function-pointer swap.
PID hiding is a string compare, so a reused PID in one session is confusing.
Files
rootkit.c — module sourceMinimal Linux Rootkit (teaching demo)
A small LKM that makes itself, its files, and chosen processes invisible to normal userland tools. Written for a Computer Security lab on Linux Mint 21.3 "Virginia" (kernel 5.15, x86_64).

Three primitives, one each:

Primitive	Mechanism	Visible effect
File hiding	getdents64 syscall hook	ls, find skip files prefixed rootkit_
Process hiding	kill syscall hook, signal 63	ps, top, /proc listing lose the PID
Module hiding	list_del_init(&THIS_MODULE->list)	lsmod, /proc/modules, rmmod lose the module
Requirements
sudo apt install build-essential linux-headers-$(uname -r)
Secure Boot must be off, or the module signed. Check with mokutil --sb-state. If it reports enabled, either disable Secure Boot in firmware or run sudo mokutil --disable-validation and complete the MOK enrolment on reboot.

Build
make
Load
sudo dmesg -C
sudo insmod rootkit.ko
dmesg | tail
To keep the module listed so rmmod still works, load with hide_self=0 instead.

Demonstrate
# 1. file hiding
touch rootkit_secret.txt notes.txt
ls                          # only notes.txt appears
stat rootkit_secret.txt     # direct path still works

# 2. process hiding
sleep 1000 &
PID=$!
kill -63 $PID               # hide
ps -p $PID                  # gone
ls /proc | grep $PID        # gone
kill -63 $PID               # toggle back
ps -p $PID                  # visible again

# 3. module hiding
lsmod | grep rootkit        # empty
Unload
sudo rmmod rootkit          # only if loaded with hide_self=0
With hide_self=1 the module is off the list and rmmod cannot find it. Reboot, or develop with hide_self=0.

How it works
sys_call_table is const and page-protected, so wp_off() clears CR0.WP with inline asm before the pointers are overwritten and wp_on() restores it. native_write_cr0() cannot be used because it re-pins the bit since 5.3. set_memory_rw() is the tidier alternative; the CR0 route is used because it shows exactly which protection is being defeated.

kallsyms_lookup_name stopped being exported in 5.7, so a throwaway kprobe on its own symbol is registered purely to read kp.addr.

getdents64 is hooked rather than readdir because every userland directory lister funnels through it. The hook copies the stream into kernel memory, folds hidden records into the preceding d_reclen, and copies it back, so userspace receives a shorter but well-formed buffer.

kill is a convenient covert channel: signal 63 is a free real-time signal, and the hook returns 0 without calling the original, so the process never sees it. PID hiding is restricted to /proc by checking s_magic on the directory fd, so a regular file named e.g. 1234 is unaffected.

Limitations
cat /proc/PID/status still works — only the directory entry is hidden.
/proc/kallsyms still lists the module's own symbols.
Nothing masks the hook: comparing sys_call_table entries against their __x64_sys_* originals reveals it instantly.
The module_mutex is not taken around list_del_init, so the unlink is technically unsynchronised.
No KPTI or SMEP/SMAP handling — it is a bare function-pointer swap.
PID hiding is a string compare, so a reused PID in one session is confusing.
Files
rootkit.c — module source