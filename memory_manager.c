#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <linux/mm_types.h>
#include <linux/moduleparam.h>
#include <linux/pid.h>
// Tried swapops.h but gave me errors found this header library on Ed Discussion
#include <linux/shmem_fs.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Nicolas Luthi");
MODULE_DESCRIPTION("CSE330 Project 5 Memory Management");


// Module parameters specified in project 5 doc
static int pid;                     // PID of target process
static unsigned long long addr;     // Virtual Address of hte process


module_param(pid, int, 0);
module_param(addr, ullong, 0); 


// Helper function to log if PTE is null in the given required format 
static void invalid_page(int pid, unsigned long long addr)
{
    printk(KERN_INFO "[CSE330-Memory-Manager] PID [%d]: virtual address [%llx] physical address [NA] swap identifier [NA]\n", pid, addr); 
}



// Helper function to log page presence in the given required format 
static void physical_addres(int pid, unsigned long long addr, unsigned long p_addr)
{
    printk(KERN_INFO "[CSE330-Memory-Manager] PID [%d]: virtual address [%llx] physical address [%lx] swap identifier [NA]\n", pid, addr, p_addr); 
}



// Helper function to log page swap presence messages in the given required format 
static void swap_location(int pid, unsigned long long addr, unsigned long swap_id)
{
    printk(KERN_INFO "[CSE330-Memory-Manager] PID [%d]: virtual address [%llx] physical address [NA] swap identifier [%lx]\n", pid, addr, swap_id);
}


/* Implements the Page Table Walk to 
    * translate virtual addr to the physical addr
    * find swap locations  
*/
static void page_table_walk(struct mm_struct *mm, unsigned long address)
{
    pgd_t *pgd;
    p4d_t *p4d;
    pmd_t *pmd;
    pud_t *pud;
    pte_t *pte;

    // get pgd from mm and the page address
    pgd = pgd_offset(mm, address);
    if (pgd_none(*pgd) || unlikely(pgd_bad(*pgd)))
    {
        // check if pgd is bad or does not exist
        invalid_page(pid, addr);
        return;
    }


    // check if pud is bad or does not exist
    p4d = p4d_offset(pgd, address);
    if (p4d_none(*p4d) || unlikely(p4d_bad(*p4d)))
    {
        // check if p4d is bad or does not exist
        invalid_page(pid, addr);
        return;
    }


    // get pud from from p4d and the page address
    pud = pud_offset(p4d, address);
    if (pud_none(*pud) || unlikely(pud_bad(*pud)))
    {
        // check if pud is bad or does not exist
        invalid_page(pid, addr);
        return;
    }


    // get pmd from from pud and the page address
    pmd = pmd_offset(pud, address);
    if (pmd_none(*pmd) || unlikely(pmd_bad(*pmd)))
    {
        // check if pmd is bad or does not exist
        invalid_page(pid, addr);
        return;
    }


    // get pte from pmd and the page address
    pte = pte_offset_kernel(pmd, address);
    if (!pte)
    {
        invalid_page(pid, addr);
        return;
    }


    // page where virtual addr belongs there but is in swap
    if (pte_present(*pte)) 
    {
        // Get physical address by combining the page frame num and offset
        unsigned long pfn = pte_pfn(*pte);
        unsigned long p_addr = (pfn << PAGE_SHIFT) | (address & ~PAGE_MASK);      // Get upper and lower buts to get page # and offset portion
        physical_addres(pid, addr, p_addr);
    }


    // Check if page is in swap
    else if (!pte_none(*pte))
    {
        swp_entry_t entry = pte_to_swp_entry(*pte);    // Convert PTE to swao entry and find swap ID
        unsigned long swap_id = entry.val;             // Stores the swap ID
        swap_location(pid, addr, swap_id);
    }

    else
    {
        invalid_page(pid, addr);
    }
}

// Checks inputs and starts the page table walk function
static int __init memory_manager_init(void)
{
    struct task_struct *task = NULL; // where task is a task_struct pointer
    struct pid *pid_struct = NULL;
    struct mm_struct* mm = task->mm;    // speicified mm struct implementation

    if (pid < 0) {
        return -EINVAL; // Invalid Argument was passed
    }

    // Get the pid struct first
    pid_struct = find_get_pid(pid);
    if (!pid_struct) {
        return -ESRCH;  // Return because process DNE
    }

    // Now that we have pid struct get task struct
    rcu_read_lock();
    task = pid_task(pid_struct, PIDTYPE_PID);
    if (!task) {
        goto cleanup_pid;
    }

    // get reference to mm_struct
    mm = get_task_mm(task);
    if (!mm) {
        goto cleanup_rcu;
    }

    page_table_walk(mm, addr);
    mmput(mm);  // cleanup

cleanup_rcu:
    rcu_read_unlock();
cleanup_pid:
    put_pid(pid_struct);

   return 0; // Returns 0 when memory managment is successful 
}


static void __exit memory_manager_exit(void)
{
}

module_init(memory_manager_init);
module_exit(memory_manager_exit);
