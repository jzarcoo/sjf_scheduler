#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

/* Name of the proc entry */
#define PROC_NAME "sjf_scheduler"
/* Buffer size for user input */
#define BUFFER_SIZE 128
/* Maximum number of processes that can be scheduled */
#define MAX_NUM_PROCESSES 100

/**
 * Structure to represent a process in the SJF scheduler.
 */
typedef struct{
  /* Process ID */
  int pid;
  /* Arrival time */
  int at;
  /* Burst time */
  int bt;
  /* Completion time */
  int ct;
  /* Turnaround time */
  int tat;
  /* Waiting time */
  int wt;
  /* Stauts */
  bool done;
} Process;

/* Number of processes */
static int n = 0;
/* Processes */
static Process processes[MAX_NUM_PROCESSES];

/**
 * Selects the next process to execute based on burst time and arrival time. 
 * 
 * Parameters:
 * - current_time: The current time in the scheduling process.
 * Returns:
 * - A pointer to the shortest job process, or NULL if no process is ready.
 */
static Process *select_sj(int current_time){
  Process *sj = NULL; 
  for(Process *p = processes; p < processes + n; p++){
	if (p->done || p->at > current_time){
	  continue;
	}
	if (!sj ||
		sj->bt > p->bt ||
		(sj->bt == p->bt && sj->at > p->at)){
	  sj = p;
	}
  }
  return sj;
}

/**
 * Implements the Shortest Job First scheduling algorithm. 
 * It updates the completion time, turnaround time, and waiting time for each process.
 */
static void sjf_algorithm(void){
  int completed = 0, current_time = 0;
  for(Process *p = processes; p < processes + n; p++){
	p->done=false;
  }
  while(completed < n){
	Process *p = select_sj(current_time);
	if (!p){
	  current_time++;
	  continue;
	}
    p->done = true;
    p->ct = current_time + p->bt;
    p->tat = p->ct - p->at;
    p->wt = p->tat - p->bt;
	current_time = p->ct;
	completed++;
  }
}

/**
 * Function to display the scheduling results in the /proc/sjf_scheduler entry.
 * Sequence file interface is used to format the output and manage the file operations.
 * 
 * Parameters:
 * - m: The sequence file structure used for output (kernel space).
 * - v: The current position in the sequence.
 * Returns:
 * - 0 on success, any other value on failure.
 */
static int scheduler_show(struct seq_file *m, void *v){
  if(n==0){
	seq_printf(m, "No processes loaded.\n");
	return 0;
  }
  sjf_algorithm();
  int total_waiting = 0, total_turnaround = 0;
  seq_printf(m, "PID\tAT\tBT\tCT\tTAT\tWT\n");
  for(Process *p = processes; p < processes + n; p++){
	seq_printf(m, "%d\t%d\t%d\t%d\t%d\t%d\n",
			   p->pid,
			   p->at,
			   p->bt,
			   p->ct,
			   p->tat,
			   p->wt);
	total_turnaround += p->tat;
	total_waiting += p->wt;
  }
  seq_printf(m, "\nAverage Waiting Time: %d\n", total_waiting / n);
  seq_printf(m, "Average Turnaround Time: %d\n", total_turnaround / n);
  return 0;
}

/**
 * Function to open the /proc/sjf_scheduler entry. 
 * 
 * Parameters:
 * - inode: The inode structure for the proc entry. 
 * - file: The file structure for the proc entry.
 * Returns:
 * - 0 on success, any other value on failure.
 */
static int scheduler_open(struct inode *inode, struct file *file){
  return single_open(file, scheduler_show, NULL);
}

/**
 * Function to write to the /proc/sjf_scheduler entry. 
 * It validates the input and adds a new process to the list of processes if the input is valid.
 * 
 * Parameters:
 * - file: The file being written to with kernel metadata.
 * - usr_buffer: The buffer containing the user input. It expects input in the format "arrival_time burst_time".
 * - count: The size of the user input in bytes.
 * - pos: The position in the file (offset).
 * Returns:
 * - The number of bytes written on success, or a negative error code on failure.
 * Error codes:
 * - -EINVAL: Invalid input format or values.
 * - -EFAULT: Failed to copy data from user space.
 * - -ENOMEM: Maximum number of processes reached.
 */
static ssize_t scheduler_write(struct file *file,
							   const char __user *usr_buffer,
							   size_t count,
							   loff_t *pos){
  char buffer[BUFFER_SIZE];
  int arrival_time, burst_time;
  /* Validate input sizes */
  if (count >= sizeof buffer){
    printk(KERN_WARNING "%s: Input too long. Maximum allowed is %d characters.\n", PROC_NAME, BUFFER_SIZE - 1);
	return -EINVAL;
  }
  /* Copy data from user space to kernel space */
  if (copy_from_user(buffer, usr_buffer, count)){
    printk(KERN_ERROR "%s: Failed to copy data from user space.\n", PROC_NAME);
	return -EFAULT;
  }
  /* Parse the input from the user */
  buffer[count] = '\0';
  if (sscanf(buffer, "%d %d", &arrival_time, &burst_time) != 2){
    printk(KERN_WARNING "%s: Invalid input format. Expected 'arrival_time burst_time'.\n", PROC_NAME);
	return -EINVAL;
  }
  /* Validate number of processes */
  if (n >= MAX_NUM_PROCESSES){
    printk(KERN_WARNING "%s: Maximum number of processes (%d) reached. Cannot add more processes.\n", PROC_NAME, MAX_NUM_PROCESSES);
	return -ENOMEM;
  }
  /* Validate input values */
  if (arrival_time < 0 || burst_time <= 0){
    printk(KERN_WARNING "%s: Invalid input values. Arrival time must be non-negative and burst time must be positive.\n", PROC_NAME);
	return -EINVAL;
  }
  Process *p = &processes[n];
  p->pid = ++n;
  p->at  = arrival_time;
  p->bt  = burst_time;
  return count;
}

/**
 * File operations for the /proc/sjf_scheduler entry. 
 * It uses sequence file interface for simple reading and writing operations.
 */
static const struct proc_ops scheduler_fops = {
  .proc_open = scheduler_open,
  .proc_write = scheduler_write,
  .proc_read = seq_read,
  .proc_lseek = seq_lseek,
  /* Clean up the sequence file when done */
  .proc_release = single_release,
};

/**
 * Module entry point. This function is called when the module is loaded.
 * Returns:
 * - 0 on success, any other value on failure.
 */
static int __init scheduler_init(void){
  /* creates the /proc/sjf_scheduler entry */
  /* parameters: name, mode, parent, proc_fops */
  proc_create(PROC_NAME, 0666, NULL, &scheduler_fops);
  printk(KERN_INFO "/proc/%s created.\n", PROC_NAME); 
  return 0;
}

/**
 * Module exit point. This function is called when the module is removed.
 */
static void __exit scheduler_exit(void){
  /* removes the /proc/sjf_scheduler entry */
  remove_proc_entry(PROC_NAME, NULL);
  printk(KERN_INFO "/proc/%s removed.\n", PROC_NAME);
}

module_init(scheduler_init);
module_exit(scheduler_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Julieta Flores y Antonio Zarco");
MODULE_DESCRIPTION("Shortest Job First Scheduler");
