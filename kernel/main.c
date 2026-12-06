#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
//lab6
//首先创建一个cow.c文件用来存放cow页数组的结构体还有cow页引用计数的增减函数increfcnt,decrefcnt,还有cows数组的初始化函数，给每个页的自旋锁初始化，并在main函数里添加cowinit,设置一个pte位给cow做判断左移8位(riscv.h),修改kalloc，kfree(kalloc)，分配时kalloc要增加物理页的引用计数，释放时如果引用计数不为零kfree就不会把物理页回收到freelist，因为main函数开始会kinit调用freerange把所有的物理页收回到freelist，并且时调用kfree的，但是开始并没有增加引用计数，对于这些为0的引用计数的页必须在回收前increfcnt增加计数再回收。为了解决fork子进程时不给物理页，修改uvmcopy函数，修改父进程的pte的flag去掉W加上COW标志，并映射在子进程页表的时候映射同样的flag，这样一个物理页就有俩引用，增加引用计数。封装cow页的处理函数walkaddr，这个函数的功能是返回这个表查到的va对应的pa，如果当前还是cow页，那么就kalloc一个新页返回新页地址，一般有两个触发情况，一种是read触发系统调用，用copyout把内容写进用户缓冲区里，纯软件访问到物理页后检查是否是cow页，写的时候分配新页，还有一种是store，mmu查表发现只读，触发写缺页，在usertrap中写时分配。
//分为四步，前置准备cow页的标志和数组初始化->分配页时引用计数处理->fork子进程处理->处理写时分配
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
    cow_init();      //lab6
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
