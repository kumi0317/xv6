#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;
// lab10
// 1.实现mmap和munmap这两个系统调用(声明在syscall.c,syscall.h,user.h,usys.pl),添加vm_area结构体(proc.h)
// 2.实现sys_mmap(sysfile.c)接收6个关于文件映射的参数，找到一个空闲的vma，addr设置为映射文件虚拟地址的起点，找到这些已经映射了文件的虚拟地址的末尾，从下一个虚拟页首开始映射把文件信息存储起来。修改usertrap(trap)，添加了scause为12，13，15的应对情况
// 3.修改uvmunmap()在pte不为V或者只为V的情况跳过但不报错，实现sys_munmap回收指定区域,输入addr和len，先找在哪个vma下，找到对应的vma，看这个区域是否要写回，检查addr这一页是否是脏页，代表有修改的痕迹有修改痕迹就要写回，一次处理一页，一次最多写回大小maxsz大小的内容，把addr到addr+len范围的物理页全部写回后，把这俩所在的页用uvmunmap释放，并修改vma的范围。
// 4.实现uvmgetdirty，uvmsetdirtywrite工具函数(vm.c)，用于把判断pte是否为带脏页标志，一个给pte打上可读脏页标志。
//5.修改exit，进程退出清除所有vma并解除映射(清除vma逻辑和sys_munmap差不多)，修改fork增加复制vma数组。(proc.c)
//测试:mmaptest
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
