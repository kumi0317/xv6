#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
//修改sys_sbrk(sysproc.c)去掉growproc(proc.c)，因为growproc是会因为虚拟地址扩大而自动分配和释放物理页的，所以改成只修改sz大小的就行，修改usertrap(trap.c)处理读写缺页的情况，需要scause==13或者15的时候，通过r_stval的值得到出事的虚拟地址va，先判断va是否符合规矩，va<p->sz&&va>PGROUNDDOWN(p->trapframe->sp),分配一块物理页，然后用mappage映射va和pa。修改walkaddr(vm.c)函数,是在read/writer的时候，进入内核内核读的时候会调用copyin，copyout两个函数，这两个函数都会调用walkaddr，但是因为walkaddr是纯软件查询pa，硬件异常才会进usertrap，所以处理不了懒加载，就放到walkaddr里面处理了，处理方法和usertrap一样。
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
