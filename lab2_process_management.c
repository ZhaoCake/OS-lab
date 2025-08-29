#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

/*
 * Lab2: 进程管理实验
 * 实现思路：
 * 1. PCB（进程控制块）：保存进程的所有信息，包括状态、优先级、时间片等
 * 2. 进程队列：使用链表实现就绪队列、阻塞队列
 * 3. 时间片轮转调度：每个进程分配固定时间片，用完后放到队列末尾
 * 4. 进程状态转换：就绪->运行->阻塞->就绪 的状态机制
 */

#define MAX_PROCESSES 20       // 最大进程数
#define TIME_SLICE 3          // 时间片大小
#define MAX_PROCESS_NAME 32   // 进程名最大长度

// 进程状态枚举
typedef enum {
    NEW,        // 新建
    READY,      // 就绪
    RUNNING,    // 运行
    BLOCKED,    // 阻塞
    TERMINATED  // 终止
} ProcessState;

// 进程控制块 PCB
typedef struct {
    int pid;                           // 进程ID
    char name[MAX_PROCESS_NAME];       // 进程名
    ProcessState state;                // 进程状态
    int priority;                      // 优先级
    int arrival_time;                  // 到达时间
    int burst_time;                    // 执行时间
    int remaining_time;                // 剩余执行时间
    int waiting_time;                  // 等待时间
    int turnaround_time;               // 周转时间
    int time_slice_remaining;          // 剩余时间片
    bool completed;                    // 是否完成
} PCB;

// 进程队列节点
typedef struct ProcessNode {
    PCB* process;
    struct ProcessNode* next;
} ProcessNode;

// 进程队列
typedef struct {
    ProcessNode* front;
    ProcessNode* rear;
    int size;
} ProcessQueue;

// 全局变量
PCB processes[MAX_PROCESSES];
ProcessQueue ready_queue;
ProcessQueue blocked_queue;
PCB* current_process = NULL;
int process_count = 0;
int current_time = 0;
int next_pid = 1;

// 初始化队列
void init_queue(ProcessQueue* queue) {
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

// 入队
void enqueue(ProcessQueue* queue, PCB* process) {
    ProcessNode* new_node = (ProcessNode*)malloc(sizeof(ProcessNode));
    new_node->process = process;
    new_node->next = NULL;
    
    if (queue->rear == NULL) {
        queue->front = queue->rear = new_node;
    } else {
        queue->rear->next = new_node;
        queue->rear = new_node;
    }
    queue->size++;
}

// 出队
PCB* dequeue(ProcessQueue* queue) {
    if (queue->front == NULL) {
        return NULL;
    }
    
    ProcessNode* temp = queue->front;
    PCB* process = temp->process;
    queue->front = queue->front->next;
    
    if (queue->front == NULL) {
        queue->rear = NULL;
    }
    
    free(temp);
    queue->size--;
    return process;
}

// 检查队列是否为空
bool is_queue_empty(ProcessQueue* queue) {
    return queue->front == NULL;
}

// 初始化进程管理系统
void init_process_system() {
    printf("=== 初始化进程管理系统 ===\n");
    
    // 初始化队列
    init_queue(&ready_queue);
    init_queue(&blocked_queue);
    
    // 初始化进程数组
    for (int i = 0; i < MAX_PROCESSES; i++) {
        processes[i].pid = -1;
        processes[i].state = NEW;
        processes[i].completed = false;
    }
    
    current_process = NULL;
    process_count = 0;
    current_time = 0;
    
    printf("进程管理系统初始化完成\n");
    printf("最大进程数: %d\n", MAX_PROCESSES);
    printf("时间片大小: %d\n", TIME_SLICE);
}

// 创建进程
int create_process(const char* name, int burst_time, int priority) {
    printf("\n=== 创建进程 ===\n");
    
    if (process_count >= MAX_PROCESSES) {
        printf("错误：已达到最大进程数限制\n");
        return -1;
    }
    
    // 找到空闲的PCB槽位
    int index = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid == -1) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        printf("错误：无可用PCB槽位\n");
        return -1;
    }
    
    // 初始化PCB
    PCB* new_process = &processes[index];
    new_process->pid = next_pid++;
    strcpy(new_process->name, name);
    new_process->state = NEW;
    new_process->priority = priority;
    new_process->arrival_time = current_time;
    new_process->burst_time = burst_time;
    new_process->remaining_time = burst_time;
    new_process->waiting_time = 0;
    new_process->turnaround_time = 0;
    new_process->time_slice_remaining = TIME_SLICE;
    new_process->completed = false;
    
    process_count++;
    
    printf("进程创建成功：\n");
    printf("  PID: %d\n", new_process->pid);
    printf("  名称: %s\n", new_process->name);
    printf("  执行时间: %d\n", new_process->burst_time);
    printf("  优先级: %d\n", new_process->priority);
    
    // 将新进程放入就绪队列
    new_process->state = READY;
    enqueue(&ready_queue, new_process);
    printf("进程 %d (%s) 已加入就绪队列\n", new_process->pid, new_process->name);
    
    return new_process->pid;
}

// 进程调度器 - 时间片轮转算法
void scheduler() {
    // 思路：
    // 1. 如果当前没有运行进程，从就绪队列选择一个
    // 2. 如果当前进程时间片用完，切换到就绪队列末尾
    // 3. 如果当前进程执行完毕，标记为终止状态
    
    // 检查当前进程是否需要切换
    if (current_process != NULL) {
        if (current_process->remaining_time <= 0) {
            // 进程执行完毕
            printf("进程 %d (%s) 执行完毕\n", 
                   current_process->pid, current_process->name);
            current_process->state = TERMINATED;
            current_process->completed = true;
            current_process->turnaround_time = current_time - current_process->arrival_time;
            current_process = NULL;
        } else if (current_process->time_slice_remaining <= 0) {
            // 时间片用完，重新调度
            printf("进程 %d (%s) 时间片用完，重新调度\n", 
                   current_process->pid, current_process->name);
            current_process->state = READY;
            current_process->time_slice_remaining = TIME_SLICE;
            enqueue(&ready_queue, current_process);
            current_process = NULL;
        }
    }
    
    // 从就绪队列选择下一个进程
    if (current_process == NULL && !is_queue_empty(&ready_queue)) {
        current_process = dequeue(&ready_queue);
        current_process->state = RUNNING;
        printf("调度进程 %d (%s) 开始运行\n", 
               current_process->pid, current_process->name);
    }
}

// 执行一个时间单位
void execute_time_unit() {
    current_time++;
    printf("\n--- 时间 %d ---\n", current_time);
    
    // 更新就绪队列中进程的等待时间
    ProcessNode* node = ready_queue.front;
    while (node != NULL) {
        node->process->waiting_time++;
        node = node->next;
    }
    
    // 执行当前进程
    if (current_process != NULL) {
        printf("执行进程 %d (%s)，剩余时间: %d，剩余时间片: %d\n",
               current_process->pid, current_process->name,
               current_process->remaining_time, current_process->time_slice_remaining);
        
        current_process->remaining_time--;
        current_process->time_slice_remaining--;
    } else {
        printf("CPU空闲\n");
    }
    
    // 调用调度器
    scheduler();
}

// 模拟I/O阻塞
void block_current_process(int io_time) {
    if (current_process == NULL) {
        printf("没有运行中的进程可以阻塞\n");
        return;
    }
    
    printf("进程 %d (%s) 因I/O阻塞 %d 时间单位\n", 
           current_process->pid, current_process->name, io_time);
    
    current_process->state = BLOCKED;
    // 这里简化处理，实际应该有I/O完成中断机制
    // 暂时将阻塞进程重新放回就绪队列
    current_process->state = READY;
    enqueue(&ready_queue, current_process);
    current_process = NULL;
}

// 打印所有进程状态
void print_process_status() {
    printf("\n=== 进程状态表 ===\n");
    printf("PID\t名称\t\t状态\t\t优先级\t到达时间\t执行时间\t剩余时间\t等待时间\t周转时间\n");
    printf("-------------------------------------------------------------------------------------\n");
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid != -1) {
            PCB* p = &processes[i];
            const char* state_str;
            switch (p->state) {
                case NEW: state_str = "新建"; break;
                case READY: state_str = "就绪"; break;
                case RUNNING: state_str = "运行"; break;
                case BLOCKED: state_str = "阻塞"; break;
                case TERMINATED: state_str = "终止"; break;
                default: state_str = "未知"; break;
            }
            
            printf("%d\t%-12s\t%-8s\t%d\t%d\t\t%d\t\t%d\t\t%d\t\t%d\n",
                   p->pid, p->name, state_str, p->priority, p->arrival_time,
                   p->burst_time, p->remaining_time, p->waiting_time, p->turnaround_time);
        }
    }
}

// 打印队列状态
void print_queue_status() {
    printf("\n=== 队列状态 ===\n");
    
    printf("就绪队列 (大小: %d): ", ready_queue.size);
    ProcessNode* node = ready_queue.front;
    while (node != NULL) {
        printf("P%d ", node->process->pid);
        node = node->next;
    }
    printf("\n");
    
    printf("当前运行进程: ");
    if (current_process != NULL) {
        printf("P%d (%s)\n", current_process->pid, current_process->name);
    } else {
        printf("无\n");
    }
}

// 计算平均等待时间和周转时间
void calculate_statistics() {
    printf("\n=== 性能统计 ===\n");
    
    int total_waiting_time = 0;
    int total_turnaround_time = 0;
    int completed_processes = 0;
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid != -1 && processes[i].completed) {
            total_waiting_time += processes[i].waiting_time;
            total_turnaround_time += processes[i].turnaround_time;
            completed_processes++;
        }
    }
    
    if (completed_processes > 0) {
        printf("已完成进程数: %d\n", completed_processes);
        printf("平均等待时间: %.2f\n", (double)total_waiting_time / completed_processes);
        printf("平均周转时间: %.2f\n", (double)total_turnaround_time / completed_processes);
    } else {
        printf("暂无完成的进程\n");
    }
}

// 检查是否还有未完成的进程
bool has_unfinished_processes() {
    if (current_process != NULL && !current_process->completed) {
        return true;
    }
    
    if (!is_queue_empty(&ready_queue)) {
        return true;
    }
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (processes[i].pid != -1 && !processes[i].completed) {
            return true;
        }
    }
    
    return false;
}

// 主函数 - 测试进程管理系统
int main() {
    printf("操作系统实验 - Lab2: 进程管理\n");
    printf("===============================\n");
    
    // 初始化系统
    init_process_system();
    
    // 创建测试进程
    printf("\n创建测试进程...\n");
    create_process("Editor", 8, 2);      // 编辑器进程
    create_process("Browser", 6, 1);     // 浏览器进程
    create_process("Compiler", 10, 3);   // 编译器进程
    create_process("Player", 4, 1);      // 播放器进程
    
    // 显示初始状态
    print_process_status();
    print_queue_status();
    
    // 模拟进程调度执行
    printf("\n开始进程调度模拟...\n");
    
    int max_time = 50; // 最大模拟时间
    int time_count = 0;
    
    while (has_unfinished_processes() && time_count < max_time) {
        execute_time_unit();
        
        // 每5个时间单位显示一次状态
        if (current_time % 5 == 0) {
            print_queue_status();
        }
        
        // 模拟一些进程在第10个时间单位产生I/O请求
        if (current_time == 10 && current_process != NULL) {
            block_current_process(2);
        }
        
        time_count++;
    }
    
    // 最终统计
    printf("\n=== 模拟结束 ===\n");
    print_process_status();
    calculate_statistics();
    
    printf("\nLab2 进程管理实验完成\n");
    return 0;
}
