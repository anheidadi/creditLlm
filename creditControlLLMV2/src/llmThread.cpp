//
// Created by 87293 on 2025/9/23.
//
#include "llmModel.h"
#include "signalFunc.h"
#include <mutex>
#include <thread>
#include <vector>
#include <functional>
#include <queue>
#include <condition_variable>

// 全局线程池实现
class ThreadPool {
public:
    ThreadPool(size_t threads) : stop(false) {
        for (size_t i = 0; i < threads; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock, [this] { return this->stop || !this->tasks.empty(); });
                        if (this->stop && this->tasks.empty()) return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }
                    task();
                }
            });
        }
    }

    template<class F>
    void enqueue(F&& f) {
        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            tasks.emplace(std::forward<F>(f));
        }
        condition.notify_one();
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread& worker : workers) {
            worker.join();
        }
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};

// 全局线程池（3个线程）
ThreadPool& getThreadPool() {
    static ThreadPool pool(3);
    return pool;
}

// 全局UdpClient线程安全锁
std::mutex client_mutex;

// 修复：原代码中llmres应为llm_result
std::mutex mtx1;
std::mutex mtx2;
std::mutex mtx3;
LlmModel model1 = LlmModel();
LlmModel model2 = LlmModel();
LlmModel model3 = LlmModel();

// 通用任务函数（封装原函数逻辑）
void llmInferTask(UdpClient& client, int current_phase_num, int current_phase_time_number,
                  const std::vector<int>& phase_order_numbers, int last_phase_num, int next_phase_num,
                  const std::vector<float>& occupancy_datas, int model_id) {
    std::mutex* mtx = nullptr;
    LlmModel* model = nullptr;

    // 根据model_id选择对应模型和锁
    switch(model_id) {
        case 1:
            mtx = &mtx1;
            model = &model1;
            break;
        case 2:
            mtx = &mtx2;
            model = &model2;
            break;
        case 3:
            mtx = &mtx3;
            model = &model3;
            break;
        default:
            return;
    }

    std::lock_guard<std::mutex> lock(*mtx);
    int llm_result = model->llm_decision(current_phase_num, current_phase_time_number,
                                         phase_order_numbers, last_phase_num, next_phase_num,
                                         occupancy_datas);

    // 修复：llmres → llm_result
/*    if ((llm_result == 0 && control_delta_time >= min_delta_time && continue_time >= min_delta_time) ||
        (continue_time >= max_delta_time && control_delta_time > min_delta_time)) {
        std::cout << "=====/n=====/n----- EXECUTION" << model_id << " -----/n=====/n=====" << std::endl;

        // 线程安全调用UdpClient
        {
            std::lock_guard<std::mutex> client_lock(client_mutex);
            client.controlSignal();
        }
        last_control_time = current_control_time;  // 更新手控时间戳
    }*/
}

// 通过线程池执行任务
void executeWithThreadPool(UdpClient& client, int current_phase_num, int current_phase_time_number,
                           const std::vector<int>& phase_order_numbers, int last_phase_num,
                           int next_phase_num, const std::vector<float>& occupancy_datas) {
    // 提交三个任务到线程池
    getThreadPool().enqueue([=]() { llmInferTask(client, current_phase_num, current_phase_time_number,
                                                 phase_order_numbers, last_phase_num, next_phase_num,
                                                 occupancy_datas, 1); });
    getThreadPool().enqueue([=]() { llmInferTask(client, current_phase_num, current_phase_time_number,
                                                 phase_order_numbers, last_phase_num, next_phase_num,
                                                 occupancy_datas, 2); });
    getThreadPool().enqueue([=]() { llmInferTask(client, current_phase_num, current_phase_time_number,
                                                 phase_order_numbers, last_phase_num, next_phase_num,
                                                 occupancy_datas, 3); });
}