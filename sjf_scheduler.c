#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#define PROC_NAME "sjf_scheduler"
#define BUFFER_SIZE 128
#define MAX_NUM_PROCESSES 100

typedef struct{
  // Process ID
  int pid;
  // Arrival time
  int at;
  // Burst time
  int bt;
  // Completion time
  int ct;
  // Turnaround time
  int tat;
  // Waiting time
  int wt;
  // Stauts
  bool done;
} Process;

// Number of processes
static int n = 0;
// Processes
static Process processes[MAX_NUM_PROCESSES];

static Process *select_sj(int current_time){
  Process *sj = NULL;
  for(Process *p = processes; p<processes+n; p++){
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

static int scheduler_open(struct inode *inode, struct file *file){
  return single_open(file, scheduler_show, NULL);
}

static ssize_t scheduler_write(struct file *file,
							   const char __user *usr_buffer,
							   size_t count,
							   loff_t *pos){
  char buffer[BUFFER_SIZE];
  int arrival_time, burst_time;
  if (count >= sizeof buffer){
	return -EINVAL;
  }
  if (copy_from_user(buffer, usr_buffer, count)){
	return -EFAULT;
  }
  buffer[count] = '\0';
  if (sscanf(buffer, "%d %d", &arrival_time, &burst_time) != 2){
	return -EINVAL;
  }
  if (n >= MAX_NUM_PROCESSES){
	return -ENOMEM;
  }
  if (arrival_time < 0 || burst_time <= 0){
	return -EINVAL;
  }
  Process *p = &processes[n];
  p->pid = ++n;
  p->at  = arrival_time;
  p->bt  = burst_time;
  return count;
}

static const struct proc_ops scheduler_fops = {
  .proc_open = scheduler_open,
  .proc_write = scheduler_write,
  .proc_read = seq_read,
  .proc_lseek = seq_lseek,
  .proc_release = single_release,
};

static int __init scheduler_init(void){
  proc_create(PROC_NAME, 0666, NULL, &scheduler_fops);
  printk(KERN_INFO "/proc/sjf_scheduler created.\n");  
  return 0;
}

static void __exit scheduler_exit(void){
  remove_proc_entry(PROC_NAME, NULL);
  printk(KERN_INFO "/proc/sjf_scheduler removed.\n");
}

module_init(scheduler_init);
module_exit(scheduler_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Julieta Flores y Antonio Zarco");
MODULE_DESCRIPTION("Shortest Job First Scheduler");
