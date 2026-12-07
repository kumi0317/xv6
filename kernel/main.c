#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
// memory allocator:完成给每个cpu都分配一把锁，分配一条空闲页链，将kmem改成数组，然后添加锁的名字的字段，用于给锁初始化，修改kinit(kalloc.c)给每个锁都分配名字，并用名字初始化锁，修改kfree，原本只有一个空闲页链，现在每个cpu都有一条，所以回收的页面回收到自己目前运行的cpu上，使用cpuid获取当前的cpu序号，使用cpuid前后必须关中断和开中断，并且操作kmem的时候要先请求锁，修改kalloc，分配页也是从当前cpu的空闲页链拿，如果没拿到就调用steal去从别的cpu那里偷空闲页，实现steal函数，先是循环查找cpu，如果有cpu的空闲页链不为空，那么就用快慢指针，快指针一轮走两次，慢指针一次，等到快指针走到尽头的时候，慢指针就在中心位置了，只需要让当前cpu的空闲页头指向slow的下一个页，然后slow指向的页指向为空，前面部分给偷走了，返回前面那段的头给请求页面的那个cpu。
// 测试:qemu里输入kalloctest
//./grade-lab-lock kalloctest
// buffer cache:将buf结构体的字段去掉pre，加上timestamp，因为是靠timestamp来判断出谁是最久没有被使用的，修改bcache的结构体，加上桶的锁，驱逐锁，buf已使用数量size，还有桶，修改binit，初始化加上新增字段，修改brelease，先检查自己有没有拿buf的睡眠锁，如果拿了释放睡眠锁，找到buf对应的桶号，修改buf.refcnt时先拿桶锁，减去一个引用计数的值，如果值归零了，就给timestamp赋值为当前的ticks，把之前放在链首的方法删掉，然后修改bpin和bunpin，dpin用来锁住buf不让别人替换因为引用计数不为0替换不了，dunpin就是解除锁定。
// 修改bget，这个是最重要的函数，我将分三个情况来写，第一种是按照buf的块号去相应的桶找到了这个块，直接返回，第二种情况，我去桶那里没找到，但是bcache有剩余的空闲块，我拿来用然后挂在对应的桶上，第三种我没找到也没空闲的了，我只能找有没有没人用的并在没人用里面找到最久没被使用的，也是timestamp最小的，找到了把内容替换了，然后看是不是对应的桶，如果不是对应的桶，就要把这个buf挂在对应的桶上，因为没有双向链表了，所以查找buf的时候一定要提前弄个前驱指针指向上一个节点。
//测试:qemu里输入bcachetest,usertests.
//make grade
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
