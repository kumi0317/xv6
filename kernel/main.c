#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
// lab3
// Print a page table:实现一个函数vm_print(vm.c)，输入一个当前层数和页表，循环递归输出页表的页表项和其地址的信息
// A kernel  page table per process:1.在proc结构体中增加自己内核页表的字段(proc.h)，仿照kvminit，实现每个进程初始化公共资源的函数proc_kpagetablet(vm.c)，修改procinit，原本在这里把kstack映射进总内核页表，现在改成在allocproc中把内核栈映射到自己的页表里面，最后main函数会调用scheduler(proc.c)，循环寻找运行的进程，原版是切换到全局的内核表，这里修改成切换到自己的内核表,z然后是修改freeproc(proc.c)，先释放内核栈，再释放内核页表，设计实现一个释放自己内核页表的函数proc_freekpagetable(proc.c)，内核页表不能释放到叶子节点，只用清空表就行，修改kvmpa，增加一个放指定页表的参数，之前都是找总页表，同时修改 kernel/virtio_disk.c 的 virtio_disk_rw()，用自己的表查va。
// Simplify copyin/copyinstr：将用户页表的内容复制一份内核页表，这样可以直接在内核解引用访问，和用户页表同一个虚拟地址访问到同一个地方，先实现一个拷贝函数 u2kvmcopy(vm.c),修改fork(proc.c)在父进程复制子进程把用户页表复制过去后，子进程需要将自己的用户页表复制给内核页表。修改exec，进程用户页表被替换也要把新的用户页表替换到内核页表，修改growproc(proc.c)增大和减少进程的用户空间的，增大了空间，把新空间映射复制到内核页表，减少了空间，把减少的那一页的映射取消掉，修改userinit(proc.c)，第一个用户进程，这个进程加载是独立的，他的用户页表也要复制到内核页表，替换 copyin() 和 copyinstr()，不用walk获取物理地址，直接对虚拟地址拷贝。
void
main()
{
  if(cpuid() == 0){
    consoleinit();
#if defined(LAB_PGTBL) || defined(LAB_LOCK)
    statsinit();
#endif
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
#ifdef LAB_NET
    pci_init();
    sockinit();
#endif    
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
