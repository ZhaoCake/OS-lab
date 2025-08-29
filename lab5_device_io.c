#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <math.h>

/*
 * Lab5: 设备管理与I/O实验
 * 实现思路：
 * 1. 磁盘调度算法：FCFS、SSTF、SCAN、C-SCAN等算法的实现和比较
 * 2. 设备管理：设备分配、释放、状态管理
 * 3. I/O缓冲：单缓冲、双缓冲、缓冲池管理
 * 4. 中断处理：模拟硬件中断和中断处理流程
 */

#define MAX_IO_REQUESTS 50     // 最大I/O请求数
#define MAX_DEVICES 10         // 最大设备数
#define DISK_TRACKS 200        // 磁盘磁道数
#define BUFFER_POOL_SIZE 16    // 缓冲池大小
#define SECTOR_SIZE 512        // 扇区大小

// I/O请求类型
typedef enum {
    READ_REQUEST,
    WRITE_REQUEST
} IORequestType;

// I/O请求结构
typedef struct {
    int request_id;            // 请求ID
    int process_id;            // 进程ID
    IORequestType type;        // 请求类型
    int track_number;          // 磁道号
    int sector_number;         // 扇区号
    int data_size;             // 数据大小
    time_t arrival_time;       // 到达时间
    time_t start_time;         // 开始服务时间
    time_t completion_time;    // 完成时间
    bool completed;            // 是否完成
} IORequest;

// 设备状态
typedef enum {
    DEVICE_IDLE,               // 空闲
    DEVICE_BUSY,               // 忙碌
    DEVICE_ERROR               // 错误
} DeviceState;

// 设备结构
typedef struct {
    int device_id;             // 设备ID
    char device_name[32];      // 设备名称
    DeviceState state;         // 设备状态
    int current_track;         // 当前磁道位置
    IORequest* current_request; // 当前处理的请求
    int total_seek_time;       // 总寻道时间
    int requests_served;       // 已服务请求数
} Device;

// 缓冲区结构
typedef struct {
    int buffer_id;             // 缓冲区ID
    bool occupied;             // 是否被占用
    int process_id;            // 占用进程ID
    char data[SECTOR_SIZE];    // 缓冲区数据
    time_t last_access;        // 最后访问时间
} Buffer;

// 中断类型
typedef enum {
    IO_COMPLETION_INTERRUPT,   // I/O完成中断
    TIMER_INTERRUPT,           // 时钟中断
    DEVICE_ERROR_INTERRUPT     // 设备错误中断
} InterruptType;

// 中断结构
typedef struct {
    InterruptType type;        // 中断类型
    int device_id;             // 相关设备ID
    int process_id;            // 相关进程ID
    time_t timestamp;          // 中断时间
} Interrupt;

// 全局变量
IORequest io_requests[MAX_IO_REQUESTS];
Device devices[MAX_DEVICES];
Buffer buffer_pool[BUFFER_POOL_SIZE];
Interrupt interrupt_queue[MAX_IO_REQUESTS];
int request_count = 0;
int device_count = 0;
int interrupt_count = 0;
int current_time = 0;

// 初始化I/O管理系统
void init_io_system() {
    printf("=== 初始化I/O管理系统 ===\n");
    
    // 初始化设备
    device_count = 3;
    for (int i = 0; i < device_count; i++) {
        devices[i].device_id = i;
        sprintf(devices[i].device_name, "Disk_%d", i);
        devices[i].state = DEVICE_IDLE;
        devices[i].current_track = 0;
        devices[i].current_request = NULL;
        devices[i].total_seek_time = 0;
        devices[i].requests_served = 0;
    }
    
    // 初始化缓冲池
    for (int i = 0; i < BUFFER_POOL_SIZE; i++) {
        buffer_pool[i].buffer_id = i;
        buffer_pool[i].occupied = false;
        buffer_pool[i].process_id = -1;
        buffer_pool[i].last_access = 0;
        memset(buffer_pool[i].data, 0, SECTOR_SIZE);
    }
    
    // 初始化I/O请求数组
    for (int i = 0; i < MAX_IO_REQUESTS; i++) {
        io_requests[i].request_id = -1;
        io_requests[i].completed = false;
    }
    
    request_count = 0;
    interrupt_count = 0;
    current_time = 0;
    
    printf("I/O系统初始化完成\n");
    printf("设备数量: %d\n", device_count);
    printf("缓冲池大小: %d\n", BUFFER_POOL_SIZE);
    printf("磁盘磁道数: %d\n", DISK_TRACKS);
}

// 创建I/O请求
void create_io_request(int process_id, IORequestType type, int track, int sector, int size) {
    if (request_count >= MAX_IO_REQUESTS) {
        printf("错误：I/O请求队列已满\n");
        return;
    }
    
    IORequest* req = &io_requests[request_count];
    req->request_id = request_count;
    req->process_id = process_id;
    req->type = type;
    req->track_number = track;
    req->sector_number = sector;
    req->data_size = size;
    req->arrival_time = current_time;
    req->start_time = -1;
    req->completion_time = -1;
    req->completed = false;
    
    request_count++;
    
    printf("创建I/O请求 %d：进程 %d，%s，磁道 %d，扇区 %d，大小 %d\n",
           req->request_id, process_id, 
           (type == READ_REQUEST) ? "读取" : "写入",
           track, sector, size);
}

// FCFS磁盘调度算法
int fcfs_scheduling(Device* device, IORequest requests[], int count) {
    printf("\n=== FCFS磁盘调度算法 ===\n");
    
    int total_seek_time = 0;
    int current_position = device->current_track;
    
    printf("初始磁头位置: %d\n", current_position);
    printf("访问序列: ");
    
    for (int i = 0; i < count; i++) {
        if (!requests[i].completed) {
            int seek_distance = abs(requests[i].track_number - current_position);
            total_seek_time += seek_distance;
            current_position = requests[i].track_number;
            
            printf("%d ", current_position);
            
            requests[i].start_time = current_time;
            requests[i].completion_time = current_time + seek_distance + 1;
            requests[i].completed = true;
        }
    }
    
    printf("\n总寻道距离: %d\n", total_seek_time);
    printf("平均寻道距离: %.2f\n", (double)total_seek_time / count);
    
    device->current_track = current_position;
    device->total_seek_time += total_seek_time;
    device->requests_served += count;
    
    return total_seek_time;
}

// SSTF磁盘调度算法（最短寻道时间优先）
int sstf_scheduling(Device* device, IORequest requests[], int count) {
    printf("\n=== SSTF磁盘调度算法 ===\n");
    
    int total_seek_time = 0;
    int current_position = device->current_track;
    bool visited[MAX_IO_REQUESTS] = {false};
    
    printf("初始磁头位置: %d\n", current_position);
    printf("访问序列: ");
    
    for (int i = 0; i < count; i++) {
        int min_distance = DISK_TRACKS + 1;
        int next_request = -1;
        
        // 找到最近的未访问请求
        for (int j = 0; j < count; j++) {
            if (!visited[j] && !requests[j].completed) {
                int distance = abs(requests[j].track_number - current_position);
                if (distance < min_distance) {
                    min_distance = distance;
                    next_request = j;
                }
            }
        }
        
        if (next_request != -1) {
            visited[next_request] = true;
            total_seek_time += min_distance;
            current_position = requests[next_request].track_number;
            
            printf("%d ", current_position);
            
            requests[next_request].start_time = current_time;
            requests[next_request].completion_time = current_time + min_distance + 1;
            requests[next_request].completed = true;
        }
    }
    
    printf("\n总寻道距离: %d\n", total_seek_time);
    printf("平均寻道距离: %.2f\n", (double)total_seek_time / count);
    
    device->current_track = current_position;
    device->total_seek_time += total_seek_time;
    device->requests_served += count;
    
    return total_seek_time;
}

// SCAN磁盘调度算法（电梯算法）
int scan_scheduling(Device* device, IORequest requests[], int count, bool direction_up) {
    printf("\n=== SCAN磁盘调度算法 ===\n");
    
    int total_seek_time = 0;
    int current_position = device->current_track;
    bool visited[MAX_IO_REQUESTS] = {false};
    
    printf("初始磁头位置: %d，方向: %s\n", 
           current_position, direction_up ? "向外" : "向内");
    printf("访问序列: ");
    
    // 按SCAN算法排序和访问
    while (true) {
        int next_request = -1;
        int target_distance = DISK_TRACKS + 1;
        
        if (direction_up) {
            // 向外扫描，找最近的大于等于当前位置的请求
            for (int i = 0; i < count; i++) {
                if (!visited[i] && !requests[i].completed && 
                    requests[i].track_number >= current_position) {
                    int distance = requests[i].track_number - current_position;
                    if (distance < target_distance) {
                        target_distance = distance;
                        next_request = i;
                    }
                }
            }
            
            if (next_request == -1) {
                // 没有向外的请求，改变方向
                direction_up = false;
                continue;
            }
        } else {
            // 向内扫描，找最近的小于等于当前位置的请求
            for (int i = 0; i < count; i++) {
                if (!visited[i] && !requests[i].completed && 
                    requests[i].track_number <= current_position) {
                    int distance = current_position - requests[i].track_number;
                    if (distance < target_distance) {
                        target_distance = distance;
                        next_request = i;
                    }
                }
            }
            
            if (next_request == -1) {
                // 没有向内的请求，改变方向
                direction_up = true;
                continue;
            }
        }
        
        if (next_request != -1) {
            visited[next_request] = true;
            total_seek_time += target_distance;
            current_position = requests[next_request].track_number;
            
            printf("%d ", current_position);
            
            requests[next_request].start_time = current_time;
            requests[next_request].completion_time = current_time + target_distance + 1;
            requests[next_request].completed = true;
        }
        
        // 检查是否所有请求都已处理
        bool all_done = true;
        for (int i = 0; i < count; i++) {
            if (!visited[i]) {
                all_done = false;
                break;
            }
        }
        if (all_done) break;
    }
    
    printf("\n总寻道距离: %d\n", total_seek_time);
    printf("平均寻道距离: %.2f\n", (double)total_seek_time / count);
    
    device->current_track = current_position;
    device->total_seek_time += total_seek_time;
    device->requests_served += count;
    
    return total_seek_time;
}

// 分配缓冲区
int allocate_buffer(int process_id) {
    // 查找空闲缓冲区
    for (int i = 0; i < BUFFER_POOL_SIZE; i++) {
        if (!buffer_pool[i].occupied) {
            buffer_pool[i].occupied = true;
            buffer_pool[i].process_id = process_id;
            buffer_pool[i].last_access = current_time;
            printf("为进程 %d 分配缓冲区 %d\n", process_id, i);
            return i;
        }
    }
    
    // 没有空闲缓冲区，使用LRU替换
    int lru_buffer = 0;
    time_t oldest_time = buffer_pool[0].last_access;
    
    for (int i = 1; i < BUFFER_POOL_SIZE; i++) {
        if (buffer_pool[i].last_access < oldest_time) {
            oldest_time = buffer_pool[i].last_access;
            lru_buffer = i;
        }
    }
    
    printf("缓冲区已满，使用LRU替换缓冲区 %d（原进程 %d）\n", 
           lru_buffer, buffer_pool[lru_buffer].process_id);
    
    buffer_pool[lru_buffer].process_id = process_id;
    buffer_pool[lru_buffer].last_access = current_time;
    
    return lru_buffer;
}

// 释放缓冲区
void release_buffer(int buffer_id) {
    if (buffer_id >= 0 && buffer_id < BUFFER_POOL_SIZE) {
        printf("释放缓冲区 %d（进程 %d）\n", 
               buffer_id, buffer_pool[buffer_id].process_id);
        
        buffer_pool[buffer_id].occupied = false;
        buffer_pool[buffer_id].process_id = -1;
        memset(buffer_pool[buffer_id].data, 0, SECTOR_SIZE);
    }
}

// 产生中断
void generate_interrupt(InterruptType type, int device_id, int process_id) {
    if (interrupt_count < MAX_IO_REQUESTS) {
        Interrupt* intr = &interrupt_queue[interrupt_count];
        intr->type = type;
        intr->device_id = device_id;
        intr->process_id = process_id;
        intr->timestamp = current_time;
        
        interrupt_count++;
        
        const char* type_str;
        switch (type) {
            case IO_COMPLETION_INTERRUPT: type_str = "I/O完成"; break;
            case TIMER_INTERRUPT: type_str = "时钟"; break;
            case DEVICE_ERROR_INTERRUPT: type_str = "设备错误"; break;
            default: type_str = "未知"; break;
        }
        
        printf("产生%s中断：设备 %d，进程 %d\n", type_str, device_id, process_id);
    }
}

// 处理中断
void handle_interrupt() {
    if (interrupt_count > 0) {
        Interrupt* intr = &interrupt_queue[0];
        
        printf("处理中断：");
        switch (intr->type) {
            case IO_COMPLETION_INTERRUPT:
                printf("I/O操作完成，设备 %d 变为空闲\n", intr->device_id);
                if (intr->device_id < device_count) {
                    devices[intr->device_id].state = DEVICE_IDLE;
                    devices[intr->device_id].current_request = NULL;
                }
                break;
                
            case TIMER_INTERRUPT:
                printf("时钟中断，进行时间片调度\n");
                break;
                
            case DEVICE_ERROR_INTERRUPT:
                printf("设备 %d 发生错误\n", intr->device_id);
                if (intr->device_id < device_count) {
                    devices[intr->device_id].state = DEVICE_ERROR;
                }
                break;
        }
        
        // 移除已处理的中断
        for (int i = 0; i < interrupt_count - 1; i++) {
            interrupt_queue[i] = interrupt_queue[i + 1];
        }
        interrupt_count--;
    }
}

// 打印设备状态
void print_device_status() {
    printf("\n=== 设备状态 ===\n");
    
    for (int i = 0; i < device_count; i++) {
        Device* dev = &devices[i];
        const char* state_str;
        
        switch (dev->state) {
            case DEVICE_IDLE: state_str = "空闲"; break;
            case DEVICE_BUSY: state_str = "忙碌"; break;
            case DEVICE_ERROR: state_str = "错误"; break;
            default: state_str = "未知"; break;
        }
        
        printf("设备 %s：状态=%s，当前磁道=%d，已服务=%d，总寻道时间=%d\n",
               dev->device_name, state_str, dev->current_track, 
               dev->requests_served, dev->total_seek_time);
    }
}

// 打印缓冲池状态
void print_buffer_status() {
    printf("\n=== 缓冲池状态 ===\n");
    
    int used_buffers = 0;
    for (int i = 0; i < BUFFER_POOL_SIZE; i++) {
        if (buffer_pool[i].occupied) {
            used_buffers++;
        }
    }
    
    printf("缓冲区使用情况: %d/%d\n", used_buffers, BUFFER_POOL_SIZE);
    
    for (int i = 0; i < BUFFER_POOL_SIZE && i < 8; i++) {  // 只显示前8个
        if (buffer_pool[i].occupied) {
            printf("缓冲区 %d：进程 %d，最后访问时间 %ld\n",
                   i, buffer_pool[i].process_id, buffer_pool[i].last_access);
        }
    }
}

// 磁盘调度算法比较
void compare_scheduling_algorithms() {
    printf("\n=== 磁盘调度算法比较 ===\n");
    
    // 创建测试请求序列
    int test_tracks[] = {98, 183, 37, 122, 14, 124, 65, 67};
    int test_count = 8;
    
    printf("测试请求序列：");
    for (int i = 0; i < test_count; i++) {
        printf("%d ", test_tracks[i]);
        create_io_request(i + 1, READ_REQUEST, test_tracks[i], 0, 512);
    }
    printf("\n");
    
    // 重置设备状态
    devices[0].current_track = 53;  // 起始位置
    devices[0].total_seek_time = 0;
    devices[0].requests_served = 0;
    
    // 为每种算法创建请求副本
    IORequest fcfs_requests[8], sstf_requests[8], scan_requests[8];
    for (int i = 0; i < test_count; i++) {
        fcfs_requests[i] = io_requests[i];
        sstf_requests[i] = io_requests[i];
        scan_requests[i] = io_requests[i];
        
        // 重置完成状态
        fcfs_requests[i].completed = false;
        sstf_requests[i].completed = false;
        scan_requests[i].completed = false;
    }
    
    // 测试FCFS
    devices[0].current_track = 53;
    int fcfs_time = fcfs_scheduling(&devices[0], fcfs_requests, test_count);
    
    // 测试SSTF
    devices[0].current_track = 53;
    int sstf_time = sstf_scheduling(&devices[0], sstf_requests, test_count);
    
    // 测试SCAN
    devices[0].current_track = 53;
    int scan_time = scan_scheduling(&devices[0], scan_requests, test_count, true);
    
    printf("\n=== 算法性能比较 ===\n");
    printf("FCFS总寻道时间: %d\n", fcfs_time);
    printf("SSTF总寻道时间: %d\n", sstf_time);
    printf("SCAN总寻道时间: %d\n", scan_time);
    
    printf("\n最优算法: ");
    if (fcfs_time <= sstf_time && fcfs_time <= scan_time) {
        printf("FCFS\n");
    } else if (sstf_time <= scan_time) {
        printf("SSTF\n");
    } else {
        printf("SCAN\n");
    }
}

// 主函数 - 测试I/O管理系统
int main() {
    printf("操作系统实验 - Lab5: 设备管理与I/O\n");
    printf("===================================\n");
    
    // 初始化系统
    init_io_system();
    
    // 创建一些I/O请求进行测试
    printf("\n=== 创建I/O请求 ===\n");
    create_io_request(1, READ_REQUEST, 50, 1, 1024);
    create_io_request(2, WRITE_REQUEST, 120, 3, 512);
    create_io_request(3, READ_REQUEST, 80, 2, 2048);
    
    // 测试缓冲区管理
    printf("\n=== 测试缓冲区管理 ===\n");
    int buf1 = allocate_buffer(1);
    int buf2 = allocate_buffer(2);
    int buf3 = allocate_buffer(3);
    
    // 显示已分配的缓冲区信息
    printf("已分配缓冲区：buf1=%d, buf2=%d, buf3=%d\n", buf1, buf2, buf3);
    
    current_time += 5;
    
    int buf4 = allocate_buffer(4);  // 触发LRU替换
    printf("新分配缓冲区：buf4=%d\n", buf4);
    
    release_buffer(buf2);
    
    print_buffer_status();
    
    // 测试中断处理
    printf("\n=== 测试中断处理 ===\n");
    generate_interrupt(IO_COMPLETION_INTERRUPT, 0, 1);
    generate_interrupt(TIMER_INTERRUPT, -1, 0);
    generate_interrupt(DEVICE_ERROR_INTERRUPT, 1, 2);
    
    while (interrupt_count > 0) {
        handle_interrupt();
    }
    
    // 比较磁盘调度算法
    compare_scheduling_algorithms();
    
    // 显示最终状态
    print_device_status();
    print_buffer_status();
    
    printf("\nLab5 设备管理与I/O实验完成\n");
    return 0;
}
