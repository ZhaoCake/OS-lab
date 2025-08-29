#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

/*
 * Lab4: 进程间通信实验
 * 实现思路：
 * 1. 信号量：用于进程同步，实现P(wait)和V(signal)操作
 * 2. 共享内存：多个进程共享的内存区域
 * 3. 消息队列：进程间传递消息的队列结构
 * 4. 经典同步问题：生产者-消费者、哲学家就餐、读者-写者
 */

#define MAX_PROCESSES 10      // 最大进程数
#define BUFFER_SIZE 8         // 缓冲区大小
#define MAX_MESSAGE_SIZE 128  // 最大消息长度
#define MAX_PHILOSOPHERS 5    // 哲学家数量
#define MAX_READERS 5         // 最大读者数
#define MAX_WRITERS 3         // 最大写者数

// 信号量结构
typedef struct {
    int value;              // 信号量值
    int wait_queue[MAX_PROCESSES];  // 等待队列
    int wait_count;         // 等待进程数
    char name[32];          // 信号量名称
} Semaphore;

// 消息结构
typedef struct {
    int sender_id;          // 发送者ID
    int receiver_id;        // 接收者ID
    char content[MAX_MESSAGE_SIZE];  // 消息内容
    time_t timestamp;       // 时间戳
} Message;

// 消息队列
typedef struct {
    Message messages[BUFFER_SIZE];
    int front, rear;        // 队首、队尾
    int count;              // 消息数量
    Semaphore* mutex;       // 互斥信号量
    Semaphore* not_full;    // 非满信号量
    Semaphore* not_empty;   // 非空信号量
} MessageQueue;

// 共享缓冲区（生产者-消费者）
typedef struct {
    int buffer[BUFFER_SIZE];
    int in, out;            // 生产者、消费者指针
    int count;              // 当前项目数
    Semaphore* mutex;       // 互斥信号量
    Semaphore* full;        // 满信号量
    Semaphore* empty;       // 空信号量
} SharedBuffer;

// 哲学家状态
typedef enum {
    THINKING,               // 思考
    HUNGRY,                 // 饥饿
    EATING                  // 进餐
} PhilosopherState;

// 哲学家结构
typedef struct {
    int id;
    PhilosopherState state;
    Semaphore* chopsticks[2];  // 左右筷子
} Philosopher;

// 读者-写者共享资源
typedef struct {
    int data;               // 共享数据
    int reader_count;       // 当前读者数
    Semaphore* read_mutex;  // 读者计数互斥
    Semaphore* write_mutex; // 写者互斥
} SharedResource;

// 全局变量
SharedBuffer shared_buffer;
MessageQueue message_queue;
Philosopher philosophers[MAX_PHILOSOPHERS];
SharedResource shared_resource;
int current_time = 0;

// 信号量操作
void init_semaphore(Semaphore* sem, int value, const char* name) {
    sem->value = value;
    sem->wait_count = 0;
    strcpy(sem->name, name);
    for (int i = 0; i < MAX_PROCESSES; i++) {
        sem->wait_queue[i] = -1;
    }
    printf("初始化信号量 %s，初值: %d\n", name, value);
}

// P操作（等待）
void semaphore_wait(Semaphore* sem, int process_id) {
    printf("进程 %d 对信号量 %s 执行P操作", process_id, sem->name);
    
    if (sem->value > 0) {
        sem->value--;
        printf("，成功获取资源，信号量值: %d\n", sem->value);
    } else {
        // 加入等待队列
        sem->wait_queue[sem->wait_count] = process_id;
        sem->wait_count++;
        printf("，资源不足，进程阻塞（等待队列长度: %d）\n", sem->wait_count);
    }
}

// V操作（信号）
void semaphore_signal(Semaphore* sem, int process_id) {
    printf("进程 %d 对信号量 %s 执行V操作", process_id, sem->name);
    
    if (sem->wait_count > 0) {
        // 唤醒等待进程
        int waken_process = sem->wait_queue[0];
        for (int i = 0; i < sem->wait_count - 1; i++) {
            sem->wait_queue[i] = sem->wait_queue[i + 1];
        }
        sem->wait_count--;
        printf("，唤醒进程 %d（等待队列长度: %d）\n", waken_process, sem->wait_count);
    } else {
        sem->value++;
        printf("，释放资源，信号量值: %d\n", sem->value);
    }
}

// 初始化IPC系统
void init_ipc_system() {
    printf("=== 初始化进程间通信系统 ===\n");
    
    // 初始化共享缓冲区
    shared_buffer.in = 0;
    shared_buffer.out = 0;
    shared_buffer.count = 0;
    shared_buffer.mutex = (Semaphore*)malloc(sizeof(Semaphore));
    shared_buffer.full = (Semaphore*)malloc(sizeof(Semaphore));
    shared_buffer.empty = (Semaphore*)malloc(sizeof(Semaphore));
    
    init_semaphore(shared_buffer.mutex, 1, "buffer_mutex");
    init_semaphore(shared_buffer.full, 0, "buffer_full");
    init_semaphore(shared_buffer.empty, BUFFER_SIZE, "buffer_empty");
    
    // 初始化消息队列
    message_queue.front = 0;
    message_queue.rear = 0;
    message_queue.count = 0;
    message_queue.mutex = (Semaphore*)malloc(sizeof(Semaphore));
    message_queue.not_full = (Semaphore*)malloc(sizeof(Semaphore));
    message_queue.not_empty = (Semaphore*)malloc(sizeof(Semaphore));
    
    init_semaphore(message_queue.mutex, 1, "queue_mutex");
    init_semaphore(message_queue.not_full, BUFFER_SIZE, "queue_not_full");
    init_semaphore(message_queue.not_empty, 0, "queue_not_empty");
    
    // 初始化哲学家
    for (int i = 0; i < MAX_PHILOSOPHERS; i++) {
        philosophers[i].id = i;
        philosophers[i].state = THINKING;
        philosophers[i].chopsticks[0] = (Semaphore*)malloc(sizeof(Semaphore));
        philosophers[i].chopsticks[1] = (Semaphore*)malloc(sizeof(Semaphore));
        
        char chopstick_name[32];
        sprintf(chopstick_name, "chopstick_%d", i);
        init_semaphore(philosophers[i].chopsticks[0], 1, chopstick_name);
    }
    
    // 设置相邻筷子关系
    for (int i = 0; i < MAX_PHILOSOPHERS; i++) {
        philosophers[i].chopsticks[1] = philosophers[(i + 1) % MAX_PHILOSOPHERS].chopsticks[0];
    }
    
    // 初始化读者-写者共享资源
    shared_resource.data = 0;
    shared_resource.reader_count = 0;
    shared_resource.read_mutex = (Semaphore*)malloc(sizeof(Semaphore));
    shared_resource.write_mutex = (Semaphore*)malloc(sizeof(Semaphore));
    
    init_semaphore(shared_resource.read_mutex, 1, "read_mutex");
    init_semaphore(shared_resource.write_mutex, 1, "write_mutex");
    
    printf("IPC系统初始化完成\n\n");
}

// 生产者操作
void producer(int producer_id, int item) {
    printf("\n--- 生产者 %d 生产物品 %d ---\n", producer_id, item);
    
    // 等待空缓冲区
    semaphore_wait(shared_buffer.empty, producer_id);
    
    // 获取互斥锁
    semaphore_wait(shared_buffer.mutex, producer_id);
    
    // 临界区：将物品放入缓冲区
    shared_buffer.buffer[shared_buffer.in] = item;
    printf("生产者 %d 将物品 %d 放入位置 %d\n", producer_id, item, shared_buffer.in);
    shared_buffer.in = (shared_buffer.in + 1) % BUFFER_SIZE;
    shared_buffer.count++;
    
    // 释放互斥锁
    semaphore_signal(shared_buffer.mutex, producer_id);
    
    // 通知有新物品
    semaphore_signal(shared_buffer.full, producer_id);
    
    printf("缓冲区当前物品数: %d\n", shared_buffer.count);
}

// 消费者操作
void consumer(int consumer_id) {
    printf("\n--- 消费者 %d 开始消费 ---\n", consumer_id);
    
    // 等待有物品可消费
    semaphore_wait(shared_buffer.full, consumer_id);
    
    // 获取互斥锁
    semaphore_wait(shared_buffer.mutex, consumer_id);
    
    // 临界区：从缓冲区取出物品
    int item = shared_buffer.buffer[shared_buffer.out];
    printf("消费者 %d 从位置 %d 取出物品 %d\n", consumer_id, shared_buffer.out, item);
    shared_buffer.out = (shared_buffer.out + 1) % BUFFER_SIZE;
    shared_buffer.count--;
    
    // 释放互斥锁
    semaphore_signal(shared_buffer.mutex, consumer_id);
    
    // 通知有空缓冲区
    semaphore_signal(shared_buffer.empty, consumer_id);
    
    printf("缓冲区当前物品数: %d\n", shared_buffer.count);
}

// 哲学家拿筷子
void pickup_chopsticks(int philosopher_id) {
    printf("\n--- 哲学家 %d 尝试拿筷子 ---\n", philosopher_id);
    
    philosophers[philosopher_id].state = HUNGRY;
    printf("哲学家 %d 感到饥饿\n", philosopher_id);
    
    // 拿左筷子
    semaphore_wait(philosophers[philosopher_id].chopsticks[0], philosopher_id);
    printf("哲学家 %d 拿起左筷子\n", philosopher_id);
    
    // 拿右筷子
    semaphore_wait(philosophers[philosopher_id].chopsticks[1], philosopher_id);
    printf("哲学家 %d 拿起右筷子\n", philosopher_id);
    
    philosophers[philosopher_id].state = EATING;
    printf("哲学家 %d 开始进餐\n", philosopher_id);
}

// 哲学家放筷子
void putdown_chopsticks(int philosopher_id) {
    printf("\n--- 哲学家 %d 放下筷子 ---\n", philosopher_id);
    
    philosophers[philosopher_id].state = THINKING;
    
    // 放下左筷子
    semaphore_signal(philosophers[philosopher_id].chopsticks[0], philosopher_id);
    printf("哲学家 %d 放下左筷子\n", philosopher_id);
    
    // 放下右筷子
    semaphore_signal(philosophers[philosopher_id].chopsticks[1], philosopher_id);
    printf("哲学家 %d 放下右筷子\n", philosopher_id);
    
    printf("哲学家 %d 开始思考\n", philosopher_id);
}

// 读者操作
void reader_process(int reader_id) {
    printf("\n--- 读者 %d 开始读取 ---\n", reader_id);
    
    // 更新读者计数
    semaphore_wait(shared_resource.read_mutex, reader_id);
    shared_resource.reader_count++;
    if (shared_resource.reader_count == 1) {
        // 第一个读者需要等待写者完成
        semaphore_wait(shared_resource.write_mutex, reader_id);
    }
    semaphore_signal(shared_resource.read_mutex, reader_id);
    
    // 读取共享数据
    printf("读者 %d 读取数据: %d（当前读者数: %d）\n", 
           reader_id, shared_resource.data, shared_resource.reader_count);
    
    // 更新读者计数
    semaphore_wait(shared_resource.read_mutex, reader_id);
    shared_resource.reader_count--;
    if (shared_resource.reader_count == 0) {
        // 最后一个读者离开，允许写者进入
        semaphore_signal(shared_resource.write_mutex, reader_id);
    }
    semaphore_signal(shared_resource.read_mutex, reader_id);
    
    printf("读者 %d 完成读取\n", reader_id);
}

// 写者操作
void writer_process(int writer_id, int new_data) {
    printf("\n--- 写者 %d 开始写入 ---\n", writer_id);
    
    // 获取写锁
    semaphore_wait(shared_resource.write_mutex, writer_id);
    
    // 写入共享数据
    int old_data = shared_resource.data;
    shared_resource.data = new_data;
    printf("写者 %d 将数据从 %d 更新为 %d\n", writer_id, old_data, new_data);
    
    // 释放写锁
    semaphore_signal(shared_resource.write_mutex, writer_id);
    
    printf("写者 %d 完成写入\n", writer_id);
}

// 发送消息
void send_message(int sender_id, int receiver_id, const char* content) {
    printf("\n--- 发送消息：%d -> %d ---\n", sender_id, receiver_id);
    
    // 等待队列不满
    semaphore_wait(message_queue.not_full, sender_id);
    
    // 获取队列互斥锁
    semaphore_wait(message_queue.mutex, sender_id);
    
    // 创建消息
    Message* msg = &message_queue.messages[message_queue.rear];
    msg->sender_id = sender_id;
    msg->receiver_id = receiver_id;
    strcpy(msg->content, content);
    msg->timestamp = time(NULL);
    
    message_queue.rear = (message_queue.rear + 1) % BUFFER_SIZE;
    message_queue.count++;
    
    printf("进程 %d 向进程 %d 发送消息: \"%s\"（队列长度: %d）\n", 
           sender_id, receiver_id, content, message_queue.count);
    
    // 释放队列互斥锁
    semaphore_signal(message_queue.mutex, sender_id);
    
    // 通知有新消息
    semaphore_signal(message_queue.not_empty, sender_id);
}

// 接收消息
void receive_message(int receiver_id) {
    printf("\n--- 接收消息：进程 %d ---\n", receiver_id);
    
    // 等待有消息
    semaphore_wait(message_queue.not_empty, receiver_id);
    
    // 获取队列互斥锁
    semaphore_wait(message_queue.mutex, receiver_id);
    
    // 查找发给自己的消息
    bool found = false;
    for (int i = 0; i < message_queue.count; i++) {
        int index = (message_queue.front + i) % BUFFER_SIZE;
        Message* msg = &message_queue.messages[index];
        
        if (msg->receiver_id == receiver_id) {
            printf("进程 %d 收到来自进程 %d 的消息: \"%s\"\n", 
                   receiver_id, msg->sender_id, msg->content);
            
            // 移除消息（简化处理，实际应该重新排列队列）
            found = true;
            break;
        }
    }
    
    if (found) {
        message_queue.front = (message_queue.front + 1) % BUFFER_SIZE;
        message_queue.count--;
        printf("消息队列长度: %d\n", message_queue.count);
    }
    
    // 释放队列互斥锁
    semaphore_signal(message_queue.mutex, receiver_id);
    
    // 通知队列不满
    semaphore_signal(message_queue.not_full, receiver_id);
}

// 打印系统状态
void print_ipc_status() {
    printf("\n=== IPC系统状态 ===\n");
    
    printf("共享缓冲区状态:\n");
    printf("  当前物品数: %d/%d\n", shared_buffer.count, BUFFER_SIZE);
    printf("  生产指针: %d, 消费指针: %d\n", shared_buffer.in, shared_buffer.out);
    
    printf("消息队列状态:\n");
    printf("  当前消息数: %d/%d\n", message_queue.count, BUFFER_SIZE);
    
    printf("哲学家状态:\n");
    for (int i = 0; i < MAX_PHILOSOPHERS; i++) {
        const char* state_str;
        switch (philosophers[i].state) {
            case THINKING: state_str = "思考"; break;
            case HUNGRY: state_str = "饥饿"; break;
            case EATING: state_str = "进餐"; break;
            default: state_str = "未知"; break;
        }
        printf("  哲学家 %d: %s\n", i, state_str);
    }
    
    printf("读者-写者状态:\n");
    printf("  共享数据: %d\n", shared_resource.data);
    printf("  当前读者数: %d\n", shared_resource.reader_count);
}

// 主函数 - 测试IPC系统
int main() {
    printf("操作系统实验 - Lab4: 进程间通信\n");
    printf("=================================\n");
    
    // 初始化系统
    init_ipc_system();
    
    // 测试生产者-消费者问题
    printf("=== 测试生产者-消费者问题 ===\n");
    producer(1, 100);
    producer(2, 200);
    consumer(3);
    producer(1, 300);
    consumer(4);
    
    // 测试哲学家就餐问题
    printf("\n=== 测试哲学家就餐问题 ===\n");
    pickup_chopsticks(0);
    pickup_chopsticks(2);
    putdown_chopsticks(0);
    pickup_chopsticks(1);
    putdown_chopsticks(2);
    putdown_chopsticks(1);
    
    // 测试读者-写者问题
    printf("\n=== 测试读者-写者问题 ===\n");
    writer_process(1, 42);
    reader_process(2);
    reader_process(3);
    writer_process(4, 84);
    reader_process(5);
    
    // 测试消息传递
    printf("\n=== 测试消息传递 ===\n");
    send_message(1, 2, "Hello Process 2!");
    send_message(3, 2, "Message from Process 3");
    receive_message(2);
    receive_message(2);
    
    // 显示最终状态
    print_ipc_status();
    
    printf("\nLab4 进程间通信实验完成\n");
    return 0;
}
