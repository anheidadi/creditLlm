#include "includeHeader.h"
#include "llmModel.h"
#include "llmModelV2.h"
#include <mutex>

/*LlmModel model= LlmModel();
LlmModelV2 model2=  LlmModelV2();
void infer1(){

    std::vector<int> phase_order_numbers = {0,1,2};
    int current_phase_num = 0;
    int current_phase_time_number = 5;
    int last_phase_num = 2;
    int next_phase_num = 1;
    std::vector<float> occupancy_data = {1.500000,8.333333,3.000000};
    int ntimes = 5;
    while (ntimes--) {
        int d = model.llm_decision(current_phase_num, current_phase_time_number, phase_order_numbers, last_phase_num,
                                    next_phase_num, occupancy_data);
        std::cout << "model1" << "decision: " << d << std::endl;
        std::cout << "model1" << "线程id" << std::this_thread::get_id() << "对象:" << &model << std::endl;
    }

}
void infer2() {
    std::vector<int> phase_order_numbers = {0, 1, 2};
    int current_phase_num = 0;
    int current_phase_time_number = 5;
    int last_phase_num = 2;
    int next_phase_num = 1;
    std::vector<float> occupancy_data = {1.500000, 8.333333, 3.000000};
    int ntimes = 5;
    while (ntimes--) {
    int d = model2.llm_decision(current_phase_num, current_phase_time_number, phase_order_numbers, last_phase_num,
                                 next_phase_num, occupancy_data);

    std::cout << "model2" << "decision: " << d << std::endl;
    std::cout << "model2" << "线程id" << std::this_thread::get_id() << "对象:" << &model2 << std::endl;
    }
}*/
int main(){
    int  a=(static_cast<int>(0x01 >>8) )| (static_cast<int>(0x02));
    printf("%02X",a);

//    thread if1(infer1);
//    thread if2(infer2);
//    if1.join();
//    if2.join();
//    std::this_thread::sleep_for(std::chrono::seconds(2));
//    delete model,model2;
    //std::cout << "decision 的数据类型: " << typeid(d).name() << std::endl;
}