#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

/*
 * Lab3: 文件系统实验
 * 实现思路：
 * 1. FAT文件分配表：使用数组模拟磁盘块链式分配，每个块指向下一个块
 * 2. 目录管理：使用简单的目录表结构，存储文件名和起始块号
 * 3. 空闲块管理：使用位图记录每个磁盘块的使用状态
 * 4. 文件操作：实现创建、删除、读写等基本操作
 */

#define DISK_SIZE 1024           // 磁盘总块数
#define BLOCK_SIZE 512           // 每块大小（字节）
#define MAX_FILES 64             // 最大文件数
#define MAX_FILENAME 32          // 最大文件名长度
#define ROOT_DIR_BLOCKS 8        // 根目录占用的块数
#define FAT_END_MARK -1          // FAT表结束标记
#define FAT_FREE_MARK 0          // FAT表空闲标记
#define FAT_BAD_MARK -2          // FAT表坏块标记

// 文件属性
typedef struct {
    char filename[MAX_FILENAME]; // 文件名
    int start_block;             // 起始块号
    int file_size;              // 文件大小（字节）
    time_t create_time;         // 创建时间
    time_t modify_time;         // 修改时间
    bool is_directory;          // 是否为目录
    bool in_use;                // 是否被使用
} FileEntry;

// 磁盘块结构
typedef struct {
    char data[BLOCK_SIZE];      // 块数据
} DiskBlock;

// 全局变量
int fat_table[DISK_SIZE];               // 文件分配表
bool free_block_bitmap[DISK_SIZE];      // 空闲块位图，true表示空闲
FileEntry directory[MAX_FILES];         // 根目录表
DiskBlock disk[DISK_SIZE];              // 模拟磁盘
int total_files = 0;                    // 当前文件总数

// 初始化文件系统
void init_file_system() {
    printf("=== 初始化文件系统 ===\n");
    
    // 初始化FAT表
    for (int i = 0; i < DISK_SIZE; i++) {
        fat_table[i] = FAT_FREE_MARK;
        free_block_bitmap[i] = true;  // 所有块初始为空闲
    }
    
    // 保留前几个块用于系统
    for (int i = 0; i < ROOT_DIR_BLOCKS; i++) {
        fat_table[i] = FAT_END_MARK;
        free_block_bitmap[i] = false;  // 系统块标记为已使用
    }
    
    // 初始化目录表
    for (int i = 0; i < MAX_FILES; i++) {
        directory[i].in_use = false;
        directory[i].start_block = -1;
        directory[i].file_size = 0;
        strcpy(directory[i].filename, "");
    }
    
    // 初始化磁盘数据
    for (int i = 0; i < DISK_SIZE; i++) {
        memset(disk[i].data, 0, BLOCK_SIZE);
    }
    
    total_files = 0;
    
    printf("文件系统初始化完成\n");
    printf("磁盘总容量: %d 块 x %d 字节 = %d KB\n", 
           DISK_SIZE, BLOCK_SIZE, (DISK_SIZE * BLOCK_SIZE) / 1024);
    printf("系统保留块: %d\n", ROOT_DIR_BLOCKS);
    printf("可用块数: %d\n", DISK_SIZE - ROOT_DIR_BLOCKS);
}

// 查找空闲块
int find_free_block() {
    for (int i = ROOT_DIR_BLOCKS; i < DISK_SIZE; i++) {
        if (free_block_bitmap[i]) {
            return i;
        }
    }
    return -1; // 没有空闲块
}

// 分配磁盘块
int allocate_block() {
    int block = find_free_block();
    if (block != -1) {
        free_block_bitmap[block] = false;
        fat_table[block] = FAT_END_MARK;  // 标记为链的末尾
    }
    return block;
}

// 释放磁盘块
void free_block(int block_num) {
    if (block_num >= 0 && block_num < DISK_SIZE) {
        free_block_bitmap[block_num] = true;
        fat_table[block_num] = FAT_FREE_MARK;
        memset(disk[block_num].data, 0, BLOCK_SIZE);
    }
}

// 查找文件在目录中的索引
int find_file_in_directory(const char* filename) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (directory[i].in_use && strcmp(directory[i].filename, filename) == 0) {
            return i;
        }
    }
    return -1; // 文件不存在
}

// 查找目录中的空闲条目
int find_free_directory_entry() {
    for (int i = 0; i < MAX_FILES; i++) {
        if (!directory[i].in_use) {
            return i;
        }
    }
    return -1; // 目录已满
}

// 创建文件
int create_file(const char* filename, int file_size) {
    printf("\n=== 创建文件 ===\n");
    printf("文件名: %s, 大小: %d 字节\n", filename, file_size);
    
    // 检查文件名长度
    if (strlen(filename) >= MAX_FILENAME) {
        printf("错误：文件名过长\n");
        return -1;
    }
    
    // 检查文件是否已存在
    if (find_file_in_directory(filename) != -1) {
        printf("错误：文件 %s 已存在\n", filename);
        return -1;
    }
    
    // 检查目录是否已满
    int dir_index = find_free_directory_entry();
    if (dir_index == -1) {
        printf("错误：目录已满\n");
        return -1;
    }
    
    // 计算需要的块数
    int blocks_needed = (file_size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocks_needed == 0) {
        blocks_needed = 1; // 至少分配一个块
    }
    
    printf("需要分配 %d 个块\n", blocks_needed);
    
    // 检查是否有足够的空闲块
    int free_blocks = 0;
    for (int i = ROOT_DIR_BLOCKS; i < DISK_SIZE; i++) {
        if (free_block_bitmap[i]) {
            free_blocks++;
        }
    }
    
    if (free_blocks < blocks_needed) {
        printf("错误：磁盘空间不足（需要 %d 块，可用 %d 块）\n", 
               blocks_needed, free_blocks);
        return -1;
    }
    
    // 分配第一个块
    int start_block = allocate_block();
    if (start_block == -1) {
        printf("错误：无法分配起始块\n");
        return -1;
    }
    
    printf("分配起始块: %d\n", start_block);
    
    // 分配后续块并建立FAT链
    int current_block = start_block;
    for (int i = 1; i < blocks_needed; i++) {
        int next_block = allocate_block();
        if (next_block == -1) {
            printf("错误：分配第 %d 个块失败\n", i + 1);
            // 释放已分配的块
            current_block = start_block;
            while (current_block != FAT_END_MARK) {
                int next = fat_table[current_block];
                free_block(current_block);
                current_block = next;
            }
            return -1;
        }
        
        fat_table[current_block] = next_block;  // 建立链接
        current_block = next_block;
        printf("分配块: %d，链接到前一块\n", next_block);
    }
    
    // 更新目录条目
    FileEntry* entry = &directory[dir_index];
    strcpy(entry->filename, filename);
    entry->start_block = start_block;
    entry->file_size = file_size;
    entry->create_time = time(NULL);
    entry->modify_time = time(NULL);
    entry->is_directory = false;
    entry->in_use = true;
    
    total_files++;
    
    printf("文件 %s 创建成功，起始块: %d\n", filename, start_block);
    return 0;
}

// 删除文件
int delete_file(const char* filename) {
    printf("\n=== 删除文件 ===\n");
    printf("文件名: %s\n", filename);
    
    // 查找文件
    int dir_index = find_file_in_directory(filename);
    if (dir_index == -1) {
        printf("错误：文件 %s 不存在\n", filename);
        return -1;
    }
    
    FileEntry* entry = &directory[dir_index];
    int current_block = entry->start_block;
    
    printf("释放文件占用的磁盘块：");
    
    // 遍历FAT链，释放所有块
    while (current_block != FAT_END_MARK && current_block > 0) {
        printf("%d ", current_block);
        int next_block = fat_table[current_block];
        free_block(current_block);
        current_block = next_block;
    }
    printf("\n");
    
    // 清空目录条目
    entry->in_use = false;
    entry->start_block = -1;
    entry->file_size = 0;
    strcpy(entry->filename, "");
    
    total_files--;
    
    printf("文件 %s 删除成功\n", filename);
    return 0;
}

// 写文件数据
int write_file(const char* filename, const char* data, int offset) {
    printf("\n=== 写文件数据 ===\n");
    printf("文件名: %s, 偏移: %d, 数据长度: %lu\n", 
           filename, offset, strlen(data));
    
    // 查找文件
    int dir_index = find_file_in_directory(filename);
    if (dir_index == -1) {
        printf("错误：文件 %s 不存在\n", filename);
        return -1;
    }
    
    FileEntry* entry = &directory[dir_index];
    
    // 计算起始块和块内偏移
    int block_num = offset / BLOCK_SIZE;
    int block_offset = offset % BLOCK_SIZE;
    
    // 遍历FAT链找到目标块
    int current_block = entry->start_block;
    for (int i = 0; i < block_num && current_block != FAT_END_MARK; i++) {
        current_block = fat_table[current_block];
    }
    
    if (current_block == FAT_END_MARK) {
        printf("错误：偏移量超出文件范围\n");
        return -1;
    }
    
    // 写入数据（简化处理，假设数据不跨块）
    int write_size = strlen(data);
    if (block_offset + write_size > BLOCK_SIZE) {
        write_size = BLOCK_SIZE - block_offset;
        printf("警告：数据被截断至块边界\n");
    }
    
    memcpy(disk[current_block].data + block_offset, data, write_size);
    
    // 更新文件修改时间
    entry->modify_time = time(NULL);
    
    printf("成功写入 %d 字节到块 %d（偏移 %d）\n", 
           write_size, current_block, block_offset);
    return write_size;
}

// 读文件数据
int read_file(const char* filename, char* buffer, int offset, int size) {
    printf("\n=== 读文件数据 ===\n");
    printf("文件名: %s, 偏移: %d, 读取大小: %d\n", filename, offset, size);
    
    // 查找文件
    int dir_index = find_file_in_directory(filename);
    if (dir_index == -1) {
        printf("错误：文件 %s 不存在\n", filename);
        return -1;
    }
    
    FileEntry* entry = &directory[dir_index];
    
    if (offset >= entry->file_size) {
        printf("错误：偏移量超出文件大小\n");
        return 0;
    }
    
    // 计算实际读取大小
    int actual_size = size;
    if (offset + size > entry->file_size) {
        actual_size = entry->file_size - offset;
    }
    
    // 计算起始块和块内偏移
    int block_num = offset / BLOCK_SIZE;
    int block_offset = offset % BLOCK_SIZE;
    
    // 遍历FAT链找到目标块
    int current_block = entry->start_block;
    for (int i = 0; i < block_num && current_block != FAT_END_MARK; i++) {
        current_block = fat_table[current_block];
    }
    
    if (current_block == FAT_END_MARK) {
        printf("错误：偏移量超出文件范围\n");
        return -1;
    }
    
    // 读取数据（简化处理，假设数据不跨块）
    int read_size = actual_size;
    if (block_offset + read_size > BLOCK_SIZE) {
        read_size = BLOCK_SIZE - block_offset;
    }
    
    memcpy(buffer, disk[current_block].data + block_offset, read_size);
    buffer[read_size] = '\0';
    
    printf("成功从块 %d（偏移 %d）读取 %d 字节\n", 
           current_block, block_offset, read_size);
    return read_size;
}

// 列出目录内容
void list_directory() {
    printf("\n=== 目录列表 ===\n");
    printf("文件名\t\t大小(字节)\t起始块\t创建时间\n");
    printf("--------------------------------------------------------\n");
    
    if (total_files == 0) {
        printf("目录为空\n");
        return;
    }
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (directory[i].in_use) {
            FileEntry* entry = &directory[i];
            struct tm* timeinfo = localtime(&entry->create_time);
            char time_str[64];
            strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", timeinfo);
            
            printf("%-16s\t%d\t\t%d\t%s\n",
                   entry->filename, entry->file_size, 
                   entry->start_block, time_str);
        }
    }
}

// 显示磁盘使用统计
void print_disk_stats() {
    printf("\n=== 磁盘使用统计 ===\n");
    
    int free_blocks = 0;
    int used_blocks = 0;
    
    for (int i = 0; i < DISK_SIZE; i++) {
        if (free_block_bitmap[i]) {
            free_blocks++;
        } else {
            used_blocks++;
        }
    }
    
    printf("总块数: %d\n", DISK_SIZE);
    printf("系统保留块: %d\n", ROOT_DIR_BLOCKS);
    printf("已使用块: %d\n", used_blocks);
    printf("空闲块: %d\n", free_blocks);
    printf("磁盘利用率: %.2f%%\n", (double)used_blocks / DISK_SIZE * 100);
    printf("总文件数: %d / %d\n", total_files, MAX_FILES);
}

// 显示FAT表状态（部分）
void print_fat_status() {
    printf("\n=== FAT表状态 (前32块) ===\n");
    printf("块号:\t");
    for (int i = 0; i < 32 && i < DISK_SIZE; i++) {
        printf("%3d ", i);
    }
    printf("\n");
    
    printf("FAT值:\t");
    for (int i = 0; i < 32 && i < DISK_SIZE; i++) {
        if (fat_table[i] == FAT_FREE_MARK) {
            printf("  0 ");
        } else if (fat_table[i] == FAT_END_MARK) {
            printf(" -1 ");
        } else {
            printf("%3d ", fat_table[i]);
        }
    }
    printf("\n");
    
    printf("状态:\t");
    for (int i = 0; i < 32 && i < DISK_SIZE; i++) {
        if (i < ROOT_DIR_BLOCKS) {
            printf("SYS ");
        } else if (free_block_bitmap[i]) {
            printf("FREE");
        } else {
            printf("USED");
        }
        printf(" ");
    }
    printf("\n");
}

// 主函数 - 测试文件系统
int main() {
    printf("操作系统实验 - Lab3: 文件系统\n");
    printf("===============================\n");
    
    // 初始化文件系统
    init_file_system();
    
    // 创建测试文件
    printf("\n开始文件系统操作测试...\n");
    
    create_file("test.txt", 1000);
    create_file("data.dat", 2048);
    create_file("small.txt", 100);
    
    // 显示目录和磁盘状态
    list_directory();
    print_disk_stats();
    print_fat_status();
    
    // 测试文件读写
    printf("\n测试文件读写操作...\n");
    
    const char* test_data = "Hello, File System! This is a test.";
    write_file("test.txt", test_data, 0);
    
    char read_buffer[100];
    int bytes_read = read_file("test.txt", read_buffer, 0, 50);
    if (bytes_read > 0) {
        printf("读取到的数据: %s\n", read_buffer);
    }
    
    // 测试文件删除
    printf("\n测试文件删除...\n");
    delete_file("small.txt");
    
    // 显示最终状态
    list_directory();
    print_disk_stats();
    print_fat_status();
    
    // 创建更多文件测试空间分配
    printf("\n测试大文件创建...\n");
    create_file("large.bin", 10240);  // 20个块
    
    print_disk_stats();
    
    printf("\nLab3 文件系统实验完成\n");
    return 0;
}
