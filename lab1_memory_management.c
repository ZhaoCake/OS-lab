#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/*
 * Lab1: 内存管理实验
 * 
 * 实验目标：
 * 1. 实现段页式存储管理
 * 2. 实现虚拟地址到物理地址的转换
 * 3. 实现FIFO页面置换算法
 * 4. 实现内存分配与释放
 * 
 * 请在标有 TODO 的地方完成代码实现
 */

#define MAX_SEGMENTS 16        // 最大段数
#define MAX_PAGES_PER_SEGMENT 64  // 每段最大页数
#define MAX_PHYSICAL_FRAMES 32    // 物理页框数
#define PAGE_SIZE 1024           // 页面大小（字节）
#define SEGMENT_BITS 4           // 段号位数
#define PAGE_BITS 6              // 页号位数
#define OFFSET_BITS 10           // 页内偏移位数

// 段表项结构
typedef struct {
    int page_table_base;    // 页表起始地址
    int segment_length;     // 段长度（页数）
    bool valid;            // 有效位
} SegmentTableEntry;

// 页表项结构  
typedef struct {
    int frame_number;      // 物理页框号
    bool valid;           // 有效位
    bool referenced;      // 访问位
    bool modified;        // 修改位
} PageTableEntry;

// 物理页框管理
typedef struct {
    bool allocated;       // 是否已分配
    int segment_id;       // 所属段号
    int page_id;          // 所属页号
} PhysicalFrame;

// FIFO队列节点
typedef struct FIFONode {
    int frame_number;
    struct FIFONode* next;
} FIFONode;

// 全局变量
SegmentTableEntry segment_table[MAX_SEGMENTS];
PageTableEntry page_tables[MAX_SEGMENTS][MAX_PAGES_PER_SEGMENT];
PhysicalFrame physical_frames[MAX_PHYSICAL_FRAMES];
FIFONode* fifo_head = NULL;
FIFONode* fifo_tail = NULL;
int free_frame_count = MAX_PHYSICAL_FRAMES;

// 初始化内存管理系统
void init_memory_system() {
    printf("=== 初始化内存管理系统 ===\n");
    
    // TODO: 初始化页表，将所有页表项设为无效
    // 提示：遍历page_table数组，设置valid为false，frame_number为-1
    
    // TODO: 初始化物理内存帧，将所有帧设为空闲
    // 提示：遍历physical_memory数组，设置occupied为false
    
    // TODO: 初始化FIFO队列
    // 提示：设置fifo_front和fifo_rear为0
    
    printf("内存系统初始化完成\n");
    printf("最大段数: %d\n", MAX_SEGMENTS);
    printf("物理内存: %d 帧\n", MAX_PHYSICAL_FRAMES);
}

// 分配物理页框
int allocate_frame() {
    // TODO: 实现页框分配算法
    // 提示：遍历物理页框数组，找到第一个空闲的页框
    
    // TODO: 检查每个页框是否已分配
    // 如果找到空闲页框，标记为已分配并返回页框号
    
    // TODO: 如果没有可用页框，返回-1
    
    return -1; // 学生需要实现具体逻辑
}

// FIFO页面置换算法
int fifo_page_replacement() {
    printf("执行FIFO页面置换...\n");
    
    // 检查FIFO队列是否为空
    if (fifo_head == NULL) {
        printf("FIFO队列为空，无法置换\n");
        return -1;
    }
    
    // 获取最早进入的页框
    int victim_frame = fifo_head->frame_number;
    FIFONode* temp = fifo_head;
    fifo_head = fifo_head->next;
    if (fifo_head == NULL) {
        fifo_tail = NULL;
    }
    free(temp);
    
    // 释放被置换的页框
    int seg_id = physical_frames[victim_frame].segment_id;
    int page_id = physical_frames[victim_frame].page_id;
    
    if (seg_id != -1 && page_id != -1) {
        page_tables[seg_id][page_id].valid = false;
        page_tables[seg_id][page_id].frame_number = -1;
        printf("置换页框 %d (段:%d, 页:%d)\n", victim_frame, seg_id, page_id);
    }
    
    physical_frames[victim_frame].allocated = false;
    physical_frames[victim_frame].segment_id = -1;
    physical_frames[victim_frame].page_id = -1;
    free_frame_count++;
    
    return victim_frame;
}

// 添加页框到FIFO队列
void add_to_fifo(int frame_number) {
    FIFONode* new_node = (FIFONode*)malloc(sizeof(FIFONode));
    new_node->frame_number = frame_number;
    new_node->next = NULL;
    
    if (fifo_tail == NULL) {
        fifo_head = fifo_tail = new_node;
    } else {
        fifo_tail->next = new_node;
        fifo_tail = new_node;
    }
}

// 创建段
int create_segment(int segment_id, int page_count) {
    printf("\n=== 创建段 %d，页数: %d ===\n", segment_id, page_count);
    
    if (segment_id >= MAX_SEGMENTS || page_count > MAX_PAGES_PER_SEGMENT) {
        printf("错误：段号或页数超出范围\n");
        return -1;
    }
    
    if (segment_table[segment_id].valid) {
        printf("错误：段 %d 已存在\n", segment_id);
        return -1;
    }
    
    segment_table[segment_id].segment_length = page_count;
    segment_table[segment_id].valid = true;
    
    printf("段 %d 创建成功，包含 %d 页\n", segment_id, page_count);
    return 0;
}

// 虚拟地址转换为物理地址
int virtual_to_physical(int virtual_addr) {
    // TODO: 实现地址转换算法
    // 提示：将虚拟地址拆分为段号、页号、页内偏移
    
    // TODO: 从虚拟地址中提取段号、页号、偏移
    int segment_id = (virtual_addr >> (PAGE_BITS + OFFSET_BITS)) & ((1 << SEGMENT_BITS) - 1); // TODO: 提取段号
    int page_id = (virtual_addr >> OFFSET_BITS) & ((1 << PAGE_BITS) - 1); // TODO: 提取页号
    int offset = virtual_addr & ((1 << OFFSET_BITS) - 1); // TODO: 提取偏移
    
    printf("\n=== 地址转换 ===\n");
    printf("虚拟地址: 0x%X\n", virtual_addr);
    printf("段号: %d, 页号: %d, 偏移: %d\n", segment_id, page_id, offset);
    
    // TODO: 检查段表
    if (!segment_table[segment_id].valid) { // TODO: 检查段是否有效
        printf("错误：段 %d 不存在\n", segment_id);
        return -1;
    }
    
    if (page_id >= segment_table[segment_id].segment_length) { // TODO: 检查页号是否在段范围内
        printf("错误：页号 %d 超出段长度\n", page_id);
        return -1;
    }
    
    // TODO: 检查页表并处理页面缺失
    if (!page_tables[segment_id][page_id].valid) { // TODO: 检查页面是否在内存中
        printf("页面缺失，正在分配物理页框...\n");
        
        // TODO: 尝试分配新页框
        int frame = allocate_frame();
        if (frame == -1) {
            // TODO: 无空闲页框，执行页面置换
            frame = fifo_page_replacement(); // TODO: 调用页面置换算法
            if (frame == -1) {
                printf("错误：无法获取物理页框\n");
                return -1;
            }
        }
        
        // TODO: 更新页表
        page_tables[segment_id][page_id].frame_number = frame; // TODO: 修改这里
        page_tables[segment_id][page_id].valid = true; // TODO: 修改这里
        page_tables[segment_id][page_id].referenced = true; // TODO: 修改这里
        
        // TODO: 更新物理页框信息
        physical_frames[frame].segment_id = segment_id; // TODO: 修改这里
        physical_frames[frame].page_id = page_id; // TODO: 修改这里
        
        // TODO: 添加到FIFO队列
        add_to_fifo(frame); // TODO: 传入正确的参数
        
        printf("分配页框 %d 给段 %d 页 %d\n", frame, segment_id, page_id);
    } else {
        // TODO: 页面已在内存中，更新访问位
        page_tables[segment_id][page_id].referenced = true; // TODO: 修改这里
        printf("页面已在内存中，页框号: %d\n", page_tables[segment_id][page_id].frame_number);
    }
    
    // TODO: 计算物理地址
    int physical_addr = (page_tables[segment_id][page_id].frame_number << OFFSET_BITS) | offset; // TODO: 组合页框号和偏移得到物理地址
    printf("物理地址: 0x%X\n", physical_addr);
    
    return physical_addr;
}

// 打印内存使用统计
void print_memory_stats() {
    printf("\n=== 内存使用统计 ===\n");
    printf("空闲页框数: %d / %d\n", free_frame_count, MAX_PHYSICAL_FRAMES);
    printf("已使用页框数: %d\n", MAX_PHYSICAL_FRAMES - free_frame_count);
    
    printf("\n段表状态:\n");
    for (int i = 0; i < MAX_SEGMENTS; i++) {
        if (segment_table[i].valid) {
            printf("段 %d: 长度=%d页\n", i, segment_table[i].segment_length);
        }
    }
    
    printf("\n物理页框分配情况:\n");
    for (int i = 0; i < MAX_PHYSICAL_FRAMES; i++) {
        if (physical_frames[i].allocated) {
            printf("页框 %d: 段%d-页%d\n", i, 
                   physical_frames[i].segment_id, 
                   physical_frames[i].page_id);
        }
    }
}

// 主函数 - 测试内存管理系统
int main() {
    printf("操作系统实验 - Lab1: 内存管理\n");
    printf("============================\n");
    
    // 初始化系统
    init_memory_system();
    
    // 创建几个段进行测试
    create_segment(0, 8);  // 段0，8页
    create_segment(1, 4);  // 段1，4页
    
    // 测试地址转换（会触发页面分配）
    printf("\n开始测试地址转换...\n");
    
    // 构造虚拟地址：段0页2偏移100
    int vaddr1 = (0 << (PAGE_BITS + OFFSET_BITS)) | (2 << OFFSET_BITS) | 100;
    virtual_to_physical(vaddr1);
    
    // 构造虚拟地址：段0页5偏移200
    int vaddr2 = (0 << (PAGE_BITS + OFFSET_BITS)) | (5 << OFFSET_BITS) | 200;
    virtual_to_physical(vaddr2);
    
    // 构造虚拟地址：段1页1偏移50
    int vaddr3 = (1 << (PAGE_BITS + OFFSET_BITS)) | (1 << OFFSET_BITS) | 50;
    virtual_to_physical(vaddr3);
    
    // 分配大量页面以测试置换算法
    printf("\n测试页面置换算法...\n");
    for (int i = 0; i < MAX_PHYSICAL_FRAMES + 5; i++) {
        int vaddr = (0 << (PAGE_BITS + OFFSET_BITS)) | (i << OFFSET_BITS) | 0;
        virtual_to_physical(vaddr);
    }
    
    // 打印统计信息
    print_memory_stats();
    
    printf("\nLab1 内存管理实验完成\n");
    return 0;
}
