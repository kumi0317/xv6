#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;
// lab10
// 1.实现mmap和munmap这两个系统调用(声明在syscall.c,syscall.h,user.h,usys.pl),添加vm_area结构体(proc.h)
// 2.实现sys_mmap(sysfile.c)，修改usertrap(trap)，添加了scause为12，13，15的应对情况
// 3.修改uvmunmap()在pte不为V或者只为V的情况跳过但不报错，实现sys_munmap回收指定区域
// 4.实现uvmgetdirty，uvmsetdirtywrite工具函数(vm.c)，用于把判断pte是否为带脏页标志，一个给pte打上可读脏页标志。
//5.修改exit，进程退出清除所有vma并解除映射，修改fork增加复制vma数组。(proc.c)
//  start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if(cpuid() == 0){
    consoleinit();
    printfinit();
    printf("\n");
    printf("xv6 kernel is booting\n");
    printf("\n");
    kinit();         // physical page allocator
    kvminit();       // create kernel page table
    kvminithart();   // turn on paging
    procinit();      // process table
    trapinit();      // trap vectors
    trapinithart();  // install kernel trap vector
    plicinit();      // set up interrupt controller
    plicinithart();  // ask PLIC for device interrupts
    binit();         // buffer cache
    iinit();         // inode cache
    fileinit();      // file table
    virtio_disk_init(); // emulated hard disk
    userinit();      // first user process
    __sync_synchronize();
    started = 1;
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    printf("hart %d starting\n", cpuid());
    kvminithart();    // turn on paging
    trapinithart();   // install kernel trap vector
    plicinithart();   // ask PLIC for device interrupts
  }

  scheduler();        
}
