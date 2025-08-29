# 操作系统实验 Makefile
# 用于编译三个实验的C程序

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g

# 所有目标程序
TARGETS = lab1_memory lab2_process lab3_filesystem lab4_ipc lab5_device_io

# 默认目标
all: $(TARGETS)

# Lab1: 内存管理
lab1_memory: lab1_memory_management.c
	$(CC) $(CFLAGS) -o $@ $<
	@echo "Lab1 内存管理程序编译完成"

# Lab2: 进程管理  
lab2_process: lab2_process_management.c
	$(CC) $(CFLAGS) -o $@ $<
	@echo "Lab2 进程管理程序编译完成"

# Lab3: 文件系统
lab3_filesystem: lab3_file_system.c
	$(CC) $(CFLAGS) -o $@ $<
	@echo "Lab3 文件系统程序编译完成"

# Lab4: 进程间通信
lab4_ipc: lab4_ipc.c
	$(CC) $(CFLAGS) -o $@ $<
	@echo "Lab4 进程间通信程序编译完成"

# Lab5: 设备管理与I/O
lab5_device_io: lab5_device_io.c
	$(CC) $(CFLAGS) -o $@ $< -lm
	@echo "Lab5 设备管理与I/O程序编译完成"

# 运行所有实验
run_all: $(TARGETS)
	@echo "=== 运行 Lab1 内存管理实验 ==="
	./lab1_memory
	@echo ""
	@echo "=== 运行 Lab2 进程管理实验 ==="
	./lab2_process
	@echo ""
	@echo "=== 运行 Lab3 文件系统实验 ==="
	./lab3_filesystem
	@echo ""
	@echo "=== 运行 Lab4 进程间通信实验 ==="
	./lab4_ipc
	@echo ""
	@echo "=== 运行 Lab5 设备管理与I/O实验 ==="
	./lab5_device_io

# 运行单个实验
run_lab1: lab1_memory
	@echo "=== 运行 Lab1 内存管理实验 ==="
	./lab1_memory

run_lab2: lab2_process
	@echo "=== 运行 Lab2 进程管理实验 ==="
	./lab2_process

run_lab3: lab3_filesystem
	@echo "=== 运行 Lab3 文件系统实验 ==="
	./lab3_filesystem

run_lab4: lab4_ipc
	@echo "=== 运行 Lab4 进程间通信实验 ==="
	./lab4_ipc

run_lab5: lab5_device_io
	@echo "=== 运行 Lab5 设备管理与I/O实验 ==="
	./lab5_device_io

# 清理生成的文件
clean:
	rm -f $(TARGETS)
	@echo "清理完成"

# 显示帮助信息
help:
	@echo "可用的目标："
	@echo "  all          - 编译所有实验程序"
	@echo "  lab1_memory  - 编译Lab1内存管理"
	@echo "  lab2_process - 编译Lab2进程管理"
	@echo "  lab3_filesystem - 编译Lab3文件系统"
	@echo "  lab4_ipc     - 编译Lab4进程间通信"
	@echo "  lab5_device_io - 编译Lab5设备管理与I/O"
	@echo "  run_all      - 运行所有实验"
	@echo "  run_lab1     - 运行Lab1"
	@echo "  run_lab2     - 运行Lab2"
	@echo "  run_lab3     - 运行Lab3"
	@echo "  run_lab4     - 运行Lab4"
	@echo "  run_lab5     - 运行Lab5"
	@echo "  clean        - 清理生成的文件"
	@echo "  help         - 显示此帮助信息"

.PHONY: all clean help run_all run_lab1 run_lab2 run_lab3 run_lab4 run_lab5
